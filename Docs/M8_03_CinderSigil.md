# M8-03 · 玩家近战判定与动画同步

[组件](../EmberTrial/Source/EmberTrial/Private/Combat/ETCombatTraceComponent.cpp) · [配置项](../EmberTrial/Source/EmberTrial/Public/Combat/ETCombatTraceComponent.h) · [自动化测试](../EmberTrial/Source/EmberTrial/Tests/ETBladeSweepTests.cpp)

本次公开更新提供可选的动画双点判定与回归测试。原工程的专有美术、关卡、角色姿态与蓝图配置保留在开发机。克隆公开版时，现有角色继续使用默认的手部采样。自动化使用引擎基础几何与已有角色资产，独立于本机美术。

## 动画与游戏逻辑

在需要启用的角色上，为 `CombatTrace` 指定 `BladeComponentName`。该组件是直接附着在角色骨骼上的静态网格，父级插槽须与 `TraceBoneName` 一致。网格的 `ET_EdgeStart` 和 `ET_EdgeTip` 提供两个动画采样点。确保骨骼在有效窗口内刷新，包括角色短暂离开画面时。调试绘制可显示采样段、覆盖范围与接触点。

每段轻击登记独立的 Montage 实例和序号。状态通知控制起止，组件等骨骼更新后按位移和转角插值。先检查场景遮挡，再按触碰顺序分发，同一时刻的墙面阻挡优先。每个目标每段只发一次候选。结算仍由原能力负责。

如果回调导致取消、组件销毁或切段，当前批次的旧结果停止分发。插槽不可用或跨度异常时放弃采样。未配置名称的角色仍沿用原分支。

## 复验

在 UE 5.9 对应的 Development Editor 中运行以下命令。

```text
Automation RunTests EmberTrial.M8.Combat.BladeSweep
```

检查快速移动时中间位置的命中、同段去重、墙与目标同时接触、起点重合、回调取消、丢失插槽及销毁组件。正式路线另用两次相距 5 cm 的独立站位检查边缘，实测一侧只触发一次、另一侧落空。该距离是两次站位的差值，不能直接用作其他模型的半径。
