# M8-01C 玩家三段轻击验收

**用户实机验收通过。** 2026-11-30 **18:51** 完成，用户记录手动用时 **180 分钟**。[操作指南](../M8_01C_PlayerLightCombat.md)

| 检查 | 用户反馈 |
| --- | --- |
| 资产保存 | Blender 三个 Action、UE 三条序列、Skeleton 与 Montage 正常。 |
| 动作与手感 | 横切、上挑、下劈可辨。接缝、横切左手、单击收刀、第三段右髋、脚步、重心与力度感均正常。此前原地 Fab 对照中第二段的短暂穿模已接受，测量保留在操作指南第 5.3 节。 |
| 移动起手 | 普通跑、冲刺和锁定横移能接轻击，持键与松键后恢复正常。 |
| 战斗回归 | 三段真实伤害、命中声、空挥、遮挡、连段、恢复期闪避、受击与暂停正常。 |
| 录像与回归 | 用户反馈候选斜侧与游戏镜头录像、正式应用后的短查及五项自动化均正常。本次回复未附录像具体路径或该轮五项日志。 |

## 证据与接入状态

- `EmberTrial/Saved/Logs/EmberTrial.log` 记录了 `L_ET_FabFootAdvanceProbe` 中的键鼠试玩，角色 `BP_ETFabFootAdvanceProbe` 播放 `AM_ET_FabAdvance_01/02/03`。`EmberTrial/Saved/M8_01C_FootAdvance/LockedNormalSummary.json` 记录候选三段累计前移 **75.77 cm**、横向漂移为 **0**、收招后速度为 **0**。候选有效三击的目标生命为 **100→75→50→25**。
- 本轮编辑器日志可独立核对 `Combo.Flow` 和 `Combo.RecoveryDodge` 两项 Success。`Artifacts/M8_01C/CandidateAutomation.log` 可核对 11 月 28 日旧候选五项 Success。该日志对应此前的自制动作候选。[五项测试名称](../M8_01C_PlayerLightCombat.md#4-实施检查)
- `Artifacts/M8_01C/LightCombo_Side.mp4` 和 `LightCombo_Locked.mp4` 为已找到的旧候选录像。最新脚步推进版录像具体路径待归档。
- 正式 `GA_ET_LightAttack` 和 `AM_ET_Light_01/02/03` 四个文件的磁盘 SHA-256 均与 `440c13c` 的 Git LFS 指针一致。用户的正式短查反馈已记录，当前磁盘未见正式资产已保存接入的证据。后续在本地副本验证正式路线，公开主线继续使用当前可获取的资源。[正式路线接入任务](../M8_01C_FormalRouteIntegration.md)

## Commit / Push

由 UE 内置 Codex 按正式路线接入任务第 5 节核对范围并提交本报告。验收状态和实测结果可纳入公开文档提交。[提交清单](../M8_01C_FormalRouteIntegration.md#5-commit--push)
