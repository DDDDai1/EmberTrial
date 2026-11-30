# M8-01C 玩家三段轻击验收

**用户实机验收通过。** 2026-11-30 **18:51** 完成，用户记录手动用时 **180 分钟**。[操作指南](../M8_01C_PlayerLightCombat.md)

| 检查 | 用户反馈 |
| --- | --- |
| 资产保存 | Blender 三个 Action、UE 三条序列、Skeleton 与 Montage 正常。 |
| 动作与手感 | 横切、上挑、下劈可辨。接缝、横切左手、单击收刀、第三段右髋、脚步、重心与力度感均正常。此前原地 Fab 对照中第二段的短暂穿模已接受，测量保留在操作指南第 5.3 节。 |
| 移动起手 | 普通跑、冲刺和锁定横移能接轻击，持键与松键后恢复正常。 |
| 战斗回归 | 三段真实伤害、命中声、空挥、遮挡、连段、恢复期闪避、受击与暂停正常。 |
| 录像与回归 | 用户在候选验收时反馈候选录像、短查及五项自动化正常。该轮未附录像具体路径或五项日志，正式路线副本另有可核对的独立结果。 |

## 证据与接入状态

- `EmberTrial/Saved/Logs/EmberTrial.log` 记录了 `L_ET_FabFootAdvanceProbe` 中的键鼠试玩，角色 `BP_ETFabFootAdvanceProbe` 播放 `AM_ET_FabAdvance_01/02/03`。`EmberTrial/Saved/M8_01C_FootAdvance/LockedNormalSummary.json` 记录候选三段累计前移 **75.77 cm**、横向漂移为 **0**、收招后速度为 **0**。候选有效三击的目标生命为 **100→75→50→25**。
- 本轮编辑器日志可独立核对 `Combo.Flow` 和 `Combo.RecoveryDodge` 两项 Success。`Artifacts/M8_01C/CandidateAutomation.log` 可核对 11 月 28 日旧候选五项 Success。该日志对应此前的自制动作候选。[五项测试名称](../M8_01C_PlayerLightCombat.md#4-实施检查)
- `Artifacts/M8_01C/LightCombo_Side.mp4` 和 `LightCombo_Locked.mp4` 为已找到的旧候选录像。最新脚步推进版录像具体路径待归档。
- 公开主线的正式轻击资源沿用 `440c13c` 的引用。含 Fab 脚步推进的正式路线接入已保存于本地副本。[正式路线执行记录](../M8_01C_FormalRouteIntegration.md#执行结果由-ue-内置-codex-填写)

## 正式路线接入复验（2026-12-01）

用户于 **01:17** 从 `Artifacts/M8_01C_FormalLocal/Attempt01/EmberTrial/EmberTrial.uproject` 启动 UE 编辑器，手动复验 **50 分钟**。正式路线三段、脚步推进、移动恢复、墙边、暂停，以及 Retry 后再次轻击均正常，未报告可见问题。

- 副本的 `Saved/Logs/EmberTrial.log` 在本地 **01:15** 记录 `L_ET_TrialRoute` 和正式 `BP_ThirdPersonCharacter` 完整播放 `AM_ET_FabAdvance_01/02/03`，并记录多次实际扣血。三段各结算一次、墙边截停、暂停和 Retry 的专项证据已由内置 Codex 记录在副本的 `FormalRoute_UE59_Final.log` 与 `Saved/FormalRouteEvidence/route_final.json`。
- 用户复验所列范围通过。该轮副本的新进程自动化为 **3/5**。`Combo.Flow` 固定 0.48 秒的连点采样落入新版连段窗，`Combo.RecoveryDodge` 暴露了动画根运动阻断恢复闪避的回归。公开基线对照中这两项通过，两处差异在下轮补修解决。[补修操作指南](../M8_01C_RootMotionRecovery.md)

## 根运动恢复闪避补修（2026-12-01）

主工程 `Main_Automation.log` 与同一脚步推进副本 `Candidate_Automation.log` 各记录 **5/5 Success**。受控路线检查中，命中期闪避被拒绝，恢复期交接后体力只扣 **25**，实际闪避 **150.05 cm** 且收招停稳。日志及测试环境见执行记录。[补修执行记录](../M8_01C_RootMotionRecovery.md#3-内置-codex-构建与复验)

用户于 **02:03** 完成补修窄复验，手动用时 **30 分钟**。命中期拒绝且无补闪避、恢复期闪避且单次扣 **25**、收招停稳、正常速度三连及脚步推进均正常。副本 `Saved/Logs/EmberTrial.log` 在本地 **02:00** 记录正式玩家播放新版三段，专项交接数值见补修证据。**M8-01C 结项。** 从 M8-01D 开始打磨其他玩家战斗动作。Fab 脚步推进版继续由本地副本承载。[M8-01D 开发指南](../M8_01D_PlayerCombatActions.md)

## Commit / Push

正式路线接入执行记录与恢复闪避修复分别已本地提交于 `f59d5f1` 和 `c3672a9`。最终用户验收由 UE 内置 Codex 随 M8-01D 文档归档提交。[提交清单](../M8_01D_PlayerCombatActions.md#6-commit--push)
