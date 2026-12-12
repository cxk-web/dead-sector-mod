<div align="center">

# 🎯 DeadSectorMod

#### 专为 DEAD SECTOR Demo（UE5）打造的轻量级原生 C++17 单文件修改器与暗色玻璃叠加层

[![Version](https://img.shields.io/badge/Version-v1.5.5-3B82F6?style=for-the-badge)](https://github.com/cxk-web/dead-sector-mod/releases)
[![Engine](https://img.shields.io/badge/Engine-Unreal_Engine_5-8B5CF6?style=for-the-badge)](#)
[![Build](https://img.shields.io/badge/Target-CL--16282-10B981?style=for-the-badge)](./CHANGELOG.md)

![C++17](https://img.shields.io/badge/C%2B%2B17-Native-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Language](https://img.shields.io/badge/UI-简%20|%20繁%20|%20EN-D97706?style=flat-square)
![Delivery](https://img.shields.io/badge/Single--File-Auto_Hot--Reload-10B981?style=flat-square)
![Safe Unload](https://img.shields.io/badge/END_Key-Safe_Unload-EF4444?style=flat-square)

</div>

面向 **DEAD SECTOR Demo**（`DeadSectorDemo-Win64-Shipping.exe`）实机逆向与验证的原生叠加层工具。零第三方注入器依赖，单文件 `.exe` 双击即用，支持游戏运行中热重载覆盖与 `END` 键一键安全还原。

---

## 📋 功能导航

| 模块 | 一句话说明 | 核心亮点 |
|---|---|---|
| 👁️ [**三套独立 ESP 透视**](#-三套独立-esp-透视) | 敌人、枪械、道具三套开关完全独立，互不干扰 | 短腿断肢自适应 · 8 类 Boss 包围盒 · 14 色 HSV 取色器 |
| 🎯 [**物理弹道自瞄 & 静默子追**](#-物理弹道自瞄--静默子追) | 基于游戏原生弹道物理参数做 4 次迭代拦截解算 | 真实弹速/下坠/空气衰减 · 125Hz 速度前馈 · 不晃镜静默命中 |
| 🔫 [**武器 · 33 升级 · 45 枪械库**](#-武器--33-升级--45-枪械库) | 武器数值调校、战地升级直选与全枪械分类发放 | 暂停界面 0 延迟生效 · 两步防误触预览 · 无限手雷/一键补弹 |
| 🛡️ [**生存 · 控敌 · 空投召唤**](#-生存--控敌--空投召唤) | 17 路径全无敌、技能无 CD、敌人管控与原生空投 | 飞天/穿墙/第三人称 · 体素血量缩放 · 空投箱与 7 种补给直召 |

---

## 🚀 快速使用

1. 前往右侧 [**Releases**](https://github.com/cxk-web/dead-sector-mod/releases) 下载最新版单文件 **`DeadSectorMod.exe`**。
2. 先启动游戏 **DEAD SECTOR Demo**，再双击运行 `DeadSectorMod.exe`（自动释放并注入；若已加载旧版，会自动卸载并热重载，无需重启游戏）。
3. 进游戏后使用以下快捷键操作：

| 快捷键 | 作用 | 说明 |
|---|---|---|
| `INSERT` | 显示 / 隐藏菜单 | 纯鼠标点选，支持顶部栏自由拖拽与 `[ 简 \| 繁 \| EN ]` 三语实时切换 |
| `END` | 安全卸载模组 | 自动还原全部武器 / 敌人 / 移动修改并拆除 7 组内联挂钩，不崩游戏 |

> 本地配置保存在 `%LOCALAPPDATA%\DeadSectorMod\config.ini`，菜单内支持一键保存 / 读取 / 重置 / 删除。

---

## ✨ 模块详解

<table>
<tr><td>

### 👁️ 三套独立 ESP 透视

> *"敌人、枪械、道具各走各的开关，不糊屏、不误标，爬行断肢与多段 Boss 一样框得准。"*

- **敌人 ESP**：2D 方框、实时 3D OBB 立体框、头部标记、名称 / 血量 / 血条 / 距离、顶部射线与灵动岛剩余敌人数。
  - **短腿 / 断肢自适应**：直读 `ZEnemy` 实时 11 部件坐标（头部 / 胸腔 / 骨盆）与 `ZHitBoxComponent` 缩放 OBB，敌人腿被打断降至 `72cm` 爬行时，方框与头点同步压低。
  - **8 类 Boss 精准包围盒**：合并 `ZAmalgam`、`ZMeatWagon`、`ZCentipede`、`ZTurncoat`、`ZMuster`、`ZMesterStoor`、`ZRudolpha`、`ZBloodSeed` 的真实视觉组件世界包围盒，自动剔除分离肢体与死尸。
- **枪械 ESP**：标出全部拿枪点位（墙购 `ZWallBuy`、掉枪 `ZGunDrop`、补给箱 `ZSupplyCrate`、黑市 `ZBlackMarket`），支持按 9 种枪械大类独立勾选过滤。
- **道具 ESP**：独立标出枪匠工作台（`ZGunsmithBench`）、暗格战利品（`ZLootCache`，可筛选仅未搜刮 / 仅墙面暗格）、发电机（`ZGenerator`）与空投箱（`ZAirCrate`）。
- **无焦点 HSV 取色器**：内置 GDI+ 取色盘，14 项 ESP 颜色可实时拖拽修改，不抢游戏焦点。

→ [完整更新日志](./CHANGELOG.md)

</td></tr>
</table>

<table>
<tr><td>

### 🎯 物理弹道自瞄 & 静默子追

> *"不是瞎拉准星，而是直接读游戏原生弹道公式算提前量。"*

- **真实弹道拦截解算**：实时调用原生 `GetWeaponAmmoDef` 读取当前武器弹速（`MuzzleVelocity × FlightScale`）、空气减速（`VelocityRetainedAt100m`）、同步窗口与重力下坠（`980 cm/s²`），兼容榴弹抛射（`ZProjectileSpec`）与光束武器。
- **实时 3D 目标速度**：普通敌人直读零延迟 `ZCrowdMovement::Velocity`，Boss 自动启用高精度 QPC 平滑差分速度追踪。
- **静默子弹追踪**：挂钩 `ZWeaponComponent::FireOneShot`，开火前将射线静默对齐 4 次迭代解算出的拦截点并临时清零散布，视角纹丝不动。
- **125Hz 速度前馈自瞄**：加入屏幕空间速度前馈与阻尼跟踪，高速冲刺敌人与猎犬也能顺滑贴头不抖动。

→ 底层实现见 [`src/mod/combat_assist.h`](./src/mod/combat_assist.h)

</td></tr>
</table>

<table>
<tr><td>

### 🔫 武器 · 33 升级 · 45 枪械库

> *"改数值、挑升级、换枪械，全部走游戏原生管线，暂停界面也能 0 延迟生效。"*

- **武器调校**：无限弹夹、无限备弹、无限手雷（`ZArsenalKit::AddGrenades`）、无后坐力、无扩散、伤害 / 射速 / 换弹倍率、元素触发概率覆写、自定义一键补弹快捷键。
- **33 项战地升级**：分类筛选 + 两步防误触预览，通过原生 `ZPlayerMetaComponent::ServerPickDraft_Core` 真实生效；借助非暂停 `APlayerController::TickActor` 挂钩，按 `ESC` 暂停时同样 0 延迟执行并刷新 UI。
- **45 把全枪械库**：遍历 `ZWeaponDef` 按 9 大类筛选预览，选中确认即可直接发放装备。

→ 映射与翻译见 [`src/mod/i18n_deadsector.h`](./src/mod/i18n_deadsector.h)

</td></tr>
</table>

<table>
<tr><td>

### 🛡️ 生存 · 控敌 · 空投召唤

> *"从 17 条伤害路径全拦截，到体素断肢血量缩放，再到原汁原味的空投伞降。"*

- **玩家与技能**：全路径无敌（`ApplyDamage` + `SetHealth01` 双挂钩拦截全部 17 条伤害路径）、**技能无冷却 + 大招满充能**（`ZClassAbilityComponent` + GAS `GIgnoreAbilitySystemCooldowns`）、移速倍率、可逆无限点数、3D 飞天模式、无崩溃穿墙与第三人称过肩视角。
- **敌人管理**：真实血量倍率（挂钩 `ZEnemyBodyVoxel::ApplyHit` 同步缩放总血量、11 部位血量与体素断肢）、一击必杀、移速倍率、可逆定身、每 3 秒自动清场、11 项官方 Boss / 精英召唤。
- **原生空投召唤**：支持召唤**空投补给箱（`ZAirCrate`，伞降 2 秒或立即落地）**以及全部 **7 种战地补给掉落（`ZSupplyDrop`：弹药 / 生命 / 手雷 / 点数 / 双倍点数 / 核弹清屏 / 物资补给）**。

→ 原生调用见 [`src/mod/game_actions.h`](./src/mod/game_actions.h)

</td></tr>
</table>

---

## 🛠️ 开发者说明（目录与本地编译）

<details>
<summary><b>展开查看项目目录结构与 MinGW-w64 编译命令</b></summary>

### 目录结构

```text
├── src/
│   ├── ue5/
│   │   ├── deadsector_offsets.h   # CL-16282 实测 RVA / 字段偏移 / VTable 偏移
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
│   └── DEVLOG.md                  # 完整逆向分析与演进开发日志
└── CHANGELOG.md                   # 各版本详细更新日志
```

### 本地编译与打包

需要 **MinGW-w64 (`g++` C++17)** 与 **Python 3**：

```powershell
# 1. 编译核心模组 DLL（零警告）
g++ -std=c++17 -O2 -Wall -Wextra -shared -o build\DeadSectorMod.dll src\mod\mod.cpp `
  -lgdiplus -lgdi32 -luser32 -lole32 -lpsapi -static-libgcc -static-libstdc++ `
  "-Wl,-Bstatic" -lwinpthread "-Wl,-Bdynamic"

# 2. 编译启动器存根并打包单文件 EXE
g++ -std=c++17 -O2 -Wall -Wextra -o build\stub.exe src\launcher\launcher.cpp `
  -static-libgcc -static-libstdc++
python tools\pack.py
```

输出产物位于 `dist\DeadSectorMod.exe`。详细逆向笔记见 [docs/DEVLOG.md](./docs/DEVLOG.md)。

</details>

---

<div align="center">

[Releases 下载](https://github.com/cxk-web/dead-sector-mod/releases) · [更新日志](./CHANGELOG.md) · [开发逆向日志](./docs/DEVLOG.md)

Made by [@cxk-web](https://github.com/cxk-web)

</div>
