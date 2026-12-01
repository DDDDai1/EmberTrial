# M8-01E 近战敌人动作与出招

本批在 UE 5.9 Preview 2 主工程的独立测试图完成近战敌人样板。玩家应从游戏镜头认出敌人的警戒、追击、停步和转向，以及快击与延迟重击的不同前摇。两招各自使用全身重心变化、真实命中窗和收招。普通受击与破势反应同时复查，三类敌人的死亡动作统一在后续处理。[M8 路线](M8_Roadmap.md)

## 1. 分工与启动

- **客户端 Codex**负责本指南、C++ 实现、关闭 UE 后的 Editor / Game Development 构建和原生自动化。攻击类型由 `UETGA_MeleeEnemyAttack` 选择，仍用现有近战行为树、攻击能力入口及拳部扫掠。
- **UE 内置 Codex**负责第 2–4 节的编辑器任务，包括动画、蓝图、地图、PIE 初验和执行记录。遇到原生类加载、编译或运行时逻辑问题，记录复现与日志交回客户端。原生代码变更须走关闭编辑器后的常规构建，避免 Live Coding、编辑器内 C++ Compile 和 Hot Reload。蓝图及 AnimBP 仍在编辑器内正常 Compile / Save。
- **用户**负责第 5 节的正常速度手感验收。候选资产记录在独立测试图内。正式接入与三类敌人的动作统一回读资产来源及依赖后执行。

使用主工程 `E:/UE_Project/Demo/EmberTrial/EmberTrial.uproject`。新编辑器进程中搜索父类 `ETGA_MeleeEnemyAttack`，核对加载到了客户端刚构建的原生类。

## 2. UE 内置 Codex｜隔离测试图与动作制作

### 2.1 建立测试环境

在 `/Game/EmberTrial/Tests/Animation/MeleeCombat/` 内创建关卡 `L_ET_MeleeCombatProbe` 和敌人子蓝图 `BP_ETM8MeleeProbe`。由正式 `BP_ETMeleeEnemy` 创建子蓝图，继承 `SKM_Quinn_Simple`、胶囊、AI Controller `BP_ETMeleeAIController`、Enemy 阵营、现有受击与破势能力。其 `BT_ETMeleeEnemy` 和黑板延续原配置。

优先从 `L_ET_VerticalSlice` 复制一份隔离地图，保留单 `PlayerStart`、正常玩家与 HUD，核对 World Settings 的 GameMode 能启动原生玩家和暂停链。在副本移除其他可造成伤害的敌人和会干扰测试的生成器，换上一名探针近战敌人。出生点面向敌人前侧，留一段直线接近路和可绕行的掩体。用于遮挡的组件保留 Visibility Block。重建导航，核对 PlayerStart、敌人和绕行路径在 NavMesh 上。记录敌人及 PlayerStart 的 XYZ、Yaw。若需调试 Trace，仅在探针临时打开并在保存前恢复。

### 2.2 先做全身动作，再对齐命中帧

首轮反馈是敌人出招单调，随后慢放发现右腕和双脚有形变。本轮沿用上次的两段 Fab 徒手动捕和攻击节奏，保留骨盆、转肩和挥击轨迹。用 Quinn 的本地骨长和握姿修正右手，限制手腕与前臂的偏转。双腿改以接触点求解膝踝，前脚起落与回防分别有明确落脚帧，后脚以脚尖支撑，压低抬跟幅度。

| 动作 | Fab 原始片段 | 最终动作与落脚 |
| --- | --- | --- |
| 快击 `AS_ET_M8Melee_Quick` | `H2H_PunchCombo02` 第 13–23 帧 | 前脚短踏、收肩后前压右拳。30 fps，全长 **1.00 s**。左脚第 **6** 帧落地，第 **26** 帧回位，约第 **11** 帧接触对手。 |
| 延迟重击 `AS_ET_M8Melee_Heavy` | `H2H_PunchCombo01` 第 33–46.5 帧 | 拉肩蓄力，落脚后转髋下挥。30 fps，全长 **1.40 s**。左脚第 **19** 帧落地，第 **37** 帧回位，约第 **22** 帧接触对手。 |

测试用 Quinn 的两段 AS 记录 `FootL_Plant` / `FootL_Reset`，对应的 Montage 在同帧通过 `ET_FootContact` 轨从左前脚 Socket 播放脚步音。重击用略高的脚步音量。两段是原地步法，世界中的支撑脚在重心转移期间钉住，身体转髋带手出拳。当前原生近战能力接收的是原地 Montage，继续使用已有的实际命中窗验证右手接触。

初次导入时使用 `IK_M8_Ramster_Source` 和 `RTG_M8_Ramster_Quinn` 将 Fab UE4 Mannequin 动作重定向到 Quinn。两段修订仍使用 `SK_Mannequin`，逐帧烘焙并保留独立的原地序列。

### 2.3 预览敌人自身的移动和反应

先在隔离图用现有 AnimBP 验证两份 Montage 与 Slot。随后为探针准备敌人专用的 `ABP_ET_M8MeleeProbe`，保留可驱动全身 Montage 的 `DefaultSlot` 和 **Always Update Source Pose**。可从敌人实际 AnimBP 继承或复制可编辑的父 AnimBP，保留现有足部与地面姿态处理。涉及共享 AnimBP 的修改放到测试副本。

用敌人真实地面速度匹配追击循环和脚步。调整警戒相位、起停和跑转向的过渡，验证发现目标后迈步、停在攻击距离时重心能收住、转向与行为树的实际 Yaw 一致。使用 AnimGraph、Blend Space 或姿态过渡实现，播放动画时不人为推动或旋转胶囊。若当前追击动画与速度不匹配，先修循环步速或混合，再处理脚滑。普通受击、F 破势和死亡都复查能否干净结束手部窗口，记录实际反应资产及仍需更换的视觉表现。

后续 Guardian 冲刺攻击也纳入脚步同步。冲刺期用胶囊实际位移匹配脚步相位，将落脚、受阻停步和收势与实际冲刺轨迹核对。远程守卫与 Guardian 的动作配置及回归安排在各自批次。

## 3. UE 内置 Codex｜能力蓝图与验证

1. 在测试目录新建 `GA_ET_M8MeleeAttackProbe`，父类选择 `ETGA_MeleeEnemyAttack`。Event Graph 保持空，`Instancing Policy` 为 **Instanced Per Actor**、`Net Execution Policy` 为 **Server Only**。继承原轻击与攻击状态标签及阻断规则。
2. Class Defaults 填下表。探针 `Light Attack Ability Class` 指向新 GA；核对继承的单个 CombatTrace 仍用 `hand_r` 和原采样配置。保留原胶囊 Visibility Overlap、Mesh NoCollision、原导航与玩家 HUD。

   | 属性 | 值 |
   | --- | --- |
   | Attack Montage / Attack Damage | `AM_ET_M8Melee_Quick` / **10** |
   | Heavy Montage / Heavy Damage | `AM_ET_M8Melee_Heavy` / **16** |
   | Heavy Max Distance / Heavy Cooldown | **100 cm / 2.50 游戏秒** |
   | Damage Effect Class | `GE_ET_LightAttackDamage` |
   | Attack Max Horizontal Speed / Enable Combo | **3 cm/s / False** |
   | Confirmed Hit Sound | `SW_ET_CinderBladeHit`，与玩家轻击相同 |
   | Foot Contact | Montage 的 `ET_FootContact` 轨播放 `SW_ET_M8Melee_FootPlant`，时间见第 4.1 节 |

3. GA、敌人 BP、AnimBP 与测试地图 Compile / Save。对 GA 执行 **Validate Assets**，核对项目校验结果。若遇到 `ET-MELEE-001`，先核对同骨架、两份独立的原地 Montage、各一段非循环 AS、各一条普通 `ET Attack Window`、窗口在淡出前及三项 Heavy 数值。测试重击依赖前置快击与冷却，第一招应为快击。成功开始重击后冷却从起手算起，期间可继续快击。新敌人从快击起步，暂停期间冷却冻结。

## 4. UE 内置 Codex｜实机初验与执行记录

从测试图启动新的单人 PIE，过程用 Output Log 搜索 `[M8-01E] Strike` 与 `Stage begin`，核对实际 Montage、出招次序及 Damage。玩家和一名探针参与真实战斗，先用正常速度录制，再用 `slomo 0.5` 录一段斜侧，最后恢复 `slomo 1`。

| 组别 | 操作与通过表现 |
| --- | --- |
| 接近与出招 | 从出生直线走到敌人可见区，观察启动、追击、减速与转身。站定让快击、重击分别命中。生命第一次预期 **100→90**，一次重击再扣 **16**；后续数字按实际中间快击次数记录。两招均只结算一次。 |
| 可读性与躲避 | 录到短起手和蓄力停留的区别。重击蓄力时侧移或后撤，分别核对手部空挥和是否因离开目标条件而取消。用测试掩体核对隔墙无伤害，走出后重新接近能出招。 |
| 打断和恢复 | 用玩家轻击在蓄力时打断重击，验证无迟到伤害，受击结束可重判。另一次在重击蓄力中暂停并继续，核对冻结、窗口仍只命中一次。观察 F 破势前后的追击。击败敌人或 Stop 重开，确认无旧窗口，新敌人先打快击。 |
| 最短基线 | 在主工程正式地图验证原近战敌人仍能攻击一次，原有伤害 **10**。检查玩家左键、2 与 P。若有单独 Retry 环境，复核重置后能力可再次正常发动。 |

把实际路径、参数、录像及日志记录在本节。视频和截图放 `Artifacts/M8_01E/`，运行日志留 `EmberTrial/Saved/Logs/`。实际无法触发的样本写明触发条件和卡点；代码、构建或资产许可问题列出具体对象与现象，交回客户端处理。

| 记录 | 实测 |
| --- | --- |
| 客户端构建与专项 | 2026-12-01，Editor / Game Win64 Development 构建通过，刷新三模块 CLion 索引元数据。新进程使用常规 DLL，AttackSelection、Combo.Flow、RecoveryDodge、StaggerAbility、Encounter.Mixed、Guardian.AttackRules 共 **6/6 Success**，退出码 0。构建日志 `M8_01E_EditorFinal_20261201_201046.log`、`M8_01E_GameFinal_20261201_201046.log`，自动化日志 `M8_01E_Automation_20261201_201147.log`，均在 `EmberTrial/Saved/Logs/`。 |
| 测试图、蓝图、AnimBP、两份 AS 和两份 Montage 路径、Skeleton | 运行时资产在 `/Game/EmberTrial/Tests/Animation/MeleeCombat/`。隔离图 `L_ET_MeleeCombatProbe` 沿用正式图的 GameMode、HUD 和单出生点。探针 `BP_ETM8MeleeProbe` 继承正式近战敌人的阵营、AI Controller、行为树和黑板，使用 `GA_ET_M8MeleeAttackProbe`。敌人动画资产包括 `ABP_ET_M8MeleeProbe`、`ABP_ET_M8MeleeLocomotion` 与 `BS_ET_M8MeleePursuit`。两份 `AS_ET_M8Melee_Quick` / `AS_ET_M8Melee_Heavy` 重烘焙局部骨骼，`AM_ET_M8Melee_Quick` / `AM_ET_M8Melee_Heavy` 增加落脚与回位音。骨架为 `/Game/Characters/Mannequins/Meshes/SK_Mannequin.SK_Mannequin`。脚步音 `SW_ET_M8Melee_FootPlant` 为本地制作的短音效，使用项目 Effects 声音类别。 |
| 实测位置、追击速度 / 步态和两招的实际时序、Validate | 出生点 **(-545,0,110) / 0°**，敌人 **(300,0,110) / 180°**，掩体 **(-115,260,105)**，尺寸 **40×220×210 cm**。绕开掩体后追击实测 **220 cm/s**，Yaw 到 **-161.79°**。220 步态样本速率 **0.9167**，起停混合 **0.16 / 0.18 s**，速度平滑 **0.10 s**。默认槽启用 Always Update Source Pose。GA Validate **1/1 有效、0 错误、0 警告**。当前 DLL 中 `EmberTrial.M8.MeleeEnemy.AttackSelection` 为 **Success**。变形和落脚实测见第 4.1 节。 |
| 快击 / 重击伤害、错过命中、遮挡、取消、暂停和重开 | 正常与半速均为快击 **100→90**、重击 **90→74**。侧移和后撤后重击空挥，分别在窗口内约 **138.5 / 109.1 cm** 时维持 **90 HP**。掩体样本取消重击，重获目标后快击 **90→80**。左键在重击约 **0.3505 s** 打断使敌人 **100→75**，经过原落脚帧时玩家仍为 90，未触发尚未发生的脚步音。P 在重击约 **0.581 s** 暂停，恢复后重击一次扣 16。Stop 重开首招为快击。 |
| 普通受击、破势与正式地图基线 | 本轮受击打断后恢复出招，敌人受击使用 `AM_M0_HitResult_01_Montage`。上轮 Fab 的两次 F 样本为架势 **100→40→0**，第二次产生 **1.20 s** Stagger，随后恢复架势 100。上轮四次左键击败时死亡关闭了扫掠。正式图原敌人约 80 cm 的攻击基线为 **100→90**，玩家左键、2 和 P 的首轮验证记录仍在原日志中。 |
| 素材来源 / 许可、录像和日志、实际改动路径、剩余问题 | 保留原 Fab 的 `H2H_PunchCombo02` 与 `H2H_PunchCombo01` 作为快击和重击来源。源包位于 `/Game/RamsterZ_FreeAnims_Volume1/`，原包含 71 个资产和 1 张演示图，Fab Standard 的 Personal / Professional 导入时均免费。两段烘焙动作独立运行，许可继续按原 Fab 素材处理。Quinn 重定向候选在 `/Game/Developers/M8MeleeFab/`，运行时 AS 为烘焙产物。脚步音与最终 Montage 位于测试目录。新录像、形变采样和日志见第 4.1 节。 [RamsterZ Free Anims Volume 1（作者 RamsterZ）](https://www.fab.com/listings/9319491d-0e91-422c-9b67-ad4bf6c01a02) |

### 4.1 最终动作参数与证据

| 动作 | AS 时长 | ET Attack Window（起点 / 时长） | 实际首次扣血（正常 / 半速） | 左脚落地 / 回位通知 |
| --- | --- | --- | --- | --- |
| 快击 | **1.000 s**，30 fps | **0.350000 / 0.116667 s** | **0.373 / 0.363 s** | **0.200 / 0.867 s** |
| 延迟重击 | **1.400 s**，30 fps | **0.716667 / 0.150000 s** | **0.733 / 0.719 s** | **0.633 / 1.233 s** |

两段 AS 合计回读 **74 帧**。以腕到前臂与掌骨方向的夹角计，快击最大角从 **80.73° 降为 23.00°**，重击从 **79.86° 降为 14.96°**。右脚踝到前掌的最大向下角分别由 **71.05° 降为 38.54°**、**70.81° 降为 42.54°**。观察了半速近景的快击接触、重击落脚和挥击跟随。正常及半速 PIE 的支撑段中，前后脚脚尖最大平面漂移 **0.03 cm**，胶囊平移 **0 cm**。两招均实测两次脚步音，声音组件挂在 `ball_l`。落脚前打断样本中，原定落脚点经过时未生成脚步音。

两份 Montage 保持单个原地序列、DefaultGroup.DefaultSlot、单 Section、Loop 1 和 **0.10 s** 淡入 / 淡出。独立的伤害窗是 **Branching Point**，Trigger Chance **1**、No Filtering。脚步音是两条单次播放通知。实际扣血仍由 `hand_r` 扫掠确认并播放玩家同款命中音，扫掠使用零偏移、25 cm 球半径和 200 cm 最大采样位移。伤害 **10 / 16**，重击距离 **100 cm**、冷却 **2.50 游戏秒**。

- 最新录像在 `Artifacts/M8_01E/M8_01E_Refined_Normal.mp4`、`Artifacts/M8_01E/M8_01E_Refined_Side_HalfSpeed.mp4`。三张近景 `M8_01E_Refined_Quick.png`、`M8_01E_Refined_HeavyPlant.png`、`M8_01E_Refined_HeavyFollow.png` 放在同目录。录完恢复正常速度，PIE 已停止，编辑器打开隔离图。
- `EmberTrial/Saved/M8_01E/Refinement/` 保存修正前后的骨骼采样 `BeforePoseGeometry.json`、`AfterPoseGeometry.json` 以及实机 `RefinedObservedContact.json`。PIE 日志在 `EmberTrial/Saved/Logs/`，文件名为 `M8_01E_RefinedVisualPIE.log`、`M8_01E_RefinedInputPIE.log`、`M8_01E_RefinedRecoveryPIE.log` 和 `M8_01E_RefinedEarlyInterrupt.log`。
- 正式地图首轮约 **168 cm** 样本曾出现 Recast `maxTiles` 差异提示，敌人取得目标后停在原位。约 **80 cm** 的直接攻击基线通过。本轮隔离图绕开掩体后重新追击并命中。正式地图首轮日志为 `M8_01E_RecoveryChecksPIE.log` 和 `M8_01E_DeathAndLegacyPIE.log`。

## 5. 用户手感验收

编辑器已打开 `L_ET_MeleeCombatProbe`。点 Play，以正常速度直线接近并站定，让敌人各打一轮快击与重击。用 `slomo 0.5` 从斜侧重点看右腕发力和回收时的形状、两脚支撑及脚步音与落地是否对齐。随后用 `slomo 1` 恢复正常速度，试侧移、后撤和重击蓄力时左键打断，再验证 P 暂停继续和 Stop 重开。

```text
M8-01E 用户验收
实际测试图与启动方式：
追击 / 起停 / 转向 / 脚步：
快击与延迟重击的可读性 / 右腕与双脚形态 / 落脚与声音：
真实10与16 / 空挥避让 / 中断与恢复：
暂停继续 / Stop重开 / 正式地图短查：
录像路径或失败复现方式（无填无）：
完成时分 / 实际手动分钟：
```

**通过，2026-12-02 01:48，手动 80 分钟。** 用户在 `L_ET_MeleeCombatProbe` 确认追击、起停、转向和脚步正常。两招清晰可辨，右腕与双脚形态、落脚时点和声音正常。验证真实 **10 / 16** 点伤害、空挥避让、中断恢复、暂停继续、Stop 重开及正式图短查。用户未附新增录像，执行端录像见第 4.1 节。

## 6. Commit / Push

本批合适的提交范围为新能力头文件与实现、测试、Editor 校验器、操作指南、进度、Backlog 和 M8 路线。UE 内置 Codex 在第 4 节列明实际保存的资产和依赖。项目自制且可公开发布的资产经确认后可随批提交，公开仓需先确认相关 LFS 文件与依赖。受限原件及其衍生候选、测试证据和本机设置留在本机。提交与推送按本批授权执行。

- **源码及可公开的 UE 资产**　英文 `feat(combat): add distinct melee enemy strikes`，中文 `feat(combat): 新增近战敌人快击与蓄力重击`
- **仅源码与文档**　英文 `feat(combat): add melee enemy strike selection`，中文 `feat(combat): 新增近战敌人出招选择逻辑`
- **UI 目录迁移**　英文 `fix(ui): normalize the EmberTrial UI package path`，中文 `fix(ui): 统一 EmberTrial 界面资源包路径的大小写`

公开仓库采用源码与文档提交，并独立提交第 8 节的 UI 迁移。Fab 衍生 AS 及依赖它们的能力、Montage、蓝图和隔离地图整组保留在本机。正式近战敌人仍使用正式路线基线，资产切换在统一接入时核对。

## 7. Fab 资源分类与归档

触发条件是近战、远程守卫和 Guardian 的动作资产收集完毕。届时盘点全工程的 Fab 原件、依赖和需集中归档的衍生资产，包含动画、武器或角色蓝图，以及动画蓝图。先登记源路径、类型、许可、引用者和目标名，再在 UE 内移到 `Content/EmberTrial/Fab/` 的分类目录。本轮完成近战修订，分类迁移和源目录清理仍等其余两类资产收齐。

| 类型 | 规划目录（相对 `Content/EmberTrial/Fab/`） | 命名示例 |
| --- | --- | --- |
| 动画序列、Montage、Blend Space | `Animations/Sequences`、`Animations/Montages`、`Animations/BlendSpaces` | `AS_ET_Fab_Melee_Quick`、`AM_ET_Fab_Guardian_Charge`、`BS_ET_Fab_Melee_Pursuit` |
| 蓝图、能力蓝图、动画蓝图 | `Blueprints/Actors`、`Blueprints/Abilities`、`Animations/Blueprints` | `BP_ET_Fab_RangedGuard`、`GA_ET_Fab_MeleeAttack`、`ABP_ET_Fab_Guardian` |
| 骨架、骨骼网格、物理资产、绑定和重定向 | `Characters/Skeletons`、`Characters/Meshes`、`Characters/Physics`、`Animations/Rigs`、`Animations/Retargeters` | `SK_`、`SKM_`、`PHYS_`、`IK_`、`RTG_` 加用途与来源 |
| 静态网格、材质和贴图、音效、地图 | `Art/Meshes`、`Art/Materials`、`Art/Textures`、`Audio`、`Maps` | 沿用 `SM_`、`M_`、`MI_`、`T_`、`SW_`、`L_` |

使用 UE 移动和重命名，修复重定向器，回读三类敌人、UI 和地图的直接与间接依赖，再运行 Validate 和 PIE。确认旧 Fab 下载目录中的保留资产均已迁出、无剩余使用者并备份后，删除旧下载目录。公开范围继续按资产来源和许可登记核对。

## 8. UI 目录大小写迁移

已将 `Content/EmberTrial/ui` 迁至 `Content/EmberTrial/UI`，Content Browser 下为 `/Game/EmberTrial/UI`。先用不同名字的临时目录搬迁，再换成大写路径。处理交互提示 Widget 的空旧包缓存并重新 Compile / Save。路径核对覆盖 **21 项 UI 资产**，外部引用更新到大写路径，包括 `BP_ETMainMenuController`、`BP_ETPlayerController` 和 `BP_ThirdPersonCharacter`。

- UE 工程内 Validate 检查 21 项 UI 和 1 项近战 GA，**22/22 有效，0 错误，0 警告**。
- PIE 主菜单加载大写路径下的 `WBP_ETMainMenu`。游戏内实测血量、耐力、治疗、破势和锁定 HUD、交互提示、P 暂停与恢复都能实例化或工作。
- Win64 编辑器初验的 `EmberTrial.UI.Relics.ListViewStress` 与 `EmberTrial.M8.MeleeEnemy.AttackSelection` 均为 **Success**。提交范围包含压测的精确大写类路径与资产清单的新路径。迁移前备份与基线 LFS SHA-256 逐项核对，21 项 UI 资产与 3 个外部引用均相符。
- 核对记录位于 `EmberTrial/Saved/M8_01E/Refinement/UIFinalAssetAudit.json` 和 `UIRuntimePIE.json`。迁移前的 21 项 UI 与三个直接引用蓝图的备份位于该目录的 `BeforeUI`。
