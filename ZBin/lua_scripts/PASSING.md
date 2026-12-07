# 传球脚本索引

本文只整理 Lua 层入口。完整的选点、球速、硬件映射和 C++ 算法说明见 `docs/pass_logic_current_state.md`。

## 1. 调用链

```text
play/Nor 或 play/Ref
  -> worldmodel/task.lua 中的 task.* 接口
  -> skill/*.lua 参数适配
  -> LuaModule 中的 C* 绑定
  -> Medusa/src/Strategy/skill/*.cpp
```

普通比赛主链通常不是直接调用 `task.zpass`，而是由 play 读取 Messi/MessiNew 的目标点和力度，再交给 `task.zget`、`task.zattack` 或 `task.zattackNew` 完成拿球和起脚。

## 2. 技能封装

| Lua 文件 | task 入口 | C++ 绑定 | 用途 |
| --- | --- | --- | --- |
| `skill/ZPass.lua` | `task.zpass` | `CZPass` | 持球后调整并向目标传球 |
| `skill/ZCirclePass.lua` | `task.zcirclePass` | `CZCirclePass` | 绕转/侧移后传球，当前仅有测试脚本中的注释调用 |
| `skill/ReceivePass.lua` | `task.receivePass` | `CReceivePass` | 面向来球方向接球，并通过旧式 kick manager 配置后续出球 |
| `skill/FacingPass.lua` | `task.facingPass` | `CFacingPass` | 两车配合的面对面传球状态机 |
| `skill/SelfPass.lua` | `task.goSelfPass` | `CSelfPass` | 自传自接 |

这些文件只做 Lua 到 C++ 的参数适配，不应放选点、状态切换或力度模型。

## 3. task 接口

| 接口 | 目标参数 | 力度参数 | 平/挑选择 | 建议用途 |
| --- | --- | --- | --- | --- |
| `task.zpass(target, power, chip, precision)` | 点、函数或角色名 | 数值或自动计算 | `chip` 布尔值 | 已控球后的专用传球 |
| `task.zcirclePass(target, power, chip)` | 点、函数或角色名 | 数值或自动计算 | `chip` 布尔值 | 需要绕转动作的实验技能 |
| `task.receivePass(target, power)` | 接球队员/点/函数 | 数值或自动计算 | 平球 | 接球后按旧式任务格式继续出球 |
| `task.chipPass(target, power, ...)` | 角色、点或函数 | 数值或 `cp` 函数 | 挑球 | 旧式 `ChaseKick` 传球 |
| `task.flatPass(target, power)` | 角色、点或函数 | 数值、自动计算或标定值 | 平球 | 旧式 `ChaseKickV2` 传球 |
| `task.passToPos(target, power)` | 点或函数 | 数值或自动计算 | 平球 | 明确传向一个位置 |
| `task.facingPass(playerA, playerB)` | 两个车号/函数 | C++ 内部处理 | 平球 | 双车面对面配合 |
| `task.goSelfPass(pos, angle, flag, power)` | 点 | 数值 | 由 flag 决定 | 自传测试与专项动作 |
| `task.zgetPass(...)` | 与 `task.zget` 相同 | 与 `task.zget` 相同 | 状态内切换 | 禁区附近由拿球切换到 `zpass` |

新 play 优先复用当前普通比赛链路。只有需要验证某个独立技能时，才直接使用 `zpass`、`zcirclePass`、`receivePass` 等专项入口。

## 4. 世界模型辅助

| 文件 | 职责 |
| --- | --- |
| `worldmodel/kick.lua` | `kick.none/flat/chip/auto`，供旧式 task 返回表使用 |
| `worldmodel/kickflag.lua` | C++ 技能位标志：`kick/chip/dribble/safe/rush` |
| `worldmodel/kp.lua` | 平球力度函数 |
| `worldmodel/cp.lua` | 挑球力度和飞行时间函数 |
| `worldmodel/pos.lua` | touch、反弹和定位球传球点辅助函数 |
| `worldmodel/player.lua` | 两车方向、距离、可传性和接球状态查询 |

`kick.*` 和 `kickflag.*` 不是同一套接口：前者用于 `Play.lua` 的旧式踢球管理，后者直接传给 `ZPass/ZCirclePass/ZGet` 等 C++ 技能。

## 5. 主要 play

| 类型 | 文件 | 说明 |
| --- | --- | --- |
| 当前 11v11 | `play/Nor/NormalPlay11v11_2026I.lua` | 当前普通比赛传球主链 |
| 当前 11v11 TS | `play/Nor/TSNormalPlay11v11_2026I.lua` | TS 版本普通比赛主链 |
| Messi 系列 | `play/Nor/NormalPlayMessi*.lua` | 旧版多人数普通比赛实现 |
| 定位球 | `play/Ref/*Kick/*.lua`、`play/Ref/FreeKick/*.lua` | 固定套路中的平传、挑传和二次传球 |

play 文件负责角色、状态和目标选择；力度换算应复用 `messi/messinew`、`kp`、`cp` 或 C++ 模型，避免在多个 play 中继续增加新的经验系数。

## 6. 测试脚本

| 脚本 | 主要验证内容 |
| --- | --- |
| `play/Test/TestPass.lua` | 多车环形连续传球 |
| `play/Test/TestNRobotPass.lua` | 多车站位、轮换传球队员 |
| `play/Test/TestPass&Shoot.lua` | 传球后接球队员射门 |
| `play/Test/TestTouchPass.lua` | 一脚触球/迎球传射 |
| `play/Test/TestGoaliePassPos.lua` | 门将与前场球员往返传球 |
| `play/Test/TestSelfPass*.lua` | 自传技能、路径和调试 |
| `play/Test/passchanllenge.lua` | `passrec` 算法接口；当前未加入 `TacticList.lua` |

启用测试时在 `Config.lua` 设置 `gTestPlay`。新增测试脚本后，还需要把路径加入 `TacticList.lua` 的 `gTestPlayTable`，否则启动时不会加载。

## 7. 脚本约定

1. play 内部辅助函数使用 `local`，避免所有 `dofile` 脚本共享全局命名空间时互相覆盖。
2. skill 封装中的 `execute` 和 `matchPos` 使用局部闭包。
3. `gSkillTable.CreateSkill.name` 必须与文件名及 `gSkill` 条目一致。
4. 目标点函数应按帧求值；不要在创建 task 时提前固定动态目标。
5. 平球、挑球的位标志和力度函数必须成对使用，避免把 `kick.*` 与 `kickflag.*` 混用。
