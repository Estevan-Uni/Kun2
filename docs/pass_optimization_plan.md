# 传接球逻辑优化方案

> 目标：减少传统逐车测档与固定车球模型调参，优先提高比赛控球率、接球成功率，再争取进攻收益。本文件是基于当前仓库的设计方案，不代表已经实施或得到实车效果。现状与代码摘录见 [pass_logic_current_state.md](pass_logic_current_state.md)；力度测档替代方案、数据条件和实验设计详见 [kick_calibration_research.md](kick_calibration_research.md)。

**实施范围更新**：传球力度校准仅使用现有机器人、通信、视觉和软件日志，不改机器人端，也不增加测量设备。力度按两层自适应：Medusa 从球路更新减速模型，求接球点所需初速；Athena 从实际初速更新每车指令映射。下文涉及力度校准的备选模型和参数作为研究背景；具体实施顺序与验收以 [kick_calibration_research.md](kick_calibration_research.md) 为准。

**建议决策**：先做可复现基线和事件日志；第一版采用方案 A 的保守选点及有界在线校准。没有可信旧分档曲线时，使用第 8 节的共享先验冷启动。积累足够高质量反馈后，再选择 B 的在线辨识或 C 的数据驱动评分；接球队员频繁晚到时可叠加 D 的起脚窗口规划。各路线可逐步组合，验收都以实际控球为准。

| 要解决的问题 | 第一版可交付能力 | 后续研究空间 |
| --- | --- | --- |
| 测档低效 | 从真实起脚反馈更新每车/每模式的力度映射，限制学习幅度和样本质量 | 不依赖单车旧曲线的单调在线映射与主动选取安全样本 |
| 传球不稳 | 同步接球车与目标，重排 CUDA Top-K，允许安全短传、横传和回传 | 概率风险约束、对手行为与后续球权价值联合优化 |
| 模型依赖人工参数 | 记录并修正车/球到时误差，按置信度选择截球点 | 在线辨识两段摩擦、车辆运动分布与挑球落点 |

所有公式中的位置、距离、速度和时间建议统一为 `mm`、`mm/s`、`s`；物理放电命令使用单独的 `discharge_us` 或明确的固件档位字段，不能把二者都称为 `power`。文中阈值、候选数和学习率均是**待实验选择的参数**，不是现有代码的已验证值。

## 1. 先定义可观测的目标

一次传球在数据中必须能追踪以下四段：

1. **决策**：视觉 cycle、leader/receiver 编号、模式（平/挑/触球）、目标点、期望出球速度/落点、CUDA 候选分数、接球和对手预计到时、是否更换角色。
2. **实际下发**：Lua 系数后的力度、`regulateCheck` 后力度/拒绝原因、Athena 对应车号和硬件版本、`USE_LEVEL_OF_KICK`、`kickparam.ini` 映射后档位/放电时间、最终射频或 WiFi 包值。
3. **实际出球**：起脚证据（硬件反馈与球加速一致）、起脚时间、起脚车、视觉出球速度/方向、挑球首次落点或第二落点、置信度。
4. **结果**：目标区进入、接球车红外/控球持续帧、对手先触球、出界、超时、下一步射门；记录失败的具体原因。

在同一事件上标记 `pass_id`、`kick_cycle`、`model_version`、`source_config`，避免把前一脚的球速归给后一脚。现有 `ActionModule::sendAction()` 每帧写 `BallStatus::setCommand()`，Athena `zautoshootfit.cpp` 已有测档观测代码，可以借用事件和日志概念，但比赛样本要加严格匹配、异常剔除和质量分级。

至少区分两组标签：`kick_valid` 指本次出球速度/落点足以学习力度，`control_success` 指接球队员在限定窗口内先于对手稳定控球。前者只能使用出球初段视觉与硬件反馈判定；后者受接球队员、对手和战术影响。即使传球失败，也可能是一条有效力度样本；即使控球成功，遮挡后的球速观测也可能无效。

**主指标**：接球队员在目标附近稳定控球的比例，按平/挑、距离段、车号、场地、对手密度分桶。**约束指标**：对手先触球率、出界率、近点过冲率、指令到真实起脚延迟、预测到时绝对误差、拒踢/延迟踢次数、GPU/CPU 每帧耗时。所有数值门槛先用基线数据确定；首轮建议以相对变化和置信区间评估，不预设固定“成功率提升”数字。

## 2. 必须先消除的基线歧义

仓库 `Kun2/zss.ini` 是仿真普通 play 配置，`ZBin/zss.ini` 是当前实车 `TestKeke` 配置，两者连 `USE_LEVEL_OF_KICK`、摩擦都不同。`TestKeke` 通过 `task.zget -> GetBallV4` 扫测试档位，在 `ZAutoFit/flatparamtest` 开启时跳过 regulation；`Athena/zautoshootfit.cpp` 记录速度，`ZBin/data/level_of_kick/fit_data.py` 离线拟合，比赛映射在 `Athena/src/actionmodule.cpp::kickStandardization()`。实施前需在运行日志写出进程工作目录、配置路径及哈希、通信链路、车号/硬件版、相关开关。**不用 `TestKeke` 下发的 25..125 数值直接训练“期望球速 -> 档位”**，先核验实际射频/WiFi 放电单位和视觉实测速度。

建议先做无需新算法的核查项，避免让自适应吸收已知错误：

| 问题 | 代码 | 核查/处理 |
| --- | --- | --- |
| 紧急出球读对手循环上界疑为球员半径，未来位移乘帧率 | `GetBallV4.cpp:2017` | 确认越界和时间单位，按实际 5 帧时长预测并回放急迫起脚 |
| 平球所需速度减速项被整数除法消掉 | `BallModel.cpp:158,178` | 修正两个重载的 `1/2` 为浮点表达式，回放检查力度变化范围 |
| 旧 Receiver 算平传速度 | `messidecisionnew.cpp:1944` | 确定最终 Receiver 后再算力度；避免后续 `generateReceiverTime()` 改号后不重算 |
| NO_KICK 兜底不可达 | `messidecisionnew.cpp:2030` | 上限与阈值统一并记录触发次数 |
| GPU/CPU 球摩擦不一致 | `SkillUtills.cu:50`、`BallModel.cpp:27`、`SkillUtils.cpp:84` | 统一运行时参数来源，回放比较候选与到时差 |
| 截球搜索阈值依赖配置覆盖 | `SkillUtils.cpp:482`、`ZBin/zss.ini:389` | 启动时断言 `MinDeltaTime + acceptExtraDelta <= MaxDeltaTime`；记录有效窗口 |
| 角色编号与点位时间不同步 | `generateTarget()`、`generateReceiverAndTarget()`、Lua `matchStr` | 定义同一帧不可分割的 pass plan，记录实际任务接收车 |
| Regulation 历史共享 | `kickregulation.cpp:26` | `last_dirError` 按车维护，记录计算前后方向误差 |

## 3. 共同架构：一次性 PassPlan 与反馈事件

建议在 C++ 决策层形成不可变快照：

```text
PassPlan {
  plan_id, cycle, leader_id, receiver_id, mode, target,
  desired_exit_velocity_or_chip_range, receive_time,
  ball_arrival_time, enemy_earliest_time, safety_margin,
  score, confidence, expiry_cycle, model_version
}
KickEvent {
  pass_id, kick_cycle, kicker_id, commanded_speed,
  regulated_speed, physical_command_and_unit, radio_or_wifi,
  observed_exit_velocity, observed_direction,
  observed_landing_point, observation_quality
}
```

`PassPlan` 只是建议的数据契约，不要求第一阶段立刻重构全部 Lua 接口。可先保留 `CMessiDecisionNew` 现有 getter，但**必须等 `generateAttackDecision()` 中的 `judgeLeaderState()`、侧反击等覆盖逻辑结束后**，才根据最终的 leader/receiver/目标/模式/速度形成快照；`generateReceiverAndTarget()` 结束还不是最终时刻。Lua 两套 11v11 play 读取同一版快照，且在角色匹配后记录实际执行任务的机器人。发布条件为接球车有效、目标在场内、模式与力度一致且计划未过期；若重选 Receiver 或覆盖模式，应重新计算力度和可接球裕度，否则延迟起脚。起脚后冻结快照以便归因；未起脚时只有新方案收益超过迟滞阈值才切换目标/车号。

`pass_id` 可由 `(match_session, leader_id, first_plan_cycle)` 生成；从候选计划到硬件反馈允许多帧，但同一机器人同一时间只挂一个待观测起脚事件。球在射门/碰撞/遮挡/多人同时抢球状态下不更新力度模型。模型更新依赖真实测量而非“打算踢球”的命令。

**区分两种关联。** Athena 自己知道下发给哪辆车的物理指令，也能收到同车起脚反馈；若建立每车待观测队列并用时窗、模式和视觉起球核对，就可以在 Athena 本地在线校准“请求值 -> 实际出球”，不要求 `pass_id` 传到机器人固件。Medusa 的“为何选这脚、传给谁、是否控球”是另一条跨进程关联；当前没有现成 `pass_id`，第一阶段在两进程分别记录单调时间、视觉帧号（若可得）、车号、模式和命令值，离线匹配。需要实时把比赛结果反馈给选点器时，再扩展 Medusa 与 Athena 之间的消息字段或共享序号；不必为此改动射频/WiFi 固件包。任何时间窗内出现多条可能命令的样本标为 `ambiguous`，不用于力度学习。若本地反馈无法无歧义匹配，则退到赛后拟合、下场加载。

| 事实/数据 | 建议唯一拥有者 | 向其他模块暴露的内容 |
| --- | --- | --- |
| 最终接球车、目标、期望出球速度 | Medusa `MessiDecisionNew` | 同一 `PassPlan` 版本及有效期；Lua 只取该版本的 getter |
| 实际发出的硬件量、通信协议 | Athena 编码层 | `robot_id/mode/discharge_us(or level)/command_time`，按链路记录 |
| 起脚反馈、短时球轨迹 | Athena 视觉/通信层 | 起脚时间、速度/落点观测、质量码；与命令关联后才更新力度 |
| 控球结果与预测误差 | Medusa 回放/事件评估器 | 按 `pass_id` 聚合的结果标签、预测误差与原因 |

计划生命周期建议为 `proposed -> issued -> kicked -> observed -> settled`，另有 `expired/rejected/ambiguous` 终态。连续多帧重复发送同一踢球指令只生成一个 `issued` 事件；`kicked` 必须由硬件反馈或可靠球加速确认。`observed` 可以晚于 `kicked`，但在这段等待期，同车新一脚起球会使旧样本变为 `ambiguous`。实现时为每个状态定义超时和日志原因码。

## 4. 方案 A：轻量在线残差校准 + 保守重排序（推荐先做）

### 4.1 力度：用反馈修正旧映射，而不再逐车人工扫全档

保留 `kickStandardization()` 的旧曲线作为初始先验，对每车/平挑维护在线残差。设旧映射从期望出球速度 `v*` 得到基线档位 `u0(v*)`，实际观测为 `v_obs`。更新可以有两种等价工程表达：

```text
u = clamp(u0(v*) + delta_u[id, mode, speed_bin], u_min, u_max)
error = v* - v_obs
delta_u <- clamp(delta_u + eta * error / max(local_slope, slope_floor), -delta_max, delta_max)
```

或者维护实际出球速度相对理论速度的乘性残差 `r = v_obs / v_pred`，以 EWMA 更新 `r`，请求速度改为 `v*/r`。前者更适合直接改 Athena 最终档位，后者便于在 Medusa 期望速度层实现。**只选一个更新位置**，否则与 `BallModel`、Lua 0.8/0.9 系数、`regulateCheck` 多级补偿叠加，难以归因。推荐在 Athena 物理映射层修正最终档位，并让 Medusa 的传球几何速度保持物理语义。起脚时记录原始期望速度与最终放电值，短期可保留 Lua 系数但需在日志中展示；等模型稳定再逐个移除经验系数。

样本门控：硬件起脚确认、单车触球、球连续可见至少数帧、出球方向与指令差在容差内、没有边界/对手碰撞、视觉速度估计未饱和、档位未在上下限。质量差的样本仅记录不学习。`eta` 随样本置信度、局部斜率和历史方差缩小；每次更新和每场累计漂移设限，出现连续大误差、传球成功率下降或配置变化即回退旧映射。冷启动优先使用 `ZBin/kickparam.ini` 已有曲线；无可用曲线时用相邻硬件类型的保守先验，并限制出球范围。

式中的 `local_slope` 应是由同车同模式有效样本估计的 `dv_obs/du`；冷启动时可暂用经过验证的同硬件共享斜率，不能误用 `kickStandardization()` 原曲线的 `du/dv*`。斜率未知、接近零、符号异常或指令饱和时冻结更新。对挑传改用“首跳/可控落点距离误差”及相应局部斜率，不能把平球速度误差代入挑球模型。对运动中出球，`regulateCheck` 已考虑车球相对速度，在线映射只学习硬件指令到真实出球的剩余误差；可先用近静止且无碰撞的样本训练，再逐步纳入运动出球。

平球可用刚出球的 3-6 帧拟合反推 `v0`，同时估计场地摩擦；挑球必须用起飞事件和落点观测，不能拿地面球初速直接套同一公式。按车与平/挑分别维护样本数、残差和方差；存档采用原子写入、版本号与比赛结束落盘，比赛中仅内存更新，进程重启加载上次可信版本。

### 4.2 传球点：从“最高进攻分”转为“稳健控球优先”

保留 `CUDAModule::calculateBestPass()` 和 CUDA 硬安全过滤，但让它提供 Top-K 候选而非只提供全局最高分。在 `CPassPosEvaluate` 或 `CMessiDecisionNew` 做最终重排序：

下式是**有校准概率后的目标形式**；缺数据时先使用下文的确定性门槛和规则排序。

```text
margin_ours  = t_ball_at_receiver - t_receiver_ready
margin_enemy = t_enemy_earliest - t_ball_at_risk_point
J = w1 * P_control + w2 * continuation_value - w3 * turnover_cost
```

候选特征包括 Receiver 到点裕度、到点末速度、接球朝向、球终端速度、目标距边线和己方禁区距离、最危险对手到时裕度、kick/球模型不确定度。安全候选先按风险门槛过滤，然后比较进攻分；对方压迫强或传球不确定度高时，提高 `turnover_cost`，允许横传/回传/短传。现有 `passTooClose()` 对平传 2500mm 的门槛应做参数化，并用小场景实验逐步释放 1000–2500mm 区间；CUDA 当前采样围绕 receiver 且步长 350mm，短传还需补充球附近或脚下接应的低密度候选。对“无候选”场景应显式比较持球、转移和清球风险，而非只依赖计时强制挑传。

首版若尚无足够标注数据，**不要把手工分数称为概率**。可先定义可解释的确定性门槛：`t_receiver_ready + e_receiver < t_ball_at_target`、`t_enemy_earliest - e_enemy > t_ball_on_path`、`v_ball_at_target <= v_catch_limit`，并对边线/禁区及方向误差留余量。`e_receiver/e_enemy` 先取回放预测误差的保守分位数；没有数据时取固定安全余量并明确标为规则。通过门槛的候选按“接球余量、丢球代价、现有进攻分”排序。获得足够结果标签且通过概率校准检查后，才用真实 `P_control` 替换规则项。

候选生成分两层实施：先从 `CUDAModule` 已有的私有 `passPoints/chipPoints` 构造每个接球车及平/挑模式的 Top-K，补算评分并附上 cycle/模型版本，保留原最高分接口作对照；再注入少量短传/横传候选。短传不能简单放宽 `passTooClose()` 后直接入榜：应扩展现有 CUDA 安全核处理额外目标点，或先以 `SkillUtils::validShootPos/validChipPos` 做保守复核并对齐 CUDA 判定后再上线。普通传球核没有给 `nType.deltaTime/Q` 赋值，CPU 必须另算到时裕度和评分。近球目标只有在接球车可及时停稳、角度误差带内可控、没有禁区/出界风险时才放行。候选去重、目标变化上限及缓存可防止 350mm 网格随视觉抖动频繁跳点。

计划迟滞：若旧方案仍安全且新方案 `J` 仅略高，则保持旧 Receiver/目标至少短时间；当旧方案不安全、Receiver 不可用或出现近距离对手时立即重新选。需核查 Lua `matchStr` 的 Receiver 是否在同一帧绑定到 `PassPlan.receiver_id`。平传起脚必须满足 Receiver 到位或可预测到位，且 `margin_enemy` 大于统计模型误差的安全分位数。

### 4.3 车球截球：以短时实测误差修正现有预测

`SkillUtils::predictedInterTime()` 已有 `USE_NEW_INTERPREDICT` 路径、历史截球点、`predictBallArriveTime` 和 `predictMeArriveTime`。第一版在这两函数外维护短时残差，而不替换搜索框架：对连续球轨迹估计摩擦 `a_hat = -dv/dt`，用鲁棒中位数或指数滤波修正第一/第二减速段；对车辆按车号和速度区间估计 `t_actual - t_pred`，预测到点时间加上非负保守偏差及不确定度。实时截球比较用 `t_receiver + q_sigma_receiver` 与 `t_ball - q_sigma_ball`，避免对刚好擦边的点误判可接。必须先处理源码默认实车阈值 `0.05+0.08>0.1` 的空窗口；当前 `ZBin/zss.ini` 覆盖到 `0.08/0.35` 才有有效窗口。

场地变化用最近几十次高质量滑行片段缓慢更新，球碰撞/停球/视觉丢帧时冻结。车模型区分旧车/新车、底层 S 曲线模式；如果启用新底盘模式，优先复用 `predictedTimeChassisSCurve()`，避免用一套车辆到点时间评候选、另一套控制器执行。对 `SkillUtils` 的 15mm 全线搜索可在预测置信区间内先粗后细搜索，保留旧实现作为回退并比较周期耗时。

**优点**：改动位置集中，可解释、样本量要求低、可灰度。**局限**：残差按区间学习，强非线性、换球/场地突变时需要足够新样本。

## 5. 方案 B：在线动力学辨识 + 风险约束联合优化

在 A 的事件日志稳定后，建立共享“球轨迹预测服务”与“车辆到点分布服务”：

- 平球：滑动/滚动两段模型的切换速度与两段减速度在线估计；观测更新用鲁棒最小二乘/RLS，处理视觉速度噪声，并保持减速度正值及上下界。球到时返回均值和方差。
- 挑球：用起飞、首次落点、第二落点更新水平速度、飞行时间与弹跳衰减；视觉缺失时只输出低置信度预测并保持旧固定模型兜底。
- 车辆：按机器人编号、是否新车、速度方向、初速度状态估计到点时间偏差；用实际目标下发时刻至“到位且速度/朝向合格”的时刻构造到点时间标签，并对比现有 S 曲线预测与 `goCmuRush` 轨迹。`RobotPredictError` 只可提供视觉外推误差参考，不能直接当到点时间真值；第一版不改运动控制器。
- 力度：用单调约束的分段线性 `u -> v0` 与 `u -> chip_range` 模型，在线更新斜率与截距，求逆得到目标档位。比固定二次式更容易保持“力度越大、球速越大”，又避免全档扫描。稀疏区间保持先验与更大的不确定度。

候选点评价变为风险约束：`P(我方先控球) >= p_min`、`P(对手先截球) <= q_max`、目标在场地可控范围内，然后最大化下一步攻势价值。概率从到时分布和落点分布近似计算，保守性通过 `p_min/q_max` 调整；门前、落后追分时可适当放宽，但比赛首轮建议固定保守阈值。CUDA 负责几何候选与粗筛，CPU 对 Top-K 做不确定度计算，避免在 1792×16 的核内实现复杂概率模型。

辨识时先分清可观测量：平球离脚后连续可见、无碰撞的滑行段可估计减速度；若没有覆盖“滑动转滚动”的速度区间，就只能更新已观测区间或整体残差，不能声称识别了切换点。刚出球数帧同时受视觉滤波延迟影响，应把起脚时间和视觉延迟纳入拟合或剔除；挑球只有地面二维观测而无可靠飞行高度时，优先拟合落点分布，不强行辨识完整三维弹道。车辆到点时间以同一目标保持不变的任务片段为标签，区分“进入目标半径”和“低速、朝向稳定、可接球”两个完成条件。对手预测的不确定度要单独标定，不能直接套我方车辆误差。

**优点**：模型与决策目标一致，可适应场地和车辆变化。**代价**：要统一多处球模型调用并增加在线辨识状态，训练/验证周期更长；若一次性替换 `BallModel`、`SkillUtils`、CUDA 常量，回归风险较高。建议先让新服务 shadow 输出，逐路径迁移。

## 6. 方案 C：离线数据驱动的接球成功模型 + 在线校准

在 A 的数据采集基础上积累足够比赛传球，再训练轻量模型预测 `P_control` 和实际到点误差；可选逻辑回归、梯度提升树或小网络。训练特征只使用决策时可见数据：球/车状态、候选点、对手距离/到时、平挑类型、计划期望力度、当前映射版本与模型置信度。实际下发值与真实出球速度可用于事后分析和力度模型训练，不能泄露进决策时的选点评分。按比赛日期与场地分组切分训练/验证，防止同一段轨迹泄露到测试集；校准概率曲线后用作 Top-K 重排序，在线仅更新最后一层/校准偏置。

力度仍用 A 或 B 的物理校准。纯端到端强化学习直接选择力度和点位，当前数据闭环和反事实评估不足，不建议作为第一阶段。**优点**：能捕获手工分数没表达的相互作用。**代价**：需要大量高质量标注和明确的离线到实车分布漂移监控，可解释性和回退要求更高。

### C 的数据与评估约束

失败样本必须细分为“未起脚、方向偏、力度偏、接球车未到、被拦截、出界、视觉不确定”，否则模型会把不同原因混成一个低成功率标签。训练样本只有最终实际下发的传球；未选中的候选没有真实结果，不能把它们当作失败样本。离线评估先看已执行动作的概率校准（按概率分桶比较真实成功率）和预测误差，再用 shadow 模式记录“新模型会选哪个点”；**shadow 不能证明未执行候选的真实结果**，最终收益须通过有开关的训练赛对照验证。训练时须记录决策时刻可见的特征，避免使用起脚后观测、最终球速等未来信息预测选点成功率。

## 7. 方案 D：接应跑位与起脚窗口联合规划

前三种方案的选点部分主要比较“此刻传向何处”。另一条低数据需求路线是同时比较“现在踢、短暂等待接球队员到位、立即转移/清球”。对每个通过安全筛选的候选，构造少量离散起脚时刻 `t_kick`，预测接球队员在该时刻的位置与速度、球到点时刻、对手截球余量，以及 leader 在等待期间失去球权的风险。决策变量是 `(receiver, target, mode, t_kick)`，但实时计算仍限制在 CUDA Top-K 和短预测窗口内。

```text
for candidate in top_k:
    for t_kick in {now, short_wait_1, short_wait_2}:
        if leader_possession_survival(t_kick) below threshold: continue
        if receiver_not_ready_by_ball_arrival(candidate, t_kick): continue
        if opponent_can_intercept(candidate, t_kick): continue
        compare normalized_control_margin, waiting_turnover_risk, attack_value
```

先用当前帧的保守运动预测评估，且只有持球稳定、对手未近身、接球任务已下发并保持同一版本时才允许等待。`t_kick` 到期或对手压迫突然增大时立即重算，不能把“等待接球队员”实现成无期限禁止起脚。Lua 的 `getFlag()/getCanKick()` 与起脚技能是许可入口，必须核对 `ZAttackNew`、`GetBallV4` 的强制起脚路径是否尊重该窗口；紧急清球和射门保持最高优先级。实验中分别报告等待次数、等待时丢球率、Receiver 到位率和控球率，以免只看接球率而忽略持球阶段的损失。

首版的 `leader_possession_survival` 可实现为确定性“可等待”门槛：红外/球车距离支持稳定持球、最近对手保守到达时间大于候选等待时间加余量、leader 不在危险边线区域、当前技能未触发紧急起脚。没有足够数据前不称为生存概率。若候选计划持续被每帧重新生成，应以 `plan_id` 保持窗口和 Receiver 任务版本，避免计时器每帧归零。

**适用性**：当失败主要来自接球队员任务较晚、点位在几帧内仍有效时，D 可能比学习更复杂的车模型更快见效；当 leader 经常被紧逼时，等待成本高，D 应自动退化为“立即踢/转移”。它可作为 A 的增强模块，不要求先完成 B/C。

## 8. 无旧分档曲线的冷启动路线

“取消逐车测档”不等于第一脚可凭空知道每台车的放电响应。对新车、换球或换电容，应准备按硬件类型和踢球模式共享的保守先验，先限制允许的指令范围、优先选择容错大的近中距离平传；挑传、远距离或高压场景在不确定度过大时退回可信策略。每次高质量起脚只更新发生区间附近的映射，并保持映射单调及放电边界。这样可取消每台车比赛前完整扫档，但仍保留少量安全的功能检查和比赛中持续校准。

可把冷启动视为 A/B 的另一初始化方式：`共享硬件先验 -> 车号个体偏置 -> 随实测逐步释放指令范围`。如果赛规或场地不允许探索，则采用“只从正常战术起脚学习”，不为了收集样本牺牲控球率。新车在样本不足时的性能承诺应表述为**受约束的可用性**，不能宣称已达到完成校准的精度。

## 9. 方案比较与选择

| 方案 | 实施前提 | 覆盖三项课题 | 风险/周期 | 适用选择 |
| --- | --- | --- | --- | --- |
| A 轻量残差 + 保守重排序 | 可靠起脚和接球事件、部署参数核对 | 在线力度、控球优先选点、短时车球修正 | 低到中，最早形成实车闭环 | 默认首选 |
| B 动力学辨识 + 概率约束 | A 的日志与稳定接口 | 三项均更完整，能量化不确定度 | 中到高，需跨模块迁移 | 有持续实车实验时间 |
| C 数据驱动评分 | 大量跨场地比赛数据与标签 | 有机会改善复杂场景的选点，力度仍依赖 A/B | 数据需求高，收益待对照实验验证 | A/B 后续研究方向 |
| D 接应与起脚窗口 | 稳定的持球/压迫判断，角色任务可追踪 | 优化任务时序和控球裕度；力度、球车模型仍依赖 A/B | 中等，需防止等待时丢球 | 接球车常晚到、leader 可稳定持球 |

共同的冷启动约束：A 若有可信 `kickparam.ini` 可沿用作先验；没有时使用上节的硬件共享曲线和保守放电边界。B 的在线辨识也需要这一初值。C 不能单独解决物理力度映射。

**按资源选择**：只有短期训练赛窗口时做 A，并优先修复计划一致性；失败集中在接球车晚到且 leader 可稳定持球时加入 D；能持续采到跨场地反馈时扩展 B；积累了足够独立比赛和失败原因标签后再做 C。课题报告可把 A 作为工程基线、B 或 D 作为主要算法创新、C 作为数据规模允许时的拓展实验。

建议推进顺序 `基线核验 -> A 上线 -> 按失误原因选择 D 或 B -> C 作为研究扩展`。这是一条可渐进实施的路线，方案之间不要求互斥。

## 10. 对应代码修改面

| 模块 | 最小改动 A | 扩展 B/C/D |
| --- | --- | --- |
| `Medusa/src/Algorithm/messidecisionnew.cpp` | 先锁定最终 Receiver，再计算力度/起脚许可；在所有状态覆盖后发布计划快照；目标迟滞 | B/C 用概率约束选 Top-K；D 计算起脚窗口 |
| `Medusa/src/CUDAModule/CUDAModule.cpp/.h` | 暴露 Top-K 及候选接球车/到时/模式/速度；保持原最佳点接口回退 | 接受统一球/车预测参数并返回不确定度粗筛 |
| `Medusa/src/CUDAModule/SkillUtills.cu` | 统一场地、摩擦与车辆参数的传入，核对核内索引和耗时 | 只保留几何粗筛/廉价风险边界 |
| `Medusa/src/Algorithm/passposevaluate.cpp` | 短传距离阈值参数化；加控球风险重排序，保留旧分数 | 接入校准概率模型 |
| `Medusa/src/Utils/SkillUtils.cpp` | 记录球/车预测误差，给 `predictBallArriveTime`、`predictMeArriveTime` 加有界残差 | 共享辨识服务；截球点粗到细搜索 |
| `Medusa/src/Algorithm/kickregulation.cpp` | 按车维护历史，记录角度/速度前后值 | 将方向预测残差纳入学习，但不与力度残差重复更新 |
| `Medusa/src/Algorithm/BallStatus.cpp` | 记录直接硬件反馈与无反馈时的推断来源；关联最近 10 帧命令但不将命令当起脚 | 把反馈质量传给跨进程事件日志 |
| `Athena/src/actionmodule.cpp` | 记录最终档位与下发单位；在线残差在物理映射层应用 | 单调分段力度模型 |
| `Athena/src/vision/zautoshootfit.cpp` | 复用观测机制，新增比赛起脚事件匹配与样本门控；保留 TestKeke 仅作离线对照 | 落点/球轨迹在线辨识 |
| `ZBin/lua_scripts/play/Nor/*` | 两个 2026 play 统一读取最终计划，核对 `matchStr` 和任务车号 | D 传递起脚许可窗口，并核对 `zattackNew/zget` 是否执行强制起脚 |

### 10.1 最小接口与数据生命周期

第一阶段建议新增**建议性**结构，不要求立即改变现有 CUDA 内存布局或 Lua 技能签名。`PassCandidate` 只承载一次视觉帧内可计算的量，`PassPlan` 承载所有决策覆盖完成后的唯一执行选择；二者不能互换。下方是第 3 节 `PassPlan/KickEvent` 的实现字段展开，事件 ID 应由实际起脚匹配确定，不能在每帧计划更新时无限生成新起脚事件。

```text
PassCandidate {
  vision_cycle, receiver_id, mode, target_mm,
  requested_exit_mmps_or_chip_range_mm,
  receiver_eta_s, ball_eta_s, enemy_eta_s,
  legacy_score, source_grid_or_extra, validation_flags
}
PassPlan {
  plan_id, vision_cycle, leader_id, receiver_id,
  mode, target_mm, requested_exit_mmps_or_chip_range_mm,
  expiry_cycle, candidate_source, prediction_version
}
KickSample {
  local_event_id, robot_id, mode, protocol,
  request_value_and_unit, physical_command_and_unit,
  command_time, kick_time, feedback_source,
  measured_exit_mmps_or_landing_mm, quality_flags,
  mapping_version, config_hash
}
```

`PassPlan` 在 `generateAttackDecision()` 的 `judgeLeaderState()`、侧反击/换车覆盖之后构造；此时再对 `receiver_id/mode/target/力度` 做一次一致性校验。若普通 play 的 `matchStr` 实际将 Receiver 分配给别的车，标记 `role_mismatch` 并禁止将该样本用于选点学习；若能在任务生成前修正匹配，则重新发布新版本计划。起脚车由技能执行时的实际任务车号确定，不以原计划中的 leader 代替实际命令记录。

Athena 为每车维护有界待命令队列，不沿用 `AutoShootFit` 当前单组全局 `power/kicker_team/i` 状态。命令入队时记录映射前请求、映射后物理量及协议；连续帧相同请求只更新有效时间窗。硬件起脚边沿和球加速分别记录来源；同一车同一窗口存在多条可能命令、其他车近球或视觉遮挡时标记 `ambiguous`。`BallStatus` 的 `IsBallKickedOut(num)` 在无硬件反馈时可能依赖最近 10 帧命令及红外/球速推断，不能与直接硬件反馈赋同等可信度。

### 10.2 第一版选点器的可实现伪代码

```text
candidates = cuda_valid_pass_points + separately_validated_extra_points
for c in candidates:
    if not field_and_rules_valid(c): continue
    receiver_late = c.receiver_eta_s + q_receiver_error(c.receiver_id)
    ball_early_at_target = c.ball_eta_s - q_ball_time_error(c.mode)
    if receiver_late + ready_buffer_s >= ball_early_at_target: continue
    if terminal_speed(c) > catchable_speed(c.receiver_id): continue
    enemy_margin = min_over_pass_path(
        enemy_arrival_early - ball_arrival_late)
    if enemy_margin <= safety_buffer_s: continue
    c.rank = lexicographic_rank(control_margin, turnover_risk,
                                normalized_legacy_score)
selected = apply_switch_hysteresis(previous_plan, best_rank(candidates))
if no selected: compare_hold_reposition_clear_under_current_rules()
```

这里的 `q_*_error` 来自各速度段/车型/场地的回放误差上分位；样本不足时用明确的固定保守值。敌方到时比较应沿平球轨迹或挑球可截区间取最小裕度，仅比较终点会漏掉中途拦截。`ready_buffer_s` 包含接球车减速、朝向稳定和任务传输延迟。第一版 `robust_score` 是规则分，不报告为概率；方案 B/C 才将其替换为经过校准的 `P_control`。如规则过滤使候选长期为空，应分析拒绝原因直方图，逐项调整模型/阈值，不能盲目放宽所有门槛。

### 10.3 第一版力度更新边界

以平球为例，Athena 本地模型的输入是**实际进入当前通信链路的物理指令** `u_sent`，目标是观测的刚出球速度 `v0_obs`；`desired_exit` 只作为求逆目标。先验证 `USE_LEVEL_OF_KICK`、射频/WiFi 与固件字段的单位，再决定旧 `kickparam.ini` 能否当先验。每个 `(robot_id, hardware_version, protocol, mode)` 独立维护偏置、斜率置信度、样本数和最后更新时间；样本只修改其邻近指令区间，输出必须单调、有界。

```text
if quality_ok and unique_command_match and slope_confident:
    error = requested_exit - observed_exit
    proposed_delta = learning_rate * error / measured_dv_du
    delta[robot, mode, bin] = bounded_update(proposed_delta)
else:
    record_rejection_reason_without_learning()
```

对挑球将 `requested_exit/observed_exit` 换为明确的首跳或可控落点距离，并把落点识别错误、第二次弹跳和禁区边界样本单独处理。状态异常时只冻结在线更新，不改变本次物理指令；回退的是后续指令使用的上一个可信映射版本。比赛进程可只读已发布版本，训练结果在安全时点交换版本，避免实时线程边计算边改系数。

## 11. 实验、验收和回退

1. **基线**：冻结当前二进制与配置，采集至少跨车号、短/中/长平传、挑传、静止/移动出球、不同场地的事件。用 `TestKeke` 对照测档数据，但比赛统计独立记录。先确认运行目录、实际链路、起脚检测误报率。
2. **离线回放**：同一视觉/指令日志同时运行旧、新模型。比较出球速度 MAE、车/球到时 MAE、接球前安全裕度排序、计划切换频率和每帧耗时。仅当记录完整率与误报率达标才启用在线更新。
3. **仿真/A-B**：先 shadow（新方案只记录），再启用单车或训练赛局部时段。固定相同比赛对手与初始布阵做对照；对成功率报告样本量和置信区间，避免几脚球下结论。
4. **实车逐级上线**：先确认计划一致性并上线保守选点，再启用力度修正，最后启用车球预测；每一步都有单独开关。连续质量差样本、模型参数越界、接球率下降、GPU/CPU 超预算、视觉不可用时立即回退旧值/旧模型。
5. **正式验收**：以控球成功率和对手先截球率为主，确保出界率、拒踢率、指令延迟、每帧决策时间无显著恶化；现场使用与离线回放同一模型版本和参数哈希。

**统一统计口径**：同时报告“计划层”和“实际起脚层”。计划层以发布且进入技能执行的 `PassPlan` 为分母，衡量角色错配、计划过期、拒踢和等待期间丢球；起脚层以确认真实踢出的传球为分母，衡量出球误差、接球和对手截球。只统计成功起脚会漏掉方案 D 的等待代价和 regulation 拒踢；把未起脚计划当成传球失败又会混淆硬件与决策问题。

| 指标 | 分子/分母或误差定义 | 必须同时报告的切片 |
| --- | --- | --- |
| 接球稳定控球率 | 目标 Receiver 先于对手接触，并连续满足预先固定的控球时间窗 / 已确认起脚的传球 | 平/挑、距离段、压迫程度、车号、场地 |
| 被对手先触球率 | 对手在我方稳定控球前先触球 / 已确认起脚的传球 | 传球线被截与目标附近争抢分开 |
| 计划执行率 | 同一计划版本由预期 leader 向预期目标真实起脚 / 已进入技能的计划 | 角色错配、拒踢、过期、紧急覆盖分开 |
| 出球误差 | 高质量样本的 `v0_obs - v0_target` 或挑球落点距离误差；同时报告绝对误差与偏差 | 车号、模式、指令区间、通信协议 |
| 到点误差 | 实际达到“位置 + 速度/朝向合格”时刻减去发任务时预测时刻 | 车型、初速度、移动方向、目标是否变化 |
| 实时开销 | `calculateBestPass`、CPU Top-K、计划终判及总决策时间的高分位 | 仿真/实车、候选数量和 GPU 型号 |

控球时间窗、位置半径、误差分位数和 A/B 开关在看结果前固定；对同一场比赛中的连续传球，置信区间按比赛或回合聚合，避免把高度相关的每脚球当作独立样本。分别展示“所有真实传球”和“可用于学习的高质量样本”的数量，解释被剔除样本的原因分布。对 C/D 的未执行候选，回放只能证明模型输出和时间开销，不能证明其反事实控球结果。

## 12. 关键实施边界

- 传球成功和力度误差是两个反馈：对手抢断、接球队员未到位时，不能按失败直接调踢球档位；只有高质量出球观测才校准力度。
- 刚出球速度、球减速、接球队员到时应分开估计。不能把场地摩擦变化直接误归因为踢球力度变化。
- 平球速度单位主要是 mm/s，挑球参数在不同接口可能表示首跳距离、速度或放电档位；`TestKeke` 是扫档测试。跨 Medusa、Athena、固件边界须显式单位类型及日志字段。
- 初始场地、硬件版本及通信协议不同，参数按设备和模式隔离；对未知设备/缺失系数按安全策略处理。
- 调用链已有 CUDA 同步、复杂 `SkillUtils` 截球搜索和多路径 play。上线时保留性能预算与原路径回退，不在实时循环进行磁盘写入、模型训练或动态分配大对象。

## 13. 可执行的迭代顺序

| 阶段 | 具体交付 | 进入下一阶段的证据 |
| --- | --- | --- |
| 0：基线与已知错误 | 固定运行配置/协议清单；修复 `BallModel` 整数除法、Receiver/力度顺序、急迫循环与时间单位；为两套 11v11 play 记录最终角色 | 同一视觉回放下能重现目标/车号/指令，确认真实放电单位和命令链路 |
| 1：事件与观测 | Medusa 计划日志、Athena 最终命令/起脚/球轨迹日志、离线事件关联器及质量码 | 无歧义事件比例、起脚误报率和速度/落点估计误差在预先确定的基线范围内 |
| 2：保守选点 | CUDA Top-K、接球余量重排、目标/角色迟滞、短传候选灰度开关 | 回放中接球余量和方案稳定性改善；仿真/训练赛未增加明显被截与出界 |
| 2b：起脚窗口（可选） | 对 Top-K 比较立即起脚与短暂等待；持球压力门控、超时退出、技能许可核查 | Receiver 到位率改善，等待期间丢球和整体控球率未恶化 |
| 3：在线力度 | 每车/每模式有界残差，先 shadow 再单车、再全队启用；未知车使用共享先验 | 同一距离/模式分桶的出球误差改善，且没有指令饱和或控球率退化 |
| 4：车球自适应 | 先记录预测误差，再上线摩擦/车辆残差；B 模型逐用途 shadow | 不同速度段、场地、底盘版本的到时误差降低，实时预算达标 |
| 5：数据模型（可选） | C 的结果标签、跨比赛验证、概率校准、Top-K shadow | 校准和对照实验均支持替换规则排序 |

阶段 0 的修复和阶段 1 的日志可以并行开发，但评估模型增益时应先冻结修复后的基线，避免把已知 bug 修复误算成在线学习收益。每次上线只改变一个决策环节，并保留开关、参数版本和原路径回退。

## 14. 场景与反例测试

| 场景 | 期望检查 | 失败时的处理 |
| --- | --- | --- |
| Receiver 在计划后被重新匹配 | 最终车号、目标、平/挑模式与力度同版；旧计划作废 | 延迟起脚或重算，记录 `plan_changed` |
| 最优候选高分但接球队员晚到 | 到点余量未过门槛，尝试次优安全点或持球 | 不把 CUDA 分数当控球保证 |
| 近距离横传被 2500mm 限制 | 扩展候选通过同一对手安全检查，验证球末速和刹车能力 | 未过门槛则维持原限制 |
| 射频与 WiFi 切换、`USE_LEVEL_OF_KICK` 改变 | 检测模型键变化和物理指令单位，隔离历史样本 | 冻结学习并退回对应链路先验 |
| 球碰撞、遮挡或连续两脚相邻 | `kick_valid=false` 或 `ambiguous`，不更新力度 | 仅用于失败分类/人工回放 |
| 新场地摩擦突变或换球 | 球预测残差持续增大，降低短传/擦边方案信心 | 暂用保守参数并等待高质量滑行样本 |
| 对手提前压迫近点 | 对手到时余量和丢球代价升高 | 选更安全横/回传，必要时清球 |

示意：若候选 A 的接球车预计 `0.62s` 到点、球 `0.70s` 到点，而最近一批车到点误差上分位为 `0.12s`，则保守到点时间 `0.74s`，A 不应因 `0.08s` 的名义裕度通过；候选 B 即便进攻分较低，只要有更大稳健裕度就可胜出。这里的数字仅用于说明判据，实际误差分位须从本队数据估计。

## 15. 结果呈现建议

课题报告按“修复基线 -> 加观测 -> 选点 -> 力度 -> 预测”的消融顺序报告，至少展示：平/挑传按距离分桶的出球误差分布、接球/对手到时误差分布、角色切换与无候选频次、控球/被截/出界率、每帧耗时的高分位。给出各组样本量、置信区间及不同场地/车号的结果；只用训练赛总胜率不能定位传球改进来自哪里。没有足够样本时如实报告趋势与不确定性，不宣称已达到稳定提升。
