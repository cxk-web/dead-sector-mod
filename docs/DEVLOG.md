# DeadSectorMod 开发与逆向演进日志 (v1.0 → v1.5)

本文档完整记录 **DeadSectorMod** 从立项设计、UE5 内存逆向、Steam 版本迁移、多轮实机调优到物理弹道提前量预判的完整工程过程。

---

## 阶段一：架构设计与初始实现（v1.0 → v1.0.2）

### 1.1 目标与核心约束
- **目标游戏**：`DEAD SECTOR Demo`（UE5 Shipping 构建，`DeadSectorDemo-Win64-Shipping.exe`）。
- **核心需求**：
  1. 敌人 / 枪械 / 道具三套完全独立的 ESP，各自拥有独立总开关与颜色配置；
  2. 适配游戏特有的**体素断肢 / 短腿机制**（腿部受击后模型高度从站立 `~180cm` 降至爬行 `~72cm`，头部高度与包围盒同步改变）；
  3. 去掉波次/循环功能，将卡牌替换为游戏原生 **33 项战地升级（Field Upgrades）**；
  4. 提供单文件自释放注入器与零残留 `END` 安全卸载机制。

### 1.2 初始逆向与基础架构（v1.0）
- 定位 UE5 核心全局量：`GNames`、`GObjects`、`GWorld`、`UObject::ProcessEvent` 及 `ZCheatComponent` 的 `bIsShipping` 校验开关。
- 反射解析 `ZEnemy`、`ZCharacter`、`ZPlayerState`、`ZWeaponComponent`、`ZWeaponDef`、`ZPlayerMetaComponent`、`ZWallBuy`、`ZGunDrop`、`ZSupplyCrate`、`ZBlackMarket`、`ZGunsmithBench`、`ZLootCache`、`ZGenerator`、`ZAirCrate` 等核心类。
- 搭建轻量级 `WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE` GDI+ 叠加层与两级导航深色玻璃态 UI。

### 1.3 热重载稳定性与 Steam `CL-15448` 适配（v1.0.1 → v1.0.2）
- **v1.0.1**：修复热注入重复安装内联钩子引发的崩端问题——引入进程级单例互斥体 + 命名卸载事件（新版本启动时通知旧 DLL 先恢复全部状态与挂钩并 `FreeLibraryAndExitThread`），同时为 `InstallInlineHook` 强制加上前导字节校验（Prologue Guard）。
- **v1.0.2**：Steam 推送 `CL-15448`（`152,339,968 B`）更新后，全量重扫并验证了全部 RVA 与结构体偏移，确保所有功能无缝过渡。

---

## 阶段二：12 项实机测试问题系统性攻克（v1.1）

首次实机全功能压测暴露了 12 项深度引擎机制问题，逐一反汇编根治：

1. **头部坐标错位**：反汇编确认 `EZBodyPart` 枚举实为 `0=Torso, 1=Head, 10=Pelvis`（而非传统的 `0=Pelvis`），且 `ZEnemy+0x84A0` 存有实时 11 部位 Hitbox 变换缓存（stride `0x60`），切换后站立与短腿爬行头位均严丝合缝。
2. **高强度自瞄抖动**：原线性步进在零点附近过冲振荡；引入小数累加器、步长限幅与近目标阻尼后彻底平稳。
3. **子弹追踪重写**：在 `ZWeaponComponent::FireOneShot (0x5A72C50)` 客户端弹道计算前重定向 `StartQuat`/`EndQuat` 并临时清零 `SpreadRad`/`AdsSpreadScale`，调用完成后原样恢复，实现真正的静默弹道。
4. **移动时 ESP 偏移**：渲染前直读 `PlayerCameraManager->CameraCachePrivate.POV`，并在主线程定时用原生 `UGameplayStatics::ProjectWorldToScreen (0x38E9190)` 校准视口纵横比系数 `g_projCorrX/Y`，彻底消除移动拖影与超宽屏偏差。
5. **精英怪与运尸车等 Boss 框体异常**：发现巨型精英怪在 `ZHitBoxComponent` 的 `ComponentToWorld.Scale3D` 上带有缩放倍率，且 `ZMeatWagon`、`ZMuster`、`ZBloodSeed` 不继承 `ZEnemy`，补充缩放应用与全类扫描后完整显示。
6. **战地升级不生效**：仅写堆叠数组不会触发属性重算；反汇编发现 `ZPlayerMetaComponent::ServerPickDraft_Core (0x57A8880)` 会触发完整多播委托并应用真实数值（`rev = -1` 可绕过版本检查），通过临时构造 1 项待选列表调用后再原样恢复状态，完美实现 0 副作用生效。
7. **敌人召唤补全**：从 `ZCheatComponent::ServerSpawn (0x53A4C00)` 提取全部 11 个官方合法 ID（含 `wagon`、`amalgam`、`centipede`、`mesterstoor`、`warden`、`turncoat`、`muster` 等）。
8. **移速、飞天与穿墙崩溃**：
   - 移速：挂钩 `ZCharacterMovementComponent::GetMaxSpeed (0x534C660)`，同时覆盖行走/冲刺/蹲伏/飞行；
   - 飞天：通过 VTable `+0x650` 调用原生 `SetMovementMode(MOVE_Flying)` + 相机方向 3D 速度直写；
   - 穿墙崩溃：旧方案通过 `ProcessEvent` 触发了 `UFunction` 参数栈异常；改为直接调用原生 `AActor::SetActorEnableCollision (0x3477370)`，零崩溃。

---

## 阶段三：交互精简、暂停即时执行与体素血量引擎（v1.2）

- **纯鼠标交互**：按体验反馈移除菜单键盘导航，避免与游戏按键冲突。
- **ESC 暂停下战地升级延迟**：UE5 暂停时会停止 `ZCharacter::Tick`，导致任务队列积压直到取消暂停。新增挂钩 **`APlayerController::TickActor (0x3CC5330)`**（带 `bTickEvenWhenPaused=true`），暂停状态下仍以 60Hz 消费主线程队列，并在应用后立即同步快照叠层数实现 0ms UI 刷新。
- **真实敌人血量倍率**：实测发现仅改 `ZEnemy+0x10EC` 时，体素断肢引擎 `ZEnemyBodyVoxel::ApplyHit (0x4144B70)` 仍按原始 `HitDesc.Power (+0x1A)` 扣减 11 个部位血量并雕刻致命头/胸体素，达到原版阈值直接秒杀。通过挂钩 `ApplyHit` 并以逐怪小数累加器按 `1 / enemyHpMul` 缩放 `HitDesc.Power`，使总血量、部位血量与体素断肢严格 1:1 匹配。

---

## 阶段四：全系 Boss 包围盒统一与清场可靠性（v1.3）

- **大量 Boss 绘制异常**：内存核验发现 `ZMuster`、`ZTurncoat`、`ZCentipede`、`ZRudolpha` 的 `BodyBox` 仅是极小根节点占位盒（如 `25×20×15cm`），`ZMesterStoor` 更是无 `BodyBox`，而 `ZAmalgam` 挂载的远端 `ZAmalgamLimb` 会把 `GetActorBounds` 拉爆至 200 米。最终方案：直读全部 8 类 Boss 自身视觉组件数组（`DmcRefs` / `WormCaps` / `Isms` / `Segments`）的 `USceneComponent::Bounds (+0x118)`，合并生成紧贴实体轮廓的世界空间包围盒，并过滤 `> 450cm` 分离肢体。
- **自动清场（每 3 秒）仅生效一次**：原实现遍历被 `kEnemyForcedDeath != 0` 过滤后的快照且写脏了对象池复用怪物的标记，同时漏掉了 `LifeState == 2 (Entering)` 刚入场的敌人。重写为主线程直接遍历 `PersistentLevel->Actors`，入场态先切至 `0` 再调用 `ForcedDeath (0x515C920)`，不再污染对象池标记，彻底稳定。

---

## 阶段五：技能无冷却、手雷无限与原生空投系统（v1.4）

- **精简移除自定义最大血量**：根据实机反馈移除自定义最大血量选项，保持 `ApplyDamage` + `SetHealth01` 双挂钩专职保障无敌模式全路径免疫（覆盖 17 条 Boss/环境/常规伤害通路）。
- **技能无冷却 + 满大招**：反汇编 `ZClassAbilityComponent::ServerCheat_Core (0x5006C90)` 发现内置 `cmd=2` 会遍历 `Slots (+0x1450)` 清零全部 `FullAt` 冷却时间并递增 `Serial` 触发 HUD 刷新，配合 `SetUltimateCharge (0x502ADC0)` 与 GAS CVar `GIgnoreAbilitySystemCooldowns (0x8C6E848)` 实现零冷却无限技能与满大招。
- **手雷无限**：顺着 `ZFireModelComponent::ServerThrowRelease` 定位到挂载在 `ZPlayerState` 下的 `ZArsenalKit`（`+0xD8 Grenades` / `+0xDC MaxGrenades`），直接调用原生 `ZArsenalKit::AddGrenades (0x59A6DD0)` 补满并同步 HUD。
- **直接召唤空投补给**：
  - 反汇编 `ZRunEventSubsystem` 完整还原原生 `ZAirCrate` 生成链路：`UWorld::SpawnActor (0x3A2BA60)` → `ZAirCrate::InitLoot (0x583EEA0)` → `ZAirCrate::ConfigureFall (0x5858A20)` → `AActor::FinishSpawning (0x3466990)`，支持**伞降 2 秒带降落伞音效**或**立即落地**两种模式；
  - 同步还原 `ZSupplyDrop::Init (0x508F700)`，支持直接召唤全部 7 种战地补给掉落物（弹药 / 生命 / 手雷 / 点数 / 双倍 / 核弹 / 物资）。

---

## 阶段六：物理弹道提前量预判 & 125Hz 速度前馈（v1.5）

- **发现核心根因**：高速奔跑敌人（`662.5 cm/s` 及以上）打空并非瞄点不准，而是 `MothBallisticsSubsystem` 使用真实低速物理弹道——在 `0x50BEBD0` 实锤每发子弹有效速度为：
  $$v_0 = \text{MothAmmoDef.MuzzleVelocity} \times \text{FlightScale} \times 100\ \text{cm/s}$$
  实际飞行速度仅 **187–354 m/s**（榴弹 `ZProjectileSpec` 仅 **32 m/s**），叠加空气减速（`VelocityRetainedAt100m`）、`980 cm/s²` 重力下坠与 `50ms` 同步步进窗口（`SyncWindowSeconds`）。
- **完整解法**：
  1. 主线程调用原生 `GetWeaponAmmoDef (0x59A7710)` 自动缓存当前武器精准弹道参数；
  2. `ZEnemy` 零延迟直读 `ZCrowdMovement::Velocity (+0xE0)`，Boss 采用 QPC 平滑差分追踪；
  3. 4 次不动点迭代精确解算拦截点与下坠抬高量，同时驱动 `HookFireOneShot`（同步对齐 `StartLoc = EndLoc`）与 125Hz 速度前馈自瞄，高速移动目标实现稳健命中。

---

## 当前全部 7 组内联挂钩总览（`CL-15448`）

| 序号 | 函数 | RVA | 作用 |
| :--- | :--- | :--- | :--- |
| 1 | `ZCharacter::Tick` | `0x5369480` | 主线程武器/敌人/移动/技能/手雷/弹道缓存与 3 秒清场 |
| 2 | `APlayerController::TickActor` | `0x3CC5330` | 非暂停主线程任务消费（`ESC` 暂停下战地升级与召唤即时生效） |
| 3 | `ZWeaponComponent::FireOneShot` | `0x5A72C50` | 物理弹道提前量静默子弹追踪 |
| 4 | `ZPlayerState::ApplyDamage` | `0x53D8330` | 常规伤害路径无敌拦截 |
| 5 | `ZPlayerState::SetHealth01` | `0x53DB870` | 拦截全部 15 条 Boss/环境直接扣血路径 |
| 6 | `ZCharacterMovementComponent::GetMaxSpeed` | `0x534C660` | 全姿态（走/跑/蹲/飞）真实移速倍率 |
| 7 | `ZEnemyBodyVoxel::ApplyHit` | `0x4144B70` | 真实敌人血量倍率（同步覆盖体素断肢）与一击必杀 |
