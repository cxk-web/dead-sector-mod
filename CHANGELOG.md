# Changelog

所有版本均基于 **DEAD SECTOR Demo (`DeadSectorDemo-Win64-Shipping.exe`)** 实机验证，并保留完整源码演进提交与 Git Tag。

---

## [v1.5.5] - 2026-12-12 — 适配 Steam 更新 (`CL-16282` / BuildID `27313529`)
- **全量 RVA 与内联挂钩入口重定位**：针对 `DEAD SECTOR Demo` Steam 更新 `++Milo+milo_main-CL-16282`（BuildID `27313529`，`155,212,288 B`），实机反射 + 反汇编重定位全部 6 项全局 RVA（`GNamesBlocks 0x8C8C2D0`、`GObjects 0x8D5A720`、`GWorld 0x8EE8208`、`ProcessEvent 0x12A4D60`、`CheatShippingFlag 0x8F2FBC4`、`GIgnoreAbilitySystemCooldowns 0x8F12870`）及全部 34 项原生函数 RVA。
- **挂钩序言与补给召唤适配**：
  - 同步更新 `APlayerController::TickActor`（`0x3D37D10`）入口前导字节校验（`40 57 48 81 EC F0 00 00 00`，9 字节无 RIP 相对指令），其余 6 组内联挂钩前导字节逐字节校验通过；
  - 适配 `ZSupplyDrop::Init` 内联变更：先写入 `KindNet (+0x2D8)` 再调用 `ZSupplyDrop::ApplyKind (0x5119E30)`，与游戏原生召唤链路保持 100% 一致。
- **结构体偏移全量适配（基于活体反射逐类审计）**：
  - **`ZShopProp` 派生链整体后移 `+0x28`**：更新 `ZWallBuy::Def (0x0310)`、`ZGunDrop::Def / bTaken (0x0308 / 0x0320)`、`ZSupplyCrate::Opens (0x030C)`、`ZLootCache::bWallCache / bLooted (0x0308 / 0x0310)`、`ZAirCrate::bPresent (0x03F8)`；
  - **`ZEnemy`（`0x9280 → 0x9290`, `+0x10`）**：更新 `LifeState (0x7A50)`、`MoveSpeed (0x7ED8)`、`HitCacheBase (0x8670)`（`CurHP/MaxHP` 与 `PartsTransBase` 经构造函数反汇编核实保持不变）；
  - **4 类 Boss 后移 `+0x08`**：更新 `ZAmalgam`（`0x360/0x388/0x3E4/0x420`）、`ZCentipede`（`0x350/0x450/0x3FA`）、`ZRudolpha`（`0x360/0x388/0x3A1/0x3A3`）与 `ZMesterStoor`（`0x488/0x4A8`）；
  - **`ZGameState`**：更新 `bFieldPower (0x05A5)`（受新增 `BossElements` 字段后移 `+0x10`）。

## [v1.5.4] - 2026-12-09 — 适配 Steam 大更新 (`CL-16014` / Build `16026`)
- **全量 RVA 与内联挂钩入口重定位**：针对 `DEAD SECTOR Demo` Steam 大更新 `++Milo+milo_main-CL-16014`（Build `16026`，`154,515,456 B`，较 `CL-15669` 增长 `+1,551,872 B`），重定位全部 6 项全局 RVA（`GNamesBlocks 0x8BE98D0`、`GObjects 0x8CB7D20`、`GWorld 0x8E455E8`、`ProcessEvent 0x12A1740`、`CheatShippingFlag 0x8E8CA84`、`GIgnoreAbilitySystemCooldowns 0x8E6FC20`）及全部 34 项原生函数 RVA。
- **适配 3 组挂钩前导指令变更**：同步更新 `ZCharacter::Tick`（新增 `push rdi`，`stealLen 9 → 10`）、`ZWeaponComponent::FireOneShot`（寄存器保存变更，`stealLen 7 → 8`）与 `ZEnemyBodyVoxel::ApplyHit`（`push rbx → push rsi`）的入口前导字节校验。
- **结构体偏移全量适配（7 类尺寸变动）**：
  - **`ZEnemy`（`0x8DB0 → 0x9280`, `+0x4D0`）**：更新 `DeathMode (0x4D0)`、`Capsule (0x580)`、`PoseMesh (0x588)`、`CrowdMove (0x590)`、`HitBox (0x5A8)`、`CurHP/MaxHP (0x11B8/0x11BC)`、`CurHPMirror/MaxHPMirror (0x1A38/0x1A3C)`、`PartsTransBase/PartsBase (0x2360/0x2380)`、`LifeState (0x7A40)`、`MoveSpeed (0x7EC8)` 与 `HitCacheBase (0x8660)`；
  - **`ZWeaponDef`（`0x0298 → 0x02A0`, `+0x08`）**：适配新增 `ProfileId (+0x74)` 与 `DeadTimeCycleScale (+0x84)` 导致的 `Damage (0x78)`、`Rpm (0x80)`、`ElementChance (0xBC)`、`Projectile (0xC4/0xC8)`、`Spread/Ads/Recoil (0x1B8/0x1BC/0x1C0)`、`Mag/Reserve/Reload (0x1E8/0x1EC/0x1F0)`、`Price (0x1FC)` 与 `bTool (0x218)` 后移（兼容全部 45 把武器）；
  - **`ZPlayerMetaComponent`（`0x0760 → 0x0770`, `+0x10`）**：更新 `ModStats (0x478)`、`UpgradeStacks (0x5B0)`、`PickedHistory (0x650)`；
  - **`ZCharacter`（`0x0FE0 → 0x1020`, `+0x40`）**与 **`ZGameState`**：更新 `ShoulderCam (0x0F68)` 与 `bFieldPower (0x0595)`。

## [v1.5.3] - 2026-12-08 — 修复 ESP / 自瞄相机缓存偏移 (`CL-15669` / `kCamCachePOV 0x1580`)
- **修复全部 ESP 绘制异常**：实机排查定位 `APlayerCameraManager` 随 `AActor` 派生链增长 `+0x10`，导致 `CameraCachePrivate.POV` 由 `0x1570` 后移至 **`0x1580`**（旧偏移读出移位坐标与 `FOV = NaN`，导致敌人/枪械/道具 ESP 与自瞄屏幕投影整体异常）。
- **全量实机核验**：已针对运行中的 `CL-15669` 实机进程逐项核验 `UWorld`、`AGameState`、`APlayerController`、`APlayerCameraManager`、`ZCharacter`、`ZPlayerState`、`ZEnemy` 及枪械/道具 Actor 偏移，修正 `kCamCachePOV = 0x1580` 后实机热重载通过。

## [v1.5.2] - 2026-12-07 — 适配 Steam 更新 `CL-15669`
- **全量 RVA 与内联挂钩重定位**：针对 `DEAD SECTOR Demo` Steam 更新 `++Milo+milo_main-CL-15669`（`152,963,584 B`，较 `CL-15522` 增加 `+15,872 B`），静态核验并重定位全部 6 项全局 RVA（`GNamesBlocks 0x8A7E450`、`GObjects 0x8B4C8A0`、`GWorld 0x8CDA128`、`ProcessEvent 0x129A3B0`、`CheatShippingFlag 0x8D20D44`、`GIgnoreAbilitySystemCooldowns 0x8D046E0`）及全部 34 项原生函数 RVA。
- **挂钩入口与结构体零变更核验**：
  - 全部 7 组内联挂钩（`ZCharTick`、`PCTickActor`、`FireOneShot`、`PSApplyDamage`、`PSSetHealth01`、`MoveGetMaxSpeed`、`BodyApplyHit`）入口前导字节与 `stealLen` 逐字节校验通过，无 RIP-relative 冲突；
  - 通过 UE5 `FClassParams`/`FPropertyParams` 反射表与反汇编逐项比对全部 38 个核心类（含 `AActor`、`ZCharacter`、`ZPlayerState`、`ZGameState`、`ZEnemy (0x8DB0)`、8 类 Boss、`ZWeaponDef`、`ZAirCrate`、`ZArsenalKit`、`ZClassAbilityComponent` 等）与 4 项 VTable 字节偏移（`0x358 / 0x650 / 0x768 / 0x778`），确认本版无结构体布局变动。

## [v1.5.1] - 2026-12-06 — 适配 Steam 更新 `CL-15522`
- **全量 RVA 与内联挂钩重定位**：针对 `DEAD SECTOR Demo` Steam 更新 `++Milo+milo_main-CL-15522`（`152,947,712 B`），重定位 `GNames`（`0x8A7A3D0`）、`GObjects`（`0x8B48820`）、`GWorld`（`0x8CD60A8`）、`ProcessEvent`（`0x129A3B0`）、`CheatShippingFlag`（`0x8D1CCC4`）、`GIgnoreAbilitySystemCooldowns`（`0x8D00660`）及全部 34 项原生函数 RVA，7 组内联挂钩入口字节与 `stealLen` 校验全部通过。
- **结构体偏移全量适配**：
  - 适配 `AActor` 在 `+0x1C0` 后增长 `+0x10` 导致的全部派生类偏移后移（`APlayerController`、`APawn`、`ZCharacter`、`ZPlayerState`、`ZGameState`、`ZEnemy (0x8DB0)`、8 类 Boss、`ZWallBuy`、`ZGunDrop`、`ZSupplyCrate`、`ZBlackMarket`、`ZLootCache`、`ZAirCrate`）；
  - 适配 `ZWeaponDef` 新增 `DeadTimeReloadScale (+0x1F0)` 导致的 `Price (+0x1F4)` 与 `bTool (+0x210)` 后移，同步上调 `CanRead` 边界校验长度；
  - 将 `ZAirCrate` 召唤前初始化字段收口为命名偏移常量 `kAirCrateSiteIdx (0x2C8)` 与 `kAirCrateSiteSub (0x2CC)`。

## [v1.5] - 2026-12-06 — 物理弹道提前量预判 & 125Hz 高速追踪
- **物理弹道拦截解算（`PredictInterceptPoint`）**：实锤 `MothBallisticsSubsystem` 真实飞行速度（`MuzzleVelocity * FlightScale * 100 cm/s`）、空气阻力（`VelocityRetainedAt100m`）、同步窗口（`SyncWindowSeconds`）与重力下坠（`980 cm/s²`）；直调原生 `GetWeaponAmmoDef (0x59A7710)` 自动匹配当前武器，并支持抛射武器（`ZProjectileSpec`）与光束武器。
- **全目标 3D 实时速度**：`ZEnemy` 直读 `ZCrowdMovement::Velocity (+0xE0)`，Boss 与特殊单位自动启用 QPC 平滑差分速度追踪。
- **静默子弹追踪升级**：在 `HookFireOneShot` 中接入 4 次迭代拦截点并同步对齐 `StartLoc = EndLoc`，彻底解决玩家移动或敌人高速奔跑时落空的问题。
- **125Hz 速度前馈自瞄**：加入屏幕空间目标速度前馈（Velocity Feedforward），取消 14px 增益塌陷并将追踪刷新率从 60Hz 提升至 125Hz，高速目标顺滑贴头且无抖动。
- **UI 新增**：自瞄与子追页面均新增「弹道提前量预判（含下坠补偿）」开关（默认开启）与「提前量倍率（`0.00x ~ 2.00x`）」滑块。

## [v1.4] - 2026-12-06 — 技能无冷却、手雷无限与原生空投召唤
- **移除自定义最大血量**：按实测反馈精简移除 `useCustomMaxHp` / `customMaxHp`，保留 `ApplyDamage` + `SetHealth01` 双挂钩服务于全路径无敌模式。
- **新增技能无冷却 + 大招满充能**：联动 GAS 全局 `GIgnoreAbilitySystemCooldowns (0x8C6E848)`、原生 `ZClassAbilityComponent::ServerCheat_Core (0x5006C90, cmd=2)` 清零全部技能槽冷却，并调用 `SetUltimateCharge (0x502ADC0)` 维持大招 100% 充能。
- **新增手雷无限**：定位 `ZPlayerState` 下的 `ZArsenalKit`（`+0xD8 Grenades` / `+0xDC MaxGrenades`），自动调用原生 `ZArsenalKit::AddGrenades (0x59A6DD0)` 补满并同步 HUD。
- **新增原生空投召唤**：支持在前方召唤真实可开启的**空投补给箱（`ZAirCrate`，伞降 2 秒或立即落地）**以及全部 **7 种战地补给掉落（`ZSupplyDrop`：弹药 / 生命 / 手雷 / 点数 / 双倍 / 核弹 / 物资）**。

## [v1.3] - 2026-12-06 — 全系 Boss 视觉组件包围盒 & 稳定自动清场
- **全系 Boss 精准绘制**：补齐 8 类 Boss 的视觉组件数组偏移（`DmcRefs` / `WormCaps` / `Isms` / `Segments`）与 `USceneComponent::Bounds (+0x118)`，实时合并世界空间包围盒并过滤 `> 450cm` 远端分离肢体，修复 `ZMuster`、`ZTurncoat`、`ZCentipede`、`ZRudolpha`、`ZMesterStoor` 等 Boss 框体过小或缺失问题。
- **修复「自动清场（每 3 秒）」仅生效一次**：改为主线程直接扫描 `PersistentLevel->Actors`，兼容入场态 `LifeState == 2`（先切至 `0` 再调用 `ForcedDeath`），不再写脏对象池标记，移除快照对旧 `ForcedDeath` 字段的误滤。
- **直读本机 `PlayerState`**：改由 `APawn::PlayerState (+0x2D8)` 与 `AController::PlayerState (+0x2C0)` 直接获取，消除依赖 `GameState` 同步的空窗期；数值框改为逐键生效且按 `ESC` 自动提交。

## [v1.2] - 2026-12-06 — 纯鼠标菜单、ESC 暂停即时升级与真实体素血量倍率
- **取消键盘按键选择**：移除 `TAB/方向键/Space/Enter` 菜单导航与行高亮，改为纯鼠标交互（保留 `INSERT`/`END`/自定义全局快捷键）。
- **新增 `APlayerController::TickActor (0x3CC5330)` 挂钩**：该 Tick 在 `ESC` 暂停时仍照常运行，实现暂停菜单下点击战地升级 0 延迟生效并即时刷新叠层 UI。
- **聚合物等 Boss 框体修正**：接入 Boss 专属 `BodyBox`、`bDead` 死尸过滤与 `Hp255` 血条，兜底 `GetActorBounds` 关闭 `bIncludeChild` 并限幅。
- **新增 `ZEnemyBodyVoxel::ApplyHit (0x4144B70)` 挂钩**：配逐怪小数累加器精确缩放每次命中的 `HitDesc.Power`，让敌人血量倍率同步作用于总血量、11 部位血量与体素断肢雕刻，体感与 ESP 显示严格 1:1 对齐。

## [v1.1] - 2026-12-06 — 12 项实机体验问题全面重构
- 修正 `EZBodyPart` 枚举顺序（`0=Torso, 1=Head, 10=Pelvis`），解决头部偏移及短腿瞄点错位；
- 重写阻尼自瞄（小数累加器 + 步长限幅），彻底消除高强度抖动；
- 新增 `ZWeaponComponent::FireOneShot (0x5A72C50)` 静默子弹追踪挂钩；
- 叠加 `ComponentToWorld.Scale3D` 修正巨型/缩放精英怪 OBB，并补齐 `ZMeatWagon` / `ZMuster` / `ZBloodSeed`；
- 改用 `ZPlayerMetaComponent::ServerPickDraft_Core (0x57A8880)` 使 33 项战地升级真实触发多播属性生效；
- 敌人召唤补齐全部 11 个官方 `ZCheatComponent::ServerSpawn` Boss/精英 ID；
- 新增 `ZCharacterMovementComponent::GetMaxSpeed (0x534C660)` 挂钩实现真实移速倍率，改用原生 `SetMovementMode` 实现 3D 飞天，改用原生 `AActor::SetActorEnableCollision (0x3477370)` 修复穿墙崩溃；
- 渲染与自瞄前直读实时相机 + 主线程原生 `ProjectWorldToScreen` 纵横比自动校准，消除移动拖影。

## [v1.0.2] - 2026-12-06 — 适配 Steam 更新 `CL-15448`
- 针对游戏 Steam 更新 `CL-15448`（`152,339,968 B`）全面重定位 `GNames`、`GObjects`、`GWorld`、`ProcessEvent` 及全部核心函数 RVA 与结构体偏移。

## [v1.0.1] - 2026-12-06 — 双重挂钩防崩溃加固
- 引入单例互斥锁 + 命名卸载事件（支持热重载自动安全卸载旧版 DLL）；
- 为 `InstallInlineHook` 增加函数入口前导字节校验（Prologue Guard），防止重复挂钩或版本漂移导致崩溃。

## [v1.0] - 2026-12-06 — 初始完整版本
- 搭建独立 C++17 模组框架与深色玻璃态 GDI+ 无焦点叠加层；
- 实现三套独立 ESP（含短腿自适应、9 类枪械过滤、枪匠与暗格过滤）、33 项战地升级、44 把枪械库、自瞄、子追、基础调校、三语切换、内置 HSV 取色器及单文件自释放打包工具链。
