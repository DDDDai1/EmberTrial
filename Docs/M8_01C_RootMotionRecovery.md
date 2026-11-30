# M8-01C 攻击根运动与恢复闪避补修

**补修验收通过。** 2026-12-01 **02:03** 用户完成第 4 节，手动 **30 分钟**。后续进入玩家闪避、反应与技能动作的制作。[最终验收](Reports/M8_01C_Verification.md) · [M8-01D](M8_01D_PlayerCombatActions.md)

UE 内置 Codex 执行第 1–3 节，填写执行结果并按第 5 节提交。用户只做第 4 节的窄复验。正式路线的三段动作、脚步推进、墙边、暂停与 Retry 已通过实机。这次修复恢复期交接，以及连段自动化对固定采样时间的依赖。[路线执行证据](M8_01C_FormalRouteIntegration.md) · [用户实机验收](Reports/M8_01C_Verification.md)

## 1. 固定两套验证入口

- **源码主工程**　`E:/UE_Project/Demo/EmberTrial/EmberTrial.uproject`。这里实现并验证通用 C++ 和测试修复，使用公开主线原动作资源。先读 `git status --short --branch` 与 `git diff --cached --name-only`。`f59d5f1` 是前一批独立文档提交，工作区已有 `.uproject` 本地改动与 `FabFootAdvance` 候选目录，按实际状态保留。
- **脚步推进副本**　`E:/UE_Project/Demo/Artifacts/M8_01C_FormalLocal/Attempt01/EmberTrial/EmberTrial.uproject`。只同步本轮改变的 C++ 和测试文件，然后编译重开，保留已验收的 `GA_ET_LightAttack` 与三份 `AM_ET_FabAdvance_01/02/03` 引用。两套工程都使用 **UE 5.9 Preview 2**。关闭相应编辑器后再做正常构建，保存各自日志。
- **失败基线**　副本根目录的 `Automation_UE59.log` 中 `Combo.Flow` 四次报 `Burst updates one slot`，`Combo.RecoveryDodge` 报 `Recovery dodge accepted` 及后续连带断言。`Automation_Baseline_UE59.log` 中相同构建恢复公开基线动作后两项通过。现有实机失败点是首段约 **0.300 秒**按 `2`，已过 **0.280 秒**命中窗上界，攻击继续且闪避未生效。

## 2. 实现与测试调整

### 2.1 只允许当前轻击的根运动交接

1. 检查 `ETGA_Dodge.cpp` 的 `CanActivateAbility`，以及 `ETGA_LightAttack.cpp` 的 `CanCancelIntoDodge`、`FindPlayerStageMontageInstance` 和 `ClearStageResources`。本机 UE 5.9 的 `UCharacterMovementComponent::HasRootMotionSources()` 同时检查 `CurrentRootMotion.HasActiveRootMotionSources()` 与角色动画根运动。这里需要知道哪一方在驱动位移。
2. 闪避预检遇到活动根运动时，只给已满足恢复窗口、且由当前玩家轻击实例独占的动画根运动放行。验证当前 ASC 动画所有权、Montage 实例 ID，以及其与 `UAnimInstance::GetRootMotionMontageInstance()` 的一致性。优先复用轻击现有的实例查询；如需新查询，由轻击封装当前实例身份。任何活动 `FRootMotionSource` 或其他动画的根运动继续拒绝。预检为只读，失败时攻击可以正常完成，体力与无敌状态保持原值。
3. 沿用 GAS 在 `PreActivate` 取消轻击的既有顺序。取消时由原清理路径停止旧根运动、清空 Trace 和连段预约。闪避的 `ActivateAbility` 与 `UETAbilityTask_DodgeMove::Activate` 继续检查取消后是否还有其他运动来源，再建立自己的 150 cm 闪避位移、单次体力扣费和无敌。如果取消后仍被拒绝，先记录活动 Source、Montage 实例和 ASC 动画所有者，再针对同一个已退休实例修正清理。避免清空全局根运动或扩大其他动作的放行范围。

### 2.2 用资产时序驱动连段测试

1. 在 `ETLightComboFlowTests.cpp` 查找固定 `0.48f` 用法。对 **五次点击更新同一输入槽** 的用例，按本次首段 Montage 的实际连段通知起点，选择距开启还有余量、仍在 `ComboBufferSeconds` 内的采样点。按实际播放步长验证采样时窗口尚未开启。保留五次请求更新同一缓冲、开启后仅推进一次、无残留输入和两次真实命中的断言。
2. 单独保留现有窗口内预约、过早输入过期、旧段回调和命中测试。属于「已进入恢复」的断言以实际命中窗结束时间取样，属于「窗口内点击」的断言等待真实窗口打开。其余已有有效断言按原职责保留。使用公开基线 **约 0.601 秒**与副本 **0.460 秒**两个实际连段起点交叉验证。
3. 在 `ETLightComboCancelTests.cpp` 扩充现有专项覆盖。至少确认无外部来源的三段恢复都可交接，命中中、暂停、体力不足以及外部活动根运动仍拒绝。用副本的真实根运动 Montage 覆盖成功交接，检查原攻击结束、旧段无残留推进与命中、闪避位移按原配置、体力只扣 **25**、无敌按原窗口。外部 `FRootMotionSource` 负例沿用现有引擎来源，并在测试结束后归还测试状态。无需创建临时蓝图按键或把 Fab 数据放进公共测试资产。

## 3. 内置 Codex 构建与复验

1. 主工程运行 **Editor Development / Game Development** 构建。副本同步本轮 C++ 后，运行 **Editor Development** 构建并在新进程加载正式能力。若用缓存或构建失败后重跑，记录最终实际使用的配置与结果。
2. 两套工程各跑原五项。命令在 UE 控制台输入。逐项记录结果及日志位置。

```text
Automation RunTests EmberTrial.M2.Combo.Flow
Automation RunTests EmberTrial.M2.Combo.RecoveryDodge
Automation RunTests EmberTrial.M2.Dodge.Movement
Automation RunTests EmberTrial.M2.Dodge.Invulnerability
Automation RunTests EmberTrial.M2.TargetLock.Selection
```

3. 在副本 `L_ET_TrialRoute` 用正式玩家复现首段命中期拒绝与恢复期成功。记录 Montage 位置、实际体力、旧段结束、闪避开始和收招位置。再打一套三连，核对人和墙的真实碰撞、单段一次伤害与稳定脚步推进。保留上轮路线通过证据，其余玩法用最短检查。
4. 将下表补齐，证据存放于副本 `Saved/M8_01C_RootMotionRecovery/` 或其他明确的本地路径。任一项失败时记录原始报错与剩余问题，避免把补修标为完成。

| 执行项 | 结果与证据 |
| --- | --- |
| 主工程与副本构建、实际源码改动 | 主工程通过 UE 5.9 Preview 2 Live Coding。工具调用超时后，主工程日志确认补丁成功应用。由于主工程保持打开，正常的 **Editor Development / Game Development** 在 `EmberTrial/Saved/M8_01C_RootMotionRecovery/PublicValidation/EmberTrial` 使用同源文件和公开原动作构建，结果均成功。原副本 `Attempt01` 同步五份文件后完成 **Editor Development**，第一次构建在主工程重新打开期间中断，续编成功。构建日志为主工程 `Saved/M8_01C_RootMotionRecovery/Public_Editor_Development.log`、`Public_Game_Development.log` 和原副本的 `Saved/M8_01C_RootMotionRecovery/Candidate_Editor_Development_Resume.log`。实际改动为 `ETGA_Dodge.cpp`、`ETGA_LightAttack.h/.cpp`、`ETLightComboFlowTests.cpp`、`ETLightComboCancelTests.cpp`。 |
| 主工程五项自动化与日志 | `Combo.Flow`、`Combo.RecoveryDodge`、`Dodge.Movement`、`Dodge.Invulnerability`、`TargetLock.Selection` 均 **Success**。公开原动作首段在 **0.601 秒**开窗，五次输入在 **0.480 秒**采样。日志为主工程 `Saved/M8_01C_RootMotionRecovery/Main_Automation.log`。 |
| 脚步推进副本五项自动化与日志 | 在正常构建后的新进程，`Combo.Flow`、`Combo.RecoveryDodge`、`Dodge.Movement`、`Dodge.Invulnerability`、`TargetLock.Selection` 均 **Success**。推进版首段在 **0.460 秒**开窗，五次输入在 **0.340 秒**采样。日志为原副本 `Saved/M8_01C_RootMotionRecovery/Candidate_Automation.log`。 |
| 实际窗口内拒绝、恢复期交接、体力及位移 | 正式试炼首段于 **0.205 秒**请求闪避被拒，原 Montage 继续，体力 **100→100**，收招后无补闪避。于 **0.317 秒**请求成功，旧攻击结束并释放 Trace，同一帧开始闪避，体力 **100→75**，无敌窗口 **0.150 秒**。复测世界坐标从 **(-2928.00, 0, 92.15)** 到 **(-2777.95, 0, 92.15) cm**，前移 **150.05 cm**，收招速度 **0 cm/s**。证据为副本 `Saved/M8_01C_RootMotionRecovery/RecoveryRoute.json`、`RecoveryRoute_UE59.log`、`RecoveryPositions.json` 和 `RecoveryPositions_UE59.log`。 |
| 外部来源拒绝、正常三连与用户入口 | `Combo.RecoveryDodge` 验证三段均能交接，外部移动源、命中窗内、暂停和体力不足均拒绝，保留旧攻击且不扣费。路线近战敌人三段各结算一次，生命 **100→75→50→25**。接触敌人时净前移 **22.90 cm**，空地冲刺接首段前移 **25.89 cm**，真实墙体截停在 **12.00 cm**，伤害轨迹记录 `BodyToHandBlocked`，收招速度 **0 cm/s**。主工程及原副本的正式能力文件哈希与补修前一致。用户继续用第 1 节原副本做第 4 节。 |

## 4. 用户窄复验

从上轮同一副本启动 UE，等内置 Codex 确认已切换到新构建。主菜单开始试炼，在入口空地把游戏速度暂调为 `slomo 0.5`，便于看清按键时机。

1. 单点左键，在刀挥到身前时按一次 `2`。攻击应继续，体力保持原值，收刀后没有补闪避。
2. 重新单点左键，等刀已挥过但角色还没完全收刀时按一次 `2`。原动作应结束并立刻闪避，体力只扣一次 **25**。从斜侧看，闪避结束后角色应停稳。
3. 用 `slomo 1` 恢复速度。锁定敌人打一套三连，确认连续出刀和脚步推进正常。完整流程与 Retry 已验收，本次只检查修复涉及的动作交接。

```text
M8-01C 恢复闪避补修复验
命中期拒绝 / 无补闪避：
恢复期闪避 / 单次扣25 / 收招停稳：
正常速度三连及脚步推进：
失败或异常（无填无）：
完成时分 / 实际手动分钟：
```

## 5. Commit / Push

由 UE 内置 Codex 提交通用修复。预期源码为 `ETGA_Dodge.cpp`、`ETGA_LightAttack.h/.cpp`、`ETLightComboFlowTests.cpp` 与 `ETLightComboCancelTests.cpp` 中实际修改的文件。若还需修改其他源码，先在执行记录中说明依赖。文档范围为本指南、`Docs/Reports/M8_01C_Verification.md`、`M8_01C_PlayerLightCombat.md`、`M8_01C_FormalRouteIntegration.md`、`M8_Roadmap.md`、`Progress.md` 与 `Backlog.md`。逐项核对 `git diff --cached --name-only`、`git diff --cached --check`。保留已有 `.uproject` 改动，已有其他暂存项时保留现场并报告。Fab 内容、项目副本和证据留在本机。前一批本地文档提交独立保留。Push 按当次授权进行。

- 英文 `fix(combat): allow recovery dodge after root motion light attacks`
- 中文 `fix(combat): 修复根运动轻击收招时的闪避取消`
