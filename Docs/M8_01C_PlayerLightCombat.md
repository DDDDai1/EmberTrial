# M8-01C 玩家三段轻击

让三段轻击在正式游戏镜头下可辨认。第一段用紧凑横切起手，第二段从另一侧回身上挑，第三段用下劈收势。三段一起制作和验收，因为连续播放时的握刀位置、重心和收招方向决定接缝是否自然。沿用 M8-01B 已验收的玩家骨架和移动蓝图。[M8-01B 验收](Reports/M8_01B_Verification.md)

**用户手感与本地副本正式路线通过复验。** 恢复闪避和连段测试的采样时机已完成内置复验，当前待用户窄复验。第 4 节的动画采样与回归来自 UE 5.5.4，第 5 节包含 UE 5.9 的后续记录。[验收报告](Reports/M8_01C_Verification.md) · [正式路线接入](M8_01C_FormalRouteIntegration.md) · [当前补修](M8_01C_RootMotionRecovery.md)

在内容浏览器打开 `/Game/EmberTrial/Tests/Animation/L_ET_LightComboProbe`，从默认 Player Start 开始查看原创候选。公开主线的正式地图沿用上一套动作，本地正式路线副本已接入脚步推进。地面移动接轻击的输入修正已进入共用能力。

## 1. 正式资产基线

以下为从 `GA_ET_LightAttack` 与三份正式 Montage 读回的配置。表中帧号按 **30 fps、从第 0 帧开始**换算。第 1 段连段窗在正式资产中比第 18 帧晚约 **0.0013 秒**，首次装配直接沿用原通知。

| 段 | 正式 Montage / 当前序列 | 时间范围 | 命中窗 | 连段窗 |
| --- | --- | --- | --- | --- |
| 1 | `AM_ET_Light_01` / `AS_M0_Attack_01` | 0–31 帧，1.0333 秒 | 8–14 帧 | 0.601344–0.801344 秒，约 18–24 帧 |
| 2 | `AM_ET_Light_02` / `AS_ET_Light_02` | 0–31 帧，1.0333 秒 | 8–14 帧 | 0.600000–0.800000 秒，18–24 帧 |
| 3 | `AM_ET_Light_03` / `AS_ET_Light_03` | 0–21 帧，0.7000 秒 | 6–12 帧 | 无 |

三段使用 `SK_Mannequin`，Blend In 与 Blend Out 均为 **0.10 秒**。各段有效命中窗和前两段连段窗均使用 Branching Point。基础伤害 **25**，后两段倍率均为 **1.0**，输入缓冲 **0.25 秒**。旧版玩家与 AI 共用起手速度门槛，玩家资产的 **300 cm/s** 会拒绝普通跑和冲刺。修订后玩家着地且能力可用时，一次左键即可接管移动，能力提交成功后清空移动输入和当前速度。AI 仍使用各自配置的速度门槛。有效扣血后由现有能力触发 `SW_ET_CinderBladeHit`。

正式玩家的判定当前从 `hand_r` 扫掠。M8-01C 用现有灰烬短刃检查握持和视觉接触，并用实机扣血核对动作。最终刀根／刀尖扫掠属于 M8-04。敌人共用的 `AM_M0_Attack_01_Montage` 继续承载现有单段 10 点伤害。[现有战斗接入](M2_03B_LightCombo.md) · [短刃挂载](Reports/M7_01_Verification.md)

## 2. Blender 制作

本轮参考了 Sucker Punch 对《对马岛之魂》挥击速度与读招时间的取舍，以及 PlayStation 开发者访谈中对《战神》挥击弧线、随动和命中声音的分析。本项目采用单手短刃，第一拍落脚横切，第二拍屈膝换重心上挑，第三拍向前压下再收势。用空挥和实击对照节奏，用真实扣血触发已有命中声。[Sucker Punch 开发者原文](https://blog.playstation.com/2020/06/23/ghost-of-tsushima-mastering-the-katana/) · [PlayStation 战斗设计访谈](https://blog.playstation.com/2022/10/04/game-developers-explain-what-makes-god-of-war-2018s-combat-tick/)

使用现有 Quinn 工作件的兼容骨架与正式短刃作为参考。将源文件另存为 `Artifacts/M8_01C/Quinn_PlayerLightCombat.blend`。在右手建立短刃预览物，按正式 `CinderBladeMesh` 的相对变换对位，只导出骨骼动作。三个 Action 分别命名为 `AS_ET_PlayerLight01_Crosscut`、`AS_ET_PlayerLight02_RisingCut`、`AS_ET_PlayerLight03_Downcut`。

| 段 | 动作与关键帧 | 首尾与接段 |
| --- | --- | --- |
| **1 横切** | **0–3** 持刀手先向角色右外侧起手。**2–8** 左脚迈出，左手抬到左侧胸前。**8–14** 重心移到前脚，刀从右向左切过，左手保持在刀路上方。 | **18** 保留上挑接段姿势。单击时右手先在身前回收，**26** 已回到右侧，随后从大腿外侧回到待机。 |
| **2 上挑** | **0–3** 从上一段的左侧收势进入。**6** 屈膝降重心，刀留在左下方。**8–14** 由左下向右上掠过，目标接触在 **11**，躯干和前臂相继抬起。 | **15–18** 右手收在右肩前上方，视线留在敌人身上。**18–24** 可接下劈。未续段时在 **31** 回到自然持刀。 |
| **3 下劈** | **0–3** 接上一段的高位姿势。**6–12** 随重心下沉向身前劈落，目标接触在 **9**，前脚稳定承重。 | **12–18** 右手从身前向角色右侧回收，刀柄绕过右髋外侧。**18–21** 松肘并混回待机，正面可观察持刀手与髋部的间隔。 |

制作顺序为先摆三段的起手、接触、收势，再补过渡。先在 Blender 正面与侧面连续播放，随后用 UE 锁定镜头检查接触帧。逐帧核对手腕、刀柄、肘部和支撑脚。动作中允许骨盆相对根骨转移重心，根骨保持原位，避免动作驱动与 CharacterMovement 同时产生位移。三段的出刀轮廓可在 **100% 速度**区分，接触帧和夹刀或穿模问题用慢放定位。

## 3. UE 导入与隔离接入

1. 将三段 FBX 导入 `/Game/EmberTrial/Animations/Combo/Clips`，核对 **Skeleton = SK_Mannequin**、Preview Mesh 为 **SKM_Quinn_Simple**、30 fps。以 UE 回读的时长为准，第 1／2 段 **1.033333 秒**，第 3 段 **0.700000 秒**。若差一帧，先修导出 Range 再导入。关闭 Enable Root Motion，核对 root 无漂移、序列无伤害／连段通知。
2. 在 `/Game/EmberTrial/Tests/Animation` 下复制三个玩家 Montage 供测试。每份只替换 `DefaultSlot` 的唯一序列段，核对 **倍率 1、循环 1、自动淡出。首段 Blend In 0 秒，第 2／3 段 Blend In 0.10 秒，三段 Blend Out 0.10 秒**。更换序列后关闭并重开资产，再按第 1 节读回 Notify 开始和结束，避免编辑器随段重链接时挪动通知。
3. 在 Tests 用现有玩家和能力做隔离配置。测试玩家继承正式玩家以带上 `ABP_ET_Player`、灰烬短刃和输入映射，仅覆盖轻击能力类。测试能力继承 `GA_ET_LightAttack`，首段及两段后续指向测试 Montage，两个后续倍率为 **1.0**。用测试关卡的 GameMode Override 指定测试玩家，正式地图继续由现有 GameMode 生成角色。
4. 在该测试玩家上留一段固定斜侧镜头和一段游戏镜头。若视觉接触晚于判定，先把骨骼动作的主要接触移入现有窗口，再考虑调整 Notify。确需改通知时，逐段记录原帧位、候选帧位和理由，保持每段唯一命中窗、前两段唯一连段窗、第三段无连段窗。连段窗须在命中结束后开始，在自动淡出前结束。

## 4. 实施检查

- 测试关卡放训练目标，先在旧动作能命中的同一距离做对照。统计前方站定目标的生命变化和每段攻击 Serial。近身、边缘、空挥和墙后各测一次。用 Trace 调试和侧视慢放对照扣血时刻与刀的可见轨迹，结束后恢复 Draw Debug。
- 单点停一段、主动停在二段、三段完整接续各测一轮。长按左键只发出起始输入。用一次提前输入和一次窗口内输入核对第二、三段。第 18 帧附近接入时检查手腕、右肩和刀尖方向是否突变。
- 在第 1、2、3 段的命中窗内与收招期各测试闪避。命中窗内拒绝，命中结束后的恢复期能取消，体力只扣一次 25，旧段不能接着播放或继续命中。另测受击中断和 P 暂停恢复。
- 原创三段候选的回归另开进程，在内存中给正式能力装入三段候选 Montage。直接执行下列命令会加载当次工程的正式能力。脚步推进版在本地副本接入并重开核对引用，再使用相同命令回归。[正式路线接入](M8_01C_FormalRouteIntegration.md)

在 UE 控制台执行完整命令。进入 Session Frontend 的 Automation 可以查看每项的结果。

```text
Automation RunTests EmberTrial.M2.Combo.Flow
Automation RunTests EmberTrial.M2.Combo.RecoveryDodge
Automation RunTests EmberTrial.M2.Dodge.Movement
Automation RunTests EmberTrial.M2.Dodge.Invulnerability
Automation RunTests EmberTrial.M2.TargetLock.Selection
```

接入前五项基线已运行，均通过。实际配置和基线日志位于 `Artifacts/M8_01C/CombatBaseline.json` 与 `Artifacts/M8_01C/Automation.log`。

### 4.1 实施结果

| 检查 | 实测结果 |
| --- | --- |
| Blender 源件 | Blender 5.3.0 重开 `Quinn_PlayerLightCombat.blend` 成功。三条 Action 分别为 31、31、21 个帧间隔，并可查看随右手运动的短刃。 |
| UE 序列和通知 | 三条序列用 `SK_Mannequin`，30 fps，实长 1.033333／1.033333／0.700000 秒，采样确认 root 原地。三份候选 Montage 逐段核对了 `DefaultSlot`、序列、Branching Point、命中窗和连段窗。 |
| 测试入口 | `L_ET_LightComboProbe` 用独立 GameMode 生成 `BP_ETLightComboProbe`。该角色继承正式玩家，轻击走 `GA_ET_LightComboProbe` 与 `AM_ET_LightProbe_01/02/03`。出生即面向可按 Tab 锁定的静止训练目标，双方初始距离 100 cm。 |
| 真实扣血与声音 | 斜侧与锁定镜头均完成三段，目标 **100→75→50→25**。三次扣血分别记录一个攻击 Serial 和一次 `SW_ET_CinderBladeHit` 播放请求。长按停在一段，主动停在二段通过。 |
| 距离与墙体 | 最终版在 100 cm 完成三段，在 105 cm 站定横切命中一次。目标移至 241 cm，或在双方间加入挡墙，目标均保持 100 生命。 |
| 取消与暂停 | 三段均验证命中期按 2 拒绝、收招期按 2 接入闪避且只扣 25。第 1 段前摇受击中断后目标保留 100 生命。P 能冻结播放与扣血状态，恢复后继续。 |
| 构建与自动化 | UE 5.5.4 的 Editor 和 Game Development 构建通过，三个模块已刷新 CLion 索引。表前所列五项候选自动化均为 Success。`Combo.Flow` 新增了空中请求保留动量、地面冲刺请求进入首段、速度与积存输入归零的断言。 |
| 正式路线预览 | 上一轮在独立进程临时装入候选动作，从正式主菜单进入试炼。一次 25 点伤害、Q、F、冲刺时暂停、闪避、混合遭遇切锁、祭坛 E、Retry 和 Continue 均通过。本轮穿插复验使用候选图。通过玩家验收后，再按第 5 节做正式应用短查。 |

**按实机截图复查穿插。** 在候选图固定正面镜头，用真实左键先单击收招，再打完整三连。第一段横切时，旧版刀身从正面盖住左手。这段采样中刀与左臂网格没有相交。单击后收刀至 **0.867–0.883 秒**时，刀刃确实穿入腿部。第三段 **0.550 秒**测到短刃与腿相交，随后刀柄或持刀手在回到待机时也碰到髋腿。此前只测刀到左手骨段的距离，漏掉了这些位置。

左手改为随胸口转动的屈肘护位，在刀通过前抬起。持刀手按身前、右髋外侧、待机的顺序回收。UE 读取候选 Quinn 的 LOD0 蒙皮表面与实际挂载短刃，逐帧检查刀刃、整把短刃与双手附近的三角面，包含 Montage 淡入淡出。正常速度固定 **60 Hz**，相同的 **263 帧**中，测到相交的帧数由 **20 降至 0**。另用 `slomo 0.5` 实际重跑相同输入，按 60 Hz 采集 **480 帧**（游戏时间每帧约 1/120 秒），相交帧数同为 **0**。握刀手掌与刀柄的正常接触排除在计数外。[第一段与第三段正面对照录像，左为修正前，右为修正后](../Artifacts/M8_01C/LightCombo_FrontComparison.mp4)

UE 新进程读回三条序列，三段骨盆高度变化分别为 **9.08 / 14.73 / 15.66 cm**。第一段左前脚掌相对起始位置最大移动 **18.77 cm**。两次接段从前段第 18 帧到后段第 0 帧检查 root、骨盆、左右脚掌、双手与双前臂，骨点位置差在 **0.001 cm** 的记录精度内均为零。三条序列 root 原地，动作步幅由腿与骨盆完成。

**地面输入实测。** 持续按 W 普通跑 **500 cm/s**、Shift 冲刺 **700 cm/s**、锁定横移 **300 cm/s** 时各点一次左键，下一采样帧均已进入首段且水平速度为 **0**。从起手后第 1 至第 19 个采样帧，胶囊水平漂移记录均为 **0.0 cm**。持续按 W 或横移键，收招后恢复相应步态。冲刺中起手后松开移动键，收招后仍站定。另测 700 cm/s 冲向训练目标，在相距 **101.67 cm** 时点一次，真实生命 **100→75**。空中按左键保留移动，落地后没有补发攻击。

2026-11-28 用本次重导入的序列复跑，12 个战斗 PIE 场景、5 个移动输入场景和上列 5 项候选自动化均通过。重开资产后，两处接段的骨点位置差均为 0.000 cm。

本地证据均位于 `Artifacts/M8_01C`。12 个战斗 PIE 场景见 `CandidatePIE.json`，5 个移动输入场景见 `MovingAttackPIE.json`，骨骼采样见 `JointAuditSurface.json` 与 `RevisedMotionAudit.json`。`Surface/Before`、`Surface/After`、`Surface/Slow` 各自的 `intersections.json` 保留每帧对应的段号、Montage 时间与相交部位。可直接观看同版 30 fps 的[斜侧三连](../Artifacts/M8_01C/LightCombo_Side.mp4)、[锁定三连](../Artifacts/M8_01C/LightCombo_Locked.mp4)和[冲刺接轻击](../Artifacts/M8_01C/LightCombo_SprintEntry.mp4)。录像为无声采集，实际听感留给键鼠复验。

## 5. 用户验收与反馈

在 UE 内容浏览器搜索 **L_ET_LightComboProbe** 并打开，按 Play 后面向出生点正前方的训练目标。先按正常速度试一轮。要测跑动起手，先退开数步，再按住 **W + Shift** 冲回，进入短刃距离时直接点左键。Stop → Play 重置目标后，按 **Tab** 从锁定镜头看三连击。第 1、2 段都在命中后一小拍点下一下。需要定位怪帧时用 `slomo 0.5`，结束后恢复 `slomo 1`。正式应用后另做最后一行的短查。

| 验收 | 操作与通过条件 |
| --- | --- |
| 动作可辨认与穿插 | 先解锁并把镜头转到角色正面，单击一次，等到完全待机。横切时看左手是否在刀路上方，收刀时看短刃是否穿入腿部。再打一套三连，看第三段下劈后刀柄是否从右髋外侧收回。必要时用 `slomo 0.5` 核对，再恢复 `slomo 1`，从游戏镜头确认节奏。 |
| 手感与移动起手 | 普通跑、冲刺和 Tab 锁定横移时，各点一次左键。第一拍能看到迈步、落重心和出刀。一轮按住方向直到收招，另一轮攻击中松键，分别确认恢复移动与站定。 |
| 真实伤害 | 空槽且无遮挡，训练目标 **100→75→50→25**。每段伤害一次，命中声每次实际扣血一次。超出距离、墙后或空挥时目标血量不变。 |
| 连段与取消 | 早按／窗内续段正常。长按单次，三段后重起回第 1 段。命中窗内的 2 被拒绝，收招期的 2 能打断并扣一次体力。 |
| 正式应用后短查 | 主菜单进入试炼，锁定后击打近战，解锁走跑和冲刺。P 继续、受击、Retry 后再次左键各测一次。正式玩家动作与隔离 Preview 一致。 |

```text
M8-01C 完成
Blender 三个 Action / UE 三序列与 Skeleton / Montage 保存：
横切、上挑、下劈的可读性 / 最明显的接缝或穿插：
横切时的左手 / 单击收刀与第三段右髋有无穿插 / 脚步、重心与力度感：
普通跑、冲刺、锁定横移接轻击 / 持键与松键恢复：
真实三段伤害、命中声、空挥与遮挡：
连段、恢复期闪避、受击和暂停：
候选斜侧与游戏镜头录像路径：
正式应用后的动作和能力短查 / 五项自动化结果（候选验收时可填待正式应用）：
完成时分 / 实际手动分钟：
```

### 5.1 UE 5.9 候选复验（2026-11-29）

在主工程 UE 5.9 Preview 2（5.9.0-60738873）打开候选图并运行 PIE。回读三段候选 Montage，确认 `DefaultSlot` 的序列、时长、淡入淡出和 Branching Point 窗口符合第 1、3 节。默认出生点按 Tab 锁定后，三次左键的实际生命变化为 **100→75→50→25**。

- **第 1 段横切。** 约 **0.36 秒**的正面画面中，短刃会短暂遮住左手。左前侧同一时段能看见刀身与左手的间隔。单击后约 **0.88 秒**及淡出抽查帧，未见短刃穿入髋腿。
- **第 3 段下劈。** 右前侧与右侧抽查约 **0.55 秒**和淡出至约 **0.71 秒**，持刀手和刀柄从右髋外侧回收，未见明显穿模。
- **移动起手。** 用键位输入复测三种起手。左键后约 **16.7 ms** 的首个采样帧均已进入第 1 段，采样期间最大水平速度与最大水平漂移均为 **0**。

| 输入 | 起手前 → 首个攻击采样帧速度（cm/s） | 收招后 |
| --- | --- | --- |
| 普通跑，持续 W | 500.0 → 0.0 | 恢复前进 |
| W + Shift 冲刺，攻击中松键 | 700.0 → 0.0 | 保持站定 |
| Tab 锁定后持续 D 横移 | 299.7 → 0.0 | 恢复横移 |

穿模部分采用慢放近景关键帧目视检查，截图在 `EmberTrial/Saved/M8_01C_UE59/Frames`。第 4.1 节保留 UE 5.5.4 的逐三角面采样。用户手感验收待完成，通过后按第 4、5 节同步正式 Montage 并复验。

### 5.2 候选防穿模与动作修订（2026-11-30）

UE 5.9 候选图复现了三角面相交。第 1 段横切后约 0.51–0.69 秒，右前臂穿入躯干。接到第 2 段时，相交持续至约 0.28 秒。逐帧检查也捕捉到移动起手和两段停手的淡出问题。

沿用 Quinn 骨架和灰烬短刃，在 Blender 重编三段。横切从双臂留出间距的姿势直接起手，右肩与肘在胸前带刀，左手抬向外侧。上挑的低位负重、快速抬刀和从右髋外侧收刀分别调整。下劈强化接触附近的重心下压与收势，并在淡出前把左上臂带离胸侧。参考《对马岛之魂》的输入响应和动作衔接，以及《战神》关于挥击随动和命中反馈的开发者讨论。[Sucker Punch 开发者文章](https://blog.playstation.com/2020/06/23/ghost-of-tsushima-mastering-the-katana/) · [PlayStation 开发者访谈](https://blog.playstation.com/2022/10/04/game-developers-explain-what-makes-god-of-war-2018s-combat-tick/)

三份候选序列和首段候选 Montage 已保存。首段 Blend In 从 0.10 秒缩为 **0 秒**，由序列自身提供起手。第 2／3 段 Blend In 和三段 Blend Out 均为 **0.10 秒**。回读确认三段为 31／31／21 帧间隔、root 位移为 0，命中窗和连段窗沿用第 1 节，两处接段最大骨点差分别为 0.00014 和 0.00018 cm。

- 双臂与躯干、髋腿及短刃采用 UE PIE 实际蒙皮 LOD0 三角面检测。排除握持处与肩部原生接合。单击、两段停手、完整三连共 **492 帧**，含淡出，未检出相交。这三组最大游戏时间采样间隔为 13.4 ms。
- 普通跑、冲刺和锁定横移合计采集 **90 帧**起手，首段播放后的样本未检出相交。冲刺中在首段播放前的两个样本仍可见移动姿势自身相交。锁定三连的实际目标生命为 **100→75→50→25**。
- 在第 5 节候选图先以正常速度试单击、两段停手和三连，再从正、斜侧复看，并重试冲刺接左键。最终手感与正式同步等待用户验收。正式同步时一并核对首段淡入设置。

源件和证据在工程 `Saved/M8_01C_ArmClearance`，源动作在 `ReadySource/Quinn_PlayerLightCombat.blend`，实机录像为 `LightCombo_Candidate.mp4`。三组站定网格检测结果在 `CompletionSolo.json`、`ReleaseDouble.json` 和 `ReleaseChain.json`。旧候选四份资产备份在 `PreviousCandidate`。

### 5.3 免费 Fab 动作对照（2026-11-30）

M8-01C 用户确认上一版穿模修订，动作手感未验收。本轮只筛 Fab 免费现成动画。沿用 Quinn、灰烬短刃、现有伤害与连段能力。UE 重定向产生候选序列，设置 Montage 淡入、通知和片段时长，全程没有手工补关键帧。

| Fab 来源 | 实际导入检查 |
| --- | --- |
| [RamsterZ Free Anims Volume 1](https://www.fab.com/listings/9319491d-0e91-422c-9b67-ad4bf6c01a02) | 两种 Standard 定价等级均免费。单手近战目录有一条前向空中挥击、一条空中两击和一条待机，缺少地面三连。 |
| [Motifect Combat Motion Pack](https://www.fab.com/listings/af87dd66-962e-4079-8e2e-6ec665818c90) | 两种 Standard 定价等级均免费。商品页提到挥剑，本次实际下载 40 个 FBX，文件名及导入的动画清单未辨识到明确剑击。未接入测试图。 |
| [Paragon: Shinbi](https://www.fab.com/listings/e3b7b93c-2633-4f60-8cf1-8ee5bf7de4a9) | Epic Games，Personal 与 Professional 均免费。本次获取 UE 5.8 内容包，在 UE 5.9 Preview 2 导入。源模型剑尖与刀根 Socket 均在 `weapon_r`。选用其中的右手基础近战动作。 |

打开 `/Game/EmberTrial/Tests/Animation/FabShortBlade/L_ET_FabLightComboProbe`，按 Play 和 Tab 锁定。先逐次试单击和两段停手，再试三连。首段约 0.46 秒后、第二段约 0.53 秒后各点下一次。先看第一拍是否干脆、第二拍抬刀是否有重心、第三拍落势是否干净，再看短刃与手臂。用户可用第 5 节的原候选图对照。第二段可用 `slomo 0.25` 逐帧复看，试完用 `slomo 1` 恢复正常速度。

| 段 | Fab 原片段 | Montage 淡入 / 命中窗 / 连段窗，单位秒 |
| --- | --- | --- |
| 1 | `PrimaryMelee_D_Slow` | 0.160 / 0.155–0.280 / 0.460–0.730 |
| 2 | `PrimaryMelee_C_Slow2` | 0.095 / 0.253–0.406 / 0.530–0.790 |
| 3 | `PrimaryMelee_C_Slow` | 0.100 / 0.240–0.480 / 无 |

- 锁定约 100 cm 处的训练目标，三段完成后目标生命由 **100 降至 25**。此前尝试的 `PrimaryMelee_B_Slow` 收尾正常播放，目标剩余 50，该片段留作本地对照。现有候选图通过动画蓝图 Slot 和原生命中／连段通知运行。
- 普通跑、冲刺、锁定横移的起手速度分别为 **500 / 700 / 300 cm/s**。三种首段采样的水平速度与胶囊水平漂移分别为 **0 cm/s 和 0 cm**。采样覆盖起手到首段约 0.24 秒。
- 首段淡入调到 0.160 秒后，54 帧单击与 106 帧完整三连未检出相交。两段停手的 126 帧中，第 2 段约 **0.266 秒**检出右上臂远端与躯干相交。随后加密采样在第 2 段约 **0.333 秒**重复检出短刃与右前臂相交。采样采用 PIE 的 Quinn LOD0 和实际挂载短刃，排除正常握持。结果见工程 `Saved/M8_01C_Fab` 下的 `ShinbiSoloTuned.json`、`ShinbiAlternateChain.json`、`ShinbiAlternateDouble.json` 和 `ShinbiFocusedDouble.json`。
- 用户试玩后确认第 2 段短暂穿模不影响体验，接受该现象。本项收口，保留现有对照动画。M8-01C 仍在进行，正式 Montage 同步与攻击位移另行安排。原始下载包和对照资产留在本地，公开提交按 [项目资源导入与授权规则](../Introduction.md#73-资源导入与授权记录)处理。来源、版本和序列哈希登记在 [AssetManifest.csv](AssetManifest.csv)。[Fab Standard License](https://www.fab.com/eula)

### 5.4 跟随脚步的攻击推进（2026-11-30）

在本地隔离图 `/Game/EmberTrial/Tests/Animation/FabFootAdvance/L_ET_FabFootAdvanceProbe` 试用本轮推进。沿用第 5.3 节的三段 Fab 姿势、淡入和命中／连段窗口。复制序列后只增加根骨前向平移。第 1、2 段分别根据右脚、左脚承重期间脚掌中点的后退量计算。第 3 段按左脚蹬地和右脚落地设置平滑的前向惯性段。角色胶囊由 Montage Root Motion 驱动。

| 段 | 推进时段，约（秒） | 根骨累计前移（cm） |
| --- | --- | --- |
| 1 | 0.13–0.43，右脚承重 | 25.90 |
| 2 | 0.23–0.40，左脚支撑 | 15.85 |
| 3 | 0.17–0.60，蹬地至落脚 | 34.02 |

轻击能力只在玩家连段且动画实例为 `Root Motion from Montages Only` 时接受带根运动的 Montage。起手保留对地面移动的接管，退段时停用旧 Montage 实例的根运动提取。

- UE 5.9 Preview 2 Live Coding 编译成功。现有自动化 `EmberTrial.M2.Combo.Flow` 和 `EmberTrial.M2.Combo.RecoveryDodge` 均通过。
- 最终保存版正常速度锁定约 100 cm 的训练目标，生命 **100→75→50→25**，胶囊总前移 **75.77 cm**，横向漂移和收招后速度均为 **0**。慢放采样的三段支撑脚前后残余位移约 **1.5 / 2.5 / 4.5 cm**，数据覆盖选定的承重时段。
- 以 **700 cm/s** 冲刺时点击左键，新段前摇的采样速度为 **0**，首段结束累计前移 **25.89 cm**。持续按前进键，收招后恢复移动。
- 首段撞墙后胶囊停在约 **11.90 cm**，该次伤害轨迹在日志中记为 `SweepBlocked`。约 **0.214 秒**受击打断时已前移 **9.13 cm**，打断后采样未记录到额外前移。
- 证据位于工程 `Saved/M8_01C_FootAdvance`。`Build.json` 保存根骨曲线数据，`LockedNormalSummary.json` 为最终正常速度结果，`Runtime.json`、`Sprint.json`、`Wall.json` 和 `Interrupted.json` 为其他实机记录。

复验时按 Play。先在空地单击一次并等收招，从斜侧镜头看前脚落地和角色停步是否同拍。再按 Tab 锁定，头两段命中后各停一拍点下一下。最后从稍远处按住 W + Shift，冲向目标并点一次左键。若要对照原地版，打开第 5.3 节测试图。用户手感已通过，正式路线接入与短查见后续任务。[验收报告](Reports/M8_01C_Verification.md) · [正式路线接入](M8_01C_FormalRouteIntegration.md)

## 6. Commit / Push

下列为历史候选提交。原创候选包括三份重做序列、轻击能力、连段测试和 `Tests/Animation` 下的原创测试图及其依赖。Blender 源件、FBX、录像和测试日志保存在本地 `Artifacts/M8_01C`。当前接入批次由 UE 内置 Codex 按后续任务提交，公开仓只提交记录文档。[当前提交清单](M8_01C_FormalRouteIntegration.md#5-commit--push)

- 候选英文 `feat(combat): rework full-body light combos and allow attacks from grounded locomotion`
- 候选中文 `feat(combat): 重做全身三段轻击，支持地面移动中起手`
- 若上一版候选已经提交，本轮补修英文 `fix(animation): clear the off-hand and hips during light combo recovery`
- 对应中文 `fix(animation): 调整轻击护手与收刀轨迹，消除髋腿穿插`
- 免费 Fab 对照记录英文 `docs(animation): record the M8-01C free Fab animation trial`
- 免费 Fab 对照记录中文 `docs(animation): 记录 M8-01C 免费 Fab 动作对照`
- 本次记录提交范围为本指南、`Progress.md` 与 `AssetManifest.csv`。下载包与本地测试图留在本地。
- 攻击推进英文 `feat(combat): sync light attack advances with footfalls`
- 攻击推进中文 `feat(combat): 让三段轻击随脚步同步推进`
- 攻击推进提交纳入 `ETGA_LightAttack.cpp` 与本轮三份文档。经确认可以共享 Fab 衍生资产的私有仓库可一并纳入 `FabFootAdvance` 下 10 个候选资产。公开源码镜像按项目授权规则保留源码与文档。
