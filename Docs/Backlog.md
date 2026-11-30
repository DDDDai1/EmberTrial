# 开发任务板

更新于 2026-11-20。M7-07 Shipping 发布候选已验收。新增 M8 负责动作、关卡、角色与武器升级，原作品交付与面试整体移至 M9。[M7-07 验收](Reports/M7_07_Verification.md) · [M8 路线](M8_Roadmap.md)

状态使用“完成 / 待用户操作 / 待开始 / 进行中 / 待验证 / 待补修”。只有有对应证据时才标记完成。

| 编号 | 任务 | 负责人 | 状态 | 验收条件 |
|---|---|---|---|---|
| M0-00 | 环境清点与协作约定 | 我 | 完成 | 引擎 / 工具链安装已检查，说明其与构建验证的区别；操作与报错指南落盘 |
| M0-01A | 创建第三人称 C++ 工程 | 你 | 完成 | 实际以 5.4.4 创建，路径与 Source 已核实；用户同意切换 5.5.4，无需重建工程 |
| M0-01B | 编辑器关闭状态构建 | 你执行，我复核 / 排障 | 完成 | 5.5.4 / Development Editor / Win64 构建成功，MSVC 14.38.33145 / SDK 10.0.22621.0 |
| M0-01C | 模板运行验收 | 你操作，我检查日志 | 完成 | 用户确认 5.5.4 复验正常；最新日志确认版本、D3D12 独显与 ThirdPersonMap PIE 启停 |
| M0-02 | Git / LFS 与基础目录 | 我配置，你了解规则 | 完成 | 仓库与规则已建立，迁移前检查点 3562f61，212 个 LFS 资产通过完整性检查；当时无远端，后续已由用户推送GitHub |
| M0-03 | 基础 C++ Actor 与蓝图子类练习 | 你实现，我说明 / 审查 | 完成 | 源码与日志已核对，实例独立输出；A 改为 Target_Changed 无需重编译；实际约 15 分钟 |
| M0-04 | 最小交互与 UMG 原型（总任务） | 你完成基础节点，我处理复杂部分 | 完成 | A / B / C 全部由用户实机验收通过；手动用时合计约 190 分钟，协助排障另计 |
| M0-04A | 事件驱动范围提示与候选切换 | 你实现，我说明 / 审查 / 排障 | 完成 | 用户确认初始重叠补修及相关回归通过；日志 / 资产保存已核对；手动用时约 60 + 10 分钟，协助排障另计 |
| M0-04B | 按键交互与结果刷新 | 你实现，我说明 / 审查 | 完成 | 用户确认全部验收通过，约 40 分钟；日志支持 A / B 首次激活与资产保存，中途编译错误已按最终结果归档 |
| M0-04C | 暂停菜单与输入恢复 | 你实现，我说明 / 审查 | 完成 | 用户约 80 分钟，全部验收通过；日志有最终 9 组完整开关，10 次连续操作和具体输入场景以用户反馈为据 |
| M0-05 | 动画四动作试验（总任务） | 共同 | 完成 | A / B / C 全部通过；共享骨架 + Control Rig 占位 + 原地 Montage + CharacterMovement 位移路线有资产、实机 / 自动回归及组合视频证据 |
| M0-05A | 第一段攻击占位与烘焙流程 | 你实践，我说明 / 审查 / 排障 | 完成 | 用户约 80 分钟，独立播放、无漂移、保存与基础回归通过；UE API 已核对共同骨架、玩家绑定、ABP_Manny 父类及 31 个帧间隔 / 32 个采样点 / 1.033 秒 |
| M0-05B | 闪避 / 受击占位资源 | 你实践，我校准 / 审查 / 排障 | 完成 | 已报告 80 + 20 分钟；9/27 最终复核目标参数差异 0，闪避左臂 Z=25、AS 首尾一致，时长 / 骨架 / root / 脚检查通过 |
| M0-05C | Montage / Slot 与四动作实机试验（总任务） | 共同 | 完成 | C1 / C2 / C3 全部通过；动画接入、状态 / 位移与连续实机表现已复核 |
| M0-05C1 | 三段 Montage 与站定按键播放 | 你实践，我说明 / 审查 / 排障 | 完成 | 用户约 80 分钟，完整实机验收通过且已保存；此前磁盘连线 / 输入 / 引用 / Slot 复验通过，详见 C1 验收记录 |
| M0-05C2 | 动作状态、位移与打断 | 共同 | 完成 | C2-01 / 02 / 03 全部通过，包含实机边界、Lifecycle、真实位移专项回归 |
| M0-05C2-01 | 基础 C++ 动作组件与装配 | 你实践，我审查 / 排障 | 完成 | 用户约 40 分钟，Build / 单组件 / 查询 / 三次 PIE / 原功能及 C1 边界通过，初始化日志与源码已核对 |
| M0-05C2-02 | 状态与 Montage 生命周期 | 我实现复杂代码，你配置 / 接线 / 验收 | 完成 | Build / 综合自动测试通过；用户约 15 分钟完成全部资源 / 接线 / 实机验收并保存，日志样本已核对 |
| M0-05C2-03 | CharacterMovement 闪避位移（总任务） | 共同 | 完成 | A / B / C 全部通过；实机碰撞 / 坡面 / 暂停 / 打断、参数保护及真实位移自动回归已有证据 |
| M0-05C2-03A | 手动新增闪避配置属性 | 你实现，我说明 / 审查 / 排障 | 完成 | 用户约 10 分钟，新增属性 / Build / Details / 原功能全部通过，源码已复核 |
| M0-05C2-03B | 闪避位移与清理接入 | 你手动编码 / 验收，我给代码 / 审查 | 完成 | 用户 50 + 30 分钟，正常场景 / Build / 扩展 Lifecycle 通过；源码与 8 + 1 条拒绝、150.0 cm / SourceTime=0.300 / 约 119 FPS 样本已核实 |
| M0-05C2-03C | 真实位移专项自动回归 | 你手动编码 / 执行，我给代码 / 审查 | 完成 | 用户 30 分钟，Build / 两次 DodgeMovement / Lifecycle 通过；源码与指南一致，本地确认一次新测试 Success，三步长各 150.05 cm / 0.3001 s；重复运行按用户反馈登记 |
| M0-05C3 | 四动作组合验收与记录 | 共同 | 完成 | 用户约 3 分钟；56.52 秒 / 1652×952 / 60 fps 视频抽帧复核通过，日志支持 150 cm 闪避、125 cm 时打断、暂停恢复和 A / B 激活，已形成 M0-05 结论 |
| M0-06 | 首次 Windows 打包 | 你完成必要编辑器操作，我协助配置 / 排障 | 完成 | 用户手动 30 min / 等待 26 min，全部功能与两次启动通过；直接核实 UAT ExitCode=0、Game receipt / 包和一轮运行日志，第一轮未留存的边界已记录 |
| M0-07 | 时间、资源与风险校准 | 共同 | 完成 | 每周 30 h / 无硬期限 / 百元预算 / 键鼠范围确认；工时、硬件、资产清单和剩余风险落盘，M1 范围冻结 |
| M1-01 | 正式纵向测试地图 | 你搭建，我说明 / 复核 | 完成 | 用户约 20 min，两次运行 / 全项通过；地图保存与一次新地图 PIE、动作 / 交互 / 暂停日志已核对 |
| M1-02 | 正式对象与模块边界（总任务） | 你手动代码 / 配置，我设计 / 审查 | 完成 | A / B / C1 / C2 全部通过；本批累计手动 180 / 等待 29 min，总验收已记录 |
| M1-02A | UI Runtime 模块与 CLion 索引 | 你手动实现，我给代码 / 审查 | 完成 | 用户全项通过，手动 30 / 等待 5 min；构建 / 独立索引 / 加载核对，导航调整光标后恢复 |
| M1-02B | Framework 对象与角色公开边界 | 你手动实现，我给代码 / 审查 | 完成 | 用户手动 50 / 等待 15 min，全项通过；源码 / 构建 / 正式类 / 保存与日志范围已核对 |
| M1-02C1 | 本地 UI 生命周期与 Pawn 订阅 | 你手动实现，我给代码 / 审查 | 完成 | 用户手动 30 / 等待 4 min，全项通过；源码 / 构建 / 四轮初始化与清理核对，日志覆盖边界记录 |
| M1-02C2 | UI Bootstrap / Widget 装配与重绑显示（总任务） | 你手动实现，我设计 / 审查 | 完成 | C2-01 / 02 全部通过；装配、重建、实际新 Pawn / None / 新实例恢复已验证 |
| M1-02C2-01 | 状态 Widget / Bootstrap 与重建 | 你手动实现，我给代码 / 审查 | 完成 | 手动 40 / 等待 5 min，全项通过；源码 / receipt / 索引、15 组订阅清理、三次 PIE 与快照核对，Native Tick 补修完成 |
| M1-02C2-02 | 真正的新 Pawn 替换验证 | 你手动配置 / 验收，我设计 / 审查 | 完成 | 用户手动 30 min，全项通过；源码不变、Probe / Controller 保存和三轮 PIE / 真实替换日志核对 |
| M1-03 | GAS 基础属性与 HUD 数据流（总任务） | 共同 | 完成 | A / B通过且补项关闭；C按方案B复用证据，当前源码 / 清单资产不变，完成总验收 |
| M1-03A1 | ASC 所有权与 ActorInfo | 你手动代码 / 配置，我设计 / 审查 | 完成 | 用户手动45 / 等待3 min，全项通过；源码范围、双receipt / 索引与刷新 / 清理日志已核对 |
| M1-03A2 | 生命属性与 GameplayReady（总任务） | 你手动代码 / 配置，我设计 / 审查 | 完成 | 01 / 02通过，手动80 / 等待5 min；属性 / 就绪 / 真实Effect范围与幂等已验收 |
| M1-03A2-01 | Health / MaxHealth、初始化与就绪契约 | 你手动实现，我设计 / 审查 | 完成 | 手动30 / 等待5 min；源码 / receipt / 索引与日志核对，完整实机结果通过 |
| M1-03A2-02 | Gameplay Effect 与动态属性边界 | 你手动实现，我设计 / 审查 | 完成 | 手动50 min，五份GE与源码不变核对，43份Current / Base一致快照 / 动态边界 / 全项反馈通过 |
| M1-03B | Presenter 与最小 HUD | 你手动实现，我设计 / 审查 | 完成 | B1 / B2 / B3均通过；旧结束保护与Waiting复制资产补项已关闭，B3报告第6节汇总结论 |
| M1-03B1 | Health Presenter与事件快照 | 你手动实现，我设计 / 审查 | 完成 | 手动60 / 等待5 min；功能通过，带入B2的旧状态面板结束保护已补齐 |
| M1-03B2 | 最小血条Widget | 你手动实现，我设计 / 审查 | 完成 | 手动60 / 等待5 min；源码 / 双receipt / 17轮日志与全项反馈通过，41组创建清理 / 无解绑后更新 |
| M1-03B3 | 正式数据源更换与就绪时序 | 你手动配置 / 验收，我设计 / 审查 | 完成 | 主体70 / 收尾10 min；不同身体 / 旧源隔离与就绪已验收；新原生样例非法100/60及合法40/80日志通过，清理保存 / 正式短基线确认 |
| M1-03C | 属性 / UI 数据流阶段汇总 | 我汇总，你可阅读 | 完成 | 33份源码 / 29项资产基线一致，数据流 / 源码入口 / 证据与后续专项触发清单落盘；无新缺口，不重复执行旧矩阵 |
| M1-04 | 单段攻击与受击 / 死亡 | 共同 | 完成 | A / B / C / D通过；45份Source / 35项资产，窗口内死亡真实PIE通过，配置已恢复 |
| M1-04A | 正式GAS攻击、Montage与迁移门控 | 你手动实现，我设计 / 审查 | 完成 | 手动50 / 等待2min，全项反馈通过；37份源码 / 双receipt / 18cpp索引、13组开始结束 / 取消清标签、Lifecycle Success核对 |
| M1-04B | 命中窗口 / 扫掠 / 去重 / 真实伤害 | 共同 | 完成 | B1 / B2已通过，真实伤害完整；手动75 / 等待10min；死亡规则在C处理 |
| M1-04B1 | 动画窗口 / 球形扫掠 / 每攻击去重 | 你手动实现，我设计 / 审查 | 完成 | 手动40 / 等待5min；41份源码 / 20cpp索引、19组登记清理、去重 / 取消 / 遮挡日志与全项实机反馈通过；清单33项，本批不扣血 |
| M1-04B2 | 真实GameplayEffect伤害 | 你手动实现，我设计 / 审查 | 完成 | 手动35 / 等待5min；四文件一致、41份Source / 20cpp、10条真实伤害与拒绝 / 配置 / 取消暂停证据，全项反馈通过，清单34项 |
| M1-04C | 正式受击与一次死亡 | 共同 | 完成 | C1 / C2通过；Health事件驱动受击与死亡，UI只观察；开窗死亡缺口已关闭 |
| M1-04C1 | 身体生命观察与正式受击能力 | 你手动实现，我设计 / 审查 | 完成 | 手动25 / 等待5min；45份Source / 22cpp、双receipt、正式受击 / 独立身体 / 取消清理与全项反馈通过；清单35项 |
| M1-04C2 | 一次死亡与行动封锁 | 你手动实现，我设计 / 审查；时序项经授权由我测试 | 完成 | 用户主体25 / 窄复验1 / 等待5min；助手实际WindowOpen后死亡，主动关窗 / Tick0 / 取消 / Tag释放通过；已恢复100/100、Debug False并保存 |
| M1-04D | 短闭环与阶段总验收 | 我汇总，你可阅读 | 完成 | 链路 / 入口 / 专项触发 / 总验收已保存；沿用已通过基线，无新用户操作 |
| M1-05 | 一个近战占位敌人（总任务） | 共同 | 完成 | A / B / C / D通过；真实自动交战与两种死亡中止成立，[总验收](Reports/M1_05_Verification.md)无待补；D不增加运行改动 |
| M1-05A | 独立敌人身体 / AI控制权 / 导航基础 | 你手动实现，我设计 / 审查 | 完成 | 手动30 / 等待5分钟，47Source / 双Build / 索引23cpp、独立敌人 / 导航、真实伤害 / 受击死亡与清理通过；清单36项 |
| M1-05B | 感知与行为树追击（总任务） | 你手动实现，我设计 / 审查 | 完成 | B1 / B2已验收；感知 / 追击 / 停走 / 两种死亡 / 暂停清理与两个专项均通过，等待父连接补修关闭 |
| M1-05B1 | 视觉感知 / 有效黑板目标 | 你手动实现，我设计 / 审查；7.4由我经授权补查 | 完成 | 手动15 / 等待5分钟；47Source / 23cpp / 双Build、BB与Controller BP、感知与生命周期通过；清单38，尚不追击 |
| M1-05B2 | [行为树真实追击](M1_05B2_BehaviorTreePursuit.md) | 你手动实现 / 补修，我复核 | 完成 | 双Build / 25cpp、主要结果与两个专项通过；IdleOrRetry已直连Selector，失败间隔0.549–0.551秒、目标持续有效；51Source / 39资产最终基线、手动32 / 等待5分钟 |
| M1-05C | AI近战攻击与玩家受伤（总任务） | 你手动实现，我设计 / 审查 | 完成 | C1 / C2通过；共享能力、阵营 / 真实伤害，自动转向 / 请求 / 结束 / 有限重试与取消清理成立 |
| M1-05C1 | [共享攻击支持AI与阵营](M1_05C1_SharedAttackAndTeams.md) | 你手动实现，我设计 / 审查 | 完成 | 手动35 / 等待5；三Source局部修改、八新片段一致、双receipt / 25cpp；真实10点伤害 / 同方拒绝 / 取消清理与全项反馈通过，清单40 |
| M1-05C2 | [停步转向与BT自动攻击](M1_05C2_BehaviorTreeMeleeAttack.md) | 你手动实现，我设计 / 审查 | 完成 | 手动35 / 等待5；53Source / 26cpp / 清单40；七PIE、58任务闭合、41拒绝平均0.5541秒、17能力释放Tag0、真实伤害 / 受击 / 两种死亡 / 暂停；无待补，主体9cdbc75已提交 |
| M1-05D | [敌人交战链路与章末复盘](M1_05D_EnemyCombatReview.md) | 我整理文档，你阅读与Push | 完成 | 复用A / B / C证据，职责 / 时序 / 实际问题与专项触发汇总；53Source / 40资产不变，无新测试入口 / 构建，可选视频不阻塞验收 |
| M1-06 | [主菜单、失败重试 / 检查点 / 暂停](M1_06_FlowRoadmap.md) | 共同 | 完成（功能） | A / B / C / D全部通过，[总验收](Reports/M1_06_Verification.md)无待补；69Source / 34cpp / 46资产，手动315 / 等待20，新包与性能留M1-07 |
| M1-06A | [独立主菜单与战斗入口](M1_06A_MainMenu.md) | 你手动实现，我设计 / 复核 | 完成（功能） | [报告](Reports/M1_06A_Verification.md)：六新 / 两旧Source、双构建 / 29cpp、四资产 / 两Config与切图清理通过；手动45 / 等待5；当时空HUD Warning已在B关闭 |
| M1-06B | [真实失败与整图重试](M1_06B_FailureAndRetry.md) | 你手动实现，我设计 / 复核 | 完成（功能） | [报告](Reports/M1_06B_Verification.md)：验收时65Source / 32cpp / 清单45，手动80 / 等待5、无待补；主体与报告现均已提交 |
| M1-06C | [会话检查点与菜单继续](M1_06C_SessionCheckpoints.md) | 你手动实现，我设计 / 复核 | 完成（功能） | [报告](Reports/M1_06C_Verification.md)：67Source / 33cpp / 清单46，三Retry / 两Continue / 三NewRun / 缺失ID回退修正与清理通过；手动85 / 等待5，无待补，主体3351b53，当前补收尾文档 |
| M1-06D | [暂停迁移与菜单流程闭环](M1_06D_PauseFlow.md) | 你手动实现；GUI经当次授权协助，我复核 | 完成（功能） | [报告](Reports/M1_06D_Verification.md)：105 / 等待5；八Source / 四旧资产，Pause / Failure互斥、焦点 / 门控 / 返回菜单 / 清理通过，左键补线关闭 |
| M1-07 | [阶段包 / 性能与校验](M1_07_ReleaseRoadmap.md) | 共同 | 完成 | A / B / C1 / C2 / C3全部通过；[总验收](Reports/M1_07_Verification.md)，手动175 / 已明确等待45分钟 |
| M1-07A | [当前阶段Windows Development包](M1_07A_StagePackaging.md) | 你手动打包 / 运行，我核对 | 完成 | UAT ExitCode0、完整Run01 Checkpoint_A闭环 / 新Run02 Entry、三日志正常退出；30 / 25分钟，Source / 资产不变 |
| M1-07B | [Insights材料 / 函数收尾](M1_07B_InsightsBaseline.md) | 你手动落地，我核查 | 完成 | 性能分析 / 用户功能反馈与精简函数Editor通过；C1已补Game / include；Attempt02留C3 |
| M1-07C | 有限配置校验与M1收口 | 共同 | 完成 | 两Editor校验器 / 配置脚本 / 已有自动化与Attempt02通过，M1报告及复盘完成 |
| M1-07C1 | [Editor模块与BT / UMG校验](M1_07C1_EditorValidation.md) | 你手动实施，我复核 | 完成 | 73 / 36 / 47；双构建 / 三索引 / 两正式Valid / Probe失败恢复；40 / 5，无待补 |
| M1-07C2 | [战斗引用与共享配置](M1_07C2_GameplayValidation.md) | 你手动实施，我核查 | 完成 | 75 / 37 / 48、九Valid / GA失败恢复 / 两Success / 配置0/0；20 / 5，无待补 |
| M1-07C3 | [Attempt02与M1阶段收口](M1_07C3_UpdatedPackage.md) | 你打包 / 实机，我核查 / 复盘 | 完成 | [报告](Reports/M1_07C3_Verification.md)：UAT ExitCode0、两次Move90 / 二十次敌人10伤害、A点Retry / Continue、新进程Entry；手动10 / 等待10 |
| M1 | 最小纵向闭环与阶段复盘 | 共同 | 完成 | [总验收](Reports/M1_Verification.md)与[复盘](M1_Review.md)，手动1338分钟；当前灰盒范围与最终作品差距明确 |
| M2 | [四类战斗能力、资源与锁定](Reports/M2_Verification.md) | 共同 | 完成 | 01–06、07A包 / B分析与C材料交付收尾；不代表最终美术 / Shipping / 面试能力认证 |
| M2-01 | [资源基础总验收](Reports/M2_01_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | A / B1 / B2全部通过，87 / 44 / 49；130 / 15分钟，治疗次数已定契约、实现留04 |
| M2-01A | [体力属性、一次初始化与Ready](M2_01A_StaminaFoundation.md) | 你手动实现，我审查 | 完成 | [验收](Reports/M2_01A_Verification.md)：78 / 39 / 48，三身体Valid / 测试Success / 两轮PIE，IsCombatDead补项关闭；60 / 5 |
| M2-01B | 体力恢复与必要变化观察 / 显示 | 你手动实现，我设计 / 审查 | 完成 | B1恢复与B2体力HUD通过；70 / 10分钟，无正式成本 / 无敌 |
| M2-01B1 | [延迟恢复、Tag阻断与复用入口](M2_01B1_StaminaRecovery.md) | 你手动实现，我给代码 / 审查 | 完成 | [验收](Reports/M2_01B1_Verification.md)：83 / 42 / 48、双构建 / 三索引 / 三Valid / 两Success / 短PIE；40 / 5，无待补 |
| M2-01B2 | [事件驱动体力观察 / 显示](M2_01B2_StaminaHUD.md) | 你手动实现，我设计 / 审查 | 完成 | [验收](Reports/M2_01B2_Verification.md)：87 / 44 / 49、双构建 / 三索引 / Widget Valid、四世界View清理；30 / 5 |
| M2-02 | [正式方向闪避整章验收](Reports/M2_02_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | A / B / C全部通过，96 / 50 / 51；方向 / 成本 / 无敌 / 集成成立，110 / 15分钟，无待补 |
| M2-02A | [GAS闪避动作与成本提交](M2_02A_DodgeAction.md) | 你手动实现，我审查 | 完成 | [验收](Reports/M2_02A_Verification.md)：90 / 46 / 51；四Success / 六Valid / 原地成本与清理；50 / 5，无待补 |
| M2-02B | [方向位移与正式输入](M2_02B_DirectionalDodge.md) | 你手动实现，我审查 | 完成 | [验收](Reports/M2_02B_Verification.md)：93 / 48 / 51，双构建 / 两Success / 两Valid / 正式位移与清理；30 / 5，无待补 |
| M2-02C | [短无敌与集成](M2_02C_Invulnerability.md) | 你手动实现，我审查 | 完成 | [验收](Reports/M2_02C_Verification.md)：三新 / 八旧，双构建 / 索引50 / 三项Success，时点补修关闭；实机两次保护与Retry / Continue，30 / 5 |
| M2-03 | [三段轻攻击整章验收](Reports/M2_03_Verification.md) | 你手动实现，我分批设计 / 审查 | 完成 | A / B / C通过，100 / 53 / 58；三段 / 单槽缓冲 / 恢复闪避取消 / 清理成立，140 / 20分钟，无待补 |
| M2-03A | [第2 / 3段动画与Montage](M2_03A_ComboAnimationAssets.md) | 你手动制作，我审查 | 完成 | [验收](Reports/M2_03A_Verification.md)：六新素材，96 / 50 / 清单57；旧实现保持，预览与短基线完成，50 / 10分钟，无待补 |
| M2-03B | [三段轻攻击 / 单槽缓冲](M2_03B_LightCombo.md) | 你手动实现，我审查 | 完成 | [验收](Reports/M2_03B_Verification.md)：99 / 52 / 58，双构建 / 两Success / 三段各25 / 清理通过，50 / 5，无待补 |
| M2-03C | [恢复阶段闪避取消](M2_03C_RecoveryDodgeCancel.md) | 你手动实现，我审查 | 完成 | [验收](Reports/M2_03C_Verification.md)：一新 / 七旧、双构建 / 索引53 / 三Success，三段恢复取消 / 预检拒绝保留原攻击 / Retry / Stop通过；40 / 5，编译补项已关闭 |
| M2-04 | [有限次数治疗](M2_04_HealingRoadmap.md) | 你手动实现，我设计 / 审查 | 完成 | A / B1 / B2 / C及整章已验收，185 / 等待14；Q正式消费、取消与整数HUD成立 |
| M2-04A | [治疗次数 / 成功生效事务](M2_04A_HealingResource.md) | 你手动实现，我核对 | 完成 | [验收](Reports/M2_04A_Verification.md)：105 / 56 / 58，双Build / 三Valid / Healing.Resource Success、治疗 / Pause / 耗尽 / Retry通过；60 / 5，无待补 |
| M2-04B1 | [治疗动画素材](M2_04B1_HealingAnimation.md) | 你手动制作，我核对 | 完成 | [验收](Reports/M2_04B1_Verification.md)：三新素材已保存，预览按用户确认；实际105 / 56 / 来源61，15 / 1，无待补 |
| M2-04B2 | [正式治疗能力 / 单次Notify / Q](M2_04B2_HealingAbility.md) | 你手动实现，我设计 / 核对 | 完成 | [验收](Reports/M2_04B2_Verification.md)：110 / 59 / 来源63，双Build / 四Success / 七Valid、正式治疗与取消 / 重建；40 / 5，无待补；其后清理已收尾 |
| M2-04C | [治疗次数HUD](M2_04C_HealingHUD.md) | 你手动实现，我核对 | 完成 | [报告](Reports/M2_04C_Verification.md)：六Source / 双Build / UI17 / 两Success / 新WBP Valid与四组短查；70 / 等待3，无待补 |
| M2-05A | [韧性属性基础](M2_05A_PoiseFoundation.md) | 你手动实现，我核对 | 完成 | [报告](Reports/M2_05A_Verification.md)：三新 / 三旧、双Build / 65cpp / 三Valid / 三Success、两轮出生与短基线；70 / 等待5，无待补 |
| M2-05B1 | [破势状态与行动门控](M2_05B1_StaggerState.md) | 你实现，我核对 | 完成 | 五新 / 七旧、四资产Valid、三专项Success、门控与清理通过；手动80 / 等待5 |
| M2-05B2 | [耗尽联动 / 恢复 / 占位表现](M2_05B2_PoiseReaction.md) | 你实现，我核对 | 完成 | 三新 / 九旧、四资产Valid、三专项Success，销毁测试修复 / 实机通过；手动90 / 等待5 |
| M2-05C1 | [破势施放动画素材](M2_05C1_BreakPulseAnimation.md) | 你手动制作，我给数值 / 核对 | 完成 | 三LS / AS / AM保存、预览与旧短基线通过；Source保持，来源68；手动45 / 等待5 |
| M2-05C2-01 | [施放 / 冷却与优先级](M2_05C2_01_BreakPulseAbility.md) | 你实现，我核对 | 完成 | 五新 / 八旧、双Build / 三索引、五配置Valid / 四Success与实机通过；手动70 / 等待5；136Source / 来源70 |
| M2-05C2-02 | [唯一Notify与范围结算](M2_05C2_02_BreakPulseRange.md) | 你实现，我核对 | 完成 | 八Source一致、双Build / 三索引、GA Valid / 三Success与实机两次结算恢复；手动80 / 等待10 |
| M2-05D | [冷却HUD与模块收口](M2_05D_BreakPulseHUD.md) | 你实现，我核对 | 完成 | [报告](Reports/M2_05D_Verification.md)：144 / 78、三专项Success、新WBP Valid，真实敌人F归零 / 回填 / 继续攻击；手动70 / 等待5 |
| M2-06A | [目标筛选与生命周期](M2_06A_TargetSelection.md) | 你实现，我核对 | 完成 | [报告](Reports/M2_06A_Verification.md)：六Source一致、双Build / 80cpp、Selection Success与实机死亡 / 换身体清理；手动90 / 等待5 |
| M2-06B1 | [锁定屏幕标记](M2_06B1_TargetMarker.md) | 你实现，我核对 | 完成 | [报告](Reports/M2_06B1_Verification.md)：六新UI一致、双Build / 83cpp、MarkerRules Success、单标记 / 两次重建 / 清理；手动90 / 等待5 |
| M2-06B2 | [镜头跟随](M2_06B2_LockCamera.md) | 你实现，我核对 | 完成 | [报告](Reports/M2_06B2_Verification.md)：156 / 85、正常双Build / 三Success，右肩 / 精确恢复 / UE取景通过；原用户90 / 5，助手补修不重复计时 |
| M2-06C | [左右切换 / 交战收口](Reports/M2_06C_Verification.md) | 你检查，我补修 / 审查 | 完成 | 用户检查与两项体验补修复核通过；双Build / 四Success；PIE等待需求关闭、C工时未登记 |
| M2-06 | [锁定 / 标记 / 镜头总验收](Reports/M2_06_Verification.md) | 我整理证据 | 完成 | A / B1 / B2 / C收口；157 / 86、来源75，最新独立包留下一批 |
| M2-07A | [新版独立包与集成检查](Reports/M2_07A_Verification.md) | 你操作，我核对 | 完成 | Attempt01 / 23项全Success、两轮Runtime / 四能力-HUD-AI及检查点 / 清理通过；手动30 / 等待10 |
| M2-07B | [新版包性能分析](Reports/M2_07B_Verification.md) | 你采集，我分析 | 完成 | 同一A包、真实AI / 四动作、正式导出；内窗与完整Region尖峰、实际PNG尺寸 / 环境限制均记录；手动30 / 等待10，无补采或工程修改 |
| M2-07C | [技术复盘交付 / 收尾](Reports/M2_07C_Verification.md) | 我整理，你后续可查阅 | 完成（材料） | 用户要求继续下一章，M2 / 07总报告保存；无逐项理解答卷 / C实耗，不追加旧测试 |
| M3 | [遗物装备、构筑界面与设置](M3_Roadmap.md) | 共同 | 进行中 | 两件遗物祭坛闭环、输入与显示 / 画质已验收；当前两件 / 设置新版包已验收、扩第三件，6件 / 2槽与阶段新包目标保持 |
| M3-01 | [静态遗物定义与ID契约](Reports/M3_01_Verification.md) | 你实现，我审查 | 完成 | 161 / 88 / 来源77，双Build / 三索引、两Valid / Definitions Success与短基线；代码40 / 检查2 / 等待5，无待补 |
| M3-02A | [两槽方案与纯数值预览](Reports/M3_02A_Verification.md) | 你实现，我审查 | 完成 | 164 / 90 / 25、双Build / 三索引、两库存Success与短基线，实际42 / 等待10，无待补 |
| M3-02B | [战斗属性 / 原生装备效果](Reports/M3_02B_Verification.md) | 你手动实现，我审查 | 完成 | 169 / 93 / 26，四相关Success、双Build与短查；实际52 / 等待5，无待补 |
| M3-02C1 | [会话库存 / 版本方案](Reports/M3_02C1_Verification.md) | 你手动实现，我审查 | 完成 | 172 / 95 / 27，三库存Success、双Build与真实版本1→6；实际52 / 等待5，无待补 |
| M3-02C2-01 | [身体装备GE所有权](Reports/M3_02C2_01_Verification.md) | 你手动实现，我审查 | 完成 | 175 / 97 / 28，三Success、双Build与正式创建 / 精确释放；实际42 / 等待5，无待补 |
| M3-02C2-02 | [真实换装提交 / 新身体恢复](Reports/M3_02C2_02_Verification.md) | 你手动实现，我审查 | 完成 | 176 / 98 / 29、四Success / 双Build；实机装备 / 切图反馈通过，80 / 等待5，无待补 |
| M3-03A | [列表数据对象与只读预览](Reports/M3_03A_Verification.md) | 你手动实现，我审查 | 完成 | 179 / 100 / 30，两Success / 双Build；62 / 等待4，无待补 |
| M3-03B | [暂停页遗物列表 / 详情 / 比较](Reports/M3_03B_Verification.md) | 你手动实现，我审查 | 完成 | 186 / 104 / 31，两Success / 双Build；ListEntry Auto新进程无Ensure，三轮订阅解绑闭合；139 / 等待5 |
| M3-03C | [搜索 / 筛选 / 排序与文本焦点](Reports/M3_03C_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 186 / 104 / 31，两专项Success / 双Build、实机查询与焦点通过，125 / 等待5；历史校验消息关闭 |
| M3-04A | [祭坛发现与使用资格](Reports/M3_04A_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 191 / 107 / 32、专项Success / 双Build、灰盒与清理反馈通过；70 / 等待5 |
| M3-04B | [E进入祭坛浏览页](Reports/M3_04B_Verification.md) | 你手动实现，8.1授权助手接线 / 审查 | 完成 | 专项Success / 单页 / 输入恢复与来源销毁窄项通过；87 / 等待5，无待补 |
| M3-04C1 | [祭坛换装上下文与事务门控](Reports/M3_04C1_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 193 / 108 / 32，双Build / 两Success与短查通过；57 / 等待2，无待补 |
| M3-04C2 | [祭坛确认装备与卸装UI](Reports/M3_04C2_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 十旧UI模块 / 两资产、三Success / 双Build / 最终Valid与实机；95 / 等待2，无待补 |
| M3-05A1 | [输入偏好与本地保存](Reports/M3_05A1_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 196 / 110 / 33、双Build / 两Success、实际轴与重启；60 / 等待5，无待补 |
| M3-05A2 | [暂停页输入设置与草稿确认](Reports/M3_05A2_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 201 / 113 / 34、两Success / 两Valid / 双Build与实机；100 / 等待5，无待补 |
| M3-05A3 | [主菜单复用输入卡](Reports/M3_05A3_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 四旧UI / 两旧Widget，双Build / 一Success / 两Valid与实机；55 / 等待2，无待补 |
| M3-05B1 | [视频模式快照与候选规则](Reports/M3_05B1_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 204 / 115 / 35，双Build / 一Success / 只读查询与短查；38 / 等待3，无待补 |
| M3-05B2-01 | [视频预览事务内核](Reports/M3_05B2_01_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 207 / 117 / 36，双Build / 一Success与短查；47 / 等待3，无待补 |
| M3-05B2-02 | [原生视频预览与回退](Reports/M3_05B2_02_Verification.md) | 你实现，我审查并经授权实测 | 完成 | 209 / 118 / 36，双Build / 两Success与原生回退通过；95 / 等待5，无待补 |
| M3-05B3-01 | [显示设置草稿与候选目录](Reports/M3_05B3_01_Verification.md) | 你手动实现，我审查 | 完成 | 212 / 120 / 37，双Build / 一Success / 短查；62 / 等待10 |
| M3-05B3-02 | [共享显示卡验收](Reports/M3_05B3_02_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 主体双Build / 两Success / 三Valid；首屏窄补修按用户全新进程反馈通过，未另存独立日志；170 / 等待10 |
| M3-05B4-01 | [原生画质 / 帧率验收](Reports/M3_05B4_01_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 217 / 123 / 38，双Build / 一Success / 原生应用与拒绝；Graphics03重启0-30-0查询通过，71 / 等待5 |
| M3-05B4-02 | [共享画质设置卡](Reports/M3_05B4_02_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 222 / 126 / 39、双Build / 一Success / 三Valid；真实控件与预览隔离 / 新进程1-60-0，125 / 等待5 |
| M3-05C1 | [音量偏好与本机保存](Reports/M3_05C1_Verification.md) | 你手动实现，我设计 / 审查 | 完成 | 225 / 128 / 40、双Build / 一Success与新进程0.6-0.3-0.8只读；60 / 等待5，无实际混音 |
| M3-05C2 | [实际声音路由与试听](Reports/M3_05C2_Verification.md) | 你实现，助手获授权配置资源 / 复核 | 完成 | 228 / 130 / 41、双Build / 一Success；真实分流、切图 / 新进程恢复，110 / 等待5 |
| M3-05C3 | [共用音量设置卡](Reports/M3_05C3_Verification.md) | 你实现，我设计 / 审查 | 完成 | 233 / 133 / 42、双Build / 一Success / 三Valid，真实卡片与重启0.5-0.5-1；125 / 等待5 |
| M3-06A | [当前闭环新版独立包](Reports/M3_06A_Verification.md) | 你构建，实机协作 / 我核对 | 完成 | 42项Success、Attempt01与两轮包内遗物 / 设置 / 新身体恢复，锁定独立补测；80 / 等待10，无待补 |
| M3-06B1 | [第三件代价型遗物](M3_06B1_TradeoffRelic.md) | 你手动实现，我设计 / 审查 | 完成 | [报告](Reports/M3_06B1_Verification.md)：四Success / 来源93，三行 / 80与35 / 真实40 / 不治疗通过；70 / 等待5 |
| M3-06B2-01 | [治疗加成属性与Q快照](M3_06B2_01_HealingBonusFoundation.md) | 你手动实现，我设计 / 审查 | 完成 | [报告](Reports/M3_06B2_01_Verification.md)：六源码一致、两Success、Q50→90 / 次数2与重开；65 / 等待5 |
| M3-06B2-02 | [治疗核心装备管线](M3_06B2_02_HealingEquipmentPipeline.md) | 你手动实现，我设计 / 审查 | 完成 | [报告](Reports/M3_06B2_02_Verification.md)：21源码 / 六Success / 双Build与默认Q，75 / 等待5 |
| M3-06B2-03 | [第四件治疗遗物与比较](M3_06B2_03_HealingRelicAndComparison.md) | 你手动实现，我设计 / 审查 | 完成 | [报告](Reports/M3_06B2_03_Verification.md)：四Success、Q50 / 移除40 / 不治疗，来源94；65 / 等待5 |
| M3-06B3-01 | [体力恢复速率加成基础](M3_06B3_01_StaminaRecoveryBonusFoundation.md) | 你手动实现，我设计 / 审查 | 完成 | [报告](Reports/M3_06B3_01_Verification.md)：六源码 / 两Success / 默认恢复，70 / 等待5 |
| M3-06B3-02 | [恢复装备管线验收](Reports/M3_06B3_02_Verification.md) | 你实现，我审查 | 完成 | 19源码 / 六专项 / 满值停表，85分钟 / 等待5 |
| M3-06B3-03 | [第五件恢复遗物与比较验收](Reports/M3_06B3_03_Verification.md) | 你实现，我审查 | 完成 | 五源码 / 一Config / 一资产、四专项，40分钟 / 等待5 |
| M3-06B4-01 | [F技能破势加成基础验收](Reports/M3_06B4_01_Verification.md) | 你实现，我审查 | 完成 | 两项专项、实机F扣60及新身体归零，40分钟 / 等待5 |
| M3-06B4-02 | [破势装备管线验收](Reports/M3_06B4_02_Verification.md) | 你实现，我审查 | 完成 | 19份Core、六项专项与实机，80分钟 / 等待5 |
| M3-06B4-03 | [裂势印与破势比较验收](Reports/M3_06B4_03_Verification.md) | 你实现，我审查 | 完成 | 四项专项与实机F80／60，60分钟 / 等待5 |
| M3-06C1 | [500条投影验收](Reports/M3_06C1_Verification.md) | 你实现，我审查 | 完成 | 投影平均0.241 ms、最大0.327 ms，30分钟 / 等待5 |
| M3-06C2 | [ListView条目回收验收](Reports/M3_06C2_Verification.md) | 你实现，我审查 | 完成 | 峰值6、每面板最多12、156次复用，25分钟 / 等待5 |
| M3-06C3 | [六件版独立包验收](Reports/M3_06C3_Verification.md) | 你打包与实机，我核对 | 完成 | 43项、双槽F80、Retry／Continue与新进程F60，30分钟 / 等待10 |
| M4-01A | [投射物飞行验收](Reports/M4_01A_Verification.md) | 你实现，我审查 | 完成 | 双Build、专项Success、正式地图短查，40分钟 / 等待5 |
| M4-01B | [投射物GAS伤害验收](Reports/M4_01B_Verification.md) | 你实现，我审查 | 完成 | 四项Success、正式实战25，手动30分钟 / 等待5 |
| M4-01C1 | [远程发射验收](Reports/M4_01C1_Verification.md) | 你实现，我审查 | 完成 | 三项Success、600 cm命中扣12，手动40分钟 / 等待5 |
| M4-01C2 | [远程GAS施放验收](Reports/M4_01C2_Verification.md) | 你实现，我审查 | 完成 | 四项Success、动画发射、2.5秒冷却与真实受击中断，手动60分钟 / 等待5 |
| M4-01C3 | [远程资产验收](Reports/M4_01C3_Verification.md) | 你配置与实现，我审查 | 完成 | 三份LFS指纹相符，四项Success，实测600 cm扣12，手动50分钟 / 等待5 |
| M4-01D1 | [守卫能力授予与攻击请求](Reports/M4_01D1_Verification.md) | 你实现，我审查 | 完成 | 授予、定向请求及EndPlay清理，四项Success，手动30分钟 / 等待5 |
| M4-01D2 | [远程守卫实战接入](Reports/M4_01D2_Verification.md) | 你配置与实机，我审查 | 完成 | 五项Success、追击与首发12伤害、守卫死亡和重开，手动80分钟 / 等待5 |
| M4-02 | [混合遭遇与出口门](Reports/M4_02_Verification.md) | 你装配与实机，我审查 | 完成 | 移除预放实例，进场各生成一名近战与远程，清场开门及Retry通过，手动80分钟 / 等待5 |
| M4-03A | [守关者战斗与阶段转换](Reports/M4_03A_Verification.md) | 你应用源码、装配与实机，我审查 | 完成 | 180生命、半血换阶段、开门及Retry重建，手动60分钟 / 等待5 |
| M4-03B | [守关者横扫](Reports/M4_03B_Verification.md) | 你应用源码、装配与实机，我审查 | 完成 | 0.666秒前摇、一次18伤害、避让与取消，手动40分钟 / 等待5 |
| M4-03C | [守关者突进](Reports/M4_03C_Verification.md) | 你应用源码、装配与实机，我审查 | 完成 | 固定方向、22伤害、墙挡和取消，手动60分钟 / 等待5 |
| M4-03D | [守关者三招与近距追踪](Reports/M4_03D_Verification.md) | 你应用源码、装配与实机，我审查 | 完成 | 三招选招、圆形命中与绕背复验，手动50分钟 / 等待5 |
| M4-04 | [完整试炼路线](Reports/M4_04_Verification.md) | 你应用源码、装配与实机，我审查 | 完成 | 菜单到出口、三场遭遇、祭坛装备与两检查点，手动 90 分钟 / 等待 5 |
| M4-05 | [试炼出口与胜利结算](Reports/M4_05_Verification.md) | 你应用补丁、装配与实机，我审查 | 完成 | 两轮清场数 3，键盘新试炼，鼠标返回且 Continue 禁用。手动 50 分钟 / 等待 5 |
| M4-06 | [完整试炼独立包](Reports/M4_06_Verification.md) | 你打包与实机，我核对 | 完成 | 57 项回归、Attempt01 UAT 与两轮实机通过。手动 40 分钟 / 等待 10 |
| M5-01A | [版本化存档快照](Reports/M5_01A_Verification.md) | 你应用补丁与实机，我核对 | 完成 | v1 校验及内存往返通过，手动 20 分钟 / 等待 5 |
| M5-01B | [双槽存档读写与回退](Reports/M5_01B_Verification.md) | 你应用补丁与实机，我核对 | 完成 | 三项专项通过，手动 20 分钟 / 等待 10 |
| M5-01C | [检查点自动存档](Reports/M5_01C_Verification.md) | 你配置地图与实机，我核对 | 完成 | A/B 写入序号 1/2，清场 1/2，B 两槽和治疗 2 |
| M5-02A | [主菜单读档](Reports/M5_02A_Verification.md) | 你应用补丁与实机，我核对 | 完成 | B 与清场、生命 120、治疗 2、双槽恢复。手动 25 分钟 / 等待 10 |
| M5-02B | [覆盖确认与通关存档处理](Reports/M5_02B_Verification.md) | 你应用补丁与实机，我核对 | 完成 | 通关序号 3、A 新档序号 4、覆盖序号 5；两次重开继续禁用 |
| M5-03 | [存档迁移与回退](Reports/M5_03_Verification.md) | 你应用补丁与实机，我核对 | 完成 | 旧结束档禁用、v2 A 点序号 6、重开恢复。手动 20 分钟 / 等待 5 |
| M5-04 | [存档功能独立包](Reports/M5_04_Verification.md) | 你打包与实机，我核对 | 完成 | 三个进程验证 B 恢复、Retry、通关序号 3、重启 Continue 禁用 |
| M6-01 | [正式试炼性能基线](Reports/M6_01_Verification.md) | 你采集，我分析 | 完成 | 待机、交战与同进程 Continue 三段，手动 25 分钟 |
| M6-02 | [Continue 后天空光捕获](Reports/M6_02_Verification.md) | 你配置与打包，我补采及分析 | 完成 | 旧包与候选包各三轮，六面捕获每轮 6 → 0，切图后一帧中位数 98.41 → 21.16 ms |
| M6-03 | [定位 Continue 切图的音频开销](Reports/M6_03_Verification.md) | 你采集，我分析 | 完成 | 正常音频与禁用音频各三轮，切图帧中位数 74.45 → 50.37 ms。手动 15 分钟 |
| M6-04 | [音频回调缓冲对照](Reports/M6_04_Verification.md) | 你采集与试听，我分析 | 完成 | 两组各三轮，切图帧中位数 77.33 → 62.66 ms。手动 20 分钟 |
| M6-05 | [Continue 异步加载归因](Reports/M6_05_Verification.md) | 我复用 Trace 分析 | 完成 | 六轮均见依赖包序列化，定位到天空光立方体贴图与同窗容器读取 |
| M6-06 | [Windows 音频缓冲独立包复验](Reports/M6_06_Verification.md) | 我配置、打包、实机与分析 | 完成 | 默认 512，切图中位数 63.25 ms，两次双路输出与真实交战，人工听感未采 |
| M7-01 | [灰烬短刃 Blender 试做](M7_01_CinderBladeBlenderTrial.md) | 用户导入与实机验收，助手完成材质和右手挂载 | 完成 | 源件回读、三段轻击随动、真实 25 点伤害与 Combo.Flow 通过。[验收](Reports/M7_01_Verification.md) |
| M7-02 | [双槽遗物祭坛](M7_02_RelicAltarModel.md) | 助手生成源件并完成 UE 导入与材质，用户配置蓝图与键鼠复验 | 完成 | 正式图替换灰盒，两槽装备、重开和 RelicAltar 专项通过。[验收](Reports/M7_02_Verification.md) |
| M7-03 | [玩家与敌人材质区分](M7_03_CharacterPalettes.md) | 助手生成材质实例，用户配置角色蓝图并实机验收 | 完成 | 混合遭遇同框可辨、守关者实机二阶段、Combo.Flow 与 Guardian.Phase 通过。[验收](Reports/M7_03_Verification.md) |
| M7-04 | [正式路线场景材质与光照](M7_04_RouteLightingAndSurfaces.md) | 助手制作并验证材质样板，用户配置其余表面、灯光与实机检查 | 完成 | 地面、十墙、三门使用实例覆盖，清场和祭坛交互通过。手动 25 分钟。[验收](Reports/M7_04_Verification.md) |
| M7-05A | [战斗 HUD 正式布局](M7_05A_CombatHUDPolish.md) | 助手设计与样式配置，用户实现与实机检查 | 完成 | 左下四卡、诊断开关、动态资源与两项专项通过。手动 30 / 等待 5 分钟。[验收](Reports/M7_05A_Verification.md) |
| M7-05B | [菜单、暂停与遗物界面打磨](M7_05B_MenuAndRelicPolish.md) | 助手设计，用户配置 | 对照基线 | 样式统一已提交，最终反馈归入 M7-05B-2。 |
| M7-05B-2 | [主菜单、暂停与祭坛重设计](Reports/M7_05B_2_Verification.md) | 助手实施，用户实机验收 | 完成 | 双分辨率与交互通过，总工时 120 分钟。两份菜单导航已补交。 |
| M7-06A | [灰烬短刃命中音效](Reports/M7_06A_Verification.md) | 助手接入，用户实机试听 | 完成 | 单次扣血、连击听感、音乐和音效路由通过，实机 15 分钟。 |
| M7-07 | [Win64 Shipping 发布候选](Reports/M7_07_Verification.md) | 助手构建，用户实机验收 | 完成 | 60 项自动化、UAT 和三轮实机通过。跨进程恢复 B、重试、胜利与重开正常。手动 10 分钟，等待 2 分钟。 |
| UE 5.9 迁移 | [UE 5.9 Preview 2 迁移](UE59_Migration.md) | 你安装引擎，我负责迁移验证 | 完成 | 双目标构建、三模块索引、75 资产、60 项自动化、正式路线与开发包验证通过，主工程已同步 |
| M8-01 | [动作模块](M8_Roadmap.md#m8-01-动作模块) | 共同 | 进行中 | [A 玩家移动基准](M8_01A_PlayerLocomotion.md)、[B 玩家移动与锁定步态](Reports/M8_01B_Verification.md)与 [C 三段轻击和正式路线](Reports/M8_01C_Verification.md)已通过用户复验。当前 [C 根运动恢复闪避及连段测试](M8_01C_RootMotionRecovery.md)已通过内置复验，待用户窄复验。随后进入其余玩家及敌人动作。 |
| M8-02 | [关卡地形与空间](M8_Roadmap.md#m8-02-关卡地形与空间) | 共同 | 待开始 | 不规则地形、掩体与地标，贯通导航、战斗和 A/B 存档。 |
| M8-03 | [人物模型](M8_Roadmap.md#m8-03-人物模型) | 共同 | 待开始 | 四类角色的新外观、骨架接入与动作复验。 |
| M8-04 | [武器模型、动作与命中](M8_Roadmap.md#m8-04-武器模型动作与命中) | 共同 | 待开始 | 玩家短刃、三段刀刃轨迹和真实判定。验收后提醒即将开始整体收尾。 |
| M8-05 | [整体细节与交付门槛](M8_Roadmap.md#m8-05-整体细节与交付门槛) | 共同 | 待开始 | 四项成果联合细修、性能复测和新 Shipping 候选。 |
| M9 | [作品交付与面试](../Introduction.md#112-阶段计划) | 共同 | 待开始 | 录屏、README、技术报告、简历、复盘、模拟面试及现场改动训练。 |

表内规模和工时为各阶段验收时点。当前性能验证包为 `M6_06/Attempt02`。[当前进度](Progress.md)

## 暂缓到中后期

- M7-03 的 Quinn 材质变体作为人物基线。正式模型替换和剪影区分归入 M8-03。[人物模型路线](M8_Roadmap.md#m8-03-人物模型)
- 完整构筑UI、持久化与最终表现：按后续阶段分批完成；当前四能力 / 三段、资源HUD与锁定已成立，M3先明确定义6遗物 / 2槽与最小装备事务。

## 清理关闭与当前开发

第27–29批整理工程脚本、模块 / 资产引用及文档；第30–32批补未Cook实机、当前M2打包与两轮包内流程，详细修改与检查保存在[Cleanup](Cleanup.md)各批独立章节。任务表保留完成状态，删除这里重复的下发 / 编译 / 提交流水；逐项原证据仍在各批Reports，不据删文重新判定历史功能未完成。

| 待办 | 当前边界 / 完成条件 |
| --- | --- |
| 清理后的集中实机 | 菜单 / 暂停、检查点 / Retry / Continue、真实AI伤害及正式能力接口样本通过；最后物理连续输入窄复验于10/20由用户确认通过 |
| 清理收尾时Development包（历史） | Cleanup/Attempt01当时完成Build / 完整Cook / Stage / Package与两轮检查；不代表后来新增功能，当前新包按M2-07A执行 |
| 清理结果汇总 | 32批证据与用户确认已汇总，清理验收关闭，不继续堆排版批次 |
| M3阶段完成 | 六件遗物、四类设置、500条投影与Slate条目回收、六件版集成均通过 |
| M4阶段完成 | 完整路线、胜利结算和 Win64 Development 独立包已验收 |
| M5交付基线 | 独立包验证 v2 保存、跨进程恢复、重试与通关结束 |
| M7 美术接入 | 主武器和双槽祭坛已在正式路线验收。两份 Blender 源件、FBX 与 UE 资产已纳入来源清单。 |
| M7 当前 | Win64 Shipping `M7_07/Attempt01` 已通过三轮集成实机。 |

有引用的Practice、诊断命令和Tests资源保留；目录名或阶段编号不能作为删除依据。版本管理始终由用户操作，清理前后的Git状态与未提交文件有本地快照，Raw / 构建产物不上传。

历史阶段入口：[M0校准](Reports/M0_07_Calibration.md)、[M1总验收](Reports/M1_Verification.md)、[M2路线](M2_Roadmap.md)、[当前M2-05总验收](Reports/M2_05_Verification.md)。当前架构见[Architecture](Architecture.md)，验收按[方案B](AcceptanceWorkflow_Options.md)，不在本页再次维护全部流水。

## 当前批次 Commit / Push（固定放在最后）

UE 内置 Codex 负责补修提交。[本次提交清单](M8_01C_RootMotionRecovery.md#5-commit--push)
