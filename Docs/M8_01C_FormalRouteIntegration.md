# M8-01C 脚步推进正式路线接入

**正式路线实机通过。** 2026-12-01 **01:17** 完成，用户实测 **50 分钟**。恢复闪避回归和连段测试采样点由后续补修处理。[复验记录](Reports/M8_01C_Verification.md#正式路线接入复验2026-12-01) · [补修指南](M8_01C_RootMotionRecovery.md)

UE 内置 Codex 执行第 1–3 节、填写执行结果并处理第 5 节。用户执行第 4 节，反馈交回桌面 Codex。候选手感已验收，本轮核实同一套动作在正式玩家、正式 GameMode 和真实试炼流程中的表现。[用户验收报告](Reports/M8_01C_Verification.md)

## 1. 核对源件与本地副本

1. 在 `E:/UE_Project/Demo` 核对分支、Git 状态和暂存区，识别已有改动。当前公开基线为 `440c13c`。正式能力为 `/Game/EmberTrial/Abilities/GA_ET_LightAttack`，正式玩家为 `/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter`。读回其能力引用、AnimBP 和正式三段 Montage，记录实际值。正式路线从 `/Game/EmberTrial/Maps/L_ET_MainMenu` 开始，进入 `L_ET_TrialRoute`。
2. 打开 `/Game/EmberTrial/Tests/Animation/FabFootAdvance/L_ET_FabFootAdvanceProbe`，读回 `AM_ET_FabAdvance_01/02/03` 对应的 `AS_ET_FabAdvance_D_Slow`、`AS_ET_FabAdvance_C_Slow2`、`AS_ET_FabAdvance_C_Slow`。核对骨架、通知、片段时长、Root Motion、Root Lock、默认槽与淡出。实际值以 UE 读回为准。[已验收候选数据](M8_01C_PlayerLightCombat.md#54-跟随脚步的攻击推进2026-11-30)
3. 在 `E:/UE_Project/Demo/Artifacts/M8_01C_FormalLocal/` 建一个**可重开的本地项目副本**，保留源工程目录结构。复制源码、配置、`.uproject`、项目插件（若有）、已实际下载的项目 Content 文件，以及候选 Montage 和序列的必要依赖。避免复制 `Saved` 下现有存档和用户配置。使用 `D:/UE5/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe` 打开副本，先验证三份动作能加载。确认副本有独立 `Saved`，测试不会覆盖主工程存档。执行前检查空间和路径，保留已有同名目录的内容，必要时另建 `Attempt02` 子目录。
4. 记录副本 `.uproject` 的完整路径。若现有磁盘空间或工具无法提供可重开的副本，可用独立编辑器进程做只在内存中生效的预览，保存验证状态为「临时预览」。持续接入仍待完成。无论采用哪种入口，主工程的正式资产与 Cook 配置继续沿用公开基线。

## 2. 接入已验收的三段动作

1. 在副本上编辑原 `GA_ET_LightAttack`。首段 `Attack Montage` 设为 `AM_ET_FabAdvance_01`，`Combo Follow Ups` 两个元素依次设为 `_02`、`_03`，倍率仍为 **1.0 / 1.0**。用已验收 Montage 整体替换引用，继承其淡入、循环、通知和段时长。保留能力蓝图路径、玩家类、输入映射和敌人能力。
2. 确认正式玩家的动画实例实际采用 `Root Motion from Montages Only`，且 Montage 通过 `DefaultSlot`。若需要改模式，先核对 AnimBP 是否与敌人共享，只在副本中调整玩家配置。用保存后重开的 UE 进程回读能力默认值及三个序列引用。先核对下表及同批回归，再做主路线检查。

| 段 | 预计根骨前移 | 命中窗（秒） | 连段窗（秒） |
| --- | --- | --- | --- |
| 1 | 25.90 cm | 0.155–0.280 | 0.460–0.730 |
| 2 | 15.85 cm | 0.253–0.406 | 0.530–0.790 |
| 3 | 34.02 cm | 0.240–0.480 | 无 |

3. 每段保留唯一的命中通知状态，前两段各有一个连段通知状态，均为 Branching Point。检查现有玩家每段基础伤害 **25**、输入缓冲 **0.25 秒**、空挥及遮挡行为和打断链。候选用同一套姿势及根骨曲线。手部扫掠沿用现有 `hand_r`，刀根与刀尖判定由 M8-04 处理。

## 3. 内置 Codex 复验与执行记录

1. 在新进程的副本运行原指南第 4 节的五项自动化，保留逐项结果与日志路径。若失败，先判断是否属于能力回归、测试位置或时序假设，再复现。保留既有断言覆盖，遇到无法解释的差异就把实际结果写入报告。仅改资产引用时复用已验证的 5.9 构建。副本启动需要重建模块时，记录实际构建结果。
2. 从副本主菜单开始新试炼，确认正式玩家曾在 `L_ET_TrialRoute` 播放三段候选 Montage。无装备无遮挡时，确认三个攻击 Serial 各结算一次。实际敌人若在三段完成前已死亡或离开距离，用原候选训练目标补测 **100→75→50→25**，并分开记录路线与候选证据。
3. 正式路线集中检查一次普通跑或冲刺起手、一次锁定横移起手、一次墙边推进、一次受击或恢复闪避、一次 P 恢复与一次 Retry。空地推进与隔离图同量级即可，撞墙时以胶囊停止、遮挡与无残留滑行作为通过条件。回到主工程核对磁盘上的正式资产和 Git 状态，确认副本修改仅留在本地验证目录。
4. 将下面的执行记录补齐。用户仍需亲自做第 4 节的路线验收。完成后将副本入口与日志路径发给用户。

### 执行结果（由 UE 内置 Codex 填写）

| 项目 | 实际结果与证据 |
| --- | --- |
| 副本打开方式、正式地图、正式玩家 | UE 5.9 Preview 2（5.9.0-60738873）独立项目 `E:/UE_Project/Demo/Artifacts/M8_01C_FormalLocal/Attempt01/EmberTrial/EmberTrial.uproject`。用 `D:/UE5/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe` 打开。副本使用独立 `Saved`。正式从 `L_ET_MainMenu` 的新试炼进入 `L_ET_TrialRoute`，实际 GameMode 为 `BP_ETGameMode`、玩家为 `BP_ThirdPersonCharacter`、动画实例为 `ABP_ET_Player`。 |
| 关闭重开后的三段属性、Root Motion、通知 | 新进程回读原名 `GA_ET_LightAttack`，引用 `AM_ET_FabAdvance_01/02/03`，对应 `AS_ET_FabAdvance_D_Slow / C_Slow2 / C_Slow`，基础伤害 **25**，缓冲 **0.25 秒**，倍率 **1.0 / 1.0**。三段共用 `SK_Mannequin`、`DefaultSlot`、`Root Motion from Montages Only`，序列启用 Root Motion 和 Force Root Lock，锁首帧。Montage 片段实长 **1.033333 / 1.033333 / 0.700000 秒**，各播放一次，淡入 **0.160 / 0.095 / 0.100 秒**、淡出均 **0.100 秒**。根骨前移 **25.895 / 15.852 / 34.020 cm**。命中／连段窗同第 2 节。通知字段读回为 `Queued`，两个原生状态均启用 `bIsNativeBranchingPoint`，实际按 Branching Point 执行。保存与重开证据分别在 `Saved/FormalRouteEvidence/apply.json` 与 `reopen.json`。 |
| 五项自动化与实际构建 | 副本 `EmberTrialEditor Win64 Development` 完整构建成功，见 `Build_UE59_Unity.log`。正式引用的新进程结果为 `Combo.Flow` **Fail**、`Combo.RecoveryDodge` **Fail**、`Dodge.Movement` **Success**、`Dodge.Invulnerability` **Success**、`TargetLock.Selection` **Success**，见 `Automation_UE59.log`。同一构建以内存恢复公开基线 Montage 对照，两项失败用例都 **Success**，见 `Automation_Baseline_UE59.log`。 |
| 正式路线三段、移动起手、遮挡、打断、Retry | 从主菜单进入真实试炼，正式近战敌人 **100→75→50→25**，Serial **1 / 2 / 3** 各结算一次。与敌人接触时三连净前移 **22.90 cm**。空地冲刺 **700→0 cm/s** 接首段，前移 **25.89 cm**。Tab 锁定横移 **289.96→0 cm/s** 接首段。真实墙体截停在 **11.90 cm**，速度回到 **0**，日志为 `SweepBlocked`。P 冻结 Montage 并可恢复，受击打断后额外位移 **0 cm**。死亡后通过失败界面 Retry，重生生命 **100**，再次出招播放 `AM_ET_FabAdvance_01`。证据为 `FormalRoute_UE59_Final.log` 和 `Saved/FormalRouteEvidence/route_final.json`。 |
| 主工程正式资产依赖检查、验收入口、阻塞项 | 主工程正式能力、三份正式 Montage、正式玩家和 AnimBP 的 SHA-256 均匹配 `440c13c`。主工程保留原引用，副本只有正式能力资产改用候选；主工程 Cook 配置与已有工作区改动保留。用户从本表首行副本入口做第 4 节。**发布前阻塞项**为仍在播放 Root Motion 的攻击无法按原规则进入恢复闪避。 |

- `Combo.Flow` 的连续输入断言固定在首段 **0.48 秒**。公开基线此时仍在连段窗之前，候选连段窗已在 **0.46 秒**开启。候选的首个输入立即预约推进，其余四次被 `bTransitionPending` 拒绝，正式路线仍完成三段。此项差异属于测试采样时机。
- `Combo.RecoveryDodge` 在命中窗口结束后请求恢复闪避。UE 5.9 的 `HasRootMotionSources()` 将仍播放的动画 Root Motion 计入，闪避前置检查据此拒绝。正式路线在首段 **0.300 秒**独立复现，未进入闪避。保留现有能力和自动化断言，等待单独处理这一兼容问题。

## 4. 用户实机验收

由内置 Codex 提供使用 **UE 5.9 Preview 2** 打开的本地副本路径。打开副本主菜单，启动新试炼。之前的候选手感已经通过，本次只测正式接入差异，预计 **5–10 分钟**。

1. 正式路线见到敌人后按 Tab 锁定。左键打一套三连，从画面确认每拍都有原候选的脚步推进。再任选普通跑或 Shift 冲刺，在移动中点左键，持键或松键检查一次收招恢复。
2. 靠墙试一段，观察胶囊是否被挡，收招后是否停稳。动作中按 P，再继续，确认按键没有在恢复后补触发。
3. 死亡后 Retry，确认正常出生。再次左键，仍用相同三段并可正常推进。试完 Stop。

```text
M8-01C 正式路线接入复验
副本路径与启动方式：
正式路线三段、脚步推进与移动恢复：
墙边、暂停与 Retry 后再次轻击：
最明显差异或问题（无填无）：
完成时分 / 实际手动分钟：
```

## 5. Commit / Push

由 UE 内置 Codex 先核对暂存区，再按文件名暂存本指南、验收报告 `Docs/Reports/M8_01C_Verification.md`、`Docs/M8_01C_PlayerLightCombat.md`、`Docs/M8_Roadmap.md`、`Docs/Progress.md` 和 `Docs/Backlog.md`。执行结果据实填写后用 `git diff --cached --name-only` 与 `git diff --cached --check` 核对。已有其他暂存项时保留现场并报告。副本、Fab 来源与衍生资产、日志、视频留在本机。公开提交只包含上述文档，远端推送按当次授权执行。

- 英文 `docs(animation): record light combo acceptance and local route integration`
- 中文 `docs(animation): 记录三段轻击验收与正式路线本地接入`
