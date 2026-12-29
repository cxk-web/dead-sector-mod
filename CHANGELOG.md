# Changelog

所有版本均基于 **DEAD SECTOR Demo (`DeadSectorDemo-Win64-Shipping.exe`)** 实机验证，并保留完整源码演进提交与 Git Tag。

---

## [v1.9.1] - 2026-12-29 — 适配 Steam 圣诞热更 (BuildID `27651381` / `CL-18352`) · 8 组内联挂钩全量重定位
- **全量适配 `DEAD SECTOR Demo` 2026-12-25 Steam 更新（BuildID `27651381` / `CL-18352`，`159,331,328 B`）**：
  - 重定位全部 6 个全局 RVA（`GNamesBlocks 0x90579D0`、`GObjects 0x9125E60`、`GWorld 0x92B3DE8`、`ProcessEvent 0x128DB60`、`CheatShippingFlag 0x9304D20`、`AbilityIgnoreCD 0x92E0470`）与全部 38 个原生函数 RVA；
  - 核对并更新全部 8 组内联挂钩入口字节（`ZCharacterMovementComponent::GetMaxSpeed 0x5635680` 更新为 `stealLen=8` 新栈帧序言、`ZEnemyBodyVoxel::ApplyHit 0x41DD160` 更新 `push r12` 序言，其余 6 组 RVA 重定位且零 RIP 相对寻址）；
  - 同步迁移新增字段引起的类布局偏移：
    - `ZCharacter`（新增 `bIsProne@0x680` 与 `OnRope@0xB28`）：`Camera +0x6A8`、`WeaponComp +0x6C8`、`First/ThirdPersonGun +0x6D8/+0x6E0`、`SoldierBody +0x6F8`、`ShoulderCam +0x1038`；`RevivePlayerMT` 统一收敛至权威 `ZPlayerState::SetHealth01 (0x56AA5E0)`，消除对 `+0x7BC` 侧倾角的误写；
    - `ZCharacterMovementComponent`：`SpeedScale +0x1184`、`StaminaScale +0x1190`；
    - `ZGameState`（新增 `BrokenEdges@0x460`）：`EnemiesLeft +0x470`、`RoundEnemies +0x474`、`bFieldPower +0x649`；
    - `ZWeaponComponent`（新增 `Spade*` 工兵铲字段）：`FireOneShot` 瞄准插值组 `+0x2B0..+0x321`、`RecoilCnt +0x498`、`RuntimeGeneration +0x688`；
    - `ZEnemy`（`size=0xA260`）：`CurHP/MaxHP +0x1280/+0x1284`、镜像血量 `+0x1C38/+0x1C3C`、11 部位变换/坐标 `+0x26B0/+0x26D0`、实时受击盒缓存 `+0x9410`、`LifeState +0x86F0`、`MoveSpeed +0x8C70`。
- **同步合入近期热修加固**：补齐 `ZCheatComponent::CheckBlocked (0x5642060)` 作用域守卫挂钩、扩容 `ZWeaponRuntime` 散布偏移（`+0x3A8/+0x3AC`）与新增场景物资（`ZZombieVend` / `ZAmmoStation` / `ZFieldAmmoCrate` / `ZAmmoCache` / `ZTonicStation` / `ZSupplyDrop`）识别。

## [v1.9.0] - 2026-12-23 — 适配 Steam 更新 (`CL-18352`) · 40 项战地升级 · 柔光深炭新 UI & 开源反馈入口
- **全量适配 `DEAD SECTOR Demo` Steam 更新（`CL-18352` / BuildID `27599904`，`158,457,344 B`）**：
  - 重定位全部全局与原生函数 RVA（`GNamesBlocks 0x8F8C6D0`、`GObjects 0x905AB60`、`GWorld 0x91E8AC8`、`ProcessEvent 0x128BCD0`、`CheatShippingFlag 0x9238478`、`AbilityIgnoreCD 0x9213FC0` 及全部 38 个原生函数）与 7 组内联挂钩序言字节，实机验证 7/7 挂钩全部生效；
  - 同步迁移 `ZCharacter`、`ZPlayerState`、`ZGameState`、`ZPlayerMetaComponent`、全部 8 个 Boss 与 `ZEnemy`（`size=0x9AC0`、`CurHP=+0x1278`、`LifeState=+0x7FE0`、`MoveSpeed=+0x8548`、11 部位骨架步长 `0xF0`）结构偏移；弹道属性适配新路径 `GetWeaponRuntime (0x5E9A070) + 0x398`。
- **新增 7 项 CL-18352 战地升级（总计 33 → 40 项）**：
  - 完整收录并三语汉化 `#39 跳弹 (RICOCHET)`、`#40 撕裂伤口 (OPEN WOUNDS)`、`#41 腐蚀弹药 (CORROSIVE ROUNDS)`、`#42 冻伤 (FROSTBITE)`、`#43 高爆弹 (HIGH EXPLOSIVE)`、`#44 弹药带 (AMMO BELT)`、`#45 幸运一击 (LUCKY STRIKE)`，支持稀疏 ID（`0..45`）叠层读取、单人/全队发放与一键重置；枪械库动态识别扩容至 47 件武器与工具。
- **柔光深炭 · 低饱和冰蓝灰护眼新 UI & 免费开源入口**：
  - 全面告别高饱和紫青霓虹，升级为低眩光石墨深炭面板（`#111318` / `#171A21` / `#1E222B`）+ 克制冰蓝灰点缀（`#5B8DEF` / `#8AB8F8`）与 `1px` 细线边框；
  - 标题栏新增三语「免费开源 · 严禁倒卖」胶囊、矢量 GitHub 仓库图标与「反馈 Bug」直达 GitHub Issues 入口。

## [v1.8.2] - 2026-12-23 — 全量代码体检与稳定性 / 并发 / 交互修复 (`CL-16282`)
- **线程安全与安全卸载加固**：
  - 为 `g_toastMsg` / `g_toastUntil` 增加 `g_toastMtx` 互斥保护，彻底消除跨线程 Toast 读写引发的 UAF 崩溃风险；
  - 为 `SeqCam` 补齐 `std::atomic_thread_fence(release/acquire)` 内存栅栏，并将 `g_bw`、`g_bh`、`g_menuOpen`、`g_activeBookmark` 改为 `std::atomic`；
  - 为全部 7 组内联挂钩增加 `inFlight` 原子引用计数与 `WaitInlineHookIdle()` 排空等待，`END` 卸载还原等待上限扩至 1 秒，确保在途调用全部退出后再释放代码页；`AllocNearCave` 搜索范围扩至 ±1.5GB。
- **武器、移动、弹道与联机修复**：
  - `ApplyWeaponTuningMT` 全量还原 `g_wepBase` / `g_ammoBase`，换枪/丢枪下一帧即自动还原旧武器基线；
  - 检测切图与角色重生自动清空全部跨局缓存与基线状态；第三人称关闭/卸载时精确还原原始 `FieldOfView` 与相机相对偏移；
  - 子弹追踪在第三人称下按枪口原点 `orig` 重算弹道提前量；修复客机模式下 `ScanWorldActors` 误将 `i == 0` 房主标为本机玩家，并移除 `ZAirCrate` 跨类错位读取；房主防飞天计数改为单玩家 1 秒事件节流并清理离场缓存。
- **配置、菜单交互与启动器加固**：
  - 完善配置读写校验、原子保存备份（兼容旧版缺键配置轮转 `.bak`）并新增 `tests/config_read.cpp` 回归测试，清理未接线死配置项并扩大行缓冲至 1024 字节；
  - 拖拽首帧改用独立离屏菜单画布捕获缓存，消除 ESP 像素渗入与边缘裁剪残缺；修复 `DestroySurface` 位图解绑、移除 `g_rows` 悬空栈指针、支持点击空白失焦提交数值框、全局热键按 VK 去重采样以及元素概率滑块精确 `0%`；
  - 启动器 `InjectDll` 严格校验超时避免释放远端仍在读取的路径内存，并增加模块快照兜底校验 64 位 `HMODULE`；`ExtractPayload` 运行期拼接标记避免 stub 自匹配，启动时自动清理未占用的旧临时文件；同步更新 `tools/inspect_live.py`（CL-16282）与 `tools/snapshot.py` 清单。

## [v1.8.1] - 2026-12-13 — 菜单拖动零卡顿优化 (`CL-16282`)
- **菜单拖动离屏像素缓存直拷**：拖动标题栏时自动捕获已渲染的 `1040×900` 暗色玻璃面板像素缓存并按新坐标直接像素块拷贝（< 0.3 ms），避免每帧全量 GDI+ 抗锯齿重绘，彻底消除拖动卡顿。
- **渲染与 DWM 节流优化**：消除每帧同步 `SetWindowPos(HWND_TOPMOST)`（仅窗口移动/缩放或每 2 秒刷新），用 `memset` 替代 `Gdiplus::Clear`，并仅在鼠标坐标实际变化时以 8 ms（~120 Hz）节奏刷新拖动帧。

## [v1.8.0] - 2026-12-13 — 全队联机增益 · 队友精准支援 · 房主房间守护 (`CL-16282`)
- **新增「联机整活 → 房主守护」二级子页（零新增内联挂钩，全量 `END` 无损还原）**：
  - **全队持续增益（房主权威）**：
    - **全队无敌（`coopAllGod`）**：复用 `ZPlayerState::ApplyDamage (0x54C5430)` 与 `SetHealth01 (0x54C7890)` 双挂钩，房主端自动拦截房间内全部 `Role == 3` 玩家受击与掉血；
    - **全队倒地自动急救守护（`coopAutoRevive`）**：主线程自动拉起任何倒地或濒死队友并回满生命；
    - **全队无限弹药与手雷（`coopAllInfAmmo`）**：主线程定时为全队补满枪械弹匣/备弹并调用 `GetOrCreateArsenalKit + AddGrenades` 补满手雷。
  - **全队配发神装与战地升级**：
    - 接入实锤原生 **`ZWeaponComponent::GiveWeapon (0x5C44E50)`**，支持从「枪械库」或「房主守护」页直接向**选中队友或全队**配发任意枪械（并在「枪械库」详情卡新增「向全队发放此枪械」快捷按钮）；
    - 自动定位队友专属 `ZPlayerMetaComponent`（按 `Outer == PlayerState` 缓存），支持一键向**选中队友或全队**发放当前选中的战地升级。
  - **房主防外挂与防炸房守护**：
    - **防客机飞天 / 异常高速（`hostAntiFly`）**：监控非本机客机 `MovementMode (+0x241)` 与水平速度，发现异常 `MOVE_Flying (5)` 或超速（`> 2200 cm/s`）时强制调用 `SetMovementMode(Walking)` 并拉回最近合法地面坐标（不影响房主自身飞行）；
    - **防异常刷怪炸房（`hostAntiCrash` + `hostMaxEnemies` 可调 `40~250`）**：存活普通敌人超出安全上限时自动调用 `ZEnemy::ForcedDeath` 熔断清理最远超额怪（保留全部 Boss），面板实时统计拦截/熔断次数。
- **升级「联机整活 → 玩家列表」交互支援与房主管控面板**：
  - 选中队友新增：**补满弹药与手雷**、**发放选定枪械**、**冻结 / 解冻该玩家**（坐标锚定 + 临时清零移速，列表中实时显示 `[冻结]` 徽章，支持一键全解冻与 `END` 自动还原）以及**踢出该玩家（Kick）**（通过实锤 `APlayerController::GetNetConnection (VTable +0x570)` + 引擎安全断连封装 `0x3834B40 → UNetConnection::Close (0x3B25940)` 干净踢出远程客机，双保险防踢本机）；
  - 全队一键操作新增：**全队满血复活**、**全队补满弹药与手雷**、**全队 +10,000 点数**与**全队拉至身边**。

## [v1.7.1] - 2026-12-13 — 修复活体穿甲、弹丸倍率上限 20x 与死寂时刻后世界速度失效 (`CL-16282`)
- **修复「超级穿透」无效**：反汇编实锤 `ZWeaponDef::PierceTier (+0x68)` 在引擎中被限幅至 `3` 且仅用于掩体/装甲，而**活体连续穿透数**由 `0x5B46525` 从 **`ZWeaponDef + 0x1E0`（`LivingPierce`）** + `ModStats[7]` 读取（引擎上限 `8` 名敌人）。现同步覆写 `LivingPierce (+0x1E0)`、`PierceTier (+0x68)`、`MuzzleEnergyJ (+0x6C)` 与 `MothAmmoDef::PenetrationBudget (+0x50)` / `MaxHops (+0x5C)`，活体连穿与掩体穿透双双真实生效且支持无损还原。
- **单发弹丸倍率上限提升至 `20x`**：滑块与配置上限由 `8x` 放宽至 **`20x`**，单发总弹丸封顶对齐引擎射线硬上限 **`62` 发**（实锤于 `0x516F0A3`）。
- **修复死寂时刻（Dead Time）触发后世界速度失效**：在 `ApplyTimeDilationMT` 中每帧直读 `AWorldSettings::TimeDilation (+0x400)`，当死寂时刻等游戏事件将其写回 `1.0f` 时立即自动重施用户设定的世界流速。

## [v1.7.0] - 2026-12-13 — 武器深度改装 · 枪匠与槽位扩容 · 战地升级重置 (`CL-16282`)
- **新增「武器装备 → 深度改装」二级子页（零新增内联挂钩，全量基线跟踪与 `END` 无损还原）**：
  - **武器强制附魔元素（`ZWeaponDef::Element +0xB8` & `ElementPower +0xC0`）**：支持为任意枪械自由指定 **火焰 / 冰霜 / 电击 / 酸蚀**（`EZElementTag` 实测枚举 `0..4`），默认自动补足触发率并提供 `1x ~ 10x` 元素威力倍率；
  - **全自动火控改造（`bAutomatic +0x88` & `FireModes +0x90`）**：半自动、手枪、狙击与三连发武器一键改全自动连发（覆写 `ZFireModeSpec::Mode = Auto (2)` 并清空连发间隔）；
  - **超级穿甲 · 弹丸倍增 · 无距离衰减**：直写 `PierceTier (+0x68)`、`Pellets (+0x7C, 上限 32)`、`RangeM / FalloffStartM / FalloffMinScale (+0xA4/+0xA8/+0xAC)` 并同步扩容 `MothAmmoDef::PenetrationBudget (+0x50)` 与 `MaxHops (+0x5C)`；
  - **即时高速弹道 / 零下坠**：支持实弹枪 `MothAmmoDef`（初速倍率 `1x~8x`、100% 速度保留、扩展同步窗口）与抛射榴弹 `ZProjectileSpec`（高速直飞、重力清零），同时自动刷新自瞄/子追弹道缓存确保提前量持续精准；
  - **武器槽位扩容与快捷切换**：突破 `ZWeaponComponent::MaxCarry (+0xE0)` 携枪上限至最多 **8 槽**，右栏实时展示随身武器栏与 Mark 等级，点击即通过原生 `ZWeaponComponent::ServerSelect (VTable +0x518)` 秒切；
  - **枪匠工作台强化 & 免费购枪**：支持直写 `ZWeaponComponent::Builds (+0x110)` 将当前武器或全部随身武器一键升级至满级 **`Mark V`**、调用原生 `ZGunsmithComponent::ClientOpen (VTable +0x4F8)` **远程呼出枪匠工作台界面**，以及可逆式「免费购枪 / 零价墙购」。
- **战地升级进阶管理**：
  - 「战地升级」页升级为 **`+1 层 / +5 层 / +10 层`** 一行三键快捷叠加；
  - 新增 **「清空 / 重置全部局内战地升级」**：清零 `UpgradeStacks (+0x5B0)`、`PickedHistory (+0x650)` 与 `TotalPicked (+0x1C0)`，并调用原生 **`ZPlayerMetaComponent::RebuildModStats (0x593C4C0)`** + **`RefreshAndRep (0x59329B0)`** 精准重算属性（保留职业被动与局外永久解锁）。

## [v1.6.0] - 2026-12-12 — 战术视觉增强 · 传送书签 · 吸怪时间缩放 · 队友支援面板 (`CL-16282`)
- **战斗视觉与自瞄升级（零新增内联挂钩）**：
  - **真可见性检测（`AController::LineOfSightTo` VTable `+0x7C0`）**：游戏主线程节流调用原生视线射线，敌人 ESP 墙后自动切换遮挡色，自瞄与子弹追踪新增「仅锁可见目标」独立开关；
  - **11 部位骨架与弱点环**：基于 `CL-16282` 实测 `EZBodyPart` 枚举（`Torso / Head / ArmL&R / ForearmL&R / ThighL&R / ShinL&R / Pelvis`）实时绘制全身骨骼与头部弱点环，自动过滤 `> 140cm` 断肢防止拉线；
  - **新增「战术 HUD」二级子页**：提供独立**屏幕外敌人方向预警箭头**（可调箭环半径，Boss 金色 / `12m` 内近距敌人红色提示）、**自定义战术准星**（锁敌变色）、**锁定目标信息条 + 弹道提前点菱形标记**，以及房主/客机通用的**独立队友 ESP 透视**（含方框、血条、距离与倒地求救红色高亮）；
  - **自瞄 / 子追 4 档目标优先级**：在「准星 / 距离」基础上新增 **「Boss 优先」** 与 **「残血优先」**；
  - **19 色分页取色器**：新增骨架、屏外预警箭、战术准星、队友与倒地求救 5 项自定义颜色，颜色列表自动 2 页分页。
- **位移、传送与世界交互**：
  - **超级跳 · 低重力 · 无限冲刺耐力**：接入 `JumpZVelocity (+0x1B8)`、`GravityScale (+0x1B0)` 与 `ZCharacterMovementComponent` 实时冲刺耐力（`+0xFE0 / +0x1015 / +0x1018 / +0x1128`），清除力竭锁定并支持重置/`END` 卸载无损还原；
  - **新增「传送与书签」二级子页**：基于原生 `AActor::TeleportTo (VTable +0x5F8)` 与 `UKismetSystemLibrary::LineTraceSingle (0x39FF5E0)`，支持一键传送至最近的枪匠工作台 / 未搜刮暗格 / 空投箱 / 黑市 / 发电机、**准星瞬移闪现 (Blink)**（自动沿撞击法线回退防卡墙）以及 **4 槽位自定义坐标书签**；
  - **吸怪聚怪（Vacuum）**：在「敌人属性」右栏新增可调距离螺旋聚怪（可选含 Boss），防止堆叠卡物理；
  - **世界时间缩放 & 战地补给磁吸**：接入原生 `UWorld::GetWorldSettings (0x4005020)` + `AWorldSettings::SetTimeDilation (VTable +0x7A0)` 实现 `0.15x ~ 3.00x` 子弹时间/加速，并支持自动将场上 `ZSupplyDrop` 吸至脚下拾取；
  - **新增 4 组全局自定义快捷键**：准星瞬移、吸怪开关、时间缩放开关、当前书签回传均支持菜单关闭状态下随时触发。
- **联机队友支援面板**：
  - 升级「联机整活 → 玩家列表」为双栏交互面板，直读 `APlayerState::PawnPrivate (+0x340)` 实时坐标与距离，房主可对选中队友一键执行**远程满血复活**、**赠送 +10,000 点数**、**传送至队友身边**、**拉队友到前方**及**一键拉全部队友到身边**。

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
