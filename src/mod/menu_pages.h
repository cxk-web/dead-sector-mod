#pragma once
#include "combat_assist.h"

namespace ds_mod {

enum PageId : int {
    PAGE_ESP_ENEMY  = 0,
    PAGE_ESP_WEAPON = 1,
    PAGE_ESP_PROP   = 2,
    PAGE_AIM        = 3,
    PAGE_BT         = 4,
    PAGE_WEAPON     = 5,
    PAGE_UPGRADES   = 6,
    PAGE_ARMORY     = 7,
    PAGE_ENEMY_ATTR = 8,
    PAGE_ENEMY_SUMM = 9,
    PAGE_PLAYER     = 10,
    PAGE_MOVE       = 11,
    PAGE_COOP_LIST  = 12,
    PAGE_COOP_FUN   = 13,
    PAGE_CONFIG     = 14,
    PAGE_COLORS     = 15
};

// Local pagination / selection state for Field Upgrades & Armory
inline int g_upCatFilter = 0; // 0=All, 1..5=Cat 0..4
inline int g_upPage = 0;
inline int g_upSelId = 0;

inline int g_armFamFilter = 0; // 0=All, 1..9=Family 0..8
inline int g_armPage = 0;
inline int g_armSelIdx = 0;

inline int g_summonKindIdx = 0;
inline int g_supplyDropKind = 0;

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
        { L"[道具] 发电机/空投",L"[道具] 發電機/空投",L"[Prop] Gen/AirCrate", &C.colPropExtra,    0xA29BFE },
    };
    return items;
}

inline void DrawCardBox(Graphics& g, float x, float y, float w, float h) {
    FillRound(g, RectF(x, y, w, h), 10.f, CardBg());
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f), 10.f, Color(55, 198, 178, 255), 1.f);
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
        Toggle(g, x, y, w, T(L"2D 方框（短腿自适应）", L"2D 方框（短腿自適應）", L"2D Box (Short-Leg Fit)"), &C.espBox2D); y += 44.f;
        Toggle(g, x, y, w, T(L"3D 方框（实时 OBB）", L"3D 方框（即時 OBB）", L"3D Box (Live OBB)"), &C.espBox3D); y += 44.f;
        Toggle(g, x, y, w, T(L"头部标记（追踪短腿头位）", L"頭部標記（追蹤短腿頭位）", L"Head Dot (Tracks Crawlers)"), &C.espHeadDot); y += 44.f;
        Toggle(g, x, y, w, T(L"名称与短腿标识", L"名稱與短腿標識", L"Name & Crawler Tag"), &C.espName); y += 44.f;
        Toggle(g, x, y, w, T(L"距离显示", L"距離顯示", L"Distance"), &C.espDist); y += 44.f;
        Toggle(g, x, y, w, T(L"血量文本", L"血量文本", L"HP Text"), &C.espHpText); y += 44.f;
        Toggle(g, x, y, w, T(L"自适应血条", L"自適應血條", L"Adaptive HP Bar"), &C.espHpBar); y += 44.f;
        Toggle(g, x, y, w, T(L"顶部射线", L"頂部射線", L"Snaplines"), &C.espRays); y += 44.f;
        Toggle(g, x, y, w, T(L"灵动岛（剩余敌人）", L"靈動島（剩餘敵人）", L"Dynamic Island"), &C.espIsland); y += 44.f;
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
        Toggle(g, x, y, w, T(L"黑市军火 (ZBlackMarket)", L"黑市軍火 (ZBlackMarket)", L"Black Market"), &C.espWepMarket); y += 48.f;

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

        SectionTitle(g, x, y, w, T(L"核心绘制目标", L"核心繪製目標", L"Primary Prop Targets")); y += 34.f;
        Toggle(g, x, y, w, T(L"枪匠工作台 (ZGunsmithBench)", L"槍匠工作台 (ZGunsmithBench)", L"Gunsmith Bench"), &C.espPropGunsmith); y += 44.f;
        Toggle(g, x, y, w, T(L"暗格位置 (ZLootCache)", L"暗格位置 (ZLootCache)", L"Hidden Stashes (ZLootCache)"), &C.espPropCache); y += 44.f;
        Toggle(g, x, y, w, T(L"隐藏已搜刮暗格", L"隱藏已搜刮暗格", L"Hide Looted Stashes"), &C.espPropHideLoot); y += 44.f;
        Toggle(g, x, y, w, T(L"仅显示墙面暗格 (bWallCache)", L"僅顯示牆面暗格 (bWallCache)", L"Wall Hidden Stashes Only"), &C.espPropWallOnly); y += 48.f;

        SectionTitle(g, x, y, w, T(L"附加场景道具", L"附加場景道具", L"Extra Scene Props")); y += 34.f;
        Toggle(g, x, y, w, T(L"发电机 (ZGenerator)", L"發電機 (ZGenerator)", L"Generator"), &C.espPropGen); y += 44.f;
        Toggle(g, x, y, w, T(L"空投补给箱 (ZAirCrate)", L"空投補給箱 (ZAirCrate)", L"Air Crate"), &C.espPropAirCrate); y += 44.f;
        Toggle(g, x, y, w, T(L"显示距离", L"顯示距離", L"Show Distance"), &C.espPropShowDist);

        // Right card: Live Prop counts
        DrawCardBox(g, rx, cy, rw, 280.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"当前场景道具统计", L"目前場景道具統計", L"Live Scene Prop Stats"));
        ry += 38.f;
        int cSmith = 0, cCacheTotal = 0, cCacheWall = 0, cCacheAvail = 0, cGen = 0;
        {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            for (const auto& p : g_propSpotSnap) {
                if (p.kind == PSK_GUNSMITH) ++cSmith;
                else if (p.kind == PSK_CACHE) {
                    ++cCacheTotal;
                    if (p.bWallCache) ++cCacheWall;
                    if (!p.bLooted) ++cCacheAvail;
                } else if (p.kind == PSK_GEN) ++cGen;
            }
        }
        wchar_t b1[128], b2[128], b3[128];
        swprintf(b1, 128, T(L"枪匠工作台：%d 处", L"槍匠工作台：%d 處", L"Gunsmith Benches: %d"), cSmith);
        swprintf(b2, 128, T(L"暗格总数：%d（未搜刮 %d | 墙面暗格 %d）", L"暗格總數：%d（未搜刮 %d | 牆面暗格 %d）", L"Stashes: %d (Unlooted %d | Wall %d)"), cCacheTotal, cCacheAvail, cCacheWall);
        swprintf(b3, 128, T(L"发电机：%d 处", L"發電機：%d 處", L"Generators: %d"), cGen);
        Text(g, b1, RectF(rix, ry, riw, 28.f), RgbColor(C.colPropGunsmith), g_fontSB); ry += 34.f;
        Text(g, b2, RectF(rix, ry, riw, 28.f), RgbColor(C.colPropCache),    g_fontSB); ry += 34.f;
        Text(g, b3, RectF(rix, ry, riw, 28.f), RgbColor(C.colPropExtra),    g_fontSB); ry += 42.f;
        TextWrap(g, T(
            L"提示：道具 ESP 与敌人 ESP、枪械 ESP 完全独立。\n可在「配置颜色 → ESP 颜色」中单独调整枪匠与暗格的显示颜色。",
            L"提示：道具 ESP 與敵人 ESP、槍械 ESP 完全獨立。\n可在「設定顏色 → ESP 顏色」中單獨調整槍匠與暗格的顯示顏色。",
            L"Tip: Prop ESP is fully independent of Enemy & Weapon ESP.\nCustomize Gunsmith and Stash colors in Config -> ESP Colors."),
            RectF(rix, ry, riw, 90.f), DimC(), g_fontS);
    }

    // =========================================================================
    // PAGE 3: Aimbot (Short-leg aware Part[1]/Part[10]/Part[0])
    // =========================================================================
    else if (page == PAGE_AIM) {
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"自瞄控制", L"自瞄控制", L"Aimbot Controls")); y += 34.f;
        Toggle(g, x, y, w, T(L"开启自瞄", L"開啟自瞄", L"Enable Aimbot"), &C.aimEnabled); y += 44.f;
        Toggle(g, x, y, w, T(L"自动扳机", L"自動扳機", L"Auto Fire"), &C.aimAutoFire); y += 44.f;
        Toggle(g, x, y, w, T(L"显示范围圈", L"顯示範圍圈", L"Draw FOV Circle"), &C.aimDrawFov); y += 44.f;
        Toggle(g, x, y, w, T(L"自瞄准线", L"自瞄準線", L"Draw Lock Line"), &C.aimDrawLine); y += 44.f;
        Toggle(g, x, y, w, T(L"弹道提前量预判（含下坠补偿）", L"彈道提前量預判（含下墜補償）", L"Ballistic Lead Prediction"), &C.aimPredict); y += 48.f;
        SliderReset(g, x, y, w, T(L"范围圈大小", L"範圍圈大小", L"FOV Radius"), &C.aimFov, 20.f, 800.f, L"%.0f px", 180.f); y += 54.f;
        SliderReset(g, x, y, w, T(L"自瞄强度", L"自瞄強度", L"Aim Strength"), &C.aimStrength, 0.f, 10.f, L"%.1f", 5.f); y += 54.f;
        SliderReset(g, x, y, w, T(L"提前量倍率", L"提前量倍率", L"Lead Scale"), &C.aimLeadScale, 0.f, 2.f, L"x%.2f", 1.f);

        DrawCardBox(g, rx, cy, rw, 360.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"瞄准策略（适配短腿敌人）", L"瞄準策略（適配短腿敵人）", L"Targeting (Crawler Aware)")); ry += 36.f;
        const wchar_t* prio[2] = { T(L"准星最近", L"準星最近", L"Crosshair"), T(L"距离最近", L"距離最近", L"Distance") };
        SegmentedRow(g, rix, ry, riw, prio, 2, &C.aimPriority); ry += 46.f;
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
        Toggle(g, x, y, w, T(L"开启子弹追踪", L"開啟子彈追蹤", L"Enable Bullet Track"), &C.btEnabled); y += 44.f;
        Toggle(g, x, y, w, T(L"显示子追范围圈", L"顯示子追範圍圈", L"Draw BT FOV Circle"), &C.btDrawFov); y += 44.f;
        Toggle(g, x, y, w, T(L"显示子追准线", L"顯示子追準線", L"Draw BT Lock Line"), &C.btDrawLine); y += 44.f;
        Toggle(g, x, y, w, T(L"弹道提前量预判（含下坠补偿）", L"彈道提前量預判（含下墜補償）", L"Ballistic Lead Prediction"), &C.btPredict); y += 48.f;
        SliderReset(g, x, y, w, T(L"子追范围圈", L"子追範圍圈", L"BT FOV Radius"), &C.btFov, 20.f, 800.f, L"%.0f px", 200.f); y += 54.f;
        SliderReset(g, x, y, w, T(L"子追命中概率", L"子追命中機率", L"BT Hit Chance"), &C.btChance, 0.f, 100.f, L"%.0f%%", 100.f); y += 54.f;
        SliderReset(g, x, y, w, T(L"提前量倍率", L"提前量倍率", L"Lead Scale"), &C.btLeadScale, 0.f, 2.f, L"x%.2f", 1.f);

        DrawCardBox(g, rx, cy, rw, 340.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"子追部位与触发方式", L"子追部位與觸發方式", L"BT Part & Trigger")); ry += 36.f;
        const wchar_t* prio[2] = { T(L"准星最近", L"準星最近", L"Crosshair"), T(L"距离最近", L"距離最近", L"Distance") };
        SegmentedRow(g, rix, ry, riw, prio, 2, &C.btPriority); ry += 46.f;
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
        SliderReset(g, rix, ry, riw, T(L"元素触发概率（重置为原版）", L"元素觸發機率（重置為原版）", L"Element Chance (Reset=Vanilla)"), &dispElem, 0.f, 100.f, L"%.0f%%", 0.f);
        if (dispElem > 0.5f) C.elemChance = dispElem;
        else if (C.elemChance >= 0.f && dispElem <= 0.5f) C.elemChance = -1.f;
    }

    // =========================================================================
    // PAGE 6: Field Upgrades (Replaces Cards — 33 ZFieldUpgradeRow items!)
    // =========================================================================
    else if (page == PAGE_UPGRADES) {
        // Left column: Category filter + paginated SelectButton list
        DrawCardBox(g, cx, cy, lw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"战地升级库（共 33 项）", L"戰地升級庫（共 33 項）", L"Field Upgrades (33)")); y += 32.f;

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
        for (int i = 0; i < 33; ++i) {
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
            int uid = filtered[idx];
            const auto& u = ds_i18n::kFieldUpgrades[uid];
            int stk = ws.upgradeStacks[uid];
            wchar_t rowTxt[128];
            const wchar_t* unm = T(u.scName, u.tcName, u.enName);
            if (stk > 0) swprintf(rowTxt, 128, L"%ls  [x%d]", unm, stk);
            else         swprintf(rowTxt, 128, L"%ls", unm);
            if (SelectButton(g, x, y, w, rowTxt, g_upSelId == uid, 34.f)) g_upSelId = uid;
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

        int sid = std::max(0, std::min(32, g_upSelId));
        const auto& sel = ds_i18n::kFieldUpgrades[sid];
        Text(g, T(sel.scName, sel.tcName, sel.enName), RectF(rix, ry, riw, 34.f), ValueC(), g_fontB); ry += 38.f;

        const wchar_t* rarStr = sel.rar == 0 ? T(L"普通", L"普通", L"Common")
                              : (sel.rar == 1 ? T(L"稀有", L"稀有", L"Rare") : T(L"史诗", L"史詩", L"Epic"));
        wchar_t metaBuf[128];
        swprintf(metaBuf, 128, T(L"编号 #%d  |  品质：%ls  |  当前叠层：x%d", L"編號 #%d  |  品質：%ls  |  目前疊層：x%d", L"ID #%d  |  Rarity: %ls  |  Stacks: x%d"),
                 sid, rarStr, ws.upgradeStacks[sid]);
        Text(g, metaBuf, RectF(rix, ry, riw, 24.f), SecC(), g_fontS); ry += 32.f;
        TextWrap(g, T(sel.scDesc, sel.tcDesc, sel.enDesc), RectF(rix, ry, riw, 86.f), TextC(), g_font); ry += 96.f;

        if (Button(g, rix, ry, riw, T(L"确认拿取此战地升级 (+1 层)", L"確認拿取此戰地升級 (+1 層)", L"Confirm Grant Upgrade (+1)"), 42.f)) {
            QueueJob(JOB_GIVE_UPGRADE, sid);
        }
        ry += 54.f;
        SectionTitle(g, rix, ry, riw, T(L"快捷发放工具", L"快捷發放工具", L"Quick Upgrade Actions")); ry += 36.f;
        if (Button(g, rix, ry, riw, T(L"随机拿取一项战地升级", L"隨機拿取一項戰地升級", L"Grant Random Upgrade"))) {
            QueueJob(JOB_RANDOM_UPGRADE);
        }
        ry += 46.f;
        if (Button(g, rix, ry, riw, T(L"触发 / 重Roll 战地升级抽选", L"觸發 / 重Roll 戰地升級抽選", L"Trigger Field Upgrade Draft"))) {
            QueueJob(JOB_TRIGGER_DRAFT);
        }
        ry += 46.f;
        if (Button(g, rix, ry, riw, T(L"一键拿取全部 33 项战地升级", L"一鍵拿取全部 33 項戰地升級", L"Grant All 33 Field Upgrades"))) {
            QueueJob(JOB_ALL_UPGRADES);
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
        DrawCardBox(g, rx, cy, rw, 340.f);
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

        DrawCardBox(g, rx, cy, rw, 220.f);
        float ry = cy + 14.f, rix = rx + 14.f, riw = rw - 28.f;
        SectionTitle(g, rix, ry, riw, T(L"说明", L"說明", L"Notes")); ry += 36.f;
        TextWrap(g, T(
            L"• 仅修改活体 ZEnemy 实例（按 EZEnemyLife == 0 严格筛选），不污染共享模板。\n• 波次与无尽循环功能已按需求省略。\n• 解除定身或按 END 卸载时自动还原原始移速与血量。",
            L"• 僅修改活體 ZEnemy 實例（按 EZEnemyLife == 0 嚴格篩選），不污染共享模板。\n• 波次與無盡循環功能已按需求省略。\n• 解除定身或按 END 卸載時自動還原原始移速與血量。",
            L"• Modifies live ZEnemy instances only (EZEnemyLife == 0), never shared templates.\n• Wave & Loop controls are omitted per requirements.\n• Restores original speed & HP on toggle-off or END unload."),
            RectF(rix, ry, riw, 150.f), DimC(), g_fontS);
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
        DrawCardBox(g, cx, cy, lw, 300.f);
        float y = cy + 14.f, x = cx + 14.f, w = lw - 28.f;
        SectionTitle(g, x, y, w, T(L"移动与飞行（不含循环模式）", L"移動與飛行（不含循環模式）", L"Movement & Flight")); y += 34.f;
        Toggle(g, x, y, w, T(L"飞天模式（空格/PgUp 升 · Ctrl/PgDn 降）", L"飛天模式（空白/PgUp 升 · Ctrl/PgDn 降）", L"Fly Mode (Space/PgUp · Ctrl/PgDn)"), &C.flyMode); y += 44.f;
        Toggle(g, x, y, w, T(L"穿墙模式（禁用角色碰撞）", L"穿牆模式（停用角色碰撞）", L"Noclip (Disable Collision)"), &C.noclipMode); y += 48.f;
        SliderReset(g, x, y, w, T(L"飞天速度", L"飛天速度", L"Fly Speed"), &C.flySpeed, 2.f, 40.f, L"%.1f", 12.f);
    }

    // =========================================================================
    // PAGE 12: Co-op Players List
    // =========================================================================
    else if (page == PAGE_COOP_LIST) {
        DrawCardBox(g, cx, cy, cw, ch - 8.f);
        float y = cy + 14.f, x = cx + 14.f, w = cw - 28.f;
        wchar_t hdr[128];
        swprintf(hdr, 128, T(L"联机大厅与玩家状态  |  身份：%ls  |  在线：%d 人",
                             L"連線大廳與玩家狀態  |  身分：%ls  |  在線：%d 人",
                             L"Co-op Session  |  Role: %ls  |  Players: %d"),
                 ws.isHost ? T(L"房主 / 单人", L"房主 / 單人", L"Host / Solo") : T(L"客机", L"客機", L"Client"),
                 (int)ws.players.size());
        SectionTitle(g, x, y, w, hdr); y += 38.f;
        if (ws.players.empty()) {
            Text(g, T(L"当前不在对局中或未检测到玩家列表", L"目前不在對局中或未偵測到玩家列表", L"Not in match / no players found"), RectF(x, y, w, 32.f), DimC(), g_font);
        } else {
            for (const auto& p : ws.players) {
                FillRound(g, RectF(x, y, w, 40.f), 8.f, Color(255, 28, 32, 46));
                StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, 39.f), 8.f, p.isLocal ? Accent(200) : Color(60, 255, 255, 255), 1.f);
                wchar_t row[160];
                swprintf(row, 160, L"%ls%ls   |   HP %.0f%%   |   $%d%ls",
                         p.name.c_str(), p.isLocal ? T(L" (本机)", L" (本機)", L" (You)") : L"",
                         p.hp01 * 100.f, p.points, p.downed ? T(L" [倒地]", L" [倒地]", L" [Downed]") : L"");
                Text(g, row, RectF(x + 14.f, y, w - 28.f, 40.f), p.isLocal ? ValueC() : TextC(), g_font);
                y += 46.f;
            }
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
            ShowToast(SaveConfig() ? T(L"配置已保存", L"設定已儲存", L"Config saved") : T(L"保存失败", L"儲存失敗", L"Save failed"));
        }
        y += 50.f;
        if (Button(g, x, y, w, T(L"读取已保存配置", L"讀取已儲存設定", L"Load Saved Config"), 42.f)) {
            ShowToast(LoadConfig() ? T(L"配置已读取", L"設定已讀取", L"Config loaded") : T(L"未找到配置文件", L"未找到設定檔", L"Config file not found"));
        }
        y += 50.f;
        if (Button(g, x, y, w, T(L"初始化默认配置（关闭全部开关）", L"初始化預設設定（關閉全部開關）", L"Reset All to Defaults"), 42.f)) {
            ResetConfigDefaults();
            ShowToast(T(L"已恢复默认配置", L"已恢復預設設定", L"Reset to defaults"));
        }
        y += 50.f;
        if (Button(g, x, y, w, T(L"删除本地配置文件", L"刪除本地設定檔", L"Delete Config File"), 42.f)) {
            ShowToast(DeleteConfig() ? T(L"已删除配置文件", L"已刪除設定檔", L"Config deleted") : T(L"无配置文件可删", L"無設定檔可刪", L"No config to delete"));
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
        SectionTitle(g, x, y, w, T(L"三套 ESP 颜色列表（点击编辑）", L"三套 ESP 顏色列表（點擊編輯）", L"ESP Color List")); y += 30.f;

        for (int i = 0; i < (int)items.size(); ++i) {
            bool sel = (g_colorSelIdx == i), hov = MouseIn(x, y, w, 34.f);
            FillRound(g, RectF(x, y, w, 34.f), 7.f, sel ? Color(255, 62, 50, 118) : (hov ? Color(255, 42, 46, 66) : Color(255, 30, 33, 46)));
            StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1.f, 33.f), 7.f, sel ? Accent(255) : Color(65, 255, 255, 255), sel ? 1.5f : 1.f);
            Text(g, T(items[i].sc, items[i].tc, items[i].en), RectF(x + 12.f, y, w - 76.f, 34.f), TextC(), g_fontS);
            FillRound(g, RectF(x + w - 52.f, y + 6.f, 40.f, 22.f), 5.f, RgbColor(*items[i].ptr));
            StrokeRound(g, RectF(x + w - 52.f, y + 6.f, 40.f, 22.f), 5.f, Color(180, 255, 255, 255), 1.f);
            if (Clicked(x, y, w, 34.f)) { g_colorSelIdx = i; g_colorDragMode = 0; }
            y += 38.f;
        }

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
}

} // namespace ds_mod
