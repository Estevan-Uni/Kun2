# RoboCup 传接球现状与代码审阅

> 审阅范围：本工作区 `Kun2` 当前源码，重点为 11v11 普通比赛路径。代码块是注明位置的原样摘录；长函数只展示相关片段。本文区分代码可直接证明的行为与需要运行验证的影响，尚不把静态审阅结论等同于实车故障。

**阅读顺序**：先看下表和第 8 节的问题清单，再按问题回读对应章节及源码。第 1–3 节回答“谁在何时决定传给谁”；第 4–5 节回答“候选点如何生成和评分”；第 6–7 节回答“球车如何预测、力度如何变成硬件指令”。方案设计见 [传接球优化方案](pass_optimization_plan.md)。

| 课题关注点 | 当前实现落点 | 最关键的待验证问题 |
| --- | --- | --- |
| 接球角色和任务 | `MessiDecisionNew` 选点/选人，Lua play 匹配 `Receiver` 并发移动任务 | 最终接球车、目标点、力度是否来自同一帧计划 |
| 选点稳定性 | CUDA 几何撒点及拦截硬筛，`PassPosEvaluate` 固定权重评分 | 评分能否区分“可控球”与“有进攻威胁”；2500mm 平传下限是否排除了安全短传 |
| 出球力度 | `BallModel`/Lua 系数/`KickRegulation`/Athena 映射串联 | 实际出球误差来自哪个环节，射频与 WiFi 单位是否一致 |
| 球车预测 | CUDA、`BallModel`、`SkillUtils`、`CMmotion` 各有假设 | 同一候选在不同模块的到时与摩擦参数是否一致 |

**证据标记**：下文“代码行为”表示可由给定片段直接确认；“潜在影响/需核查”表示需要运行配置、日志或实车实验才能确认发生频率与后果。源码路径均以本仓库 `Kun2/` 为起点。

| 源码导航 | 本文位置 |
| --- | --- |
| [主循环](../Medusa/src/Main/zeus_main.cpp)、[11v11 普通 play](../ZBin/lua_scripts/play/Nor/NormalPlay11v11_2026I.lua)、[TS play](../ZBin/lua_scripts/play/Nor/TSNormalPlay11v11_2026I.lua) | 第 1–2 节 |
| [传球决策](../Medusa/src/Algorithm/messidecisionnew.cpp)、[CUDA 入口](../Medusa/src/CUDAModule/CUDAModule.cpp)、[CUDA 核](../Medusa/src/CUDAModule/SkillUtills.cu) | 第 3–4 节 |
| [传球点评分](../Medusa/src/Algorithm/passposevaluate.cpp)、[球模型](../Medusa/src/Algorithm/BallModel.cpp)、[截球预测](../Medusa/src/Utils/SkillUtils.cpp)、[车辆能力](../Medusa/src/WorldModel/RobotCapability.h) | 第 5–6 节 |
| [Regulation](../Medusa/src/Algorithm/kickregulation.cpp)、[测试 play](../ZBin/lua_scripts/play/Test/TestKeke.lua)、[Athena 映射](../Athena/src/actionmodule.cpp) | 第 7 节 |

## 核心结论

现有系统并非缺少传球算法：它已经具备 CUDA 批量候选、对手拦截过滤、按状态评分、接球队员选择、车球到时预测、起脚补偿和离线测档工具。稳定性问题更像是**这些环节之间的契约尚未统一**：候选点、最终 Receiver、目标力度和实际任务可能在同一轮决策的不同阶段改变；CUDA、CPU 与底层运动技能对球车到时的假设不同；真实出球反馈尚未形成可归因的比赛样本。

| 现象或需求 | 源码中可确认的机制 | 需要观测才能下结论的部分 |
| --- | --- | --- |
| 接球队员到位但仍传丢 | `generatePassInfo` 先用旧 Receiver 算平球速度，后续还能重选人；Lua 还有独立力度系数 | 此路径在比赛中出现的频次及其对丢球的贡献 |
| 传球点进攻分高但不易接 | CUDA 先按固定模型硬筛，`PassPosEvaluate` 再按固定权重排序 | 哪类点的实际接球裕度不足，短传是否更优 |
| 每换车/场地都要调参数 | Athena 依赖离线 `kickparam.ini`；CUDA、`BallModel`、`SkillUtils` 各用不同摩擦假设 | 硬件放电、出球速度和场地摩擦分别漂移多少 |
| 有踢球反馈却未自适应 | `TestKeke`、`AutoShootFit` 面向测档；比赛决策到反馈缺少稳定事件 ID | 反馈检测、时间关联和球速估计的有效样本比例 |

因此优化顺序应是**确认运行配置与物理单位 -> 保证同一传球计划的一致性 -> 建立可归因反馈 -> 再更新力度与预测模型**。其中 `1/2` 整数除法和不可达计数阈值属于静态可证的缺陷；“这些缺陷导致多少场上失误”仍需回放或实车验证。

## 1. 工程与运行路径

| 层 | 位置 | 传球职责 |
| --- | --- | --- |
| 视觉/通信 | `Athena/src/vision/`、`Medusa/src/Vision/` | 球、车位置速度，触球/传球反馈，丢球预测 |
| 决策主循环 | `Medusa/src/Main/zeus_main.cpp`、`DecisionModule.cpp` | 每帧视觉到达后计算、执行 Lua、规划任务、发命令 |
| 战术与角色 | `ZBin/lua_scripts/SelectPlay.lua`、`play/Nor/*` | 选择 play，匹配 Leader/Receiver，生成技能任务 |
| 传球决策 | `Medusa/src/Algorithm/messidecisionnew.cpp` | leader/receiver、平挑、目标点、球速、起脚许可 |
| 候选点 | `Medusa/src/CUDAModule/{CUDAModule.cpp,SkillUtills.cu}` | 按接球车撒点，估计到点时间，排除可被拦截点 |
| 候选点评分 | `Medusa/src/Algorithm/passposevaluate.cpp` | 几何/威胁特征加权评分 |
| 技能与出球补偿 | `Medusa/src/Strategy/skill/GetBallV4.cpp`、`ZAttackNew.cpp`、`Algorithm/kickregulation.cpp` | 到球、对准、出球角度和力度补偿 |
| 下发 | `Medusa/src/WorldModel/KickStatus.h`、`Main/ActionModule.cpp`、`Simulator/CommandInterface.cpp`、`Athena/src/actionmodule.cpp` | 将目标球速或挑球距离转成实际电容放电档位 |

`Medusa.pro:12` 启用 `USE_CUDA_MODULE`，OpenACC 定义被注释。`Config.lua` 的 `gTestPlay` 最后赋值为 `TestKeke`。仓库内有 **两份不同配置**：`Kun2/zss.ini` 为仿真、`IsTestMode=false`、`USE_LEVEL_OF_KICK=true`、`Friction4Real=800`；`Kun2/ZBin/zss.ini` 为实车、`IsTestMode=true`、`USE_LEVEL_OF_KICK=false`、`flatparamtest=true`、`Friction4Real=680`。二者不能混作“当前配置”。`opponent/Other.lua` 设置 `playerNum=11`，普通比赛 play 由 `MessiNew/USE_TRANSITION_STATES` 在 `NormalPlay11v11_2026I` 与 `TSNormalPlay11v11_2026I` 之间选择；`ZBin/zss.ini` 当前设为 `true`，但测试模式会覆盖普通 play。实际部署需确认进程工作目录和加载的 `zss.ini`。

主循环关键代码，来源 `Medusa/src/Main/zeus_main.cpp:93`：

```cpp
    while (true) {
        vision->setNewVision();
#ifdef USE_PYTHON_MODULE
        PythonModule::instance()->run();
#endif
//        decisionMutex.lock();
        decision->DoDecision(false);
        if (! wireless_off) {
            action->sendAction();
        } else {
            action->sendNoAction();
        }
//        decisionMutex.unlock();
//        GDebugEngine::Instance()->send(IS_SIMULATION && option->MyColor() == TEAM_YELLOW); // Simulation Yellow no debug messages
        GDebugEngine::Instance()->send(option->MyColor() == PARAM::BLUE); //Show two teams debug messages
//        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
```

`DecisionModule::DoDecision` 先 `calculateModuleRun()`，再通过 `SelectPlay.lua` 生成任务、`PlanTasks()` 规划；`ActionModule::sendAction()` 读取 `KickStatus`，每帧末 `clearAll()`。因此“计划出球”与“真实起脚/真实出球”不是同一事件，在线学习不能直接把 `setKick()` 当作成功样本。

一脚普通传球的跨层依赖可概括为：

```text
视觉帧 -> MessiDecisionNew 计算候选/接球车/目标/球速
      -> Lua play 取 getter、匹配角色、发 leader/receiver 技能
      -> 技能判断是否起脚，KickRegulation 修正或拒踢
      -> KickStatus -> Medusa 命令接口 -> Athena 编码 -> 机器人
      -> 机器人反馈 + 球视觉轨迹 -> Athena 测档观测/比赛结果
```

这里至少有三种时间：决策帧、实际命令下发帧、真实起脚帧。现有代码没有贯穿三者的传球事件 ID，因此后续的“在线修正”首先需要把这些时间及车号匹配起来。

## 2. 战术、角色与任务下发

在 `NormalPlay11v11_2026I.lua:92`，普通进攻传球目标速度又乘仿真/实车系数；相同文件 `:429-440`、`:543-569` 使用 `gRoleNum["Leader"]`、`gRoleNum["Receiver"]` 与 `matchStr` 更新匹配，`:641-679` 根据状态下发 `zget`、`zattackNew`、`goCmuRush` 或 `zdrag`。`TSNormalPlay11v11_2026I.lua` 也有并行战术路径，实施时两个 play 都需处理。

完整函数原样摘录，来源 `ZBin/lua_scripts/play/Nor/NormalPlay11v11_2026I.lua:92`：

```lua
local function getPassVel()
    local vel = function ()
        if messinew:getCanKickNow() then
            return messinew:getPassVel() * (IS_SIMULATION and 1 or 0.85) --1.1
        end
        if not messinew:getIsFlat() then -- chip
            return messinew:getPassVel() * (IS_SIMULATION and 0.9 or 0.80)
        end
        return messinew:getPassVel() * (IS_SIMULATION and 1 or 0.9) --
    end
    return vel
end
```

普通状态的角色任务摘录，来源同文件 `:640` 与 `:672`：

```lua
        if MessiStateToString() == "fix" then
            return task.goCmuRush(messinew:getLeaderWaitPos(),player.toBallDir,_,DSS)
```

```lua
        if MessiStateToString() == "GetBall" and USE_HELPER and not ATTACK_TEST then
            return task.zhelper()
        elseif MessiStateToString() == "GetBall"  then
            return task.goCmuRush(messinew:getReceiverPos(),player.toBallDir,_,DSS)
```

`TSNormalPlay11v11_2026I.lua:129` 的同名函数又使用挑传 `0.85/0.80`、普通平传 `1/0.95` 系数，与非 TS play 不同。`ZBin/lua_scripts/worldmodel/task.lua` 将 `task.zget` 等任务封装为技能接口；Lua `skill/ZPass.lua` 是另一种传球技能适配，并非当前普通 play 的主要起脚路径。`Strategy/skill/ReceivePass.cpp` 是独立接球技能；普通 11v11 play 给 Receiver 下发的主要是前往 `messinew:getReceiverPos()` 的 `goCmuRush`/`zdrag`，而非直接调用 `ReceivePass`。起脚车通常走 `zattackNew`；`USE_ZGET` 分支才走 `zget`。因此接球成功不能只用某个“接球技能完成”事件判断，需要结合角色任务和后续球权观测。

## 3. 传球决策的数据依赖与顺序

`CMessiDecisionNew::generateAttackDecision()` 依次更新视觉/周期、判断比赛状态、选 leader、生成目标、判 leader 状态。`generateTarget()` 的核心连续代码，来源 `Medusa/src/Algorithm/messidecisionnew.cpp:1287`：

需要特别注意完整调用顺序：`generateTarget()` 内先 `generatePassInfo()`、后 `generateReceiverAndTarget()`；返回后 `judgeLeaderState()` 仍可修改 `passVel`、`isFlat`、`target`、`receiverPos`、`receiverNum`，其后还运行侧反击和换车逻辑。`generatePassInfo()` 中的 `validShootPos`/`validChipPos` 使用的 `receiverPos` 此时也尚未由 `generateReceiverAndTarget()` 设置为当轮最终目标。因而“在 `generateReceiverAndTarget()` 结束就发布最终计划”并不充分；最终快照应在本轮全部决策覆盖结束后生成，并在 Lua 匹配/任务下发时验证一致性。

调用顺序原样摘录，来源 `Medusa/src/Algorithm/messidecisionnew.cpp:275`：

```cpp
void CMessiDecisionNew::generateAttackDecision()
{               
    //更新视觉
    registerVision(vision);
    //更新cycle
    updateCycle();
    // 判断攻守状态
    // judgeState();
    // 更复杂的攻守状态以及过渡状态的状态机judgeTransitionState(), by dhh 2026
    if(!USE_TRANSITION_STATES) judgeState();
    else judgeTransitionState();
    // 处理GC指令
    processGCCommand();
    // 选择leader
    chooseLeader();
    // wang lijie add 2023.1.5 计算进攻的状态，压制性进攻还是防守反击
    judgeAttackState();
    // 计算射门点、传球点等信息   //wanglijie note 2023.1.21 receiverpos and other's running pos included
    generateTarget();
    // 判断leader状态
    judgeLeaderState();
    // 一高一快双前锋
    judgeOneHighOneFast();
    // 边路反击
    judgeSideCounter();
    //选择替换车
    chooseSubstitution();
    // 打印debug信息
    showDebug();
}
```

```cpp
    if(needRunPosUpdate() && !forceSelfPass){
        if(!isTouching){
            ZCUDAModule::instance()->calculateBestPass();
        }
        pickupPos = judgePickUpPos();
        if(cycle - lastChangeReceiverCycle > MIN_CHANGE_RECEIVER_INTERVAL || !pVision->ourPlayer(receiverNum).Valid()){
            ZCUDAModule::instance()->setReceiver(-1);
        }
        else{
            ZCUDAModule::instance()->setReceiver(receiverNum);
        }
    }
    //计算射门点
    generateShootInfo();
    //计算传球点
    generatePassInfo();
    //计算盘带点
    generateDribbleInfo();
    //计算Receiver跑位点
    generateReceiverAndTarget();
```

`generatePassInfo()` 先读取 CUDA 最佳平挑点和分数，叠加区域规则选平/挑；再选目标和球速；随后用 `validShootPos`/`validChipPos` 等判断能否起脚；最后还有禁区、远距离强制挑传、弱侧等覆盖逻辑。`normalCanKick`、`canPass`、`canKick` 并非同义。关键连续片段，来源同文件 `:1939`：

```cpp
    if(isFlat && Utils::IsInField(flatPassPos)){
        passTarget = flatPassPos;
        // receiverPos = passTarget;
        normalPassVel = BallModel::instance()->flatPassVel(pVision, passTarget, receiverNum, PASS::bufferTime, RECALCULATE::PASS_ANGLE_ERROR);
        receiverNum = ZCUDAModule::instance()->getBestFlatPassNum();
        if(Utils::InTheirPenaltyArea(passTarget, 0)){
            normalPassVel = shootVelLimit;
        }
        inValidPassCnt = 0;
        inValidShootCnt = 0;
    }
```

这段代码把 `receiverNum` **更新放在球速计算之后**。如果新旧接球车不同，`flatPassVel` 用旧车的到点时间。挑传分支先更新接球车再算速度。此前 `generateTarget()` 的 `setReceiver()` 又在 `calculateBestPass()` 之后调用，当前帧 CUDA 不一定受新锁定值影响；且 `calculateBestPass()` 中限制仅保留为注释，需明确锁定是否真正生效。

完整 `generateReceiverTime()`，来源同文件 `:1667`：

```cpp
void CMessiDecisionNew::generateReceiverTime()
{
    int tempReceiverNum = receiverNum;
    double bestInterTime = 99999;
    double bestInterPointDist = 99999;
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        // player valid, not goalie, not back or back need get ball
        if(pVision->ourPlayer(i).Valid() && (!TaskMediator::Instance()->isBack(i)) && i != goalieNum && i != leaderNum){
            CGeoSegment me2target(pVision->ourPlayer(i).Pos(), receiverPos);
            const auto theirBest = ZSkillUtils::instance()->getTheirBestPlayer();
            CGeoPoint enemyproj = me2target.projection(vision->theirPlayer(theirBest).Pos());
            CVector enemy2meLine = enemyproj - vision->theirPlayer(theirBest).Pos();
            double interTime = predictedTime(pVision->ourPlayer(i).Pos(), pVision->ourPlayer(i).Vel(), receiverPos, CVector(0, 0));
            double newInterPointDist = pVision->ourPlayer(i).Pos().dist(receiverPos);
            // not select player blocked by enemy
            if(me2target.IsPointOnLineOnSegment(enemyproj) && enemy2meLine.mod() < 1200){
                interTime += 0.5;
                newInterPointDist += 200;
            }
            if(interTime < bestInterTime && newInterPointDist < bestInterPointDist){
                bestInterTime = interTime;
                bestInterPointDist = newInterPointDist;
                tempReceiverNum = i;
            }
        }
    }
    receiverNum = tempReceiverNum;
}
```

这里要求到点时间和距离 **同时更小** 才换候选，可能跳过时间更短但距离略大的队员；再次重选 Receiver 后没有同步重算 `normalPassVel`。`generateReceiverAndTarget()` 还会在射门、侧反击、掩护、盘带等状态修改 receiverPos、target 或 receiverNum。任务正确性应以最后下发的 `(cycle, leader, receiver, target, mode, speed)` 快照核查。

起脚门槛还有一处显著死分支，来源同文件 `:2058`：

```cpp
    if ((leaderPosition.dist(ballPosition) < HOLDBALL_DIST || RobotSensor::Instance()->IsInfraredOn(leaderNum)) && !canPass) PASS::NO_KICK_CNT = PASS::NO_KICK_CNT < static_cast<int>(PARAM::Vision::FRAME_RATE * PASS::MAX_NO_KICK) ? PASS::NO_KICK_CNT + 1 : static_cast<int>(PARAM::Vision::FRAME_RATE * PASS::MAX_NO_KICK);
    else PASS::NO_KICK_CNT = 0;
    // didn't kick for a long time or need clear
    if (PASS::NO_KICK_CNT >= static_cast<int>(PARAM::Vision::FRAME_RATE * PASS::MAX_NO_KICK * 1.5)){
```

计数最多 `5s`，判断要求 `7.5s`，故该分支无法触发；后续另有低场区强制挑传条件。应区分这两种兜底。

## 4. CUDA 候选点与安全性

`SkillUtills.cu` 的编译常量：`PLAYER_NUM=16`、`ANGLE_NUM=14`、`DIST_NUM=8`、`POINT_TYPES=1`、`STEP_DIST=350mm`。每队员围绕当前车位产生 112 个点，总计 1792 个几何候选；每个候选平/挑分别检查 16 名对手。`calculateAllInterInfoV10` 计算接球队员时间，`calculateFlatVel`/`calculateChipVel` 定速度，再用 `CUDA_FlatSecurityCheck`/`CUDA_ChipSecurityCheck` 排除对手可截球的结果。`BestPass()` 是同步 GPU 包装，包含 `cudaDeviceSynchronize()` 和整批结果复制，因此频繁调用的时延也需要记录。

CUDA 结构体原样摘录，来源 `Medusa/src/CUDAModule/SkillUtills.cu:134`：

```cpp
typedef struct {
    Point Pos;
    Vector Vel;
    bool isValid;
    float dir;
} Player;

typedef struct {
    Point interPos;
    bool isValid;
    float interTime;
    float Vel;
    float dir;
    int playerIndex;
    float deltaTime;
    float Q;
} nType;
```

完整 GPU 包装函数，来源同文件 `:1237`：

```cpp
extern "C" void BestPass(Player* players, Point* ball, nType* result, int leader, double theirFlatResponseTime, double theirChipResponseTime, bool isSim) {
    nType *pointInfor;
    cudaMallocManaged((void**)&pointInfor, 2*POINT_TYPES*PLAYER_NUM*ANGLE_NUM*DIST_NUM*PLAYER_NUM*sizeof(nType));//传球方式*撒点方式*传球球员*传球角度*传球距离*防守球员
//    cudaEvent_t start, stop;
//    cudaEventCreate(&start);
//    cudaEventCreate(&stop);
//    cudaEventRecord(start);

    //new CUDA
    //printf("angleNum%d,playerNum%d,distanceNum%d\n",params->angleNum,params->playerNum,params->distanceNum);

    dim3 blocks(PLAYER_NUM, ANGLE_NUM);
    calculateAllInterInfoV10 <<<blocks, DIST_NUM * PLAYER_NUM * POINT_TYPES>>> (players,ball,pointInfor, leader, theirFlatResponseTime, theirChipResponseTime,isSim);
    cudaDeviceSynchronize();
    cudaError_t cudaStatus = cudaGetLastError();
    if (cudaStatus != cudaSuccess){
        printf("CUDA ERROR: %d\n", (int)cudaStatus);
        printf("Error Name: %s\n", cudaGetErrorName(cudaStatus));
        printf("Description: %s\n", cudaGetErrorString(cudaStatus));
    }
    for(int i = 0; i < 2*POINT_TYPES*PLAYER_NUM*ANGLE_NUM*DIST_NUM*PLAYER_NUM; ++i)
        result[i] = pointInfor[i];

//    cudaEventRecord(stop);
//    cudaEventSynchronize(stop);

//    float milliseconds = 0;
//    cudaEventElapsedTime(&milliseconds, start, stop);
//    printf("Time: %.5f ms\n", milliseconds);
    cudaFree(pointInfor);
}
```

核内关键连续片段，来源同文件 `:858`：

```cpp
    else {
        // 0-2pi/ANGLE_NUM(14); 2-9*STEP_DIST(175)
        catchPoint.x = players[catcherIndex].Pos.x + (distanceIndex + 2) * STEP_DIST * cospi(2.0 * angleIndex / ANGLE_NUM);
        catchPoint.y = players[catcherIndex].Pos.y + (distanceIndex + 2) * STEP_DIST * sinpi(2.0 * angleIndex / ANGLE_NUM);
    }

    if(!IsInField(catchPoint) || !players[catcherIndex].isValid){
        flatSecurity = chipSecurity = false;
    } else if (IsInPenalty(catchPoint)) {
        flatSecurity = chipSecurity = false;
        if (catchPoint.x > 0 && (fabs(catchPoint.y) > PENALTY_WIDTH / 2 - 400 || catchPoint.x < PITCH_LENGTH / 2 - PENALTY_LENGTH + 100)) {
            chipSecurity = true;
        }
    }
```

核内安全判断连续片段，来源同文件 `:909`：

```cpp
    if(players[blockerIndex + PLAYER_NUM].isValid == 1 && flatSecurity){
          flatSecurity = CUDA_FlatSecurityCheck(players[blockerIndex + PLAYER_NUM].Pos,*ballPos,catchPoint,players[blockerIndex + PLAYER_NUM].Vel,ballFlatVel,
                         enemyRole,theirFlatResponseTime,IGNORE_DIST,IGNORE_GOALIE,IGNORE_GUARD,isSim);
    }

    if(players[blockerIndex + PLAYER_NUM].isValid == 1 && chipSecurity){
          chipSecurity = CUDA_ChipSecurityCheck(players[blockerIndex + PLAYER_NUM].Pos,*ballPos,catchPoint,players[blockerIndex + PLAYER_NUM].Vel,ballChipVel,
                         enemyRole,theirChipResponseTime,IGNORE_GUARD,isSim);
    }
```

`CUDAModule::calculateBestPass()` 把我方及对手状态写入 GPU 数据，禁用禁区内我方车、门将与 leader；所有有效对手均须判安全，再经 `CPassPosEvaluate::validPass`、`evaluateFunc` 取最高分。平传在反击/压制状态使用 `COUNTER_PASS`/`SUPPRESSIVE_PASS`，挑传也分模式。`CUDAModule` 存点、车号、候选球速和分数供 `MessiDecisionNew` 使用。注意 CUDA 的 `ROLLING_FRACTION_REAL=700`，而 CPU 从配置读取 `Friction4Real`（仓库顶层配置为 800，`ZBin/zss.ini` 为 680）；GPU 与 CPU 对同一球的到时和力度预测可能不同。

更精确地说，`CUDAModule.h:162-163` 已有私有 `passPoints`、`chipPoints`，`calculateBestPass()` 在通过 GPU 全对手校验和 `validPass()` 后向其加入 `nType`。当前公开 getter 主要给出各类全局最佳点，并未给出带评分、来源 cycle 和模型版本的候选列表。因此 Top-K 可从已有通过硬筛的点构造，须在 CPU 评分时补齐元数据，而不必从原始 1792 点重新筛起。`calculateAllInterInfoV10` 写入位置、接球车、到点时间、速度、方向和有效性，但没有写 `nType.deltaTime` 或 `Q`；这两个字段不能直接当作已计算的安全余量或最终分数。

## 5. 传球点评分与保守传球空间

`CPassPosEvaluate::evaluateFunc()` 构造射门角、对手与传球线夹角、车到球/候选点、最近对手和队友距离、二次传球威胁、罚区等特征，然后按 `EvaluateMode` 的固定权重线性加总。对手拦截风险的硬过滤主要在 CUDA，最终评分更偏进攻收益。`PASS_PARAM`、`COUNTER_PASS_PARAM`、`SUPPRESSIVE_PASS_PARAM` 不是在线学习参数。当前平传最小距离固定 2500mm，这直接限制了保守短传。

传球评估类的完整声明，来源 `Medusa/src/Algorithm/passposevaluate.h:28`：

```cpp
class CPassPosEvaluate {
public:
    CPassPosEvaluate();
    std::vector<float> evaluateFunc(CGeoPoint candidate,CGeoPoint leaderPos, EvaluateMode mode);
    std::vector<CGeoPoint> generateFreeKickPoints();
    std::vector<CGeoPoint> generateFreeKickPoints_static();
    std::vector<CGeoPoint> generateFreeKickFlatPoints(CGeoPoint ballPos); // wang lijie add 
    std::vector<CGeoPoint> generateLautaroWaitPoints(CGeoPoint LukakuStancePos); // wang lijie add
    std::vector<CGeoPoint> generatePointsInRectangle(CGeoPoint p1, CGeoPoint p2, CGeoPoint p3, CGeoPoint p4, int numPoints); //wang lijie add
    bool passBack(CGeoPoint candidate,CGeoPoint leaderPos, bool isFlat);
    bool pass2lowThreat(CGeoPoint candidate,CGeoPoint leaderPos);
    bool passTooClose(CGeoPoint candidate,CGeoPoint leaderPos,bool selfPass);
    bool chipInvalid(CGeoPoint candidate,CGeoPoint leaderPos);
    bool passAcrossPenalty(CGeoPoint candidate,CGeoPoint leaderPos);
    bool validPass(CGeoPoint candidate,CGeoPoint leaderPos,bool flat);
    bool validSelfPass(CGeoPoint candidate,CGeoPoint leaderPos);
    bool canTouch(const CGeoPoint &candidate,const CGeoPoint &leaderPos, const CGeoPoint &ballPos);
    bool passBlocked(const CGeoPoint &candidate,const CGeoPoint &leaderPos);
    // float evaluateSelfPass(CGeoPoint candidate, CGeoPoint neymarPos, float neymarDir, float rotVel, CGeoPoint finalPos);
};
typedef Singleton<CPassPosEvaluate> PassPosEvaluate;
```

`evaluateFunc()` 的 `COUNTER_PASS` 分支完整代码，来源 `Medusa/src/Algorithm/passposevaluate.cpp:935`：

```cpp
    case COUNTER_PASS:
        totalWeight = COUNTER_PASS_PARAM::wClosestAllyDist
                        + COUNTER_PASS_PARAM::wFront
                        + COUNTER_PASS_PARAM::wClosestEnemyDist
                        + COUNTER_PASS_PARAM::wTurnAngle;

        scores.push_back(1 / totalWeight * 100 * (
                COUNTER_PASS_PARAM::wClosestAllyDist * closestAllyDist
                + COUNTER_PASS_PARAM::wFront * frontPassScore
                + COUNTER_PASS_PARAM::wClosestEnemyDist * closestEnemyDist
                + COUNTER_PASS_PARAM::wTurnAngle * turnAngle
            ));

        scores.push_back(1 / totalWeight * 100 * COUNTER_PASS_PARAM::wClosestAllyDist * closestAllyDist);
        scores.push_back(1 / totalWeight * 100 * COUNTER_PASS_PARAM::wFront * frontPassScore);
        scores.push_back(1 / totalWeight * 100 * COUNTER_PASS_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1 / totalWeight * 100 * COUNTER_PASS_PARAM::wTurnAngle * turnAngle);
        break;
```

当前 `COUNTER_PASS_PARAM` 中只有 `wClosestAllyDist=0.3`，其余三项都是 0；该分支本质只按候选点最近队友距离打分，安全性依赖前置 CUDA 过滤。`evaluateFunc` 全函数约 780 行，包含其它模式，正文仅复制传球关键分支以保持可读；完整代码在源文件 `:199-978`。

完整可行性函数及其基础限制，来源 `Medusa/src/Algorithm/passposevaluate.cpp:1162`、`:1205`：

```cpp
bool CPassPosEvaluate::passTooClose(CGeoPoint candidate, CGeoPoint leaderPos, bool selfPass){
    return (leaderPos.dist(candidate) < minPassDist && !selfPass) || leaderPos.dist(candidate) < minSelfPassDist;
}
bool CPassPosEvaluate::chipInvalid(CGeoPoint candidate, CGeoPoint leaderPos){
     return leaderPos.dist(candidate) < minchipPassDist || leaderPos.dist(candidate) > maxchipPassDist;
}
```

```cpp
bool CPassPosEvaluate::validPass(CGeoPoint candidate, CGeoPoint leaderPos,bool flat){
    //flat pass
    if(flat&&passTooClose(candidate,leaderPos,false)) return false;
    // if(flat&&passBlocked(candidate,leaderPos)) return false;
    //chip pass
    if(!flat&&chipInvalid(candidate,leaderPos)) return false;
    if(!flat&&!Utils::IsInField(candidate, 200)) return false;
    //common
    if(passBack(candidate,leaderPos, flat)) return false;
    //if(pass2lowThreat(candidate,leaderPos)) return false;
    // if(SkillChallenge2023 && passAcrossPenalty(candidate, leaderPos)) return false;
    return true;
}
```

`passBlocked` 硬检查当前被注释，不能仅凭函数存在就认为已生效。更保守选点可保留现有 hard filter，再引入“我方到点裕度、终端球速、方向误差容忍区间、传球后球权概率”对候选重新排序。

**如何理解当前最高分**：CUDA 的“安全”表示在既定球车模型与反应时间假设下，没有被硬筛判为可截；`evaluateFunc()` 的“高分”表示固定权重的战术偏好。两者都不是实测“我方稳定控球概率”。例如对手恰好在硬筛边界之外时，候选仍可获得高进攻分；球速和接球车的误差会改变边界。保守优化的关键不是单纯调低权重，而是把接球余量、模型误差和失败代价带入最终排序。

## 6. 球模型、车模型和截球点

`CBallModel` 使用平球滑动/滚动两阶段模型，`flatPassVel` 根据接球队员 `predictedTime`、角度误差两侧最坏时间和 `bufferTime` 估计目标初速；挑传按目标距离除以固定跳球比例并限幅。平球模型完全依赖固定 `ROLL_FRICTION`、`SLIDE_FACTOR`；计算不含当前轮次的实测场地摩擦反馈。

注意下文 `flatPassVel()` 中 `1/2* ROLL_BALL_ACC` 使用整数字面量，C++ 里 `1/2 == 0`，因此这项减速度修正实际没有进入计算；CUDA `calculateFlatVel()` 写的是 `1.0/2.0`，两者也因此不同。另一个同名 `flatPassVel` 重载有相同问题。

`CBallModel` 的完整类声明，来源 `Medusa/src/Algorithm/BallModel.h:8`：

```cpp
class CBallModel
{

public:
    CBallModel();
    double flatSlideDist(double startVel);
    double flatRollDist(double startVel);
    double flatSlideTime(double startVel);
    double flatRollTime(double startVel);
    double flatStopTime(double startVel);
    // 计算球的速度
    double flatMoveVel(const double initVel, const double time);
    // 计算球移动的距离
    double flatMoveDist(const CVector initVel, const double time);
    CGeoPoint flatPos(CGeoPoint currentPos, CVector startVel, double t);
    double chipToTargetTime(double chipPower, double distToTarget); //chipPower == first jump dist
    double chipSecondJumpDist(double chipPower);
    double chipJumpTime(double chipPower);
    // 计算平射传球力度
    double flatPassVel(const CVisionModule* pVision, CGeoPoint passPos, int receiver, double bufferTime=0, double angleError=0);
    double flatPassVel(CGeoPoint ballPos, CGeoPoint passPos, CGeoPoint receiverPos, CVector receiverVel, double bufferTime = 0.4, double angleError = 2); // for lua
    // 计算挑射传球力度
    double chipPassVel(const CVisionModule* pVision, CGeoPoint passPos);
    double chipPassVel(CGeoPoint ballPos, CGeoPoint passPos); // for lua
    // seperate flat model to only roll
    double rollVel(const double initVel, const double time);
    double rollDist(const double initVel, const double time);
};
typedef Singleton <CBallModel> BallModel;
```

完整平传速度函数，来源 `Medusa/src/Algorithm/BallModel.cpp:146`：

```cpp
double CBallModel::flatPassVel(const CVisionModule *pVision, CGeoPoint passPos, int receiver, double bufferTime, double angleError){
    double passVel = 0;
    CGeoPoint ballPos = pVision->ball().Pos();
    CVector passLine = passPos - ballPos;
    double distance = ballPos.dist(passPos);
    CGeoPoint abnormalPos1 = ballPos + Utils::Polar2Vector(distance, passLine.dir() + angleError*PARAM::Math::PI/180);
    CGeoPoint abnormalPos2 = ballPos + Utils::Polar2Vector(distance, passLine.dir() - angleError*PARAM::Math::PI/180);
    double abnormalTime = std::max(predictedTime(pVision->ourPlayer(receiver), abnormalPos1), predictedTime(pVision->ourPlayer(receiver), abnormalPos2));
    double predictTime = std::max(predictedTime(pVision->ourPlayer(receiver), passPos), abnormalTime);
    double arriveTime = predictTime + bufferTime;
    arriveTime = std::max(arriveTime, 0.4);
    double minPassVel = sqrt(ROLL_FRICTION*distance);
    passVel = std::max((distance + 1/2* ROLL_BALL_ACC * pow(arriveTime, 2))/arriveTime, minPassVel);
    passVel /= FLAT_ROLL_RATIO;
    passVel = std::min(passVel, 5000.0);
    passVel = std::max(passVel, 2000.0);
    double ratio = passVel > 3000 ? 1.0 : (passVel < 2000 ? 1.5 : ((3000 - passVel) / 2000.0 + 1.0));
    passVel *= ratio;
    return passVel;
}
```

完整挑传速度函数，来源同文件 `:187`：

```cpp
double CBallModel::chipPassVel(const CVisionModule *pVision, CGeoPoint passPos){
    double passVel = 0;
    CGeoPoint ballPos = pVision->ball().Pos();
    double distance = ballPos.dist(passPos);
    passVel = distance / CHIP_LENGTH_RATIO;
    passVel = std::min(passVel, 4300.0);
    passVel = std::max(passVel, 500.0);
    return passVel;
}
```

`CMmotion.cpp` 有多种 `predictedTime` 重载：按 PlayerVisionT 的函数使用 `pre_max_acc/pre_max_dec/PRE_MAX_VEL`；按点和速度的重载使用另一组全局值及 `inter_predict_factor`；还有 `predictedTimeChassisSCurve` 用车体坐标 x/y、底层 S 曲线与指令延迟预测。调用重载不一致会使同一候选的接球时间不一致。`docs/chassis_scurve_control.md` 说明新车模式的开关和底层参数同步。

`WorldModel_basic.cpp`、`WorldModel_enemy.cpp` 主要提供世界状态查询/对手归类，而非本条传球路径的统一到时预测器；`RobotCapability.h` 定义按车型获取最大速度、加减速等能力的接口；`WorldDefine.h` 的 `VisionObjectT` 已有挑球预测点、第二落点和飞行时间字段。新方案可读取这些能力与观测，但仍需明确预测使用的具体车型、参数版本和时间基准。`RobotPredictError.cpp` 比较的是视觉预测状态与后续原始视觉状态，适合评估视觉外推误差；它本身不是“车辆到接球点实际耗时”的标签。

`SkillUtils::predictedInterTime()` 对球速小于 300mm/s 直接取球位；否则沿球轨迹搜索交会点，比较球/车到时，并包括上次截球点与边界保护。`GetBall/USE_NEW_INTERPREDICT` 默认启用时，它先检查历史截球点是否仍在球线上，再由 `predictBallArriveTime()` 和 `predictMeArriveTime()` 比较到时；必要时沿球速线以 15mm 步长重新搜索。若没有有效点，回退旧遍历。旧遍历中的 `if (0)` 令单段 `BallModel::flatMoveDist` 分支不可达，实际执行仿真 `3.5` 倍/实车 `7.5` 倍早期减速的两段模型。`GetBall/twoSegFric` 控制的是显示信息，并没有使这段 `if (0)` 生效。`GetBall/useBallModelV2` 已加载但多处调用被注释，不能视作当前算法。`GetBallV4` 会根据状态在 `INTER`、`WAIT_TOUCH`、`INTER_TOUCH` 等接球模式切换。`BallSpeedModel` 又是一套单摩擦近似；`BallPredictor` 负责视觉球状态和短时丢球外推。设计新模型必须先明确哪一层提供唯一的“球到点时间”接口。

| 预测用途 | 主要实现 | 当前输入与输出 | 对传球的影响 |
| --- | --- | --- | --- |
| 候选可截性 | `SkillUtills.cu` | 车/球状态、固定反应时间与摩擦；输出候选安全性和到时 | 决定哪些点能进入评分 |
| 计划出球速度 | `BallModel.cpp::flatPassVel` | 接球队员 `predictedTime`、距离、角度误差；输出目标初速 | 决定后续 Lua/Regulation 的力度基准 |
| 实际抢球截点 | `SkillUtils.cpp::predictedInterTime` | 当前车球状态、两段摩擦与接受时间窗；输出截点/到时 | 决定技能如何接近运动中的球 |
| 车辆到点时间 | `CMmotion.cpp` 的多个重载 | 当前速度、加减速限制、部分路径使用底盘 S 曲线 | 同一接球任务可能因调用路径得到不同预测 |

因此“统一模型”应先统一**输入快照、单位和参数版本**，再比较各调用点预测误差；立即用一套公式替换所有用途，可能把候选筛选与底层技能同时改动，难以定位收益来源。

新搜索的接受条件是 `candidateDeltaTime >= minArriveTimeThreshold + acceptExtraDelta && <= maxArriveTimeThreshold`。实车源码默认 `0.05 + 0.08 > 0.1`，若无配置覆盖则不可能成功；`ZBin/zss.ini` 把最小/最大改为 `0.08/0.35`，实际窗口为 `[0.16, 0.35]`。这也说明部署配置与算法可达性有关。

`SkillUtils::predictBallArriveTime()` 的实车分支原样摘录，来源 `Medusa/src/Utils/SkillUtils.cpp:813`。函数仿真分支类似，但第一段减速倍数是 `3.5`、切换速度是 `0.65*maxBallVel+222`：

```cpp
    } else {
        double splitSpeed = maxBallVel * 0.90 - 750.0;

        if (V < splitSpeed) {
            // 只处于第二阶段：纯滚动摩擦
            double A = rollFriction;
            double delta = V * V - 2.0 * A * D;

            if (delta >= 0) {
                ballArriveTime = (V - sqrt(delta)) / A;
            }

        } else {
            // 第一阶段：较大减速度
            double A1 = 7.5 * rollFriction;
            double t1 = (V - splitSpeed) / A1;
            double d1 = (V + splitSpeed) * t1 / 2.0;

            if (D <= d1) {
                double delta = V * V - 2.0 * A1 * D;

                if (delta >= 0) {
                    ballArriveTime = (V - sqrt(delta)) / A1;
                }
            } else {
                // 第二阶段：纯滚动摩擦
                double A2 = rollFriction;
                double D2 = D - d1;
                double delta = splitSpeed * splitSpeed - 2.0 * A2 * D2;

                if (delta >= 0) {
                    double t2 = (splitSpeed - sqrt(delta)) / A2;
                    ballArriveTime = t1 + t2;
                }
            }
        }
    }
    return ballArriveTime;
}
```

新预测主循环的关键连续片段，来源同文件 `:432`：

```cpp
                    const double SEARCH_STEP = 15.0;
                    const double SEARCH_MAX_DIST = 10000.0;

                    for(double searchDist = SEARCH_STEP; searchDist <= SEARCH_MAX_DIST; searchDist += SEARCH_STEP) {
                        CGeoPoint candidatePoint = searchStartPoint + Utils::Polar2Vector(searchDist, ball.Vel().dir() + (searchSign > 0 ? 0 : PARAM::Math::PI)); // 沿球速线搜索

                        // 出界则停止搜索
                        if(!Utils::IsInField(candidatePoint)) {
                            break;
                        }
```

新路径的到时预测函数原样摘录，来源同文件 `:853`（函数首尾和核心状态划分；中间分支见原文件）：

```cpp
double SkillUtils::predictMeArriveTime(const PlayerVisionT& me, CGeoPoint targetPoint) {
    if(!me.Valid()) {
        return 9999.0;
    }

    // 将二维问题拆成两个一维问题：
    // x轴沿“车到目标点”方向，负责真正走完距离；y轴为垂直方向，只要求横向速度刹停。
    const CVector me2Target = targetPoint - me.Pos();
    const double dist = me2Target.mod();
    const double maxVel = std::max(1.0, predict_me_max_vel);
    double maxAcc = std::max(1.0, predict_me_max_acc);
    double maxDec = std::max(1.0, predict_me_max_dec);
```

```cpp
    // x方向负责到点，y方向只估计横向速度消除时间；总时间取较慢的一维约束。
    const double timeX = predict1d(dist, startVelX, maxVel, maxAcc, maxDec);
    const double timeY = fabs(startVelY) / maxDec;
    return std::max(timeX, timeY);
}
```

已有实验与基础：`ZBin/lua_scripts/play/Test/TestInterceptPredict.lua` 能做两车传接和截球实验；`Medusa/src/Vision/RobotPredictError.cpp` 比较预测与真实位置误差；`docs/chassis_scurve_control.md` 和 `predictedTimeChassisSCurve()` 是车辆到点预测实验；`Athena/src/vision/zautoshootfit.cpp` 记录平/挑踢反馈及 Bayes 拟合试验。`runtimepredictor.cpp` 目前是空壳，不应当作现成预测模型。

## 7. Regulation 与力度分档

`CKickRegulation::regulateCheck()` 对平球构造目标出球速度向量，估算车平移/旋转、球当前速度对出球的贡献，计算需要的踢球速度，并且仅在方向误差落入容差时返回力度，否则返回 0；返回值限制在目标球速的 0.8-1.2 倍。挑球按 `CHIP_POWER_PRECISION` 搜索力度。`GetBallV4.cpp:2030` 在正常起脚路径调用它，急迫起脚放宽容差；`WAIT_TOUCH/INTER_TOUCH` 分支绕过该调用，触球力度另有 `getRegulateTouchPower`。这个行为是后续校准样本必须区分的模式。

完整 `CKickRegulation` 类声明，来源 `Medusa/src/Algorithm/kickregulation.h:37`：

```cpp
class CKickRegulation
{
public:
    CKickRegulation();
    bool regulate(int player, const CGeoPoint& target, double& needBallVel, double& playerDir, bool isChip = false);
    double regulateCheck(int player, double needBallVel, double needDir, bool isChip = false, double tolerance = 0.08, bool isTurnAroundBall = false, bool forceDebug = false);
    double predict(const int player,const double needBallVelMod,const bool isChip,double& predictDir);
    double getRegulateTouchPower(double needpower, double alpha, double beta, double inVel, double e, bool isChip);
    CVector predictWithKickPower(const int player,const double kickPower, const bool isChip=false, bool forceDebug=false);
    CVector getRegulateFlatVel(const int player, double needBallVel, double needDir);
    double getRegulateAngle(const int player);
    double getZbreakRegulateAngle(const int player);
    double getBallVel(int player, double& needBallVel, double needDir, bool forceDebug=false);
private:
    CVector getRobotSupportVel(int player, bool forceDebug = false);
    bool needCompensateAngle;
    int rotateDirection;
    int getBallRotateDirection[PARAM::Field::MAX_PLAYER] = {};
    SlideWindow<double> needDirHistory;
    SlideWindow<double> needBallVelHistory;
    SlideWindow<double> rotateVelHistory;
};
typedef Singleton<CKickRegulation> KickRegulation;
```

原样摘录，来源 `Medusa/src/Strategy/skill/GetBallV4.cpp:2028`：

```cpp
        if(!isParamTest)
        { 
            if(!emergencyKick) power = KickRegulation::instance()->regulateCheck(robotNum, power, getballTask.player.angle, chip, precision*PARAM::Math::PI/180.0, false, true);
            else{
                power = KickRegulation::instance()->regulateCheck(robotNum, power, getballTask.player.angle, chip, 30 / 180 * PARAM::Math::PI, true, true);
```

`GetBallV4.cpp:2017` 的急迫判定循环上界写成 `PARAM::Vehicle::V2::PLAYER_SIZE`（毫米尺寸常量），而循环内访问 `theirPlayer(i)`，按意图应为 `MAX_PLAYER`。同一段 `enemy.Vel().mod() * PARAM::Vision::FRAME_RATE * 5` 若意图预测 5 帧，其时间换算方向也反了。这两项需要优先核查运行表现。`kickregulation.cpp:344` 会在 `getRobotSupportVel()` 后通过 `getRegulateFlatVel()` 再调用一次 `getRobotSupportVel()`；该函数里有静态 `lastDir`，重复调用造成共享状态和不必要的计算。`last_dirError` 也是全局而非按车维护，多个车连续调用时可能互相污染方向容差历史。

Medusa 命令路径：`KickStatus::setKick/setChipKick` -> `ActionModule::sendAction` -> `CPlayerKickV2::execute` -> `CommandInterface::setKick`（mm/s 或 mm 值除以 1000）-> Athena `actionmodule.cpp`。仓库顶层 `Kun2/zss.ini:17` 设 `USE_LEVEL_OF_KICK=true`，而 `ZBin/zss.ini` 设为 `false`；只有打开该开关时，Athena `kickStandardization()` 才从运行目录 `kickparam.ini` 读每车 `Robot{id}_New` 的 `FLAT_A/B/C/MIN/MAX` 或 `CHIP_A/B/MIN/MAX` 并映射为放电档位。这是传统测分档在比赛指令中的主要依赖。仿真命令按目标球速/距离发给 grSim，不能用仿真成功代替实车档位验证。

完整映射函数，来源 `Athena/src/actionmodule.cpp:1119`：

```cpp
double kickStandardization(int team, quint8 id, bool isNew, bool mode, quint16 power, double input_vel) {
    double new_power = 0;
    double a, b, c;
    double min_power, max_power;
    QString key = "";
    QSettings read_ini("kickparam.ini", QSettings::IniFormat);
    key = QString("Robot%1%2/%3_A").arg(id).arg(isNew ? "_New" : "").arg(mode ? "CHIP" : "FLAT");   // segmentation fault here !!!
    a = read_ini.value(key).toDouble();
    key = QString("Robot%1%2/%3_B").arg(id).arg(isNew ? "_New" : "").arg(mode ? "CHIP" : "FLAT");
    b = read_ini.value(key).toDouble();
    if(!mode){
        key = QString("Robot%1%2/%3_C").arg(id).arg(isNew ? "_New" : "").arg("FLAT");
        c = read_ini.value(key).toDouble();
    }
    key = QString("Robot%1%2/%3_MIN").arg(id).arg(isNew ? "_New" : "").arg(mode ? "CHIP" : "FLAT");
    min_power = read_ini.value(key).toDouble();
    key = QString("Robot%1%2/%3_MAX").arg(id).arg(isNew ? "_New" : "").arg(mode ? "CHIP" : "FLAT");
    max_power = read_ini.value(key).toDouble();
    new_power = mode ? (a * power + b) : (a * power * power + b * power + c);
    new_power = (std::max(min_power, std::min(new_power, max_power)));
    if (mode) { // 用于画debug
        ZActionModule::instance()->kick_param[id].cb = b;
        ZActionModule::instance()->kick_param[id].cc = c;
    }
    else {
        ZActionModule::instance()->kick_param[id].fb = b;
        ZActionModule::instance()->kick_param[id].fc = c;
    }

    return new_power;
}
```

`encodeRadioCmd()` 把映射返回值乘 `50us`，再把结果截到 `0..126` 写入旧射频包；`encodeWifiCmd()` 的路径则把 `discharge_time` 放入 protobuf。两条物理链路的单位和限幅不同，新算法需要分别记录“请求速度、regulation 后速度、换算档位、实际下发值”。`ZBin/kickparam.ini` **确实存在**，其中含 `Robot0_New` 等新车系数；旧车 `[RobotN]` 的多项踢球系数为 0。它仍是离线测档拟合结果，需确认运行目录实际读取的是哪份文件。`zautoshootfit.cpp` 已记录 `send_power` 与观测出球速度，但 `online_fit=false`，写入目标是 `kickparam_test.ini`，不能证明比赛中已有在线自适应生效。

**链路级核查点**：当前射频实现既设置 `command.kick_discharge_time(discharge_time)`，也将 `int(discharge_time)` 限幅到 `0..126` 写入旧包；WiFi 将 `discharge_time` 留在 protobuf。这里的 `*50`、包字段和固件解释若不一致，模型会在错误单位上学习。需要用当前部署协议抓包和实测放电时间确认，不能仅据函数注释认定 `0..126` 必然代表同一物理量。`kickStandardization()` 的局部变量 `c` 在挑球模式不赋值，却被后面的 debug 字段使用，也值得单独修正或核查。

### 7.1 `TestKeke` 的真实测档链路

`ZBin/zss.ini` 打开测试模式且 `gTestPlay=TestKeke` 时，`TestKeke.lua` 按左右车列轮换 kicker，平球以 25 为起点、步长 10 扫到 125；挑球从 `25+20` 起步、步长 5，但挑球分支没有使用 `max_power=85` 限幅。车先取球、到等待位、红外稳定且方向稳定后才调用 `task.zget(target_pos, _, power(), KICK_FLAG)`。`TestKeke` 的数值是测试放电档位意图，不能直接解释成比赛需要的 mm/s。源码片段，来源 `ZBin/lua_scripts/play/Test/TestKeke.lua:24` 与 `:218`：

```lua
local power = function()
    return function()
    	if not IS_SIMULATION then 
    		currentPower = low_power_threshold + step * nkick
			if IS_CHIP then
				return low_power_threshold + 20 + step * nkick
			elseif currentPower <= max_power then
				currentPower = low_power_threshold + step * nkick
			else
				currentPower = min_power
			end
			return currentPower
    	end	
		return 3000
    end
end
```

```lua
	elseif STATE == WAIT_KICK then
		debugEngine:gui_debug_msg(CGeoPoint(-5500,2200),"wait kick",3)
		return task.zget(target_pos,_,power(),KICK_FLAG)
```

`task.zget()` -> Lua `GetBallV4` -> `LuaModule.cpp:427` 的 `Skill_GetBallV4` -> `Factory.cpp:624`（力度放在 `player.rotdir`）-> `GetBallV4.cpp:249` 读出。`GetBallV4` 在 `ZAutoFit/flatparamtest || chipparamtest` 时跳过 `regulateCheck()`，随后 `KickStatus` 下发。Athena `communicator.cpp:157` 收到踢球状态调用 `AutoShootFit::getKickerMes()`；`visionmodule.cpp:177` 调 `AutoShootFit::run()`，`zautoshootfit.cpp` 延时观测平球最大速度或挑球落点，记录到 `data/level_of_kick/data_online.txt` / `data_chip.txt`。`ZBin/data/level_of_kick/fit_data.py` 从这些记录离线拟合系数，再由 Athena `kickStandardization()` 读取。当前 `ZBin/zss.ini` 的 `USE_LEVEL_OF_KICK=false` 与 `flatparamtest=true` 组合正是直接扫档的测试配置；常规比赛通常应改回映射开关和测试开关，但不能仅凭仓库推定部署状态。

反馈基础也有边界：`BallStatus::CheckKickOutBall()` 使用 `RobotSensor::IsKickerOn`；`BallStatus::IsBallKickedOut(num)` 若没有硬件反馈，还会检查最近 `MAX_CMD_STORED=10` 帧内是否下过踢球命令，再结合红外变化、球速和球车距离推断起脚。两种证据应分别记为 `hardware` 与 `vision_inferred`，质量等级不同。Athena 的 `AutoShootFit` 当前把 `power`、`send_power`、`kicker_team`、`i` 保存在一组全局可变状态中，`run()` 也仅在平/挑参数测试开关下工作；因此它可作为观测流程参考，却不能直接作为比赛多车、多脚并发事件队列。

无硬件反馈时的关键条件，来源 `Medusa/src/Algorithm/BallStatus.cpp:202`：

```cpp
    bool sendKick = false;
    for(int i=0;i<MAX_CMD_STORED;i++){
        if (_kickCmd[num][i]->normalKick() > 0 || _kickCmd[num][i]->chipKick() > 0){
            sendKick = true;
            break;
        }
    }

    if(sendKick && RobotSensor::Instance()->fraredOn(num) ==0 && RobotSensor::Instance()->fraredOff(num) <= 5 && vision->ball().Vel().mod() > 300 && vision->ball().Pos().dist(vision->ourPlayer(num).Pos()) > 1.5*PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,0),"I kick ball!!!!", 1, 0, 180);
        return true;
    }
```

**单位陷阱**：Athena 射频路径在关闭映射时 `discharge_time=power`，WiFi 路径则是 `discharge_time=power*50`；而 `power=command.desire_power()*1000`。必须实测确认实际链路、固件所需单位与饱和范围后，才能把 `TestKeke` 样本用于在线学习。

## 8. 优先核查的问题

| 优先级 | 代码位置 | 证据与影响 |
| --- | --- | --- |
| P0 | `GetBallV4.cpp:2017` | 急迫出球对手循环上界疑用球员半径，可能越界读 `theirPlayer` |
| P0 | `BallModel.cpp:158,178` | `1/2` 整数除法令平传滚动减速项为零，两个重载都受影响 |
| P0 | `GetBallV4.cpp:2020` | 对手“未来 5 帧”位移乘帧率，时间单位疑错误 |
| P1 | `messidecisionnew.cpp:1944` | 先按旧 Receiver 算平传速度再换 Receiver，可能错误力度 |
| P1 | `messidecisionnew.cpp:293,295,1984` | `generatePassInfo` 的安全判断使用当轮目标更新前的 `receiverPos`；`judgeLeaderState` 还会在目标生成后覆盖模式/速度，最终计划需在更后阶段核验 |
| P1 | `messidecisionnew.cpp:1667` | Receiver 重选为双条件“同时更小”，可能错过更快接球队员 |
| P1 | `messidecisionnew.cpp:2030` | NO_KICK 计数上限小于触发阈值，兜底死分支 |
| P1 | `SkillUtills.cu:50`、`BallModel.cpp:27` | GPU 实车摩擦硬编码 700、CPU 读取配置 680 或 800，候选安全和起脚力度使用不同假设 |
| P1 | `SkillUtils.cpp:482` | 源码给定的实车搜索阈值形成空窗口；`ZBin/zss.ini:389` 有覆盖，部署须核验 |
| P1 | `Kun2/zss.ini:8`、`ZBin/zss.ini:8` | 两份配置在仿真/实车、测试模式、分档开关和摩擦参数上互相矛盾，需确认工作目录 |
| P1 | `GetBallV4.cpp:2073`、`Athena/src/actionmodule.cpp:1019` | 多级传递和射频/WiFi 差异，缺少一次起脚的关联日志；射频 `*50` 后又写入 `0..126` 字段，需抓包确认固件单位 |
| P2 | `passposevaluate.cpp:1162` | 2500mm 平传下限妨碍保守短传；需结合对手风险重新检验 |
| P2 | `kickregulation.cpp:26,344` | 方向误差历史共享且车支撑速度重复计算，影响多车一致性 |
| P2 | `CUDAModule.cpp:342,447`、`SkillUtills.cu:923` | 已有通过安全筛的点列表，但普通传球核未填 `deltaTime/Q`；Top-K 不能直接复用这些字段当安全分或最终评分 |

上述是优先验证清单而非已确认实车故障。对应的实施方案、实验协议和可选路线见 [pass_optimization_plan.md](pass_optimization_plan.md)。

为便于复核，建议每项问题按“复现配置、输入视觉帧、实际调用路径、下发报文、实测结果、修复前后差异”保存证据。静态可证的错误（如 `1/2` 和不可达计数阈值）可先写最小回放；涉及硬件单位和控球率的结论必须以同一配置的比赛或训练数据判断。
