#pragma once
#include "combat_assist.h"

namespace ds_mod {

enum PageId : int {
    PAGE_ESP_ENEMY   = 0,
    PAGE_ESP_WEAPON  = 1,
    PAGE_ESP_PROP    = 2,
    PAGE_AIM         = 3,
    PAGE_BT          = 4,
    PAGE_WEAPON      = 5,
    PAGE_UPGRADES    = 6,
    PAGE_ARMORY      = 7,
    PAGE_ENEMY_ATTR  = 8,
    PAGE_ENEMY_SUMM  = 9,
    PAGE_PLAYER      = 10,
    PAGE_MOVE        = 11,
    PAGE_COOP_LIST   = 12,
    PAGE_COOP_FUN    = 13,
    PAGE_CONFIG      = 14,
    PAGE_COLORS      = 15,
    PAGE_TACTICAL    = 16,
    PAGE_TELEPORT    = 17,
    PAGE_WEAPON_MODS = 18,
    PAGE_COOP_GUARD  = 19
};

// Local pagination / selection state for Field Upgrades, Armory, Co-op & Colors
inline int g_upCatFilter = 0; // 0=All, 1..5=Cat 0..4
inline int g_upPage = 0;
inline int g_upSelId = 0;

inline int g_armFamFilter = 0; // 0=All, 1..9=Family 0..8
inline int g_armPage = 0;
inline int g_armSelIdx = 0;

inline int g_summonKindIdx = 0;
inline int g_supplyDropKind = 0;
inline int g_coopSelIdx = 0;
inline int g_colorPage = 0;

struct ColorItemDef {
    const wchar_t* sc;
    const wchar_t* tc;
    const wchar_t* en;
    int* ptr;
    int  defVal;
};

inline const std::vector<ColorItemDef>& GetColorItems() {
    static const std::vector<ColorItemDef> items = {
        { L"[敌人] 方框默认",   L"[敵人] 方框預設",   L"[Enemy] Box",         &C.colEnemyBox,     0x76EBFF },
        { L"[敌人] 可见高亮",   L"[敵人] 可見高亮",   L"[Enemy] Visible",     &C.colEnemyVis,     0x4CFF88 },
        { L"[敌人] 遮挡颜色",   L"[敵人] 遮擋顏色",   L"[Enemy] Occluded",    &C.colEnemyOcc,     0xFF5566 },
        { L"[敌人] 头部标记",   L"[敵人] 頭部標記",   L"[Enemy] Head Dot",    &C.colEnemyHead,    0xFFEB55 },
        { L"[敌人] 射线颜色",   L"[敵人] 射線顏色",   L"[Enemy] Rays",        &C.colEnemyRays,    0x8B6CFF },
        { L"[敌人] 名称文本",   L"[敵人] 名稱文本",   L"[Enemy] Name",        &C.colEnemyName,    0xFFFFFF },
        { L"[敌人] 血条填充",   L"[敵人] 血條填充",   L"[Enemy] HP Bar",      &C.colEnemyHpBar,   0x4CFF88 },
        { L"[枪械] 墙上购枪",   L"[槍械] 牆上購槍",   L"[Weapon] WallBuy",    &C.colWepWall,      0x64D8FF },
        { L"[枪械] 地面掉枪",   L"[槍械] 地面掉槍",   L"[Weapon] GunDrop",    &C.colWepDrop,      0xFFD166 },
        { L"[枪械] 补给箱",     L"[槍械] 補給箱",     L"[Weapon] Crate",      &C.colWepCrate,     0xC6B2FF },
        { L"[枪械] 黑市军火",   L"[槍械] 黑市軍火",   L"[Weapon] Market",     &C.colWepMarket,    0xFF8C66 },
        { L"[道具] 枪匠工作台", L"[道具] 槍匠工作台", L"[Prop] Gunsmith",     &C.colPropGunsmith, 0xFF9F43 },
        { L"[道具] 暗格战利品", L"[道具] 暗格戰利品", L"[Prop] Hidden Stash", &C.colPropCache,    0x55EFC4 },
        { L"[道具] 弹药补给站", L"[道具] 彈藥補給站", L"[Prop] Ammo Station", &C.colPropAmmo,     0x56CCF2 },
        { L"[道具] 药剂饮料站", L"[道具] 藥劑飲料站", L"[Prop] Tonic Station",&C.colPropTonic,    0xFF7EB3 },
        { L"[道具] 战地补给",   L"[道具] 戰地補給",   L"[Prop] Supply Drop",  &C.colPropDrop,     0xFFE66D },
        { L"[道具] 发电机/空投",L"[道具] 發電機/空投",L"[Prop] Gen/AirCrate", &C.colPropExtra,    0xA29BFE },
        { L"[战术] 11部位骨架", L"[戰術] 11部位骨架", L"[HUD] Skeleton",      &C.colSkeleton,     0xFFE680 },
        { L"[战术] 屏外预警箭", L"[戰術] 屏外預警箭", L"[HUD] Offscreen",     &C.colOffscreen,    0xFF6B81 },
        { L"[战术] 战术准星",   L"[戰術] 戰術準星",   L"[HUD] Crosshair",     &C.colCrosshair,    0x76EBFF },
        { L"[队友] 正常颜色",   L"[隊友] 正常顏色",   L"[Team] Teammate",     &C.colTeammate,     0x55EFC4 },
        { L"[队友] 倒地求救",   L"[隊友] 倒地求救",   L"[Team] Downed",       &C.colTeammateDown, 0xFF5566 },
    };
    return items;
}

inline void DrawCardBox(Graphics& g, float x, float y, float w, float h) {
    FillRound(g, RectF(x, y, w, h), 10.f, CardBg());
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f), 10.f, Color(165, 37, 42, 53), 1.f);
}

inline void DrawPageContent(Graphics& g, int page, float cx, float cy, float cw, float ch, const WorldSnap& ws) {
    float lw = std::min(410.f, (cw - 20.f) * 0.50f);
    float rx = cx + lw + 18.f;
    float rw = cw - lw - 18.f;

    // =========================================================================
    // PAGE 0: Enemy ESP (Independent #1)
    // =========================================================================
    if (page == PAGE_ESP_ENEMY) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"敌人 ESP 总控（独立开关）", L"敵人 ESP 總控（獨立開關）", L"Enemy ESP (Independent)"));
        y += 34.f;
        Toggle(g, x, y, w, T(L"开启敌人 ESP", L"開啟敵人 ESP", L"Enable Enemy ESP"), &C.espEnemy); y += 44.f;
        Toggle(g, x, y, w, T(L"2D 方框（短腿自适应）", L"2D 方框（短腿自適應）", L"2D Box (Short-Leg Fit)"), &C.espBox2D); y += 42.f;
        Toggle(g, x, y, w, T(L"3D 方框（实时 OBB）", L"3D 方框（即時 OBB）", L"3D Box (Live OBB)"), &C.espBox3D); y += 42.f;
        Toggle(g, x, y, w, T(L"11 部位骨架与弱点环", L"11 部位骨架與弱點環", L"11-Part Skeleton & Weakpoint"), &C.espSkeleton); y += 42.f;
        Toggle(g, x, y, w, T(L"真可见性检测（墙后变色）", L"真可見性偵測（牆後變色）", L"True Visibility Check (LOS)"), &C.espVisCheck); y += 42.f;
        Toggle(g, x, y, w, T(L"头部标记（追踪短腿头位）", L"頭部標記（追蹤短腿頭位）", L"Head Dot (Tracks Crawlers)"), &C.espHeadDot); y += 42.f;
        Toggle(g, x, y, w, T(L"名称与短腿标识", L"名稱與短腿標識", L"Name & Crawler Tag"), &C.espName); y += 42.f;
        Toggle(g, x, y, w, T(L"距离显示", L"距離顯示", L"Distance"), &C.espDist); y += 42.f;
        Toggle(g, x, y, w, T(L"血量文本", L"血量文本", L"HP Text"), &C.espHpText); y += 42.f;
        Toggle(g, x, y, w, T(L"自适应血条", L"自適應血條", L"Adaptive HP Bar"), &C.espHpBar); y += 42.f;
        Toggle(g, x, y, w, T(L"顶部射线", L"頂部射線", L"Snaplines"), &C.espRays); y += 42.f;
        Toggle(g, x, y, w, T(L"灵动岛（剩余敌人）", L"靈動島（剩餘敵人）", L"Dynamic Island"), &C.espIsland); y += 42.f;
        SliderReset(g, x, y, w, T(L"最大绘制距离", L"最大繪製距離", L"Max Distance"), &C.espEnemyMaxDist, 20.f, 400.f, L"%.0f m", 250.f);

        // Right card: Live enemy anatomy & short-leg status
        DrawCardBox(g, rx, cy, rw, 290.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"短腿/断肢实时适配状态", L"短腿/斷肢即時適配狀態", L"Short-Leg Adaptation"));
        ry += 36.f;
        int liveCnt = 0, shortCnt = 0;
        {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            liveCnt = (int)g_enemySnap.size();
            for (const auto& e : g_enemySnap) if (e.isShortLeg) ++shortCnt;
        }
        wchar_t st[128];
        swprintf(st, 128, T(L"场上活体敌人：%d   |   短腿爬行：%d", L"場上活體敵人：%d   |   短腿爬行：%d", L"Live Enemies: %d   |   Crawlers: %d"), liveCnt, shortCnt);
        Text(g, st, RectF(rix, ry, riw, 28.f), ValueC(), g_fontSB); ry += 36.f;
        Toggle(g, rix, ry, riw, T(L"短腿敌人显示 [短腿] 标签", L"短腿敵人顯示 [短腿] 標籤", L"Highlight [Crawler] Label"), &C.espShortLegTag); ry += 46.f;
        TextWrap(g, T(
            L"自动读取 ZEnemy 实时 11 部件坐标（Part[1] 头部）与 ZHitBoxComponent 活体包围盒：\n• 站立高度 180cm → 短腿断肢降至 72cm 时，2D/3D 框与头部圆点自动随模型同步压低与前倾。\n• 敌人 / 枪械 / 道具三套 ESP 开关完全独立，互不影响。",
            L"自動讀取 ZEnemy 即時 11 部件座標（Part[1] 頭部）與 ZHitBoxComponent 活體包圍盒：\n• 站立高度 180cm → 短腿斷肢降至 72cm 時，2D/3D 框與頭部圓點自動隨模型同步壓低與前傾。\n• 敵人 / 槍械 / 道具三套 ESP 開關完全獨立，互不影響。",
            L"Reads ZEnemy 11-part live coordinates (Part[1] Head) and live ZHitBoxComponent OBB:\n• When legs are dismembered (180cm -> 72cm), 2D/3D boxes and head markers automatically adapt.\n• Enemy, Weapon, and Prop ESPs operate completely independently."),
            RectF(rix, ry, riw, 150.f), DimC(), g_fontS);
    }

    // =========================================================================
    // PAGE 1: Weapon ESP (Independent #2 — All pickup spots + 9-category filter)
    // =========================================================================
    else if (page == PAGE_ESP_WEAPON) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"枪械 ESP 总控（独立开关）", L"槍械 ESP 總控（獨立開關）", L"Weapon ESP (Independent)"));
        y += 34.f;
        Toggle(g, x, y, w, T(L"开启枪械 ESP", L"開啟槍械 ESP", L"Enable Weapon ESP"), &C.espWeapon); y += 44.f;
        SliderReset(g, x, y, w, T(L"枪械绘制距离", L"槍械繪製距離", L"Max Distance"), &C.espWeaponDist, 10.f, 300.f, L"%.0f m", 150.f); y += 56.f;

        SectionTitle(g, x, y, w, T(L"场景拿取枪械点位来源", L"場景拿取槍械點位來源", L"Weapon Pickup Sources")); y += 34.f;
        Toggle(g, x, y, w, T(L"墙上购枪点 (ZWallBuy)", L"牆上購槍點 (ZWallBuy)", L"Wall Buys (ZWallBuy)"), &C.espWepWallBuy); y += 44.f;
        Toggle(g, x, y, w, T(L"地面掉落枪械 (ZGunDrop)", L"地面掉落槍械 (ZGunDrop)", L"Ground Drops (ZGunDrop)"), &C.espWepDrop); y += 44.f;
        Toggle(g, x, y, w, T(L"武器补给箱 (ZSupplyCrate)", L"武器補給箱 (ZSupplyCrate)", L"Supply Crates"), &C.espWepCrate); y += 44.f;
        Toggle(g, x, y, w, T(L"黑市军火 / 贩卖机 (ZZombieVend)", L"黑市軍火 / 販賣機 (ZZombieVend)", L"Black Market / Vend"), &C.espWepMarket); y += 48.f;

        SectionTitle(g, x, y, w, T(L"标签显示内容", L"標籤顯示內容", L"Label Content")); y += 34.f;
        Toggle(g, x, y, w, T(L"显示枪械名称", L"顯示槍械名稱", L"Show Weapon Name"), &C.espWepShowName); y += 44.f;
        Toggle(g, x, y, w, T(L"显示种类标签", L"顯示種類標籤", L"Show Category Tag"), &C.espWepShowFam); y += 44.f;
        Toggle(g, x, y, w, T(L"显示距离", L"顯示距離", L"Show Distance"), &C.espWepShowDist); y += 44.f;
        Toggle(g, x, y, w, T(L"显示价格", L"顯示價格", L"Show Price"), &C.espWepShowPrice);

        // Right card: 9 Weapon Category Multi-Select Filter
        DrawCardBox(g, rx, cy, rw, ch - 8.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"枪械种类筛选绘制（多选）", L"槍械種類篩選繪製（多選）", L"Weapon Category Filter"));
        ry += 34.f;
        float halfW = (riw - 10.f) * 0.5f;
        if (Button(g, rix, ry, halfW, T(L"全选种类", L"全選種類", L"Select All"), 34.f)) {
            for (int i = 0; i < ds_i18n::WF_COUNT; ++i) C.espWepFam[i] = true;
        }
        if (Button(g, rix + halfW + 10.f, ry, halfW, T(L"全部取消", L"全部取消", L"Clear All"), 34.f)) {
            for (int i = 0; i < ds_i18n::WF_COUNT; ++i) C.espWepFam[i] = false;
        }
        ry += 44.f;

        for (int i = 0; i < ds_i18n::WF_COUNT; ++i) {
            Toggle(g, rix, ry, riw, ds_i18n::FamilyLabel(i, C.uiLang), &C.espWepFam[i]);
            ry += 43.f;
        }

        // Live scene weapon count summary
        int cWall = 0, cDrop = 0, cCrate = 0;
        {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            for (const auto& s : g_weaponSpotSnap) {
                if (s.kind == WSK_WALLBUY) ++cWall;
                else if (s.kind == WSK_GUNDROP) ++cDrop;
                else if (s.kind == WSK_CRATE) ++cCrate;
            }
        }
        wchar_t info[128];
        swprintf(info, 128, T(L"当前场景：墙购 %d | 掉枪 %d | 补给箱 %d", L"目前場景：牆購 %d | 掉槍 %d | 補給箱 %d", L"Scene: Wall %d | Drop %d | Crate %d"), cWall, cDrop, cCrate);
        Text(g, info, RectF(rix, ry + 6.f, riw, 26.f), ValueC(), g_fontS);
    }

    // =========================================================================
    // PAGE 2: Prop ESP (Independent #3 — Gunsmith + Hidden Stashes)
    // =========================================================================
    else if (page == PAGE_ESP_PROP) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"道具 ESP 总控（独立开关）", L"道具 ESP 總控（獨立開關）", L"Prop ESP (Independent)"));
        y += 34.f;
        Toggle(g, x, y, w, T(L"开启道具 ESP", L"開啟道具 ESP", L"Enable Prop ESP"), &C.espProp); y += 44.f;
        SliderReset(g, x, y, w, T(L"道具绘制距离", L"道具繪製距離", L"Max Distance"), &C.espPropDist, 10.f, 300.f, L"%.0f m", 150.f); y += 56.f;

        SectionTitle(g, x, y, w, T(L"核心绘制目标", L"核心繪製目標", L"Primary Prop Targets")); y += 32.f;
        Toggle(g, x, y, w, T(L"枪匠工作台 (ZGunsmithBench)", L"槍匠工作台 (ZGunsmithBench)", L"Gunsmith Bench"), &C.espPropGunsmith); y += 40.f;
        Toggle(g, x, y, w, T(L"暗格位置 (ZLootCache)", L"暗格位置 (ZLootCache)", L"Hidden Stashes (ZLootCache)"), &C.espPropCache); y += 40.f;
        Toggle(g, x, y, w, T(L"隐藏已搜刮暗格", L"隱藏已搜刮暗格", L"Hide Looted Stashes"), &C.espPropHideLoot); y += 40.f;
        Toggle(g, x, y, w, T(L"仅显示墙面暗格 (bWallCache)", L"僅顯示牆面暗格 (bWallCache)", L"Wall Hidden Stashes Only"), &C.espPropWallOnly); y += 44.f;

        SectionTitle(g, x, y, w, T(L"补给站点与场景道具", L"補給站點與場景道具", L"Stations & Scene Props")); y += 32.f;
        Toggle(g, x, y, w, T(L"弹药补给站 / 弹药箱 (ZAmmoStation)", L"彈藥補給站 / 彈藥箱 (ZAmmoStation)", L"Ammo Stations & Caches"), &C.espPropAmmo); y += 40.f;
        Toggle(g, x, y, w, T(L"药剂饮料站 (ZTonicStation)", L"藥劑飲料站 (ZTonicStation)", L"Tonic Stations"), &C.espPropTonic); y += 40.f;
        Toggle(g, x, y, w, T(L"战地补给掉落 (ZSupplyDrop)", L"戰地補給掉落 (ZSupplyDrop)", L"Supply Drops (Buffs/Ammo)"), &C.espPropSupplyDrop); y += 40.f;
        Toggle(g, x, y, w, T(L"发电机 (ZGenerator)", L"發電機 (ZGenerator)", L"Generator"), &C.espPropGen); y += 40.f;
        Toggle(g, x, y, w, T(L"空投补给箱 (ZAirCrate)", L"空投補給箱 (ZAirCrate)", L"Air Crate"), &C.espPropAirCrate); y += 40.f;
        Toggle(g, x, y, w, T(L"显示距离", L"顯示距離", L"Show Distance"), &C.espPropShowDist);

        // Right card: Live Prop counts
        DrawCardBox(g, rx, cy, rw, 360.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"当前场景道具统计", L"目前場景道具統計", L"Live Scene Prop Stats"));
        ry += 36.f;
        int cSmith = 0, cCacheTotal = 0, cCacheWall = 0, cCacheAvail = 0, cAmmo = 0, cTonic = 0, cDrop = 0, cGen = 0, cAir = 0;
        {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            for (const auto& p : g_propSpotSnap) {
                if (p.kind == PSK_GUNSMITH) ++cSmith;
                else if (p.kind == PSK_CACHE) {
                    ++cCacheTotal;
                    if (p.bWallCache) ++cCacheWall;
                    if (!p.bLooted) ++cCacheAvail;
                } else if (p.kind == PSK_AMMO) ++cAmmo;
                else if (p.kind == PSK_TONIC) ++cTonic;
                else if (p.kind == PSK_SUPPLYDROP) ++cDrop;
                else if (p.kind == PSK_GEN) ++cGen;
                else if (p.kind == PSK_AIRCRATE) ++cAir;
            }
        }
        wchar_t b1[128], b2[128], b3[128], b4[128], b5[128];
        swprintf(b1, 128, T(L"枪匠工作台：%d 处", L"槍匠工作台：%d 處", L"Gunsmith Benches: %d"), cSmith);
        swprintf(b2, 128, T(L"暗格总数：%d（未搜刮 %d | 墙面 %d）", L"暗格總數：%d（未搜刮 %d | 牆面 %d）", L"Stashes: %d (Unlooted %d | Wall %d)"), cCacheTotal, cCacheAvail, cCacheWall);
        swprintf(b3, 128, T(L"弹药站/箱：%d   |   药剂站：%d", L"彈藥站/箱：%d   |   藥劑站：%d", L"Ammo Stations: %d   |   Tonics: %d"), cAmmo, cTonic);
        swprintf(b4, 128, T(L"战地补给掉落：%d 处", L"戰地補給掉落：%d 處", L"Supply Drops: %d"), cDrop);
        swprintf(b5, 128, T(L"发电机：%d   |   空投箱：%d", L"發電機：%d   |   空投箱：%d", L"Generators: %d   |   Air Crates: %d"), cGen, cAir);
        Text(g, b1, RectF(rix, ry, riw, 26.f), RgbColor(C.colPropGunsmith), g_fontSB); ry += 30.f;
        Text(g, b2, RectF(rix, ry, riw, 26.f), RgbColor(C.colPropCache),    g_fontSB); ry += 30.f;
        Text(g, b3, RectF(rix, ry, riw, 26.f), RgbColor(C.colPropAmmo),     g_fontSB); ry += 30.f;
        Text(g, b4, RectF(rix, ry, riw, 26.f), RgbColor(C.colPropDrop),     g_fontSB); ry += 30.f;
        Text(g, b5, RectF(rix, ry, riw, 26.f), RgbColor(C.colPropExtra),    g_fontSB); ry += 38.f;
        TextWrap(g, T(
            L"提示：道具 ESP 已适配 CL-18352 全部新交互站点（弹药站、药剂站、战地补给掉落）与黑市贩卖机。\n可在「配置颜色 → ESP 颜色」中单独调整各项颜色。",
            L"提示：道具 ESP 已適配 CL-18352 全部新互動站點（彈藥站、藥劑站、戰地補給掉落）與黑市販賣機。\n可在「設定顏色 → ESP 顏色」中單獨調整各項顏色。",
            L"Tip: Prop ESP supports all CL-18352 stations (Ammo/Tonic/Supply Drops) and Zombie Vend.\nCustomize every color in Config -> ESP Colors."),
            RectF(rix, ry, riw, 90.f), DimC(), g_fontS);
    }

    // =========================================================================
    // PAGE 3: Aimbot (Short-leg aware Part[1]/Part[10]/Part[0])
    // =========================================================================
    else if (page == PAGE_AIM) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"自瞄控制", L"自瞄控制", L"Aimbot Controls")); y += 34.f;
        Toggle(g, x, y, w, T(L"开启自瞄", L"開啟自瞄", L"Enable Aimbot"), &C.aimEnabled); y += 42.f;
        Toggle(g, x, y, w, T(L"仅锁可见目标 (LineOfSight)", L"僅鎖可見目標 (LineOfSight)", L"Visible Targets Only (LOS)"), &C.aimVisOnly); y += 42.f;
        Toggle(g, x, y, w, T(L"自动扳机", L"自動扳機", L"Auto Fire"), &C.aimAutoFire); y += 42.f;
        Toggle(g, x, y, w, T(L"显示范围圈", L"顯示範圍圈", L"Draw FOV Circle"), &C.aimDrawFov); y += 42.f;
        Toggle(g, x, y, w, T(L"自瞄准线", L"自瞄準線", L"Draw Lock Line"), &C.aimDrawLine); y += 42.f;
        Toggle(g, x, y, w, T(L"弹道提前量预判（含下坠补偿）", L"彈道提前量預判（含下墜補償）", L"Ballistic Lead Prediction"), &C.aimPredict); y += 46.f;
        SliderReset(g, x, y, w, T(L"范围圈大小", L"範圍圈大小", L"FOV Radius"), &C.aimFov, 20.f, 800.f, L"%.0f px", 180.f); y += 54.f;
        SliderReset(g, x, y, w, T(L"自瞄强度", L"自瞄強度", L"Aim Strength"), &C.aimStrength, 0.f, 10.f, L"%.1f", 5.f); y += 54.f;
        SliderReset(g, x, y, w, T(L"提前量倍率", L"提前量倍率", L"Lead Scale"), &C.aimLeadScale, 0.f, 2.f, L"x%.2f", 1.f);

        DrawCardBox(g, rx, cy, rw, 360.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"瞄准策略（适配短腿敌人）", L"瞄準策略（適配短腿敵人）", L"Targeting (Crawler Aware)")); ry += 36.f;
        const wchar_t* prio[4] = { T(L"准星", L"準星", L"Crosshair"), T(L"距离", L"距離", L"Dist"), T(L"Boss", L"Boss", L"Boss"), T(L"残血", L"殘血", L"LowHP") };
        SegmentedRow(g, rix, ry, riw, prio, 4, &C.aimPriority); ry += 46.f;
        const wchar_t* parts[3] = { T(L"头部", L"頭部", L"Head"), T(L"胸部", L"胸部", L"Chest"), T(L"下盘/腿", L"下盤/腿", L"Pelvis") };
        SegmentedRow(g, rix, ry, riw, parts, 3, &C.aimPart); ry += 46.f;
        const wchar_t* trigs[5] = { T(L"开火", L"開火", L"Fire"), T(L"开镜", L"開鏡", L"ADS"), T(L"同时", L"同時", L"Both"), T(L"常驻", L"常駐", L"Always"), T(L"按键", L"按鍵", L"Key") };
        SegmentedRow(g, rix, ry, riw, trigs, 5, &C.aimTrigger); ry += 46.f;
        HotkeyBar(g, rix, ry, riw, T(L"自定义触发键", L"自訂觸發鍵", L"Custom Key"), C.aimKey, &g_bindAimKey); ry += 50.f;
        TextWrap(g, T(L"瞄准部位直接读取 ZEnemy 实时部件坐标（Part[1] 头部 / Part[10] 胸部 / Part[0] 骨盆），敌人断腿爬行时自动压低瞄点。",
                      L"瞄準部位直接讀取 ZEnemy 即時部件座標（Part[1] 頭部 / Part[10] 胸部 / Part[0] 骨盆），敵人斷腿爬行時自動壓低瞄點。",
                      L"Targets live ZEnemy 11-part coordinates (Part[1] Head / Part[10] Chest / Part[0] Pelvis), tracking lowered crawler heads."),
                 RectF(rix, ry, riw, 80.f), DimC(), g_fontS);
    }

    // =========================================================================
    // PAGE 4: Bullet Tracking (Silent ServerFire Aim Redirect)
    // =========================================================================
    else if (page == PAGE_BT) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"子弹追踪（静默弹道）", L"子彈追蹤（靜默彈道）", L"Bullet Tracking (Silent)")); y += 34.f;
        Toggle(g, x, y, w, T(L"开启子弹追踪", L"開啟子彈追蹤", L"Enable Bullet Track"), &C.btEnabled); y += 42.f;
        Toggle(g, x, y, w, T(L"仅锁可见目标 (LineOfSight)", L"僅鎖可見目標 (LineOfSight)", L"Visible Targets Only (LOS)"), &C.btVisOnly); y += 42.f;
        Toggle(g, x, y, w, T(L"显示子追范围圈", L"顯示子追範圍圈", L"Draw BT FOV Circle"), &C.btDrawFov); y += 42.f;
        Toggle(g, x, y, w, T(L"显示子追准线", L"顯示子追準線", L"Draw BT Lock Line"), &C.btDrawLine); y += 42.f;
        Toggle(g, x, y, w, T(L"弹道提前量预判（含下坠补偿）", L"彈道提前量預判（含下墜補償）", L"Ballistic Lead Prediction"), &C.btPredict); y += 46.f;
        SliderReset(g, x, y, w, T(L"子追范围圈", L"子追範圍圈", L"BT FOV Radius"), &C.btFov, 20.f, 800.f, L"%.0f px", 200.f); y += 54.f;
        SliderReset(g, x, y, w, T(L"子追命中概率", L"子追命中機率", L"BT Hit Chance"), &C.btChance, 0.f, 100.f, L"%.0f%%", 100.f); y += 54.f;
        SliderReset(g, x, y, w, T(L"提前量倍率", L"提前量倍率", L"Lead Scale"), &C.btLeadScale, 0.f, 2.f, L"x%.2f", 1.f);

        DrawCardBox(g, rx, cy, rw, 340.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"子追部位与触发方式", L"子追部位與觸發方式", L"BT Part & Trigger")); ry += 36.f;
        const wchar_t* prio[4] = { T(L"准星", L"準星", L"Crosshair"), T(L"距离", L"距離", L"Dist"), T(L"Boss", L"Boss", L"Boss"), T(L"残血", L"殘血", L"LowHP") };
        SegmentedRow(g, rix, ry, riw, prio, 4, &C.btPriority); ry += 46.f;
        const wchar_t* parts[3] = { T(L"头部", L"頭部", L"Head"), T(L"胸部", L"胸部", L"Chest"), T(L"下盘/腿", L"下盤/腿", L"Pelvis") };
        SegmentedRow(g, rix, ry, riw, parts, 3, &C.btPart); ry += 46.f;
        const wchar_t* trigs[5] = { T(L"开火", L"開火", L"Fire"), T(L"开镜", L"開鏡", L"ADS"), T(L"同时", L"同時", L"Both"), T(L"常驻", L"常駐", L"Always"), T(L"按键", L"按鍵", L"Key") };
        SegmentedRow(g, rix, ry, riw, trigs, 5, &C.btTrigger); ry += 46.f;
        HotkeyBar(g, rix, ry, riw, T(L"自定义触发键", L"自訂觸發鍵", L"Custom Key"), C.btKey, &g_bindBtKey); ry += 50.f;
        TextWrap(g, T(L"挂钩 ZWeaponComponent::FireOneShot 在客户端弹道射线计算前静默重定向瞄准方向，不晃动视角，同样适配短腿与低矮 Boss。",
                      L"掛鉤 ZWeaponComponent::FireOneShot 在用戶端彈道射線計算前靜默重定向瞄準方向，不晃動視角，同樣適配短腿與低矮 Boss。",
                      L"Hooks ZWeaponComponent::FireOneShot before client ballistic tracing for silent guaranteed hits on crawlers & bosses."),
                 RectF(rix, ry, riw, 72.f), DimC(), g_fontS);
    }

    // =========================================================================
    // PAGE 5: Weapon Tuning
    // =========================================================================
    else if (page == PAGE_WEAPON) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"武器基础调校", L"武器基礎調校", L"Weapon Tuning")); y += 34.f;
        Toggle(g, x, y, w, T(L"无限弹夹", L"無限彈夾", L"Infinite Magazine"), &C.infMag); y += 44.f;
        Toggle(g, x, y, w, T(L"无限备弹", L"無限備彈", L"Infinite Reserve"), &C.infReserve); y += 44.f;
        Toggle(g, x, y, w, T(L"无限手雷", L"無限手雷", L"Infinite Grenades"), &C.infGrenades); y += 44.f;
        Toggle(g, x, y, w, T(L"无后坐力", L"無後座力", L"No Recoil"), &C.noRecoil); y += 44.f;
        Toggle(g, x, y, w, T(L"无扩散", L"無擴散", L"No Spread"), &C.noSpread); y += 48.f;
        SliderReset(g, x, y, w, T(L"武器伤害倍率", L"武器傷害倍率", L"Damage Multiplier"), &C.wepDamageMul, 0.1f, 50.f, L"x%.2f", 1.f); y += 54.f;
        SliderReset(g, x, y, w, T(L"射速倍率 (RPM)", L"射速倍率 (RPM)", L"Fire Rate Multiplier"), &C.wepRpmMul, 0.2f, 10.f, L"x%.2f", 1.f); y += 54.f;
        SliderReset(g, x, y, w, T(L"换弹速度倍率", L"換彈速度倍率", L"Reload Speed Multiplier"), &C.wepReloadMul, 0.2f, 10.f, L"x%.2f", 1.f);

        DrawCardBox(g, rx, cy, rw, 290.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"快捷补弹与元素触发", L"快捷補彈與元素觸發", L"Ammo & Elemental")); ry += 36.f;
        if (Button(g, rix, ry, riw, T(L"立即补满所有武器弹药", L"立即補滿所有武器彈藥", L"Instant Refill All Ammo"))) {
            QueueJob(JOB_REFILL_AMMO);
        }
        ry += 46.f;
        HotkeyBar(g, rix, ry, riw, T(L"一键补弹全局快捷键", L"一鍵補彈全域快捷鍵", L"Global Refill Hotkey"), C.refillKey, &g_bindRefillKey); ry += 50.f;
        float dispElem = C.elemChance < 0.f ? 0.f : C.elemChance;
        float prevDisp = dispElem;
        bool elemReset = SliderReset(g, rix, ry, riw, T(L"元素触发概率（重置为原版）", L"元素觸發機率（重置為原版）", L"Element Chance (Reset=Vanilla)"), &dispElem, 0.f, 100.f, L"%.0f%%", 0.f);
        if (elemReset) C.elemChance = -1.f;
        else if (fabsf(dispElem - prevDisp) > 0.01f) C.elemChance = dispElem;
    }

    // =========================================================================
    // PAGE 6: Field Upgrades (Replaces Cards — 40 ZFieldUpgradeRow items in CL-18352!)
    // =========================================================================
    else if (page == PAGE_UPGRADES) {
        // Left column: Category filter + paginated SelectButton list
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"战地升级库（共 40 项）", L"戰地升級庫（共 40 項）", L"Field Upgrades (40)")); y += 32.f;

        const wchar_t* cats[6] = {
            T(L"全部", L"全部", L"All"),
            T(L"武器", L"武器", L"Wep"),
            T(L"生存", L"生存", L"Surv"),
            T(L"爆破", L"爆破", L"Expl"),
            T(L"元素", L"元素", L"Elem"),
            T(L"支援", L"支援", L"Util")
        };
        int prevCat = g_upCatFilter;
        SegmentedRow(g, x, y, w, cats, 6, &g_upCatFilter, 30.f);
        if (g_upCatFilter != prevCat) g_upPage = 0;
        y += 38.f;

        std::vector<int> filtered;
        for (int i = 0; i < ds_i18n::kFieldUpgradeCount; ++i) {
            if (g_upCatFilter == 0 || ds_i18n::kFieldUpgrades[i].cat == (uint8_t)(g_upCatFilter - 1)) {
                filtered.push_back(i);
            }
        }
        const int perPage = 11;
        int maxPage = std::max(0, ((int)filtered.size() - 1) / perPage);
        if (g_upPage > maxPage) g_upPage = maxPage;

        int start = g_upPage * perPage;
        int end   = std::min((int)filtered.size(), start + perPage);
        for (int idx = start; idx < end; ++idx) {
            int rowIdx = filtered[idx];
            const auto& u = ds_i18n::kFieldUpgrades[rowIdx];
            int stk = (u.id < ds_i18n::kMaxUpgradeId) ? ws.upgradeStacks[u.id] : 0;
            wchar_t rowTxt[128];
            const wchar_t* unm = T(u.scName, u.tcName, u.enName);
            if (stk > 0) swprintf(rowTxt, 128, L"%ls  [x%d]", unm, stk);
            else         swprintf(rowTxt, 128, L"%ls", unm);
            if (SelectButton(g, x, y, w, rowTxt, g_upSelId == rowIdx, 34.f)) g_upSelId = rowIdx;
            y += 38.f;
        }

        // Pagination footer
        float py = cy + ch - 54.f;
        float bw = 90.f;
        if (Button(g, x, py, bw, T(L"上一页", L"上一頁", L"Prev"), 32.f) && g_upPage > 0) --g_upPage;
        wchar_t pgTxt[32]; swprintf(pgTxt, 32, L"%d / %d", g_upPage + 1, maxPage + 1);
        Text(g, pgTxt, RectF(x + bw, py, w - bw * 2.f, 32.f), DimC(), g_fontS, true);
        if (Button(g, x + w - bw, py, bw, T(L"下一页", L"下一頁", L"Next"), 32.f) && g_upPage < maxPage) ++g_upPage;

        // Right column: Two-step Preview Card + Confirm Grant + Utility buttons
        DrawCardBox(g, rx, cy, rw, ch - 8.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"战地升级详情（两步防误触）", L"戰地升級詳情（兩步防誤觸）", L"Upgrade Preview")); ry += 36.f;

        int sidx = std::max(0, std::min(ds_i18n::kFieldUpgradeCount - 1, g_upSelId));
        const auto& sel = ds_i18n::kFieldUpgrades[sidx];
        int realId = (int)sel.id;
        int curStk = (realId < ds_i18n::kMaxUpgradeId) ? ws.upgradeStacks[realId] : 0;
        Text(g, T(sel.scName, sel.tcName, sel.enName), RectF(rix, ry, riw, 34.f), ValueC(), g_fontB); ry += 38.f;

        const wchar_t* rarStr = sel.rar == 0 ? T(L"普通", L"普通", L"Common")
                              : (sel.rar == 1 ? T(L"稀有", L"稀有", L"Rare") : T(L"史诗", L"史詩", L"Epic"));
        wchar_t metaBuf[128];
        swprintf(metaBuf, 128, T(L"编号 #%d  |  品质：%ls  |  当前叠层：x%d", L"編號 #%d  |  品質：%ls  |  目前疊層：x%d", L"ID #%d  |  Rarity: %ls  |  Stacks: x%d"),
                 realId, rarStr, curStk);
        Text(g, metaBuf, RectF(rix, ry, riw, 24.f), SecC(), g_fontS); ry += 32.f;
        TextWrap(g, T(sel.scDesc, sel.tcDesc, sel.enDesc), RectF(rix, ry, riw, 86.f), TextC(), g_font); ry += 96.f;

        float bw3 = (riw - 16.f) / 3.f;
        if (Button(g, rix, ry, bw3, T(L"拿取 +1 层", L"拿取 +1 層", L"Grant +1"), 40.f)) {
            QueueJob(JOB_GIVE_UPGRADE, realId);
        }
        if (Button(g, rix + bw3 + 8.f, ry, bw3, T(L"叠加 +5 层", L"疊加 +5 層", L"Grant +5"), 40.f)) {
            QueueJob(JOB_GIVE_UPGRADE_MULTI, (5 << 8) | realId);
        }
        if (Button(g, rix + (bw3 + 8.f) * 2.f, ry, bw3, T(L"叠加 +10 层", L"疊加 +10 層", L"Grant +10"), 40.f)) {
            QueueJob(JOB_GIVE_UPGRADE_MULTI, (10 << 8) | realId);
        }
        ry += 52.f;
        SectionTitle(g, rix, ry, riw, T(L"快捷发放与重置工具", L"快捷發放與重置工具", L"Quick Upgrade Actions")); ry += 34.f;
        if (Button(g, rix, ry, riw, T(L"随机拿取一项战地升级", L"隨機拿取一項戰地升級", L"Grant Random Upgrade"), 38.f)) {
            QueueJob(JOB_RANDOM_UPGRADE);
        }
        ry += 44.f;
        if (Button(g, rix, ry, riw, T(L"触发 / 重Roll 战地升级抽选", L"觸發 / 重Roll 戰地升級抽選", L"Trigger Field Upgrade Draft"), 38.f)) {
            QueueJob(JOB_TRIGGER_DRAFT);
        }
        ry += 44.f;
        if (Button(g, rix, ry, riw, T(L"一键拿取全部 40 项战地升级", L"一鍵拿取全部 40 項戰地升級", L"Grant All 40 Field Upgrades"), 38.f)) {
            QueueJob(JOB_ALL_UPGRADES);
        }
        ry += 44.f;
        if (Button(g, rix, ry, riw, T(L"清空 / 重置全部局内战地升级", L"清空 / 重置全部局內戰地升級", L"Reset All Field Upgrades"), 38.f)) {
            QueueJob(JOB_RESET_UPGRADES);
        }
    }

    // =========================================================================
    // PAGE 7: Weapon Armory (44 ZWeaponDef, two-step preview & grant)
    // =========================================================================
    else if (page == PAGE_ARMORY) {
        std::vector<WeaponDefEntry> defs;
        { std::lock_guard<std::mutex> lk(g_snapMtx); defs = g_armoryDefs; }

        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        wchar_t hdr[64];
        swprintf(hdr, 64, T(L"枪械库（共 %d 把）", L"槍械庫（共 %d 把）", L"Armory (%d Weapons)"), (int)defs.size());
        SectionTitle(g, x, y, w, hdr); y += 32.f;

        // 2 rows of family filter buttons (All + 9 families)
        const wchar_t* r1[5] = { T(L"全部", L"全部", L"All"), ds_i18n::FamilyLabel(0, C.uiLang), ds_i18n::FamilyLabel(1, C.uiLang), ds_i18n::FamilyLabel(2, C.uiLang), ds_i18n::FamilyLabel(3, C.uiLang) };
        const wchar_t* r2[5] = { ds_i18n::FamilyLabel(4, C.uiLang), ds_i18n::FamilyLabel(5, C.uiLang), ds_i18n::FamilyLabel(6, C.uiLang), ds_i18n::FamilyLabel(7, C.uiLang), ds_i18n::FamilyLabel(8, C.uiLang) };
        int s1 = (g_armFamFilter < 5) ? g_armFamFilter : -1;
        int s2 = (g_armFamFilter >= 5) ? (g_armFamFilter - 5) : -1;
        int os1 = s1, os2 = s2;
        SegmentedRow(g, x, y, w, r1, 5, &s1, 28.f); y += 33.f;
        SegmentedRow(g, x, y, w, r2, 5, &s2, 28.f); y += 36.f;
        if (s1 != os1 && s1 >= 0) { g_armFamFilter = s1; g_armPage = 0; }
        else if (s2 != os2 && s2 >= 0) { g_armFamFilter = s2 + 5; g_armPage = 0; }

        std::vector<int> filtered;
        for (int i = 0; i < (int)defs.size(); ++i) {
            if (g_armFamFilter == 0 || defs[i].famIdx == (g_armFamFilter - 1)) filtered.push_back(i);
        }
        const int perPage = 10;
        int maxPage = std::max(0, ((int)filtered.size() - 1) / perPage);
        if (g_armPage > maxPage) g_armPage = maxPage;

        int start = g_armPage * perPage, end = std::min((int)filtered.size(), start + perPage);
        for (int idx = start; idx < end; ++idx) {
            int wi = filtered[idx];
            wchar_t lb[128];
            swprintf(lb, 128, L"[%ls] %ls", ds_i18n::FamilyLabel(defs[wi].famIdx, C.uiLang), defs[wi].dispName.c_str());
            if (SelectButton(g, x, y, w, lb, g_armSelIdx == wi, 33.f)) g_armSelIdx = wi;
            y += 37.f;
        }
        float py = cy + ch - 54.f, bw = 90.f;
        if (Button(g, x, py, bw, T(L"上一页", L"上一頁", L"Prev"), 32.f) && g_armPage > 0) --g_armPage;
        wchar_t pgTxt[32]; swprintf(pgTxt, 32, L"%d / %d", g_armPage + 1, maxPage + 1);
        Text(g, pgTxt, RectF(x + bw, py, w - bw * 2.f, 32.f), DimC(), g_fontS, true);
        if (Button(g, x + w - bw, py, bw, T(L"下一页", L"下一頁", L"Next"), 32.f) && g_armPage < maxPage) ++g_armPage;

        // Right card: Preview & Confirm Equip
        DrawCardBox(g, rx, cy, rw, 405.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"枪械详情预览", L"槍械詳情預覽", L"Weapon Preview")); ry += 38.f;
        if (!defs.empty()) {
            int si = std::max(0, std::min((int)defs.size() - 1, g_armSelIdx));
            const auto& d = defs[si];
            Text(g, d.dispName.c_str(), RectF(rix, ry, riw, 34.f), ValueC(), g_fontB); ry += 40.f;
            wchar_t l1[128], l2[128], l3[128];
            swprintf(l1, 128, T(L"种类：%ls   |   ID：%ls", L"種類：%ls   |   ID：%ls", L"Category: %ls   |   ID: %ls"),
                     ds_i18n::FamilyLabel(d.famIdx, C.uiLang), ue5::Utf8ToWide(d.idStr).c_str());
            swprintf(l2, 128, T(L"基础伤害：%.1f   |   射速：%.0f RPM", L"基礎傷害：%.1f   |   射速：%.0f RPM", L"Damage: %.1f   |   RPM: %.0f"), d.damage, d.rpm);
            swprintf(l3, 128, T(L"弹匣 / 备弹：%d / %d   |   价格：$%d", L"彈匣 / 備彈：%d / %d   |   價格：$%d", L"Mag / Res: %d / %d   |   Price: $%d"), d.mag, d.reserve, d.price);
            Text(g, l1, RectF(rix, ry, riw, 26.f), SecC(), g_fontS); ry += 30.f;
            Text(g, l2, RectF(rix, ry, riw, 26.f), TextC(), g_font); ry += 30.f;
            Text(g, l3, RectF(rix, ry, riw, 26.f), DimC(), g_font); ry += 44.f;
            if (Button(g, rix, ry, riw, T(L"确认拿取并装备此枪械", L"確認拿取並裝備此槍械", L"Confirm Grant Weapon"), 42.f)) {
                QueueJob(JOB_GIVE_WEAPON, 0, d.id);
            }
            ry += 50.f;
            if (Button(g, rix, ry, riw, T(L"向全队发放此枪械（房主生效）", L"向全隊發放此槍械（房主生效）", L"Grant This Weapon to Entire Squad (Host)"), 38.f)) {
                QueueJob(JOB_COOP_GIVE_WEAPON_ALL, si);
            }
        }
    }

    // =========================================================================
    // PAGE 8: Enemy Attributes (No Wave Tab!)
    // =========================================================================
    else if (page == PAGE_ENEMY_ATTR) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"敌人属性控制（不含波次）", L"敵人屬性控制（不含波次）", L"Enemy Attributes")); y += 34.f;
        NumericInputReset(g, x, y, w, T(L"敌人血量倍率", L"敵人血量倍率", L"Enemy HP Mul"), &C.enemyHpMul, 0.05f, 9999999.f, 1.f, L"x"); y += 54.f;
        SliderReset(g, x, y, w, T(L"敌人移速倍率", L"敵人移速倍率", L"Enemy Speed Mul"), &C.enemySpeedMul, 0.1f, 5.f, L"x%.2f", 1.f); y += 54.f;
        Toggle(g, x, y, w, T(L"一击必杀（将活体血量压至最低）", L"一擊必殺（將活體血量壓至最低）", L"One-Hit Kill"), &C.oneHitKill); y += 44.f;
        Toggle(g, x, y, w, T(L"定住敌人（可随时解除）", L"定住敵人（可隨時解除）", L"Freeze Enemies (Reversible)"), &C.freezeEnemies); y += 44.f;
        Toggle(g, x, y, w, T(L"自动清场（每 3 秒）", L"自動清場（每 3 秒）", L"Auto Clear (Every 3s)"), &C.autoClear); y += 50.f;
        if (Button(g, x, y, w, T(L"立即清光当前全部敌人", L"立即清光目前全部敵人", L"Clear All Active Enemies Now"), 42.f)) {
            QueueJob(JOB_CLEAR_ENEMIES);
        }

        DrawCardBox(g, rx, cy, rw, ch - 8.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"吸怪聚怪（单人 / 房主生效）", L"吸怪聚怪（單人 / 房主生效）", L"Enemy Vacuum (Solo / Host)")); ry += 36.f;
        Toggle(g, rix, ry, riw, T(L"开启吸怪聚怪（聚到准星前方）", L"開啟吸怪聚怪（聚到準星前方）", L"Vacuum Enemies to Front"), &C.vacuumEnemies); ry += 46.f;
        SliderReset(g, rix, ry, riw, T(L"聚怪距离", L"聚怪距離", L"Pull Distance"), &C.vacuumDist, 1.5f, 15.f, L"%.1f m", 4.5f); ry += 56.f;
        Toggle(g, rix, ry, riw, T(L"同时拉取 Boss / 精英", L"同時拉取 Boss / 精英", L"Include Bosses / Elites"), &C.vacuumIncludeBoss); ry += 46.f;
        HotkeyBar(g, rix, ry, riw, T(L"吸怪开关全局快捷键", L"吸怪開關全域快捷鍵", L"Vacuum Toggle Hotkey"), C.vacuumKey, &g_bindVacuumKey); ry += 58.f;
        SectionTitle(g, rix, ry, riw, T(L"说明", L"說明", L"Notes")); ry += 32.f;
        TextWrap(g, T(
            L"• 仅作用于普通/精英 ZEnemy 活体实例（不含独立 Boss 类），不污染共享模板。\n• 吸怪带螺旋微距散开，防物理堆叠卡死；解除定身或按 END 卸载时自动还原原始移速与血量。",
            L"• 僅作用於普通/精英 ZEnemy 活體實例（不含獨立 Boss 類），不污染共享模板。\n• 吸怪帶螺旋微距散開，防物理堆疊卡死；解除定身或按 END 卸載時自動還原原始移速與血量。",
            L"• Modifies live ZEnemy instances only (excludes standalone Boss actors), never shared templates.\n• Vacuum spreads enemies in a tight spiral to prevent physics overlap; END restores all."),
            RectF(rix, ry, riw, 120.f), DimC(), g_fontS);
    }

    // =========================================================================
    // PAGE 9: Enemy Summon (All 11 Verified Official ZCheatComponent::ServerSpawn IDs!)
    // =========================================================================
    else if (page == PAGE_ENEMY_SUMM) {
        struct SummonEntry { const char* id; const wchar_t* sc; const wchar_t* tc; const wchar_t* en; };
        static const SummonEntry kKinds[11] = {
            { "horde",       L"尸潮小队 (Horde x10)",     L"屍潮小隊 (Horde x10)",     L"Horde (x10)" },
            { "squad",       L"精英混合小队 (Squad)",     L"精英混合小隊 (Squad)",     L"Elite Squad" },
            { "wagon",       L"运尸车 Boss (MeatWagon)",  L"運屍車 Boss (MeatWagon)",  L"Meat Wagon Boss" },
            { "amalgam",     L"聚合怪 Boss (Amalgam)",    L"聚合怪 Boss (Amalgam)",    L"Amalgam Boss" },
            { "centipede",   L"蜈蚣 Boss (Centipede)",    L"蜈蚣 Boss (Centipede)",    L"Centipede Boss" },
            { "mesterstoor", L"巨蠕虫 Boss (MesterStoor)",L"巨蠕蟲 Boss (MesterStoor)",L"MesterStoor Boss" },
            { "warden",      L"典狱长 Boss (Warden)",     L"典獄長 Boss (Warden)",     L"Warden Boss" },
            { "turncoat",    L"叛变者精英 (Turncoat)",    L"叛變者精英 (Turncoat)",    L"Turncoat Elite" },
            { "muster",      L"集结者精英 (Muster)",      L"集結者精英 (Muster)",      L"Muster Elite" },
            { "plane",       L"空袭战机 (Plane)",         L"空襲戰機 (Plane)",         L"Airstrike Plane" },
            { "minefield",   L"雷区事件 (Minefield)",     L"雷區事件 (Minefield)",     L"Minefield" }
        };

        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"官方召唤列表（含全部 Boss / 精英）", L"官方召喚列表（含全部 Boss / 精英）", L"Official Spawner (All Bosses & Elites)")); y += 34.f;
        for (int i = 0; i < 11; ++i) {
            if (SelectButton(g, x, y, w, T(kKinds[i].sc, kKinds[i].tc, kKinds[i].en), g_summonKindIdx == i, 34.f)) {
                g_summonKindIdx = i;
            }
            y += 38.f;
        }

        DrawCardBox(g, rx, cy, rw, 310.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"召唤设置与执行", L"召喚設定與執行", L"Spawn Control")); ry += 38.f;
        int ki = std::max(0, std::min(10, g_summonKindIdx));
        Text(g, T(kKinds[ki].sc, kKinds[ki].tc, kKinds[ki].en), RectF(rix, ry, riw, 32.f), ValueC(), g_fontB); ry += 42.f;

        float cntF = (float)C.summonCount;
        SliderReset(g, rix, ry, riw, T(L"召唤次数 / 数量", L"召喚次數 / 數量", L"Spawn Count"), &cntF, 1.f, 10.f, L"%.0f", 1.f);
        C.summonCount = (int)roundf(cntF);
        ry += 62.f;

        if (Button(g, rix, ry, riw, T(L"确认生成选中敌人 / Boss", L"確認生成選中敵人 / Boss", L"Spawn Selected Target"), 44.f)) {
            ue5::FName fn = ue5::FindFNameByText(kKinds[ki].id);
            QueueJob(JOB_SUMMON_ENEMY, C.summonCount, fn);
            ShowToast(T(L"已请求生成目标（需房主/单人权限）", L"已請求生成目標（需房主/單人權限）", L"Spawn requested (Host/Solo)"));
        }
        ry += 58.f;
        TextWrap(g, T(L"使用 CL-15522 官方 ZCheatComponent::ServerSpawn 全量合法 ID；Boss 体积较大建议每次 1~2 只。",
                      L"使用 CL-15522 官方 ZCheatComponent::ServerSpawn 全量合法 ID；Boss 體積較大建議每次 1~2 隻。",
                      L"Uses verified CL-15522 official ZCheatComponent::ServerSpawn IDs. Spawn 1-2 bosses at a time."),
                 RectF(rix, ry, riw, 60.f), DimC(), g_fontS);
    }

    // =========================================================================
    // PAGE 10: Player State & World Actions
    // =========================================================================
    else if (page == PAGE_PLAYER) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"玩家生存与技能", L"玩家生存與技能", L"Player Status & Skills")); y += 34.f;
        Toggle(g, x, y, w, T(L"无敌模式 (God Mode)", L"無敵模式 (God Mode)", L"God Mode"), &C.godMode); y += 44.f;
        Toggle(g, x, y, w, T(L"技能无冷却（含大招满充能）", L"技能無冷卻（含大招滿充能）", L"Skill No Cooldown + Full Ult"), &C.skillNoCooldown); y += 44.f;
        Toggle(g, x, y, w, T(L"手雷无限（自动补满）", L"手雷無限（自動補滿）", L"Infinite Grenades"), &C.infGrenades); y += 48.f;
        SliderReset(g, x, y, w, T(L"玩家移速倍率", L"玩家移速倍率", L"Move Speed Mul"), &C.playerSpeedMul, 1.f, 20.f, L"x%.2f", 1.f); y += 54.f;
        Toggle(g, x, y, w, T(L"无限点数（关闭自动还原）", L"無限點數（關閉自動還原）", L"Infinite Points (Reversible)"), &C.infPoints); y += 48.f;
        if (Button(g, x, y, w, T(L"+10,000 点数", L"+10,000 點數", L"+10,000 Points"))) {
            QueueJob(JOB_ADD_POINTS, 10000);
        }
        y += 50.f;
        SectionTitle(g, x, y, w, T(L"世界时间与补给磁吸（房主/单人）", L"世界時間與補給磁吸（房主/單人）", L"Time Dilation & Magnet")); y += 34.f;
        Toggle(g, x, y, w, T(L"启用世界时间缩放（子弹时间/加速）", L"啟用世界時間縮放（子彈時間/加速）", L"Enable World Time Scale"), &C.timeScaleOn); y += 42.f;
        SliderReset(g, x, y, w, T(L"时间流速倍率", L"時間流速倍率", L"Time Scale"), &C.timeScale, 0.15f, 3.f, L"x%.2f", 1.f); y += 52.f;
        HotkeyBar(g, x, y, w, T(L"时间缩放全局热键", L"時間縮放全域熱鍵", L"Time Scale Hotkey"), C.timeScaleKey, &g_bindTimeScaleKey); y += 48.f;
        Toggle(g, x, y, w, T(L"战地补给磁吸（自动吸取 ZSupplyDrop）", L"戰地補給磁吸（自動吸取 ZSupplyDrop）", L"Supply Drop Magnet"), &C.supplyMagnet);

        DrawCardBox(g, rx, cy, rw, ch - 8.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"局内快捷行动与空投召唤", L"局內快捷行動與空投召喚", L"World Actions & Airdrops")); ry += 36.f;
        if (Button(g, rix, ry, riw, T(L"立即复活 / 回满血", L"立即復活 / 回滿血", L"Instant Revive & Full Heal"), 38.f)) {
            QueueJob(JOB_REVIVE_HEAL);
        }
        ry += 46.f;
        float hw = (riw - 10.f) * 0.5f;
        if (Button(g, rix, ry, hw, T(L"召唤空投补给箱（伞降）", L"召喚空投補給箱（傘降）", L"Call Airdrop Crate"), 40.f)) {
            QueueJob(JOB_SUMMON_AIRCRATE, 0);
        }
        if (Button(g, rix + hw + 10.f, ry, hw, T(L"空投补给箱（立即落地）", L"空投補給箱（立即落地）", L"Drop Crate Instant"), 40.f)) {
            QueueJob(JOB_SUMMON_AIRCRATE, 1);
        }
        ry += 50.f;
        SectionTitle(g, rix, ry, riw, T(L"召唤战地补给掉落 (ZSupplyDrop)", L"召喚戰地補給掉落 (ZSupplyDrop)", L"Summon Supply Pickup")); ry += 32.f;
        const wchar_t* sRow1[4] = {
            T(L"弹药", L"彈藥", L"Ammo"),
            T(L"生命", L"生命", L"Health"),
            T(L"手雷", L"手雷", L"Grenade"),
            T(L"点数", L"點數", L"Points")
        };
        const wchar_t* sRow2[3] = {
            T(L"双倍点数", L"雙倍點數", L"Double"),
            T(L"核弹清屏", L"核彈清屏", L"Nuke"),
            T(L"物资补给", L"物資補給", L"Supplies")
        };
        int sr1 = (g_supplyDropKind < 4) ? g_supplyDropKind : -1;
        int sr2 = (g_supplyDropKind >= 4) ? (g_supplyDropKind - 4) : -1;
        int osr1 = sr1, osr2 = sr2;
        SegmentedRow(g, rix, ry, riw, sRow1, 4, &sr1, 30.f); ry += 36.f;
        SegmentedRow(g, rix, ry, riw, sRow2, 3, &sr2, 30.f); ry += 38.f;
        if (sr1 != osr1 && sr1 >= 0) g_supplyDropKind = sr1;
        else if (sr2 != osr2 && sr2 >= 0) g_supplyDropKind = sr2 + 4;
        if (Button(g, rix, ry, riw, T(L"在前方生成选中补给掉落", L"在前方生成選中補給掉落", L"Spawn Selected Supply Drop"), 38.f)) {
            QueueJob(JOB_SUMMON_SUPPLY_DROP, g_supplyDropKind);
        }
        ry += 48.f;
        if (Button(g, rix, ry, hw, T(L"全图通电", L"全圖通電", L"Field Power ON"), 36.f)) {
            QueueJob(JOB_POWER_ON);
        }
        if (Button(g, rix + hw + 10.f, ry, hw, T(L"打开全部区域门", L"打開全部區域門", L"Open All Doors"), 36.f)) {
            QueueJob(JOB_OPEN_DOORS);
        }
        ry += 46.f;
        wchar_t pinfo[160];
        swprintf(pinfo, 160, T(L"血量：%.0f%%  |  手雷：%d/%d  |  点数：%d  |  电源：%ls",
                               L"血量：%.0f%%  |  手雷：%d/%d  |  點數：%d  |  電源：%ls",
                               L"HP: %.0f%% | Gren: %d/%d | Pts: %d | Pwr: %ls"),
                 ws.hp, ws.grenades, ws.maxGrenades, ws.points, ws.fieldPower ? T(L"开", L"開", L"ON") : T(L"关", L"關", L"OFF"));
        Text(g, pinfo, RectF(rix, ry, riw, 28.f), ValueC(), g_fontS);
    }

    // =========================================================================
    // PAGE 11: Movement (No Loop Mode!)
    // =========================================================================
    else if (page == PAGE_MOVE) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"飞行、跳跃与冲刺控制", L"飛行、跳躍與衝刺控制", L"Flight, Jump & Stamina")); y += 34.f;
        Toggle(g, x, y, w, T(L"飞天模式（空格/PgUp 升 · Ctrl/PgDn 降）", L"飛天模式（空白/PgUp 升 · Ctrl/PgDn 降）", L"Fly Mode (Space/PgUp · Ctrl/PgDn)"), &C.flyMode); y += 44.f;
        Toggle(g, x, y, w, T(L"穿墙模式（禁用角色碰撞）", L"穿牆模式（停用角色碰撞）", L"Noclip (Disable Collision)"), &C.noclipMode); y += 44.f;
        Toggle(g, x, y, w, T(L"无限冲刺耐力（永不力竭）", L"無限衝刺耐力（永不力竭）", L"Infinite Sprint Stamina"), &C.infStamina); y += 48.f;
        SliderReset(g, x, y, w, T(L"飞天速度", L"飛天速度", L"Fly Speed"), &C.flySpeed, 2.f, 40.f, L"%.1f", 12.f); y += 56.f;
        SliderReset(g, x, y, w, T(L"超级跳倍率 (JumpZ)", L"超級跳倍率 (JumpZ)", L"Super Jump Mul"), &C.jumpMul, 0.5f, 5.f, L"x%.2f", 1.f); y += 56.f;
        SliderReset(g, x, y, w, T(L"重力倍率（调低即月球跳）", L"重力倍率（調低即月球跳）", L"Gravity Scale"), &C.gravityScale, 0.1f, 2.f, L"x%.2f", 1.f);

        DrawCardBox(g, rx, cy, rw, 260.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"移动操作说明", L"移動操作說明", L"Movement Notes")); ry += 36.f;
        TextWrap(g, T(
            L"• 飞天模式：WASD 沿相机方向飞行，Shift 加速 1.8x，空格/PgUp 上升，Ctrl/PgDn 下降。\n• 超级跳与低重力在关闭飞天时即时生效，重置或按 END 卸载自动还原原版物理参数。\n• 无限耐力直写 ZCharacterMovementComponent 实时耐力并清除力竭锁定。",
            L"• 飛天模式：WASD 沿相機方向飛行，Shift 加速 1.8x，空白/PgUp 上升，Ctrl/PgDn 下降。\n• 超級跳與低重力在關閉飛天時即時生效，重置或按 END 卸載自動還原原版物理參數。\n• 無限耐力直寫 ZCharacterMovementComponent 即時耐力並清除力竭鎖定。",
            L"• Fly: WASD camera-relative, Shift 1.8x boost, Space/PgUp up, Ctrl/PgDn down.\n• Super Jump & Low Gravity apply outside Fly Mode and cleanly restore on reset/END.\n• Infinite Stamina refills live movement stamina and clears exhaustion lock."),
            RectF(rix, ry, riw, 180.f), DimC(), g_fontS);
    }

    // =========================================================================
    // PAGE 12: Co-op Players List & Support Panel
    // =========================================================================
    else if (page == PAGE_COOP_LIST) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        wchar_t hdr[128];
        swprintf(hdr, 128, T(L"联机玩家（%ls | %d 人）",
                             L"連線玩家（%ls | %d 人）",
                             L"Players (%ls | %d)"),
                 ws.isHost ? T(L"房主/单人", L"房主/單人", L"Host/Solo") : T(L"客机", L"客機", L"Client"),
                 (int)ws.players.size());
        SectionTitle(g, x, y, w, hdr); y += 36.f;
        if (ws.players.empty()) {
            Text(g, T(L"当前不在对局中或未检测到玩家列表", L"目前不在對局中或未偵測到玩家列表", L"Not in match / no players found"), RectF(x, y, w, 32.f), DimC(), g_font);
        } else {
            if (g_coopSelIdx < 0 || g_coopSelIdx >= (int)ws.players.size()) g_coopSelIdx = 0;
            for (int i = 0; i < (int)ws.players.size(); ++i) {
                const auto& p = ws.players[i];
                bool frozen = IsPlayerFrozen(p.ps);
                wchar_t row[180];
                if (p.isLocal) {
                    swprintf(row, 180, L"%ls%ls | %.0f%% | $%d",
                             p.name.c_str(), T(L"(本机)", L"(本機)", L"(You)"), p.hp01 * 100.f, p.points);
                } else {
                    swprintf(row, 180, L"%ls | %.0f%% | %.0fm%ls%ls",
                             p.name.c_str(), p.hp01 * 100.f, p.distM,
                             p.downed ? T(L" [倒地]", L" [倒地]", L" [DOWN]") : L"",
                             frozen   ? T(L" [冻结]", L" [凍結]", L" [FROZEN]") : L"");
                }
                if (SelectButton(g, x, y, w, row, g_coopSelIdx == i, 38.f)) g_coopSelIdx = i;
                y += 44.f;
            }
        }

        // Right card: Selected Teammate Support & Host Control Panel
        DrawCardBox(g, rx, cy, rw, ch - 8.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"队友支援与房主控制（房主生效）", L"隊友支援與房主控制（房主生效）", L"Teammate Support & Control (Host)")); ry += 36.f;
        if (!ws.players.empty()) {
            int si = std::max(0, std::min((int)ws.players.size() - 1, g_coopSelIdx));
            const auto& sel = ws.players[si];
            bool selFrozen = IsPlayerFrozen(sel.ps);
            Text(g, sel.name.c_str(), RectF(rix, ry, riw, 30.f), ValueC(), g_fontB); ry += 32.f;
            wchar_t pinfo[140];
            swprintf(pinfo, 140, T(L"血量：%.0f%%  |  点数：$%d  |  距离：%.0fm%ls%ls",
                                   L"血量：%.0f%%  |  點數：$%d  |  距離：%.0fm%ls%ls",
                                   L"HP: %.0f%%  |  Pts: $%d  |  Dist: %.0fm%ls%ls"),
                     sel.hp01 * 100.f, sel.points, sel.distM,
                     sel.downed ? T(L" [倒地]", L" [倒地]", L" [DOWN]") : L"",
                     selFrozen  ? T(L" [已冻结]", L" [已凍結]", L" [FROZEN]") : L"");
            Text(g, pinfo, RectF(rix, ry, riw, 24.f), (sel.downed || selFrozen) ? Color(255, 255, 95, 110) : SecC(), g_fontS); ry += 34.f;

            float hw = (riw - 10.f) * 0.5f;
            if (Button(g, rix, ry, hw, T(L"远程满血复活", L"遠端滿血復活", L"Revive & Heal"), 38.f)) {
                QueueJob(JOB_COOP_REVIVE_PLAYER, 0, {}, sel.ps);
            }
            if (Button(g, rix + hw + 10.f, ry, hw, T(L"补满弹药与手雷", L"補滿彈藥與手雷", L"Refill Ammo/Nades"), 38.f)) {
                QueueJob(JOB_COOP_REFILL_PLAYER, 0, {}, sel.ps);
            }
            ry += 44.f;
            if (Button(g, rix, ry, hw, T(L"赠送 +10,000 点", L"贈送 +10,000 點", L"Grant +10k Pts"), 38.f)) {
                QueueJob(JOB_COOP_GIVE_POINTS, 10000, {}, sel.ps);
            }
            if (Button(g, rix + hw + 10.f, ry, hw, T(L"发放选定枪械", L"發放選定槍械", L"Give Sel Weapon"), 38.f)) {
                QueueJob(JOB_COOP_GIVE_WEAPON_ONE, g_armSelIdx, {}, sel.ps);
            }
            ry += 44.f;
            if (Button(g, rix, ry, hw, T(L"传送到该队友身边", L"傳送到該隊友身邊", L"TP to Player"), 38.f)) {
                QueueJob(JOB_COOP_TP_TO_PLAYER, 0, {}, sel.ps);
            }
            if (Button(g, rix + hw + 10.f, ry, hw, T(L"拉该队友到我前方", L"拉該隊友到我前方", L"Pull Player Here"), 38.f)) {
                QueueJob(JOB_COOP_PULL_PLAYER, 0, {}, sel.ps);
            }
            ry += 44.f;
            const wchar_t* frzLb = selFrozen
                ? T(L"解冻该玩家", L"解凍該玩家", L"Unfreeze Player")
                : T(L"冻结该玩家行动", L"凍結該玩家行動", L"Freeze Player");
            if (Button(g, rix, ry, hw, frzLb, 38.f)) {
                QueueJob(JOB_COOP_TOGGLE_FREEZE, 0, {}, sel.ps);
            }
            if (Button(g, rix + hw + 10.f, ry, hw, T(L"踢出该玩家 (Kick)", L"踢出該玩家 (Kick)", L"Kick Player"), 38.f)) {
                QueueJob(JOB_COOP_KICK_PLAYER, 0, {}, sel.ps);
            }
            ry += 52.f;

            SectionTitle(g, rix, ry, riw, T(L"全队一键支援（房主权威）", L"全隊一鍵支援（房主權威）", L"Squad Quick Support (Host)")); ry += 34.f;
            if (Button(g, rix, ry, hw, T(L"全队满血复活", L"全隊滿血復活", L"Revive All"), 38.f)) {
                QueueJob(JOB_COOP_REVIVE_ALL);
            }
            if (Button(g, rix + hw + 10.f, ry, hw, T(L"全队补满弹药", L"全隊補滿彈藥", L"Refill All Ammo"), 38.f)) {
                QueueJob(JOB_COOP_REFILL_ALL);
            }
            ry += 44.f;
            if (Button(g, rix, ry, hw, T(L"全队 +10,000 点", L"全隊 +10,000 點", L"Squad +10k Pts"), 38.f)) {
                QueueJob(JOB_COOP_POINTS_ALL, 10000);
            }
            if (Button(g, rix + hw + 10.f, ry, hw, T(L"全队拉至我身边", L"全隊拉至我身邊", L"Pull All Here"), 38.f)) {
                QueueJob(JOB_TP_PLAYERS_HERE);
            }
            ry += 48.f;
            TextWrap(g, T(L"提示：更多全队无敌、自动急救、防飞天与防炸房熔断请在「联机整活 → 房主守护」中开启；队友 ESP 请在「战术 HUD」开启。",
                          L"提示：更多全隊無敵、自動急救、防飛天與防炸房熔斷請在「連線整活 → 房主守護」中開啟；隊友 ESP 請在「戰術 HUD」開啟。",
                          L"Tip: Open Co-op -> Host Guard for Squad God Mode, Auto-Revive, Anti-Fly & Anti-Crash; Teammate ESP is under Tactical HUD."),
                     RectF(rix, ry, riw, 72.f), DimC(), g_fontS);
        } else {
            TextWrap(g, T(L"进入对局后即可在此选择队友进行远程支援、补弹、发枪、冻结、踢人与互传。",
                          L"進入對局後即可在此選擇隊友進行遠端支援、補彈、發槍、凍結、踢人與互傳。",
                          L"Join a match to select teammates for remote support, weapon grants, freeze, kick, and teleport."),
                     RectF(rix, ry, riw, 80.f), DimC(), g_fontS);
        }
    }

    // =========================================================================
    // PAGE 13: Third Person & Fun
    // =========================================================================
    else if (page == PAGE_COOP_FUN) {
        DrawCardBox(g, cx, cy, lw, 340.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"第三人称过肩视角", L"第三人稱過肩視角", L"Third-Person Shoulder View")); y += 34.f;
        Toggle(g, x, y, w, T(L"开启第三视角", L"開啟第三視角", L"Enable Third Person"), &C.thirdPerson); y += 44.f;
        SliderReset(g, x, y, w, T(L"镜头距离", L"鏡頭距離", L"Camera Distance"), &C.tpDist, 1.f, 12.f, L"%.1f m", 3.2f); y += 54.f;
        SliderReset(g, x, y, w, T(L"视野角度 (FOV)", L"視野角度 (FOV)", L"Field of View"), &C.tpFov, 45.f, 120.f, L"%.0f°", 90.f); y += 54.f;
        HotkeyBar(g, x, y, w, T(L"第三视角全局快捷键", L"第三視角全域快捷鍵", L"Third-Person Hotkey"), C.tpKey, &g_bindTpKey);
    }

    // =========================================================================
    // PAGE 14: Config Management
    // =========================================================================
    else if (page == PAGE_CONFIG) {
        DrawCardBox(g, cx, cy, lw, 330.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"本地配置文件管理", L"本地設定檔管理", L"Config Management")); y += 38.f;
        if (Button(g, x, y, w, T(L"保存当前配置 (config.ini)", L"儲存目前設定 (config.ini)", L"Save Config (config.ini)"), 42.f)) {
            bool backupFailed = false;
            if (!SaveConfig(&backupFailed)) ShowToast(T(L"保存失败", L"儲存失敗", L"Save failed"));
            else if (backupFailed) ShowToast(T(L"配置已保存，备份更新失败", L"設定已儲存，備份更新失敗", L"Saved, but backup update failed"));
            else ShowToast(T(L"配置已保存", L"設定已儲存", L"Config saved"));
        }
        y += 50.f;
        if (Button(g, x, y, w, T(L"读取已保存配置", L"讀取已儲存設定", L"Load Saved Config"), 42.f)) {
            switch (LoadConfig()) {
                case ConfigRead::Loaded: ShowToast(T(L"配置已读取", L"設定已讀取", L"Config loaded")); break;
                case ConfigRead::Missing: ShowToast(T(L"未找到配置文件", L"未找到設定檔", L"Config file not found")); break;
                case ConfigRead::Invalid: ShowToast(T(L"配置为空或无效，已保留当前设置", L"設定為空或無效，已保留目前設定", L"Empty or invalid config. Settings unchanged.")); break;
                case ConfigRead::Error: ShowToast(T(L"无法读取配置文件", L"無法讀取設定檔", L"Cannot read config file")); break;
            }
        }
        y += 50.f;
        if (Button(g, x, y, w, T(L"初始化默认配置（关闭全部开关）", L"初始化預設設定（關閉全部開關）", L"Reset All to Defaults"), 42.f)) {
            ResetConfigDefaults();
            ShowToast(T(L"已恢复默认配置", L"已恢復預設設定", L"Reset to defaults"));
        }
        y += 50.f;
        if (Button(g, x, y, w, T(L"删除本地配置文件", L"刪除本地設定檔", L"Delete Config File"), 42.f)) {
            switch (DeleteConfig()) {
                case ERROR_SUCCESS: ShowToast(T(L"已删除配置文件", L"已刪除設定檔", L"Config deleted")); break;
                case ERROR_FILE_NOT_FOUND:
                case ERROR_PATH_NOT_FOUND: ShowToast(T(L"无配置文件可删", L"無設定檔可刪", L"No config to delete")); break;
                case ERROR_ACCESS_DENIED: ShowToast(T(L"文件只读或无删除权限", L"檔案唯讀或無刪除權限", L"Read-only file or access denied")); break;
                case ERROR_SHARING_VIOLATION: ShowToast(T(L"配置文件正在使用", L"設定檔正在使用", L"Config file in use")); break;
                default: ShowToast(T(L"删除配置失败", L"刪除設定失敗", L"Could not delete config"));
            }
        }

        DrawCardBox(g, rx, cy, rw, 220.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"配置路径与说明", L"設定路徑與說明", L"Config Path")); ry += 36.f;
        TextWrap(g, ConfigPath().c_str(), RectF(rix, ry, riw, 60.f), ValueC(), g_fontS); ry += 64.f;
        TextWrap(g, T(L"启动时若存在 config.ini 将自动读取；默认全部主动改写项为关闭状态。",
                      L"啟動時若存在 config.ini 將自動讀取；預設全部主動改寫項為關閉狀態。",
                      L"Auto-loads config.ini on startup if present; all active modifiers default to OFF."),
                 RectF(rix, ry, riw, 60.f), DimC(), g_fontS);
    }

    // =========================================================================
    // PAGE 15: Built-in Focus-Free HSV Color Palette (All 3 ESP Groups!)
    // =========================================================================
    else if (page == PAGE_COLORS) {
        const auto& items = GetColorItems();
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 12.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"全部 ESP 与 HUD 颜色（点击编辑）", L"全部 ESP 與 HUD 顏色（點擊編輯）", L"All ESP & HUD Colors")); y += 30.f;

        const int perPage = 14;
        int maxPage = std::max(0, ((int)items.size() - 1) / perPage);
        if (g_colorPage > maxPage) g_colorPage = maxPage;
        int start = g_colorPage * perPage;
        int end   = std::min((int)items.size(), start + perPage);

        for (int i = start; i < end; ++i) {
            bool sel = (g_colorSelIdx == i), hov = MouseIn(x, y, w, 34.f);
            FillRound(g, RectF(x, y, w, 34.f), 7.f, sel ? Color(255, 34, 44, 62) : (hov ? Color(255, 38, 43, 54) : Color(255, 28, 32, 40)));
            StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, 33.f), 7.f, sel ? Accent(215) : Color(130, 45, 51, 64), sel ? 1.3f : 1.f);
            Text(g, T(items[i].sc, items[i].tc, items[i].en), RectF(x + 12.f, y, w - 76.f, 34.f), TextC(), g_fontS);
            FillRound(g, RectF(x + w - 52.f, y + 6.f, 40.f, 22.f), 5.f, RgbColor(*items[i].ptr));
            StrokeRound(g, RectF(x + w - 52.f, y + 6.f, 40.f, 22.f), 5.f, Color(180, 255, 255, 255), 1.f);
            if (Clicked(x, y, w, 34.f)) { g_colorSelIdx = i; g_colorDragMode = 0; }
            y += 38.f;
        }
        float py = cy + ch - 54.f, bw = 90.f;
        if (Button(g, x, py, bw, T(L"上一页", L"上一頁", L"Prev"), 32.f) && g_colorPage > 0) --g_colorPage;
        wchar_t pgTxt[32]; swprintf(pgTxt, 32, L"%d / %d", g_colorPage + 1, maxPage + 1);
        Text(g, pgTxt, RectF(x + bw, py, w - bw * 2.f, 32.f), DimC(), g_fontS, true);
        if (Button(g, x + w - bw, py, bw, T(L"下一页", L"下一頁", L"Next"), 32.f) && g_colorPage < maxPage) ++g_colorPage;

        // Right column: Interactive 2D SV square + Hue bar + Hex preview + 12 presets
        DrawCardBox(g, rx, cy, rw, 440.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        int idx = std::max(0, std::min((int)items.size() - 1, g_colorSelIdx));
        const auto& cur = items[idx];
        SectionTitle(g, rix, ry, riw, T(cur.sc, cur.tc, cur.en)); ry += 36.f;

        float hVal = 0.f, sVal = 1.f, vVal = 1.f;
        RgbToHsv(*cur.ptr, hVal, sVal, vVal);
        EnsureColorPickerBitmaps(hVal);

        float svX = rix, svY = ry, svW = riw, svH = 160.f;
        g.DrawImage(g_colorSvBmp, RectF(svX, svY, svW, svH));
        StrokeRound(g, RectF(svX, svY, svW, svH), 4.f, Color(160, 255, 255, 255), 1.2f);
        float dotX = svX + sVal * svW, dotY = svY + (1.f - vVal) * svH;
        Pen pW(Color(255, 255, 255, 255), 2.f);
        g.DrawEllipse(&pW, dotX - 5.f, dotY - 5.f, 10.f, 10.f);
        if (Clicked(svX, svY, svW, svH) || (MouseIn(svX, svY, svW, svH) && g_mdown && g_colorDragMode == 0)) g_colorDragMode = 1;
        if (g_colorDragMode == 1 && g_mdown) {
            sVal = std::max(0.f, std::min(1.f, ((float)g_mx - svX) / svW));
            vVal = std::max(0.f, std::min(1.f, 1.f - ((float)g_my - svY) / svH));
            *cur.ptr = HsvToRgb(hVal, sVal, vVal);
        }
        ry += svH + 12.f;

        // Hue rainbow bar
        float hbX = rix, hbY = ry, hbW = riw, hbH = 22.f;
        g.DrawImage(g_colorHueBmp, RectF(hbX, hbY, hbW, hbH));
        StrokeRound(g, RectF(hbX, hbY, hbW, hbH), 4.f, Color(160, 255, 255, 255), 1.f);
        float hx = hbX + (hVal / 360.f) * hbW;
        g.DrawRectangle(&pW, hx - 2.f, hbY - 1.f, 4.f, hbH + 2.f);
        if (Clicked(hbX, hbY, hbW, hbH) || (MouseIn(hbX, hbY, hbW, hbH) && g_mdown && g_colorDragMode == 0)) g_colorDragMode = 2;
        if (g_colorDragMode == 2 && g_mdown) {
            hVal = std::max(0.f, std::min(359.5f, ((float)g_mx - hbX) / hbW * 360.f));
            *cur.ptr = HsvToRgb(hVal, sVal, vVal);
        }
        ry += hbH + 14.f;

        // Preview + Hex code
        FillRound(g, RectF(rix, ry, 54.f, 28.f), 6.f, RgbColor(*cur.ptr));
        StrokeRound(g, RectF(rix, ry, 54.f, 28.f), 6.f, Color(200, 255, 255, 255), 1.f);
        wchar_t hexBuf[32]; swprintf(hexBuf, 32, L"#%06X", (*cur.ptr) & 0xFFFFFF);
        Text(g, hexBuf, RectF(rix + 64.f, ry, 140.f, 28.f), ValueC(), g_fontSB);
        ry += 38.f;

        // 12 quick presets
        static const int kPresets[12] = {
            0x76EBFF, 0x4CFF88, 0xFF5566, 0xFFEB55, 0x8B6CFF, 0xFFFFFF,
            0xFF9F43, 0x55EFC4, 0xFD79A8, 0x74B9FF, 0xFDCB6E, 0xE17055
        };
        float pw = (riw - 5.f * 6.f) / 6.f;
        for (int i = 0; i < 12; ++i) {
            float px = rix + (i % 6) * (pw + 6.f);
            float py = ry + (i / 6) * 32.f;
            FillRound(g, RectF(px, py, pw, 24.f), 5.f, RgbColor(kPresets[i]));
            StrokeRound(g, RectF(px, py, pw, 24.f), 5.f, Color(140, 255, 255, 255), 1.f);
            if (Clicked(px, py, pw, 24.f)) *cur.ptr = kPresets[i];
        }
        ry += 74.f;

        float hw = (riw - 10.f) * 0.5f;
        if (Button(g, rix, ry, hw, T(L"重置此项颜色", L"重置此項顏色", L"Reset Color"), 36.f)) *cur.ptr = cur.defVal;
        if (Button(g, rix + hw + 10.f, ry, hw, T(L"重置全部颜色", L"重置全部顏色", L"Reset All"), 36.f)) {
            for (const auto& it : items) *it.ptr = it.defVal;
        }
    }

    // =========================================================================
    // PAGE 16: Tactical HUD & Teammate ESP
    // =========================================================================
    else if (page == PAGE_TACTICAL) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"屏幕外预警与战术准星", L"螢幕外預警與戰術準星", L"Offscreen Warning & Tactical HUD")); y += 34.f;
        Toggle(g, x, y, w, T(L"屏幕外敌人方向预警箭头", L"螢幕外敵人方向預警箭頭", L"Offscreen Enemy Arrows"), &C.espOffscreen); y += 44.f;
        SliderReset(g, x, y, w, T(L"预警箭环半径", L"預警箭環半徑", L"Warning Ring Radius"), &C.espOffscreenRadius, 100.f, 500.f, L"%.0f px", 260.f); y += 58.f;
        Toggle(g, x, y, w, T(L"自定义战术准星（锁敌变色）", L"自訂戰術準星（鎖敵變色）", L"Tactical Crosshair"), &C.espCrosshair); y += 44.f;
        Toggle(g, x, y, w, T(L"锁定目标信息条与弹道提前点", L"鎖定目標資訊條與彈道提前點", L"Target Info Bar & Lead Marker"), &C.espTargetInfo); y += 52.f;
        TextWrap(g, T(
            L"• 屏幕外预警不依赖敌人 ESP 总开关，可单独开启；Boss 自动金色高亮，12m 内近距敌人自动变红提醒。\n• 锁敌信息条位于顶部灵动岛下方，实时展示当前自瞄/子追目标名称、血条、距离与可见性。",
            L"• 螢幕外預警不依賴敵人 ESP 總開關，可單獨開啟；Boss 自動金色高亮，12m 內近距敵人自動變紅提醒。\n• 鎖敵資訊條位於頂部靈動島下方，即時展示目前自瞄/子追目標名稱、血條、距離與可見性。",
            L"• Offscreen Arrows work independently of Enemy ESP; Bosses highlight gold and <12m threats flash red.\n• Lock Info Bar displays live Aim/BT target name, HP bar, distance, and LOS status."),
            RectF(x, y, w, 130.f), DimC(), g_fontS);

        DrawCardBox(g, rx, cy, rw, ch - 8.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"队友 ESP 透视（房主/客机通用）", L"隊友 ESP 透視（房主/客機通用）", L"Teammate ESP (Host & Client)")); ry += 34.f;
        Toggle(g, rix, ry, riw, T(L"开启队友 ESP 透视", L"開啟隊友 ESP 透視", L"Enable Teammate ESP"), &C.espTeammate); ry += 44.f;
        Toggle(g, rix, ry, riw, T(L"绘制队友方框", L"繪製隊友方框", L"Teammate 2D Box"), &C.espTeammateBox); ry += 44.f;
        Toggle(g, rix, ry, riw, T(L"倒地队友红色求救高亮", L"倒地隊友紅色求救高亮", L"Highlight Downed Teammates"), &C.espTeammateDowned); ry += 52.f;

        int teamCnt = 0, downCnt = 0;
        for (const auto& p : ws.players) {
            if (!p.isLocal) { ++teamCnt; if (p.downed) ++downCnt; }
        }
        wchar_t tbuf[128];
        swprintf(tbuf, 128, T(L"当前联机队友：%d 人   |   倒地：%d 人", L"目前連線隊友：%d 人   |   倒地：%d 人", L"Remote Teammates: %d   |   Downed: %d"), teamCnt, downCnt);
        Text(g, tbuf, RectF(rix, ry, riw, 28.f), ValueC(), g_fontSB); ry += 36.f;
        TextWrap(g, T(L"可在「配置颜色 → ESP 颜色」第 2 页自定义骨架、预警箭、准星与队友颜色。",
                      L"可在「設定顏色 → ESP 顏色」第 2 頁自訂骨架、預警箭、準星與隊友顏色。",
                      L"Customize Skeleton, Offscreen, Crosshair & Teammate colors on Page 2 of ESP Colors."),
                 RectF(rix, ry, riw, 60.f), DimC(), g_fontS);
    }

    // =========================================================================
    // PAGE 17: Point Teleport, Crosshair Blink & Coordinate Bookmarks
    // =========================================================================
    else if (page == PAGE_TELEPORT) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"一键点位传送（自动寻找最近）", L"一鍵點位傳送（自動尋找最近）", L"Teleport to Nearest Spot")); y += 36.f;
        float hw = (w - 10.f) * 0.5f;
        if (Button(g, x, y, hw, T(L"最近枪匠工作台", L"最近槍匠工作台", L"Nearest Gunsmith"), 38.f)) QueueJob(JOB_TP_NEAREST_SPOT, 0);
        if (Button(g, x + hw + 10.f, y, hw, T(L"最近未搜暗格", L"最近未搜暗格", L"Unlooted Stash"), 38.f)) QueueJob(JOB_TP_NEAREST_SPOT, 1);
        y += 46.f;
        if (Button(g, x, y, hw, T(L"最近空投补给箱", L"最近空投補給箱", L"Nearest Air Crate"), 38.f)) QueueJob(JOB_TP_NEAREST_SPOT, 2);
        if (Button(g, x + hw + 10.f, y, hw, T(L"最近黑市军火", L"最近黑市軍火", L"Black Market"), 38.f)) QueueJob(JOB_TP_NEAREST_SPOT, 3);
        y += 46.f;
        if (Button(g, x, y, w, T(L"最近发电机 (ZGenerator)", L"最近發電機 (ZGenerator)", L"Nearest Generator"), 38.f)) QueueJob(JOB_TP_NEAREST_SPOT, 4);
        y += 54.f;

        SectionTitle(g, x, y, w, T(L"准星瞬移 / 闪现 (Blink)", L"準星瞬移 / 閃現 (Blink)", L"Crosshair Blink")); y += 36.f;
        if (Button(g, x, y, w, T(L"立即闪现至准星所指位置", L"立即閃現至準星所指位置", L"Blink to Crosshair Now"), 40.f)) {
            QueueJob(JOB_BLINK_CROSSHAIR);
        }
        y += 48.f;
        SliderReset(g, x, y, w, T(L"最大闪现距离", L"最大閃現距離", L"Max Blink Distance"), &C.blinkMaxDist, 10.f, 200.f, L"%.0f m", 60.f); y += 56.f;
        HotkeyBar(g, x, y, w, T(L"准星闪现全局快捷键", L"準星閃現全域快捷鍵", L"Blink Global Hotkey"), C.blinkKey, &g_bindBlinkKey);

        // Right card: 4 Custom Coordinate Bookmarks
        DrawCardBox(g, rx, cy, rw, ch - 8.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"自定义坐标书签（4 槽位）", L"自訂座標書籤（4 槽位）", L"Coordinate Bookmarks (4 Slots)")); ry += 36.f;

        TeleportBookmark bms[4]{};
        { std::lock_guard<std::mutex> lk(g_bmMtx); for (int i = 0; i < 4; ++i) bms[i] = g_bookmarks[i]; }

        for (int i = 0; i < 4; ++i) {
            wchar_t lbl[128];
            if (bms[i].valid) {
                swprintf(lbl, 128, T(L"书签 #%d  (%.0f, %.0f, %.0f)", L"書籤 #%d  (%.0f, %.0f, %.0f)", L"Slot #%d  (%.0f, %.0f, %.0f)"),
                         i + 1, bms[i].pos.x * 0.01, bms[i].pos.y * 0.01, bms[i].pos.z * 0.01);
            } else {
                swprintf(lbl, 128, T(L"书签 #%d  [空槽位]", L"書籤 #%d  [空槽位]", L"Slot #%d  [Empty]"), i + 1);
            }
            if (SelectButton(g, rix, ry, riw, lbl, g_activeBookmark == i, 36.f)) g_activeBookmark = i;
            ry += 42.f;
        }
        ry += 6.f;
        float bw3 = (riw - 16.f) / 3.f;
        if (Button(g, rix, ry, bw3, T(L"保存当前位置", L"儲存目前位置", L"Save Here"), 38.f)) {
            QueueJob(JOB_SAVE_BOOKMARK, g_activeBookmark);
        }
        if (Button(g, rix + bw3 + 8.f, ry, bw3, T(L"传送到书签", L"傳送到書籤", L"Teleport"), 38.f)) {
            QueueJob(JOB_TP_BOOKMARK, g_activeBookmark);
        }
        if (Button(g, rix + (bw3 + 8.f) * 2.f, ry, bw3, T(L"清空槽位", L"清空槽位", L"Clear"), 38.f)) {
            std::lock_guard<std::mutex> lk(g_bmMtx);
            g_bookmarks[g_activeBookmark].valid = false;
            ShowToast(T(L"已清空该书签", L"已清空該書籤", L"Bookmark cleared"));
        }
        ry += 50.f;
        HotkeyBar(g, rix, ry, riw, T(L"回传当前书签全局快捷键", L"回傳目前書籤全域快捷鍵", L"Bookmark TP Hotkey"), C.bookmarkKey, &g_bindBookmarkKey); ry += 54.f;
        TextWrap(g, T(L"提示：选中任意书签槽位后保存坐标，局内随时按全局热键一键回传；瞬移自动沿撞击法线回退防卡墙。",
                      L"提示：選中任意書籤槽位後儲存座標，局內隨時按全域熱鍵一鍵回傳；瞬移自動沿撞擊法線回退防卡牆。",
                      L"Tip: Select any slot to save your position and bind a global hotkey for instant recall. Blink auto-offsets off walls."),
                 RectF(rix, ry, riw, 90.f), DimC(), g_fontS);
    }

    // =========================================================================
    // PAGE 18: Deep Weapon Mods, Gunsmith & Loadout Slot Expansion (v1.7)
    // =========================================================================
    else if (page == PAGE_WEAPON_MODS) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"元素附魔 · 火控 · 弹道与穿甲", L"元素附魔 · 火控 · 彈道與穿甲", L"Element, Fire Control & Ballistics")); y += 34.f;

        const wchar_t* elems[5] = {
            T(L"原版", L"原版", L"Vanilla"),
            T(L"火焰", L"火焰", L"Fire"),
            T(L"冰霜", L"冰霜", L"Frost"),
            T(L"电击", L"電擊", L"Shock"),
            T(L"酸蚀", L"酸蝕", L"Acid")
        };
        SegmentedRow(g, x, y, w, elems, 5, &C.wepForceElement, 32.f); y += 42.f;
        SliderReset(g, x, y, w, T(L"元素威力倍率", L"元素威力倍率", L"Element Potency Mul"), &C.wepElemPowerMul, 1.f, 10.f, L"x%.2f", 1.f); y += 52.f;
        Toggle(g, x, y, w, T(L"全自动火控改造（半自动/连发改全自动）", L"全自動火控改造（半自動/連發改全自動）", L"Full-Auto Fire Control"), &C.wepFullAuto); y += 42.f;
        Toggle(g, x, y, w, T(L"无距离伤害衰减（全距离满伤害）", L"無距離傷害衰減（全距離滿傷害）", L"Zero Damage Falloff"), &C.wepNoFalloff); y += 42.f;
        Toggle(g, x, y, w, T(L"即时高速弹道 / 零下坠（激光直打）", L"即時高速彈道 / 零下墜（雷射直打）", L"Instant High-Velocity / Zero Drop"), &C.wepInstantBall); y += 46.f;
        SliderReset(g, x, y, w, T(L"子弹 / 抛射物初速倍率", L"子彈 / 拋射物初速倍率", L"Muzzle Velocity Mul"), &C.wepBulletSpdMul, 1.f, 8.f, L"x%.2f", 1.f); y += 52.f;
        float pierceF = (float)C.wepPierceBonus;
        SliderReset(g, x, y, w, T(L"超级穿透（活体穿敌 + 穿掩体）", L"超級穿透（活體穿敵 + 穿掩體）", L"Super Penetration (Living + Cover)"), &pierceF, 0.f, 8.f, L"+%.0f", 0.f);
        C.wepPierceBonus = (int)roundf(pierceF);
        y += 52.f;
        float pelletF = (float)C.wepPelletMul;
        SliderReset(g, x, y, w, T(L"单发弹丸数量倍增（上限 20x / 62发）", L"單發彈丸數量倍增（上限 20x / 62發）", L"Pellet Multiplier (Up to 20x / 62)"), &pelletF, 1.f, 20.f, L"x%.0f", 1.f);
        C.wepPelletMul = (int)roundf(pelletF);

        // Right card: Gunsmith Upgrade, Free Shop, Slot Expansion & Quick Slot Switcher
        DrawCardBox(g, rx, cy, rw, ch - 8.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"枪匠强化 · 槽位扩容 · 黑市", L"槍匠強化 · 槽位擴容 · 黑市", L"Gunsmith, Slots & Shop")); ry += 34.f;

        float carryF = (float)C.wepMaxCarry;
        SliderReset(g, rix, ry, riw, T(L"武器携带槽位上限（0=原版）", L"武器攜帶槽位上限（0=原版）", L"Carry Slot Cap (0=Vanilla)"), &carryF, 0.f, 8.f, L"%.0f", 0.f);
        C.wepMaxCarry = (int)roundf(carryF);
        ry += 52.f;
        Toggle(g, rix, ry, riw, T(L"免费购枪 / 零价墙购（关闭还原原价）", L"免費購槍 / 零價牆購（關閉還原原價）", L"Free WallBuy & Weapon Prices"), &C.wepFreeShop); ry += 46.f;

        float hw = (riw - 10.f) * 0.5f;
        if (Button(g, rix, ry, hw, T(L"当前武器 Mark +1", L"目前武器 Mark +1", L"Active Mark +1"), 36.f)) {
            QueueJob(JOB_GUNSMITH_SET_MARK, 0);
        }
        if (Button(g, rix + hw + 10.f, ry, hw, T(L"当前武器满级 Mark V", L"目前武器滿級 Mark V", L"Active Max Mark V"), 36.f)) {
            QueueJob(JOB_GUNSMITH_SET_MARK, 1);
        }
        ry += 44.f;
        if (Button(g, rix, ry, hw, T(L"全部携枪满级 Mark V", L"全部攜槍滿級 Mark V", L"All Guns Mark V"), 36.f)) {
            QueueJob(JOB_GUNSMITH_SET_MARK, 2);
        }
        if (Button(g, rix + hw + 10.f, ry, hw, T(L"远程呼出枪匠界面", L"遠端呼出槍匠介面", L"Remote Gunsmith UI"), 36.f)) {
            QueueJob(JOB_GUNSMITH_OPEN_UI);
        }
        ry += 44.f;
        if (Button(g, rix, ry, hw, T(L"传至最近枪匠台", L"傳至最近槍匠台", L"TP Nearest Gunsmith"), 34.f)) {
            QueueJob(JOB_TP_NEAREST_SPOT, 0);
        }
        if (Button(g, rix + hw + 10.f, ry, hw, T(L"传至最近黑市", L"傳至最近黑市", L"TP Black Market"), 34.f)) {
            QueueJob(JOB_TP_NEAREST_SPOT, 3);
        }
        ry += 46.f;

        wchar_t lhdr[96];
        swprintf(lhdr, 96, T(L"当前随身武器栏（%d / %d 槽 · 点击直切）", L"目前隨身武器欄（%d / %d 槽 · 點擊直切）", L"Carried Loadout (%d / %d · Click to Switch)"),
                 (int)ws.loadout.size(), std::max(ws.maxCarry, (int)ws.loadout.size()));
        SectionTitle(g, rix, ry, riw, lhdr); ry += 32.f;
        if (ws.loadout.empty()) {
            Text(g, T(L"进入对局装备武器后显示槽位列表", L"進入對局裝備武器後顯示槽位列表", L"Equip weapons in match to see loadout slots"), RectF(rix, ry, riw, 28.f), DimC(), g_fontS);
        } else {
            int maxShow = std::min(6, (int)ws.loadout.size());
            for (int i = 0; i < maxShow; ++i) {
                const auto& ce = ws.loadout[i];
                wchar_t lb[128];
                swprintf(lb, 128, L"#%d  %ls  [MK %d]%ls", ce.slot + 1, ce.name.c_str(), (int)ce.mark,
                         ce.active ? T(L"  (手持)", L"  (手持)", L"  (Active)") : L"");
                if (SelectButton(g, rix, ry, riw, lb, ce.active, 32.f)) {
                    QueueJob(JOB_WEAPON_SELECT_SLOT, ce.slot);
                }
                ry += 36.f;
            }
        }
    }

    // =========================================================================
    // PAGE 19: Squad Buffs & Host Room Guard (v1.8)
    // =========================================================================
    else if (page == PAGE_COOP_GUARD) {
        // Left card: Continuous Squad Buffs + Batch Weapon / Field Upgrade Grants
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"全队持续增益（房主权威生效）", L"全隊持續增益（房主權威生效）", L"Squad Buffs (Host Authority)")); y += 34.f;
        Toggle(g, x, y, w, T(L"全队无敌（免受伤害与倒地）", L"全隊無敵（免受傷害與倒地）", L"All-Squad God Mode"), &C.coopAllGod); y += 44.f;
        Toggle(g, x, y, w, T(L"全队倒地自动急救守护", L"全隊倒地自動急救守護", L"Auto-Revive Downed Teammates"), &C.coopAutoRevive); y += 44.f;
        Toggle(g, x, y, w, T(L"全队无限弹药与手雷补给", L"全隊無限彈藥與手雷補給", L"Squad Infinite Ammo & Grenades"), &C.coopAllInfAmmo); y += 52.f;

        SectionTitle(g, x, y, w, T(L"全队配发神装与战地升级", L"全隊配發神裝與戰地升級", L"Squad Weapon & Upgrade Grants")); y += 34.f;

        // Current selected Armory weapon preview
        std::wstring selWepName = T(L"（请先在枪械库加载）", L"（請先在槍械庫載入）", L"(Open Armory to load)");
        int selWepIdx = -1;
        {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            if (!g_armoryDefs.empty()) {
                selWepIdx = std::max(0, std::min((int)g_armoryDefs.size() - 1, g_armSelIdx));
                selWepName = g_armoryDefs[selWepIdx].dispName;
            }
        }
        uintptr_t selPlayerPS = 0;
        std::wstring selPlayerName = T(L"未选中", L"未選中", L"None");
        if (!ws.players.empty()) {
            int pi = std::max(0, std::min((int)ws.players.size() - 1, g_coopSelIdx));
            selPlayerPS = ws.players[pi].ps;
            selPlayerName = ws.players[pi].name;
        }

        wchar_t wepHdr[160];
        swprintf(wepHdr, 160, T(L"枪械库当前选中：%ls", L"槍械庫目前選中：%ls", L"Selected Weapon: %ls"), selWepName.c_str());
        Text(g, wepHdr, RectF(x, y, w, 24.f), ValueC(), g_fontS); y += 28.f;
        float hw = (w - 10.f) * 0.5f;
        if (Button(g, x, y, hw, T(L"发给选中队友", L"發給選中隊友", L"Give to Selected"), 36.f) && selWepIdx >= 0 && selPlayerPS) {
            QueueJob(JOB_COOP_GIVE_WEAPON_ONE, selWepIdx, {}, selPlayerPS);
        }
        if (Button(g, x + hw + 10.f, y, hw, T(L"全队一键发放", L"全隊一鍵發放", L"Give to All Squad"), 36.f) && selWepIdx >= 0) {
            QueueJob(JOB_COOP_GIVE_WEAPON_ALL, selWepIdx);
        }
        y += 48.f;

        // Current selected Field Upgrade preview
        int sidx = std::max(0, std::min(ds_i18n::kFieldUpgradeCount - 1, g_upSelId));
        const auto& upSel = ds_i18n::kFieldUpgrades[sidx];
        int upRealId = (int)upSel.id;
        wchar_t upHdr[160];
        swprintf(upHdr, 160, T(L"战地升级当前选中：%ls", L"戰地升級目前選中：%ls", L"Selected Upgrade: %ls"),
                 T(upSel.scName, upSel.tcName, upSel.enName));
        Text(g, upHdr, RectF(x, y, w, 24.f), ValueC(), g_fontS); y += 28.f;
        if (Button(g, x, y, hw, T(L"发给选中队友", L"發給選中隊友", L"Grant to Selected"), 36.f) && selPlayerPS) {
            QueueJob(JOB_COOP_GIVE_UPGRADE_ONE, upRealId, {}, selPlayerPS);
        }
        if (Button(g, x + hw + 10.f, y, hw, T(L"全队一键发放", L"全隊一鍵發放", L"Grant to All Squad"), 36.f)) {
            QueueJob(JOB_COOP_GIVE_UPGRADE_ALL, upRealId);
        }
        y += 50.f;

        wchar_t curTgt[128];
        swprintf(curTgt, 128, T(L"当前目标队友（来自玩家列表）：%ls", L"目前目標隊友（來自玩家列表）：%ls", L"Target Teammate (Players tab): %ls"),
                 selPlayerName.c_str());
        Text(g, curTgt, RectF(x, y, w, 24.f), SecC(), g_fontS); y += 30.f;
        if (Button(g, x, y, hw, T(L"全队满血复活", L"全隊滿血復活", L"Revive All Squad"), 36.f)) {
            QueueJob(JOB_COOP_REVIVE_ALL);
        }
        if (Button(g, x + hw + 10.f, y, hw, T(L"全队补满弹药", L"全隊補滿彈藥", L"Refill All Ammo"), 36.f)) {
            QueueJob(JOB_COOP_REFILL_ALL);
        }

        // Right card: Host Anti-Cheat / Anti-Crash Room Guard
        DrawCardBox(g, rx, cy, rw, ch - 8.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"房主房间守护（防外挂 / 防炸房）", L"房主房間守護（防外掛 / 防炸房）", L"Host Room Guard (Anti-Cheat / Crash)")); ry += 36.f;

        const wchar_t* authTxt = ws.isHost
            ? T(L"当前权限：房主 / 单人权威（守护功能已就绪）", L"目前權限：房主 / 單人權威（守護功能已就緒）", L"Authority: Host / Solo (Room Guard Ready)")
            : T(L"当前权限：客机（房主守护与全队增益仅房主生效）", L"目前權限：客機（房主守護與全隊增益僅房主生效）", L"Authority: Client (Host Guard requires Host)");
        Text(g, authTxt, RectF(rix, ry, riw, 26.f), ws.isHost ? Color(255, 85, 240, 150) : Color(255, 255, 165, 95), g_fontSB); ry += 36.f;

        Toggle(g, rix, ry, riw, T(L"防客机飞天 / 异常高速（强制拉回地面）", L"防客機飛天 / 異常高速（強制拉回地面）", L"Anti-Fly & Speed-Hack Guard (Remote)"), &C.hostAntiFly); ry += 46.f;
        Toggle(g, rix, ry, riw, T(L"防异常刷怪炸房（超限自动熔断清理）", L"防異常刷怪炸房（超限自動熔斷清理）", L"Anti-Crash Entity Cap (Auto-Cull)"), &C.hostAntiCrash); ry += 46.f;

        float capF = (float)C.hostMaxEnemies;
        SliderReset(g, rix, ry, riw, T(L"普通敌人存活安全上限", L"普通敵人存活安全上限", L"Safe Active Enemy Cap"), &capF, 40.f, 250.f, L"%.0f", 120.f);
        C.hostMaxEnemies = (int)roundf(capF);
        ry += 58.f;

        SectionTitle(g, rix, ry, riw, T(L"守护实时统计与解冻管理", L"守護即時統計與解凍管理", L"Guard Telemetry & Freeze Control")); ry += 34.f;
        int frozenCnt = FrozenPlayerCount();
        wchar_t st1[128], st2[128];
        swprintf(st1, 128, T(L"已拦截客机飞天/超速：%d 次   |   已熔断超额怪：%d 只",
                             L"已攔截客機飛天/超速：%d 次   |   已熔斷超額怪：%d 隻",
                             L"Anti-Fly Blocks: %d   |   Culled Excess Enemies: %d"),
                 g_antiFlyBlockedCnt.load(std::memory_order_relaxed),
                 g_antiCrashCulledCnt.load(std::memory_order_relaxed));
        swprintf(st2, 128, T(L"当前已冻结远程玩家：%d 人", L"目前已凍結遠端玩家：%d 人", L"Currently Frozen Players: %d"), frozenCnt);
        Text(g, st1, RectF(rix, ry, riw, 26.f), ValueC(), g_fontS); ry += 28.f;
        Text(g, st2, RectF(rix, ry, riw, 26.f), frozenCnt > 0 ? Color(255, 255, 110, 125) : SecC(), g_fontS); ry += 38.f;

        if (Button(g, rix, ry, riw, T(L"一键解冻全部被冻结玩家", L"一鍵解凍全部被凍結玩家", L"Unfreeze All Players"), 40.f)) {
            QueueJob(JOB_COOP_UNFREEZE_ALL);
        }
        ry += 52.f;

        TextWrap(g, T(L"说明：防飞天仅针对非本机客机，不影响房主自身开启飞行；防炸房仅清理超过上限的最远普通怪并保留 Boss；按 END 安全卸载时自动解冻并还原全部队友状态。",
                      L"說明：防飛天僅針對非本機客機，不影響房主自身開啟飛行；防炸房僅清理超過上限的最遠普通怪並保留 Boss；按 END 安全卸載時自動解凍並還原全部隊友狀態。",
                      L"Note: Anti-Fly applies only to remote clients (never blocks Host fly); Anti-Crash culls farthest standard enemies while preserving Bosses; END unload unfreezes all players."),
                 RectF(rix, ry, riw, 100.f), DimC(), g_fontS);
    }
}

} // namespace ds_mod
