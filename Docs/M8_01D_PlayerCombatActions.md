# M8-01D 玩家闪避、反应与技能动作

UE 内置 Codex 执行第 1–4 节、填写结果并处理第 6 节。用户按第 5 节验收。玩家走跑与三段轻击已有通过记录，本轮集中完善方向闪避、普通受击、破势踉跄、治疗和破势施放。正式角色仍用 Quinn、`SK_Mannequin` 和灰烬短刃。[M8 动作路线](M8_Roadmap.md#m8-01-动作模块) · [M8-01C 验收](Reports/M8_01C_Verification.md)

## 1. 锁定基线

1. 使用 **UE 5.9 Preview 2**，Blender 路径 `E:/Blender/blender.exe`。读取 `E:/UE_Project/Demo` 的 Git 状态和暂存区，保留用户已有 `.uproject`、Fab 资产和其他改动。正式资产和阶段验收均使用主工程 `E:/UE_Project/Demo/EmberTrial/EmberTrial.uproject`。在现有 Tests 地图执行；已存在的本地 Fab 测试图可用于轻击根运动组合复验。
2. 在主工程从 `BP_ThirdPersonCharacter` 回读 `ABP_ET_Player`、装备挂点、能力类以及 `CombatLife` 和 `CombatPoise` 的能力引用，记录下表里的实际资产与时序。尤其核对玩家与敌人是否共用受击、踉跄的 GA 或 Montage。回读主工程正式配置与现有测试图使用的配置，建立回退清单。
3. 用正式镜头和固定斜侧各录一个旧版短样本，优先拍闪避离地与停稳、普通受击和破势踉跄的区别、Q/F 生效时刻。复用现有训练目标、试炼入口、自动化和编辑器测试工具。以当前保存值为准，确认下表参数后再制作。

| 动作 | 现有入口与契约 |
| --- | --- |
| 闪避 `2` | `GA_ET_Dodge`，现用 `AM_M0_Dodge_01_Montage`。位移 **150 cm / 0.30 秒**、扣 **25** 体力、无敌 **0.15 秒**。闪避位移由现有 `ETAbilityTask_DodgeMove` 驱动。 |
| 普通受击 | `CombatLife` 在角色初始化时授予 `GA_ET_HitReact` 所指能力，实际且非致命的生命下降可以激活它。旧受击片段为 `AM_M0_HitResult_01_Montage`，回读玩家引用。 |
| 破势踉跄 | `CombatPoise` 激活 `GA_ET_Stagger` 所指能力，原持续时间 **1.2 游戏秒**，回读玩家引用。踉跄结束仍由原状态逻辑恢复。 |
| 治疗 `Q` | `GA_ET_Heal` → `AM_ET_Heal_01`，约 **0.50 秒**的唯一 `ET Heal Commit`。无遗物时治疗 **40**，已生效才消费一次次数。 |
| 破势 `F` | `GA_ET_BreakPulse` → `AM_ET_BreakPulse_01`，约 **0.40 秒**的唯一 `ET Break Pulse Commit`。默认半径 **300 cm**、架势伤害 **60**、冷却 **6 秒**。 |
| 死亡与 Retry | 本轮复验现有流程。真正的死亡动画排入后续共用死亡表现，涉及 `ETCombatLifeComponent` 冻结 Mesh 与 `ETFailureFlowComponent` 暂停世界的交接。 |

## 2. 动作制作与镜头标准

优先用 Blender 制作可公开的项目原创动作，保留有命名的 Action、骨架参考姿势和回读出的 FBX 采样。复用 M8-01B/C 的 Quinn 源件、握刀参考模型和正式身高。发现授权不适合公开的第三方候选时，将其留在本机作对照，公开工程使用已登记的项目原创资产。[资源规则](../Introduction.md#73-资源导入与授权记录)

| 动作 | 动作节奏和肉眼验收标准 |
| --- | --- |
| 方向闪避 | 前、后、左、右分别做一组。起手先降低重心，蹬地与加速同拍，移动过程中脚能离地或随步交替，落脚承接减速，站稳后自然切回移动。前闪时刀沿身体外侧收束，后闪保持看敌，侧闪由对应腿蹬向对应侧。检查镜头旋转和锁定斜向时脚步仍大致沿真实移动方向。 |
| 普通受击 | 短、突然，胸廓和肩先响应，膝与髋吸收冲击，重心快速回稳。短刃随右手回收并离开髋腿。普通受击应能从战斗镜头清楚看见，结束时迅速恢复可操作姿态。 |
| 破势踉跄 | 大幅失衡，弯膝、压低重心、明显的补步和支撑停顿，再站稳。中段失衡姿势覆盖硬直的大部分时长。用相同镜头对照普通受击，能够只靠姿势与节奏区分。 |
| 治疗 | 左手从身体前侧收拢，在胸前形成清楚的施用动作。触发帧与手部到位同拍，右手短刃留在身体外侧。结束松手回到可战斗姿势。 |
| 破势施放 | 预备时髋膝蓄力，左手前推与肩胸传力同步；脉冲生效帧应落在前推发力点。推出后有清晰回收，正面和越肩镜头均能区别于治疗。 |

先做每组的起手、主动作与结束，再接正式待机与跑动。用 UE 游戏镜头先看真实速度，然后从斜侧慢放检查脚底、持刀手、护手与髋的间距。保留首尾与接触证据。优先修姿势、IK 和节奏，保持碰撞、命中与资源规则稳定。

## 3. 资产与能力接入

1. 新建 `EmberTrial/Animations/Player/CombatActions` 下的序列与 Montage，使用 `SK_Mannequin`、`SKM_Quinn_Simple` 预览、`DefaultSlot`、单次播放。新片段采用原地动作，Root Motion 禁用。检查 `AnimBP` 仍为 `Root Motion from Montages Only`，让上轮轻击可以独占其 Montage 根运动。保留旧资产与其现有引用，为回退和其他角色提供基线。
2. **方向闪避**　四组 Montage 采用一致的长度与淡入淡出，有效动作长于 **0.30 秒**。若现有单 Montage 配置不能选方向，在 `UETGA_Dodge` 用已固定的闪避世界方向与起手角色朝向计算有符号本地方向，按主轴选择前／后／左／右，斜向使用一致的分界规则。使用现有 `DodgeMontage` 作为旧配置回退，新方向配置作为展示选择。所选 Montage 在本次激活期间固定，启动前验证无根运动及长度有效。复用 `RequestDodge`、`CheckCost`、GAS 取消、位移 Source、支付和无敌。配置无方向 Montage 的既有调用和旧蓝图资产继续可用。若扩展了可配置项，同步校验器并在已有 `Dodge.Movement` 覆盖四向、斜向与旧配置。
3. **普通受击与踉跄**　先证实正式敌人及训练目标是否复用了旧类。如果共用，基于原 GA 派生玩家版并只改玩家 `CombatLife`／`CombatPoise` 的类引用，使敌人仍走原资产。动画用同一原生能力链，避免重复授予或新增蓝图业务。受击保持可取消正在播放的攻击与技能。踉跄片段要在 **1.2 秒**的状态中有明显停顿和站回，结束仍走原来清理。保留敌人受击、AI 恢复和死亡优先级。
4. **Q 与 F**　各保留一处原生 Branching Point 通知。序列保持无能力通知，Montage 的 `ET Heal Commit` 在约 **0.50 秒**，`ET Break Pulse Commit` 在约 **0.40 秒**，均在淡入后、淡出前。对齐姿势后重新打开 Montage 核对通知有效时刻。仅替换该玩家能力使用的动作引用，保持治疗、冷却、架势、范围与遗物加成逻辑。
5. 先在主工程已有 Tests 地图验证，接入正式玩家后关闭并重新开始 PIE，回读正式和测试角色的最终引用。根运动交接可用主工程已有 Fab 测试图复查。检查正式动作依赖可公开资产。更新 `Docs/AssetManifest.csv`，逐项给出来源、许可、用途、最终包路径和哈希。

## 4. 内置 Codex 执行与记录

先确认 Montage 正式引用和实际绑定。C++、反射声明或自动化测试有改动时，先保存，关闭目标工程编辑器，等进程完全退出后，用 UE 5.9 的 Build.bat 正常构建 Editor 和 Game Development，参数为 `-WaitMutex -NoHotReloadFromIDE -DisableAdaptiveUnity -NoUBA -MaxParallelActions=2`。构建成功后用新进程加载正式 DLL，再跑自动化与主工程 Tests。纯资产变更可复用已验证的构建。禁用 Live Coding、编辑器内 C++ Compile 和 Hot Reload。

```text
Automation RunTests EmberTrial.M2.Dodge.Movement
Automation RunTests EmberTrial.M2.Dodge.Invulnerability
Automation RunTests EmberTrial.M2.Combo.RecoveryDodge
Automation RunTests EmberTrial.M2.Healing.Ability
Automation RunTests EmberTrial.M2.Combat.BreakPulseRange
Automation RunTests EmberTrial.M2.Combat.StaggerAbility
```

- 主工程运行六项。在 `Tests/Animation/L_ET_LightComboProbe` 检查四向、锁定斜向、墙边停稳、Q/F 一次生效和两类玩家反应。可在已有的 `Tests/Animation/FabFootAdvance/L_ET_FabFootAdvanceProbe` 检查轻击根运动和新版闪避交接。死亡与 Retry 用现有可触发该流程的测试环境或对应回归。Q 可用真实敌方伤害或已有开发伤害入口。玩家踉跄优先用现有测试世界、正式 Poise 架势效果或 MCP 触发正式链路，保留能复用的测试入口。玩家触发 F 时所看到的是敌人的踉跄。
- 测同一视角的一段旧版与新版正常速度录像，另留短的方向分组与 Q/F 触发帧证据。保存到 `E:/UE_Project/Demo/Artifacts/M8_01D/`，由内置 Codex 提供具体路径。出现动作与碰撞不同步或原测试失败时，先修到可复验，再交给用户。预计实施、调动作和内部验证约 **6–10 小时**，以实际动作成熟度为准。

| 执行项 | UE 内置 Codex 填写实际结果与证据 |
| --- | --- |
| Blender 源件、动作最终命名、骨架与前后录像 | 源件 `SourceAssets/Animations/PlayerCombatActions/Quinn_PlayerCombatActions.blend`。最终为 `AS_ET_Player*` / `AM_ET_Player*` 八对，后缀为 DodgeForward、DodgeBack、DodgeLeft、DodgeRight、HitReact、Stagger、Heal、BreakPulse。`SK_Mannequin`、`SKM_Quinn_Simple`、`DefaultSlot` 已回读，八个序列均禁用 Root Motion。正式和测试玩家使用 `ABP_ET_Player` 的 Montages Only，PIE 回读短刃挂在 `hand_r`。录像见下方。 |
| 四向闪避选择、命中／恢复窗口与脚步接地 | `L_ET_LightComboProbe` 中四向和锁定斜向位移均为 150.05 cm，单次扣 25 体力，结束速度 0。墙边实际位移 11.44 cm，恢复 Idle。脚掌骨采样显示动作中有抬脚，最终回到约 6–7 cm 的骨点高度，接地观感留给第 5 节用录像和实机复核。Fab 段一 0.214 s 命中窗拒绝闪避、扣 0，0.314 s 恢复窗切入前闪、扣 25、移动 150.05 cm 后停稳。 |
| 敌人共享引用隔离、Q/F 通知与原数值 | 三种正式敌人与训练目标继续引用 `GA_ET_HitReact` / `GA_ET_Stagger`。正式玩家和两个测试玩家读取玩家专用类。PIE 按 4 播放受击 Montage，生命 100→75，并恢复 Idle。`ET_Poise -999` 播放玩家踉跄，架势 100→0→100，采样约 1.26 游戏秒回到 Idle。Q/F 各保存一个原生 Branching Point，名义时间 0.50/0.40 s，PIE 首次观测为 0.509/0.409 s。Q 生命 50→90、次数 3→2。F 起手启动 6 s 冷却，命中半径 300 cm 内的目标后架势 100→40。F 在 0.150 s 用 P 暂停，通过暂停菜单恢复后只结算一次。 |
| 构建、六项自动化和 Tests 回归 | UE 5.9 Preview 2（CL 60738873）正常 Editor / Game Development 构建均为 `Succeeded`。构建参数 `-WaitMutex -NoHotReloadFromIDE -DisableAdaptiveUnity -NoUBA -MaxParallelActions=2`。新进程加载常规 DLL，六项自动化均为 `Success`，退出码 0。22 个资产全部 Valid，0 警告。正式角色与动作共核对 199 个项目依赖包，未发现 Fab 候选引用。主工程正式路线生命归零并出现失败页，Retry 到达入口恢复 100 生命，再次左键播放 `AM_ET_Light_01`。原 PIE 存档哈希前后一致。 |
| 最终项目入口、玩家踉跄复验方式、公开提交文件 | 主工程 `EmberTrial.uproject`，打开 `/Game/EmberTrial/Tests/Animation/L_ET_LightComboProbe`。PIE 控制台输入 `ET_Poise -999`。已核对 `Docs/AssetManifest.csv` 的 23 个本批源码资产与 UE 资产哈希。实现范围为四个 C++／测试文件、正式玩家蓝图、五个能力蓝图、16 个动作资产、一个 Blender 源件及清单。第 5 节等待用户实机验收。 |

- 录像与生效帧位于 `E:/UE_Project/Demo/Artifacts/M8_01D/`，包含 `Baseline_0.mp4`、`Baseline_78.mp4`、`FinalUpdated_0.mp4`、`FinalUpdated_78.mp4`、`FinalDirections.mp4`、`Final_Q_Commit.png` 和 `Final_F_Commit.png`。PIE 遥测见工程 `Saved/M8_01D/Final*.json`。
- 正常构建日志位于工程 `Saved/Logs/M8_01D_PCHRebuild.log` 和 `Saved/Logs/M8_01D_OfflineGameBuild.log`。第一次离线 Editor 构建的跨模块 LNK2001/LNK1120 记录在 `Saved/Logs/M8_01D_OfflineEditorBuild.log`。定位后仅备份并重建 `SharedPCH.UnrealEd.Project.ValApi.ValExpApi.Cpp20.h` 的 `.pch` 与 `.obj`，备份位于 `Saved/M8_01D_ColdBuildCache_20261201_130933/`。
- 本机最早记录的热编译崩溃发生于 13:01，堆栈经过 `patch_0 → dynamic initializer for FETDodgeMovementTestAutomationTestInstance → dllmain_crt_process_attach`。首次日志与堆栈位于 `Saved/Crashes/UECC-Windows-71EFDCC043354D559E9212855603DFCD_0000/` 的 `EmberTrial.log` 和 `CrashContext.runtime-xml`。本轮复验的独立进程首次启动遇到 DDC 无可写节点，加入 `-DDC-ForceMemoryCache` 后完成六项。成功日志为 `Saved/Logs/M8_01D_FinalAutomation_MemoryDDC.log`。

## 5. 用户实机验收

在主工程中打开内容浏览器的 `/Game/EmberTrial/Tests/Animation/L_ET_LightComboProbe` 并按 Play。选用已有的 `FabFootAdvance/L_ET_FabFootAdvanceProbe` 检查三段推进和恢复期接闪避。普通受击可用敌人攻击，也可在 PIE 中按 `4` 扣 25 生命。触发玩家踉跄时，打开 PIE 控制台输入 `ET_Poise -999` 并回车，然后关掉控制台观察。预计 **10–15 分钟**。

1. **闪避。** 在入口空地分别按住 W、A、S、D 并各按一次 `2`，体力恢复后锁定一名敌人，再试一次斜向。看身体是否沿闪避方向降重心并落稳，停下后是否恢复输入。另试一次墙边和一段轻击恢复期接 `2`。
2. **受击与踉跄。** 让敌人命中一次看普通受击，再用上表给出的方式触发玩家踉跄。观察一个是否能迅速回稳，另一个是否有明显失衡和站回，两者都能恢复原控制。玩家施放 F 后也看一次真实敌人反应。
3. **Q/F。** 受伤后按 Q，手到位时生命上升、次数只减一次。站定按 F，发力时生效并进入原冷却。任一动作中开 P 再恢复，确认没有补触发。最后用一次正常三连或 Retry 后再出招短查。

```text
M8-01D 完成 / 未通过
实际项目入口与测试方式：
四向与锁定斜向闪避 / 墙边 / 轻击恢复接闪避：
普通受击与玩家踉跄 / 控制恢复：
Q/F 动作与生效帧 / 次数与冷却 / P：
三连或 Retry 短查：
最明显的穿插、脚滑或时序问题（无填无）：
完成时分 / 实际手动分钟：
```

## 6. Commit / Push

UE 内置 Codex 把 M8-01C 最终验收归档与本指南作为文档提交，把 M8-01D 的通用源码、原创 Blender 源件、正式 UE 资产和资产清单作为实现提交。文档范围为本指南、`Docs/Reports/M8_01C_Verification.md`、`M8_01C_RootMotionRecovery.md`、`M8_01C_PlayerLightCombat.md`、`M8_Roadmap.md`、`Progress.md`、`Backlog.md`。实现路径以第 4 节最终清单为准。逐项暂存并检查 `git diff --cached --name-only`、`git diff --cached --check` 与 `git lfs status`。已有无关暂存项时保留现场并报告。Fab 受限资产、测试证据与录像留在本地。Push 按当次授权执行。

- 归档英文 `docs(animation): close M8-01C and plan player combat actions`
- 归档中文 `docs(animation): 完成 M8-01C 验收并规划玩家战斗动作`
- 实现英文 `feat(animation): polish player dodge, reactions, and ability casts`
- 实现中文 `feat(animation): 打磨玩家闪避、受击反应与技能施放动作`
