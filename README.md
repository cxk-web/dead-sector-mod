# DeadSectorMod (UE5)

专为 **DEAD SECTOR Demo**（Unreal Engine 5, `DeadSectorDemo-Win64-Shipping.exe`, `CL-16014`）开发的轻量级原生 C++17 模组与叠加层工具，提供独立三套 ESP、物理弹道提前量预判自瞄/子弹追踪、战地升级、全枪械库、技能无冷却、手雷无限与空投补给召唤等功能。

> 最新成品单文件启动器可在右侧 **Releases** 下载（内置自释放与热重载机制，无需重启游戏即可覆盖更新）。

---

## 核心功能一览

### 1. 三套完全独立的 ESP 透视系统（互不干扰）
- **敌人 ESP**：2D 方框、实时 3D OBB 方框、头部标记、名称/血量/血条/距离、顶部射线与灵动岛剩余敌人数；
  - **短腿 / 断肢自适应**：直读 `ZEnemy` 实时 11 部件坐标（`Part[1]` 头部 / `Part[0]` 胸腔 / `Part[10]` 骨盆）与 `ZHitBoxComponent` 缩放 OBB，敌人腿部被打断降至 `72cm` 爬行时，方框与头部圆点同步压低；
  - **全系 Boss 精准绘制**：合并 8 类 Boss（`ZAmalgam`、`ZMeatWagon`、`ZCentipede`、`ZTurncoat`、`ZMuster`、`ZMesterStoor`、`ZRudolpha`、`ZBloodSeed`）自身视觉组件（`DmcRefs` / `WormCaps` / `Isms` / `Segments`）世界空间包围盒，自动剔除远端分离肢体与死尸。
- **枪械 ESP**：绘制场景全部拿枪点位（墙上购枪 `ZWallBuy`、地面掉枪 `ZGunDrop`、补给箱 `ZSupplyCrate`、黑市 `ZBlackMarket`），支持按 9 种枪械大类独立勾选过滤。
- **道具 ESP**：独立绘制枪匠工作台（`ZGunsmithBench`）、暗格战利品（`ZLootCache`，支持仅显示未搜刮 / 仅显示墙面暗格）、发电机（`ZGenerator`）与空投补给箱（`ZAirCrate`）。
- **内置无焦点 HSV 取色器**：所有 14 项 ESP 颜色可实时拖拽调整。

### 2. 物理弹道预判自瞄 & 静默子弹追踪（v1.5 升级）
- **真实弹道拦截解算**：游戏使用 `MothBallisticsSubsystem` 真实物理弹道，模组实时调用原生 `GetWeaponAmmoDef` 读取当前武器真实弹速（`MuzzleVelocity * FlightScale * 100 cm/s`）、空气减速（`VelocityRetainedAt100m`）、同步窗口（`SyncWindowSeconds`）与重力下坠（`980 cm/s²`），同时适配抛射类榴弹（`ZProjectileSpec`）与光束武器。
- **实时 3D 敌人速度**：`ZEnemy` 直读零延迟 `ZCrowdMovement::Velocity`，Boss 自动启用高精度 QPC 平滑差分速度追踪。
- **静默子弹追踪（`ZWeaponComponent::FireOneShot` 挂钩）**：发射前静默对齐 `StartLoc`/`StartQuat`/`EndQuat` 至 4 次迭代解算的拦截点并临时清零散布，不晃动视角。
- **125Hz 速度前馈自瞄**：加入屏幕空间目标速度前馈与阻尼跟踪，高速冲刺敌人与猎犬顺滑贴头且无抖动。

### 3. 武器装备 & 战地升级
- **武器调校**：无限弹夹、无限备弹、无限手雷、无后坐力、无扩散、伤害倍率、射速倍率、换弹倍率、元素触发概率覆写、一键补弹快捷键。
- **战地升级（33 项）**：分类筛选 + 两步防误触预览，通过原生 `ZPlayerMetaComponent::ServerPickDraft_Core` 真实生效；借助非暂停 `APlayerController::TickActor` 挂钩，即使按 `ESC` 暂停时也能 0 延迟执行并刷新 UI。
- **全枪械库（45 把 `ZWeaponDef`）**：按 9 类筛选预览并直接发放装备。

### 4. 敌人管理、玩家生存与空投召唤
- **敌人控制**：真实血量倍率（挂钩 `ZEnemyBodyVoxel::ApplyHit` 同步缩放总血量、11 部位血量与体素断肢雕刻）、一击必杀、移速倍率、可逆定身、直接扫描 `PersistentLevel->Actors` 的每 3 秒自动清场、11 项官方 Boss/精英召唤。
- **玩家与技能**：全路径无敌模式（`ApplyDamage` + `SetHealth01` 双挂钩拦截全部 17 条伤害路径）、**技能无冷却 + 大招满充能**（`ZClassAbilityComponent` + GAS `GIgnoreAbilitySystemCooldowns`）、**无限手雷**（`ZArsenalKit::AddGrenades`）、移速倍率（`GetMaxSpeed` 挂钩）、可逆无限点数、飞天模式（原生 `SetMovementMode` 3D 飞行）、无崩溃穿墙（原生 `SetActorEnableCollision`）、第三人称过肩视角。
- **空投召唤**：支持原生召唤**空投补给箱（`ZAirCrate`，伞降 2 秒或立即落地）**以及全部 **7 种战地补给掉落（`ZSupplyDrop`：弹药 / 生命 / 手雷 / 点数 / 双倍点数 / 核弹清屏 / 物资补给）**。

---

## 操作说明
- **`INSERT`**：显示 / 隐藏菜单（纯鼠标点选，支持简中 / 繁中 / English 三语切换与顶栏拖拽）
- **`END`**：安全卸载模组（自动还原所有武器/敌人/移动修改并拆除全部 7 组内联挂钩，不崩游戏）
- **配置保存**：支持保存/读取/重置/删除本地 `config.ini`

---

## 目录结构

```text
├── src/
│   ├── ue5/
│   │   ├── deadsector_offsets.h   # CL-16014 实测 RVA / 字段偏移 / VTable 偏移
│   │   └── ue5_core.h             # SEH 安全读写、GObjects/FName 反射、W2S 投影与内联挂钩
│   ├── mod/
│   │   ├── config.h               # 配置结构与 INI 持久化
│   │   ├── i18n_deadsector.h      # 三语表、33 项战地升级与 9 类枪械映射
│   │   ├── scanner.h              # 世界扫描、短腿/Boss 实时包围盒与速度追踪
│   │   ├── game_actions.h         # 主线程任务队列、7 组 UE5 挂钩、技能/手雷/空投原生调用
│   │   ├── combat_assist.h        # 4 次迭代物理弹道拦截、静默子追与 125Hz 前馈自瞄
│   │   ├── ui_widgets.h           # 深色玻璃态 GDI+ 无焦点控件与 HSV 取色器
│   │   ├── menu_pages.h           # 16 个二级菜单页面渲染
│   │   └── mod.cpp                # 叠加层窗口、热键与生命周期管理
│   └── launcher/
│       └── launcher.cpp           # 单文件自释放注入器（支持热重载自动卸载旧版）
├── tools/
│   ├── pack.py                    # 将 DLL 打包进单文件 EXE 启动器
│   └── snapshot.py                # 源码/产物快照与回滚脚本
├── docs/
│   └── DEVLOG.md                  # 完整逆向分析与 v1.0 → v1.5 演进开发日志
└── CHANGELOG.md                   # 各版本详细更新日志
```

---

## 本地编译与打包

需要 **MinGW-w64 (`g++` C++17)** 与 **Python 3**：

```powershell
# 1. 编译核心模组 DLL（零警告）
g++ -std=c++17 -O2 -Wall -Wextra -shared -o build\DeadSectorMod.dll src\mod\mod.cpp `
  -lgdiplus -lgdi32 -luser32 -lole32 -lpsapi -static-libgcc -static-libstdc++ `
  "-Wl,-Bstatic" -lwinpthread "-Wl,-Bdynamic"

# 2. 编译启动器存根并打包单文件 EXE
g++ -std=c++17 -O2 -Wall -Wextra -o build\launcher_stub.exe src\launcher\launcher.cpp `
  -static-libgcc -static-libstdc++
python tools\pack.py
```

输出产物位于 `dist\DeadSectorMod.exe`。详细开发历程与逆向笔记见 [docs/DEVLOG.md](docs/DEVLOG.md) 与 [CHANGELOG.md](CHANGELOG.md)。
