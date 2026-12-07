# 比赛中踢球映射在线修正：首版实现与验证

## 状态

首版已接入 Athena，逐车、平球/挑球分开记录和估计修正量。默认配置为影子模式：在线收集样本、计算候选比例并写日志，但不改变比赛踢球命令。`ShadowMode=false` 才会把已配置的 `FLAT_SCALE` 或 `CHIP_SCALE` 用于实际目标。

首版目前完成代码路径和公式级验证，尚未完成编译、影子日志检查或实车对照验收。当前工作环境未发现 `qmake` 或 Qt 开发头文件，因此 Athena 编译未能运行；启用实车修正前必须先在有 Qt 的构建环境完成这些验证。

## 代码实现与当前行为声明

本节描述的是当前仓库中代码实际执行的行为，后续章节中的“建议”“应验证”属于后续工作，不代表已有功能。

**已经写入代码的功能：**

- 从 `kick_adaptive.ini` 读取启用开关、影子模式、样本窗口、阈值、学习率、步长、比例边界、目标区间和观察条件；从各机器人配置节读取平球与挑球应用比例和候选比例。
- 仅在 `Enabled=true`、非仿真、非测试且事件属于当前己方队伍时接收有效在线样本。命令调整与登记还要求现有 `USE_LEVEL_OF_KICK=true`，因为两个编码调用点位于该映射开关分支内。
- 在射频和 WiFi 编码路径登记命令；通过机器人回传状态的上升沿识别起脚，再从 Athena 视觉维护数据得到平球速度或挑球预测距离。
- 对各车、各踢法单独维护固定长度批次。默认 5 个有效样本中至少 3 个异常时，以异常样本的对数误差中位数更新比例，并写回 INI 和 CSV。
- 默认影子模式只推进 `*_PROPOSED_SCALE`；只有 `ShadowMode=false` 时，`*_SCALE` 才乘入映射前目标。代码不自动把候选复制为应用比例。

**当前没有实现的功能：**

- 没有在线重拟合或直接修改 `kickparam.ini` 的多项式/线性曲线系数；首版只使用单一乘法比例调整映射输入。
- 没有对挑球真实落地触地点做视觉确认，使用的是 Athena 稳定后的 `best_predict_pos` 预测落点。
- 没有覆盖高速带球起脚、所有碰撞、球种变化等环境因素；不符合筛选条件的事件会丢弃，筛选通过也不等于完全排除了干扰。
- 没有在本环境完成 Athena 编译、仿真运行、实车日志审查或 A/B 效果验证。
- `Enabled`、`ShadowMode` 和在线阈值等 INI 项在构造时读取；运行中刷新的是仿真、测试和队伍颜色门控值，不支持在线热改滤波参数。

所以目前交付的是“基于现有静态曲线的逐车/逐模式输入比例在线候选”，不应描述为“比赛中自动重拟合整条映射函数”。

## 现有链路

赛前测档在 [`TestKeke.lua`](../ZBin/lua_scripts/play/Test/TestKeke.lua) 中轮换机器人、按档位生成踢球命令。Medusa 将平球速度或挑球距离作为物理请求传给 Athena。Athena 的 [`kickStandardization()`](../Athena/src/actionmodule.cpp) 根据 `kickparam.ini` 中对应车号的 `FLAT_A/B/C/MIN/MAX` 或 `CHIP_A/B/MIN/MAX`，将物理请求变为踢球输出值。

赛前观测由 `CAutoShootFit` 采集：平球使用球速，挑球使用 `ChipSolver` 预测落点。比赛中的新采集复用 Athena 已有视觉维护结果和机器人踢球回传，不从 Lua 的战术角色推断哪辆车实际踢球。

```text
Lua task.zget / task.zpass
  → Medusa 发送目标速度或挑球距离、车号、kick mode
  → Athena encodeVelLegacy / encodeWifiCmd
  → 按 kickparam.ini 静态映射并发送
  → 机器人反馈 flat/chip kick 状态
  → Athena 视觉跟踪球速或挑球预测落点
  → 逐车、逐模式写入 online_adaptation.csv
  → 五个可信样本中超过阈值的样本至少三个时，更新比例候选
```

## 首版改动与调用关系

- 封装逻辑位于 [`zautoshootfit.cpp`](../Athena/src/vision/zautoshootfit.cpp) 的 `KickAdaptation`，由 `CAutoShootFit` 持有。它管理待匹配命令、起脚事件、视觉观测、五样本分组、候选比例、配置落盘和 CSV 日志。
- [`zautoshootfit.h`](../Athena/src/vision/zautoshootfit.h) 增加调整目标、登记编码命令、接收踢球状态的接口。
- [`actionmodule.cpp`](../Athena/src/actionmodule.cpp) 在平球/挑球静态映射前调用 `adjustKickTarget()`，并在编码后调用 `recordKickCommand()`；射频和 WiFi 两条路径都经过插入点。
- [`communicator.cpp`](../Athena/src/communicator.cpp) 将每车 `flat`、`chip` 状态交给 `getKickStatus()`。首次状态只建立基线，后续上升沿才与最近一次同车、同模式命令配对，避免启动或切队时把已有高电平误记为新踢球。
- [`visionmodule.cpp`](../Athena/src/vision/visionmodule.cpp) 原本每帧调用 `CAutoShootFit::run()`；该入口现在也推进在线球观测状态机，无需增加新调用点。
- [`kick_adaptive.ini`](../ZBin/kick_adaptive.ini) 存放在线阈值、滤波参数、逐车平挑比例和影子候选值。
- [`TestKeke.lua`](../ZBin/lua_scripts/play/Test/TestKeke.lua) 未修改；其他 Lua 调用脚本也未修改。

### 文件职责和接入点

| 文件 | 本次职责 | 是否改动 |
| --- | --- | --- |
| `Athena/src/vision/zautoshootfit.cpp` | `KickAdaptation` 实现；管理配置、命令快照、状态沿、视觉观测、样本批次、比例更新和 CSV | 是，核心实现 |
| `Athena/src/vision/zautoshootfit.h` | 对 `CAutoShootFit` 暴露目标调整、命令登记、踢球状态接收接口，并持有封装对象 | 是，接口接线 |
| `Athena/src/actionmodule.cpp` | 在两种通信编码函数中，静态映射前调整目标，编码后保存本次命令 | 是，必要接入 |
| `Athena/src/communicator.cpp` | 把机器人回传的 flat/chip 状态送入适配器；同时保留原有赛前测档状态处理 | 是，必要接入 |
| `Athena/src/vision/visionmodule.cpp` | 每个视觉周期调用 `CAutoShootFit::run()`，驱动起脚后的观测和样本判定 | 否，复用已有调用 |
| `ZBin/kick_adaptive.ini` | 开关、阈值、滤波参数、逐车逐模式比例和候选比例 | 新增 |
| `.gitignore` | 允许上述 INI 纳入版本控制 | 是，1 条规则 |
| `TestKeke.lua` 和其他 Lua | 赛前测试和比赛策略不参与在线样本筛选 | 否 |

调用顺序是：`actionmodule.cpp` 发送物理请求前调用 `adjustKickTarget()`；静态 `kickStandardization()` 根据现有赛前标定曲线算出放电字段；编码后调用 `recordKickCommand()` 保存快照。机器人回传由 `communicator.cpp` 送入 `getKickStatus()`。视觉周期中，已有 `CAutoShootFit::run()` 调用读取球和车的维护结果，完成有效性筛选并更新样本。所有在线逻辑都集中在 `zautoshootfit.cpp` 内的 `KickAdaptation`，没有新增 Lua 调用或改动传球策略。

## 样本定义与筛选

每个事件使用静态映射前的原始物理请求作为目标：平球单位为 `mm/s`，挑球单位为 `mm`。修正比例作用于目标输入，再送入现有赛前拟合曲线；静态曲线系数不被在线覆盖。

### 平球

1. Athena 编码命令时保存车号、模式、原始速度目标、实际送入静态曲线的目标以及编码输出字段。
2. 收到该车 `flat` 踢球状态的上升沿后，要求球和车位置有效、球在车 `450 mm` 范围内，且起脚时车速不超过 `500 mm/s`。
3. 随后最多观察 12 个视觉处理周期，取球速峰值；窗口内曾由有效视觉帧确认 `_flat_pass` 且速度至少 `500 mm/s` 才接纳，避免只检查窗口末帧而漏掉短暂确认状态。

### 挑球

1. 以同样方式将 `chip` 命令和回传状态配对，并应用相同的车速门槛。
2. 等待球状态机确认 `_chip_pass`，并要求 `best_predict_pos` 连续 3 帧变化不超过 `80 mm`。
3. 视觉线程处理起脚事件时记录机器人位置，并计算到稳定预测落点的距离作为实测挑球距离。由于回传事件与视觉线程异步，这个起点可能比真实起脚晚一个视觉周期；120 帧仍未得到稳定落点则拒绝该样本。

通信字段被截断、命令模式不匹配、命令与回传间隔超过 1 秒、目标超出配置的已标定范围、球车位置无效、球不在车附近、起脚车速超过门槛或观测不可靠的事件均不会进入五样本窗口。拒绝原因也写入日志。首版因此只从比赛中的低速起脚学习，不把车体运动速度混入静态映射偏差。

样本是可信的已确认起脚，不是每帧重复命令。统计键按车号和模式分开；平球样本不会改变挑球比例。`online_adaptation.csv` 的 `sample` 行保存 `target`、实际送入映射的 `adjusted_target`、`observed`、`log_ratio`、异常标记和比例；`rejected` 行保存拒绝原因；`batch` 行保存五样本判定与新候选比例。`sent_field` 在 WiFi 路径记录微秒字段，在射频路径记录最终字节值，截断的射频样本会单独拒绝。

### 一次踢球事件的状态流转

```text
命令编码完成
  → 按 team/robot 保存最近命令快照和时间戳
  → 首次收到状态时只初始化 flat/chip 状态基线
  → 后续检测到 flat 或 chip 从 false 变为 true
  → 检查最近命令是否同模式、是否在 1 秒内、是否被编码截断
  → 检查起脚位置、球车距离和机器人速度
  → 建立一个视觉观测任务
  → 平球在 12 帧窗口取有效球速峰；挑球等稳定预测落点
  → 合格事件写入该车该模式的 5 样本批次
  → 批次达到 5 个可信样本后作一次更新或保持
```

状态基线用于避免 Athena 启动或切换运行模式时，机器人回传已经处于高电平而被误判为新踢球。若 flat 和 chip 同时出现上升沿，事件会标记为歧义并丢弃，同时消费对应命令快照，避免该快照被下一次回传误配。切换仿真/实车、测试/比赛或队伍颜色时，未完成命令配对、视觉观测和样本批次都会清空；已持久化的比例不会因此重置。

### CSV 字段说明

日志默认为 `data/level_of_kick/online_adaptation.csv`，代码会尝试在 `ZBin/data/level_of_kick/` 下创建目录。每行包含：

| 字段 | 含义 |
| --- | --- |
| `event` / `timestamp` | `sample`、`rejected` 或 `batch` 事件及 UTC 时间 |
| `team` / `robot` / `mode` | 队伍编号、车号、`flat` 或 `chip` |
| `target` | 原始物理目标：平球为速度，挑球为距离 |
| `adjusted_target` | 实际送入赛前映射曲线的目标；影子模式下等于原目标 |
| `observed` / `log_ratio` | 视觉实测值及 `ln(observed / target)` |
| `anomaly` | 相对误差是否超过配置阈值，1 为异常 |
| `applied_scale` / `proposed_scale` | 当前实际应用比例和影子候选比例 |
| `shadow` | 1 表示影子模式，0 表示在线应用模式 |
| `batch_size` / `anomaly_count` | 当前批次大小及异常样本数 |
| `decision` / `reason` | `pending`、`hold`、`shadow_proposal`、`applied`、`discarded` 等结果和具体拒绝原因 |
| `sent_field` | 映射后的通信输出字段，用于定位编码量化或截断问题 |

排查时先按 `event=sample` 检查 `target`、`observed`、`mode` 和车号是否可信；再看 `rejected` 的 `reason`；最后查看 `batch` 的异常数、比例和决策。`rejected` 不进入五样本窗口，不能把拒绝行当成有效踢球样本。

## 在线算法

令 `x` 为战术请求的目标速度/距离，`y` 为视觉观测的实际速度/距离。定义相对误差与异常：

```text
e = ln(y / x)
anomaly = abs(y - x) / x > 0.12
```

每辆车、每种踢法各自缓存五个连续可信样本。异常数不足三个则保持当前比例；达到三个时，取异常样本 `e` 的中位数，用小步长在对数域更新目标比例：

```text
s_next = clamp(s_current · clamp(exp(-η · median(e_anomaly)), 1-d, 1+d), 0.90, 1.10)
x_adjusted = clamp(x · s, min_calibrated_target, max_calibrated_target)
η = 0.20，d = MaxScaleStep = 0.04
```

若球踢得偏慢，`e < 0`，目标比例增加；偏快时比例减少。学习率控制常规更新，单批 4% 步长上限抑制极端观测，总比例限制在 `0.90–1.10`。五个样本构成**不重叠批次**，完成判定后清空窗口，避免同一组异常在滑动窗口中重复触发。

只用一个比例状态是首版取舍：它适合整车整体变强或变弱，保持简单、便于回退；若不同力度区间的误差方向不同，全局比例可能无法同时改善两端。届时应先用日志和留出场次证据，再扩展为带力度区间覆盖检查的双状态滤波，不能仅凭单个力度区间的多次样本推断整条曲线。

**对应当前实现的细节：**异常比较始终使用原始请求 `target`，即 `abs(observed-target)/target`；对数残差也为 `ln(observed/target)`。若应用模式已启用，`adjusted_target` 另记录实际送入静态曲线的输入，但当前比例更新仍以原始 `target` 为目标。影子模式下 `adjusted_target` 与 `target` 相同。代码中的批次不滑动：每 5 个有效样本判定一次，无论更新还是保持，判定后都会清空该批次。目标超出 INI 指定的已标定区间不会进入样本批次。

### 代码级执行步骤

以下顺序对应 `KickAdaptation` 当前实现。这里的“样本”指一个完成视觉观测并通过筛选的起脚事件；命令、状态帧和视觉帧本身都不直接增加五样本计数。

**A. 启动和状态隔离**

1. `KickAdaptation` 构造时读取 `[OnlineAdaptation]` 和 `[Robot0]` 至 `[Robot15]`。`FLAT_SCALE`、`CHIP_SCALE` 是应用比例；两个 `*_PROPOSED_SCALE` 是影子候选比例。缺省比例为 `1.0`。
2. `safeScale()` 将读到的有限正比例限制在 `MinScale..MaxScale`；非法比例回到 `1.0`。学习率限制到 `0..1`，异常阈值、单批步长和若干范围参数也会做基本合法性检查。
3. `refreshRuntimeConfig()` 每次视觉 `run()`、调整目标和登记命令时刷新 `IsSimulation`、`IsTestMode`、`IsYellow`。三者任一变化，就清除所有待配对命令、正在观测的踢球事件和未完成样本批次；持久化比例保留。
4. 样本入口要求 `Enabled`、非仿真、非测试、事件队伍为当前己方队伍。真正使用在线比例还要求 `ShadowMode=false`；而编码模块只在 `USE_LEVEL_OF_KICK=true` 的静态映射分支调用适配器。

**B. 从命令建立候选配对**

1. RF `encodeVelLegacy()` 或 WiFi `encodeWifiCmd()` 得到原始目标和 kick mode 后，映射前调用 `adjustKickTarget(team, robot, chip, target)`。
2. 若运行门控不通过、机器人编号越界、目标不是有限数、目标不在对应区间，或处于影子模式，函数原样返回 `target`。否则返回 `clamp(target * applied_scale, min_target, max_target)`。
3. 静态映射和通信字段编码完成后，调用 `recordKickCommand()` 保存该队伍/机器人最近一条可配对命令。记录字段包括 kick mode、原始目标、调整目标、最终输出字段、RF 是否被 `0..126` 限幅、时间戳。
4. `pending_` 每个队伍/机器人只有一条快照；同一机器人在收到起脚回传前再次发送有效踢球命令，会覆盖之前快照。因此实现按“最近一次命令”配对，不是完整命令队列。

**C. 用回传上升沿识别起脚**

1. `communicator.cpp` 每次处理机器人状态都调用 `getKickStatus(team, id, flat, chip)`。`CAutoShootFit::getKickStatus()` 同时保留原有赛前测档所用的 `getKickerMes()` 行为。
2. `updateKickStatus()` 首次看到某车状态时只保存 `lastFlat/lastChip` 基线，不生成事件。之后分别判断 `flat && !lastFlat` 和 `chip && !lastChip`。
3. 只有一个模式上升时，复制该车最近命令快照并立即消费 `pending_.valid`；若快照不存在，后续视觉线程记录 `kick_command_not_matched`。两个状态同一轮同时上升时，记录歧义事件并消费快照，不猜测踢法。
4. 状态事件由后续视觉周期的 `run()` 处理。起脚状态只说明机器人报告了 kick；仍需命令模式相符、命令年龄不超过 1 秒、目标有效、输出未被 RF 限幅，才创建观测任务。

**D. 建立可信观测**

`startObservation()` 使用 Athena 当前维护帧读取球和起脚机器人状态。球或机器人无效、机器人速度大于 `MaxRobotSpeed`、球到车距离大于 `450 mm` 时拒绝。目标有效区间再次检查，避免非法目标流入统计。

- 平球 `updateObservation()` 最多计 `FlatObservationFrames` 个视觉周期。仅球有效时，记录窗口里是否曾出现 `_flat_pass`；从第 2 帧开始更新球速最大值。窗口结束时，必须确认过 `_flat_pass` 且峰值不低于 `MinFlatObservation`，才把峰值作为 `observed`。否则分别记 `flat_ball_path_not_confirmed` 或 `flat_speed_unreliable`。
- 挑球仅处理 `_chip_pass` 下且预测点满足 `abs(x)<6000`、`abs(y)<4500` 的 `best_predict_pos`。和上一有效预测点距离不超过 `ChipStableTolerance` 时稳定计数加一，否则重置为 1；达到 `ChipStableFrames` 后，计算该预测点到起脚机器人位置的欧氏距离作为 `observed`。达到 `ChipTimeoutFrames` 仍未完成则记 `chip_landing_unreliable`。
- 最终观测必须是有限正数；挑球观测还必须不超过 `8000 mm`。这些拒绝事件会写 CSV，但不加入样本批次。

**E. 判异常和结算批次**

每个合格观测生成 `Sample{target, adjustedTarget, observed, sentField, error, anomaly}`。实现中：

```text
error   = ln(observed / target)
anomaly = abs(observed - target) / target > AnomalyThreshold
```

`corrections_` 用 `robot * 2 + mode` 索引，因此一台车有平球、挑球两个独立的 `applied`、`proposed` 和 `batch`。`target` 必须是正的且已通过正值范围检查，因此这里的除法有定义。只有完成有效观测的事件才 push 到该模式的 `batch`；丢弃事件不会占据 5 次中的一次。

达到 `WindowSize` 后统计异常数。低于 `AnomaliesRequired` 时决策为 `hold`，比例不变；达到门槛时，将异常样本的 `error` 排序并取中位数。若异常数为偶数，中位数是中间两项的平均值。计算更新因子并限制单批步长：

```text
raw_factor    = exp(-LearningRate * median_error)
update_factor = clamp(raw_factor, 1-MaxScaleStep, 1+MaxScaleStep)
next_scale    = clamp(old_scale * update_factor, MinScale, MaxScale)
```

默认参数下，`update_factor` 每批在 `0.96..1.04` 之间；累计比例在 `0.90..1.10` 之间。更新方向如下：`observed < target` 时中位误差为负，因子大于 1，比例上调；`observed > target` 时误差为正，比例下调。无论本批 `hold` 还是更新，五个样本结算后都会清空 `batch`，下一批从零计数。

### 影子模式与应用模式的比例状态

代码用两个比例字段分开保护实际控制和候选估计：

| 模式 | 批次开始比例 `old_scale` | 更新写入 | 发给机器人时使用 |
| --- | --- | --- | --- |
| `ShadowMode=true` | `proposed` | 只改 `proposed`；持久化时 `applied` 保持原值 | `applied`，默认通常为 1.0 |
| `ShadowMode=false` | `applied` | 同时令 `applied=proposed=next_scale` | `applied` |

**需特别注意当前影子算法的含义：**影子模式下候选比例会以先前 `proposed` 为 `old_scale` 跨批累积，但真实命令始终仍用 `applied`。因此，如果机器人连续多批都呈现同样欠速，观测误差不会因影子候选改变而减小，候选会继续逐批上调，直至误差改变或触及总比例边界。这是“试算控制器如果逐批应用会如何更新”的候选轨迹，不是针对现有未修正命令的一次性绝对校准值，也不是已验证的反事实预测。把该候选用于实车前要人工审阅；后续更严谨的影子设计应保持固定基线计算绝对候选，或用离线回放比较候选应用后的预测结果，避免将累积试算值误读为已验证的最佳比例。

在应用模式下，`applied` 实际改变输入，后续观测反映新输入下的输出，更新逻辑才构成闭环。每批比例乘更新因子并设上下限；INI 写入 `*_SCALE` 和 `*_PROPOSED_SCALE`，重启后继续使用持久化值。

### 计算例子

假设某机器人平球目标 `x=3000 mm/s`，五个有效观测中三个为 `2550 mm/s`，另外两个在 12% 阈值内。三个异常的误差都是 `ln(2550/3000)=ln(0.85)≈-0.1625`，中位误差也为 `-0.1625`。默认 `η=0.20` 时：

```text
raw_factor = exp(-0.20 * -0.1625) ≈ 1.033
update_factor = clamp(1.033, 0.96, 1.04) = 1.033
next_scale = clamp(1.0 * 1.033, 0.90, 1.10) = 1.033
```

应用模式下，下批目标输入变为约 `3099 mm/s`（仍受配置目标区间限制）；影子模式下只是将候选记录为约 `1.033`，下批实发输入仍为 `3000 mm/s`。如果再出现相同的一批欠速样本，当前影子代码会由 `1.033` 再乘一次约 `1.033`，得到约 `1.067`，这解释了上文所述影子候选累积行为。

## 理论验证

若某车在当前力度区间内近似满足 `y ≈ k · (s x)^g`，其中 `g = d ln(y)/d ln(x) > 0` 是局部响应斜率，则一次更新后的对数误差近似为：

```text
e_next ≈ (1 - ηg) · e
```

当更新未触发单批步长限制、`x_adjusted` 未触及目标限幅且 `0 < ηg < 2` 时，误差局部收敛；当 `0 < ηg ≤ 1` 时不发生符号交替。当前 `η=0.20` 是保守初值，不代表已测得真实 `g`。若映射曲线在某区间压档、局部斜率过大或目标已在限幅区，收敛假设可能不成立，因此首版限制目标范围、限制每批与总比例，并要求先影子验证。

一个可复算的例子：五脚中三脚的实测为目标的 `85%`，另两脚在阈值内。三条异常均超过 `12%`，其中位对数误差为 `ln(0.85) ≈ -0.1625`，候选比例由 `1.0` 变为 `exp(-0.20 × ln(0.85)) ≈ 1.033`。在局部线性近似下，这会把 `0.85x` 提高到约 `0.878x`，降低欠速但不做一次性大幅补偿。后续批次继续观测，比例最多到 `1.10`。

这证明的是更新方向、步长和限幅符合控制目标，不证明真实机器人一定达到目标。真实收敛性需按车、模式、通信路径和目标区间，用实测的局部响应及独立场次误差验证。

## 配置与运行

`ZBin/kick_adaptive.ini` 的关键项：

| 配置 | 首版值 | 含义 |
| --- | ---: | --- |
| `Enabled` | `true` | 允许实车非测试模式收集样本 |
| `ShadowMode` | `true` | 只更新 `*_PROPOSED_SCALE`，不改变命令 |
| `WindowSize` / `AnomaliesRequired` | `5` / `3` | 批次与异常门槛 |
| `AnomalyThreshold` | `0.12` | 相对误差大于 12% 记异常 |
| `LearningRate` | `0.20` | 对数误差滤波步长 |
| `MaxScaleStep` | `0.04` | 单批比例变化不超过 4% |
| `MinScale` / `MaxScale` | `0.90` / `1.10` | 总修正边界 |
| `Min/MaxFlatTarget` | `1000` / `7000` | 平球已标定目标输入范围，单位 `mm/s` |
| `Min/MaxChipTarget` | `1000` / `5500` | 挑球已标定目标输入范围，单位 `mm` |
| `MaxRobotSpeed` | `500` | 纳入学习时允许的最大机器人平移速度，单位 `mm/s` |

当前 INI 还配置 `MinFlatObservation=500`、`FlatObservationFrames=12`、`ChipStableFrames=3`、`ChipStableTolerance=80`、`ChipTimeoutFrames=120` 和 `LogFile`。代码会对部分参数做基本范围检查，非法值退回内置缺省值或夹到合法范围；建议修改参数后重启 Athena，不要依赖运行时编辑立即生效。

修改只在 Athena 启动时读入；在线候选比例会写回同一个 INI。实际启用时建议先检查新生成的 `data/level_of_kick/online_adaptation.csv`，确认 `sample` 行的车号、模式、目标、实测量及拒绝原因符合预期。通过影子验证后，人工将目标车辆/模式的 `FLAT_PROPOSED_SCALE` 或 `CHIP_PROPOSED_SCALE` 复制到相应 `*_SCALE`，再关闭 `ShadowMode` 并重启 Athena。配置路径会从进程工作目录和可执行文件目录分别向上查找最多 6 层，并优先找 `kick_adaptive.ini` 或 `ZBin/kick_adaptive.ini`；部署时仍需确认实际命中的配置文件以及该文件的写权限。

逐车配置节名是 `[Robot0]` 至 `[Robot15]`。每节包含 `FLAT_SCALE`、`FLAT_PROPOSED_SCALE`、`CHIP_SCALE`、`CHIP_PROPOSED_SCALE` 四项，初始均为 `1.0`。应用比例决定实际目标；候选比例只表示滤波算法建议值。影子模式下候选逐批累积更新，但实际踢球仍使用原始目标。提议值不会自动复制到应用值，以避免未经审核的候选直接影响比赛。

其余观测参数也可在 `[OnlineAdaptation]` 调整：`MinFlatObservation` 是平球最低可采信球速；`FlatObservationFrames` 是平球观测窗口；`ChipStableFrames`、`ChipStableTolerance` 和 `ChipTimeoutFrames` 控制挑球预测落点稳定判定；`LogFile` 指定日志路径。目标范围应与当前赛前测档有效区间一致，范围之外的数据不参与学习。INI 参数在进程启动时载入；仿真、测试、队伍颜色等运行态门控则从现有参数管理器刷新。

仿真、测试和队伍颜色由现有 `zss.ini`/界面参数控制；在线模块在视觉周期和踢球命令入口刷新这些值。运行状态发生变化时会清除未完成的命令配对与样本窗口，防止跨模式或跨队混合统计。

实车启用前还要确认同一工作目录中的 `kickparam.ini`、通信路径和参数：

- 运行 `Alert/IsSimulation=false`、`Alert/USE_LEVEL_OF_KICK=true`、`ZAlert/IsTestMode=false`。
- 当前仓库快照中，根目录 [`zss.ini`](../zss.ini) 是仿真且开映射；[`ZBin/zss.ini`](../ZBin/zss.ini) 是实车但关映射、开测试模式。需要确认进程实际读取哪一份；首版不会绕过这些保护条件。
- 静态映射代码目前把 `isNew=true` 传入 `kickStandardization()`，所以运行时读取 `kickparam.ini` 的 `[Robot{id}_New]` 区段。在线比例按车号保存，并作用于同一条映射路径。

## 重要限制与首轮评估

- 射频编码分支先将映射结果乘以 `50`，随后写入 `0–126` 限幅字段。首版会把发生截断的射频样本标记为 `transport_field_clipped` 并拒绝学习，避免把饱和误认为车况变化。若实车使用该分支且日志大量出现此原因，应先根据机器人接收协议核实该字段单位并修正编码，再做在线适配；首版不会猜测或更改协议语义。
- WiFi 分支将映射结果以 `kick_discharge_time` 发送，当前插入点可记录对应物理目标和编码字段。
- 观测到的速度/落点会受球体差异、场地、碰撞和视觉预测影响。首版要求起脚时机器人低速，并用回传、球车距离及球状态分类筛选；它仍不能完全排除踢后碰撞，且会舍弃大部分高速带球起脚。异常样本因此只能作为候选统计，不能立即等同于静态映射失准。
- 芯片距离使用稳定的预测落点，不是人工确认的最终触地点。后续应以标注或落地观测验证其误差与可用比例。
- 现有 `kickparam.ini` 有个别重复或格式异常的区段值，且两个 `zss.ini` 对仿真、测试及映射开关不同。上线前必须核验实际运行目录与配置解析值。
- 目前没有用真车数据证明误差下降。首轮验收应先影子运行，分平球/挑球、车号、链路统计样本量、有效比例、异常比例和预测候选；随后用同车同场交替对照，比较 MAE、P90、起脚失败率和接球结果。收益未复现时保持影子模式或关闭功能。

## 推荐迭代

1. 编译 Athena 并在仿真/测试模式确认不启用；代码路径通过后再连接实车。
2. 同一场次先以 `ShadowMode=true` 收集样本，人工抽查至少各 20 个平球和挑球事件的配对与观测；样本不足就继续收集，不做比例推广。
3. 分通信链路查看拒绝原因。尤其先确认射频字段是否量化/限幅，未确认前不对射频车启用。
4. 对影子候选做离线按时间回放，比较旧请求与建议请求的误差，冻结评估阈值后再进行训练赛 A/B。
5. A/B 验证无退化后，才逐车逐模式将候选比例从 INI 提升为应用比例；保留静态映射和 `1.0` 比例作为即时回退值。

## 验收指标和回退

比较基线与适配方案时，应按车号、踢法、通信链路和目标区间分层统计，避免平球与挑球、不同机器人的样本互相抵消。建议至少比较绝对误差 MAE、误差 P90、有效样本率、起脚失败率和传球接球结果。对照数据应来自同场或条件接近的交替试验，且使用未参与生成候选值的留出样本；只观察训练样本上的误差会高估收益。

出现以下情况时继续保持影子模式或回滚到单位比例：候选比例频繁触及上下限、同一模式误差正负交替且幅度增大、日志有效样本过少、拒绝原因集中在观测失真或通信截断、独立对照指标没有改善或起脚/接球指标变差。回滚时将对应车号和模式的 `*_SCALE` 设为 `1.0`，保持静态测档曲线不变并重启 Athena；候选日志和 INI 可留存用于后续分析。

## 当前完成度

- 已完成：现有测档和映射调用链梳理；最小接入点实现；逐车、平球/挑球拆分；五次中至少三次异常判定；对数域中位数滤波；比例限幅、影子模式、INI 落盘、状态和视觉样本筛选、CSV 记录；公式级方向和局部稳定性分析。
- 尚未完成：有 Qt 的构建环境下编译；真实运行目录中配置路径和写权限确认；影子模式日志审阅；RF 字段协议核验；真车 A/B 及独立数据集误差评估。
- 所以当前交付是可审阅的首版实现与验证方案，不能据此声称已通过编译或实车验证。启用实际比例前，应先完成以上尚未完成的验收项。
