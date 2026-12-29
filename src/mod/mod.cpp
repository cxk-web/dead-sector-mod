// DeadSectorMod — Dark-Glass UE5 Overlay & Mod for DEAD SECTOR Demo (MOTH_ZOMBIES)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <share.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <atomic>
#include <string>
#include <thread>
#include <vector>
#include "menu_pages.h"

using namespace ds_mod;

static void OpenExternalUrl(const wchar_t* url) {
    if (!url || !url[0]) return;
    std::wstring u(url);
    std::thread([u]() {
        HMODULE hShell = LoadLibraryW(L"shell32.dll");
        if (!hShell) return;
        using ShellExecWFn = HINSTANCE(WINAPI*)(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
        auto fn = (ShellExecWFn)(void*)GetProcAddress(hShell, "ShellExecuteW");
        if (fn) fn(nullptr, L"open", u.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }).detach();
}

static void DrawGitHubIcon(Graphics& g, float cx, float cy, float r, Color col) {
    SolidBrush br(col);
    // Head
    g.FillEllipse(&br, cx - r * 0.62f, cy - r * 0.56f, r * 1.24f, r * 0.96f);
    // Ears
    PointF earL[3] = { {cx - r * 0.54f, cy - r * 0.24f}, {cx - r * 0.48f, cy - r * 0.84f}, {cx - r * 0.14f, cy - r * 0.50f} };
    PointF earR[3] = { {cx + r * 0.54f, cy - r * 0.24f}, {cx + r * 0.48f, cy - r * 0.84f}, {cx + r * 0.14f, cy - r * 0.50f} };
    g.FillPolygon(&br, earL, 3);
    g.FillPolygon(&br, earR, 3);
    // Shoulders / body
    g.FillEllipse(&br, cx - r * 0.42f, cy + r * 0.22f, r * 0.84f, r * 0.68f);
    // Curved tail
    Pen tail(col, std::max(1.6f, r * 0.19f));
    tail.SetStartCap(LineCapRound);
    tail.SetEndCap(LineCapRound);
    g.DrawBezier(&tail, cx - r * 0.34f, cy + r * 0.58f, cx - r * 0.72f, cy + r * 0.68f,
                 cx - r * 0.78f, cy + r * 0.28f, cx - r * 0.96f, cy + r * 0.30f);
}

static void DrawBugIcon(Graphics& g, float cx, float cy, float r, Color col) {
    Pen pen(col, 1.45f);
    SolidBrush br(col);
    // Body + head
    g.DrawEllipse(&pen, cx - r * 0.44f, cy - r * 0.32f, r * 0.88f, r * 0.98f);
    g.FillEllipse(&br,  cx - r * 0.28f, cy - r * 0.68f, r * 0.56f, r * 0.44f);
    // Antennae
    g.DrawLine(&pen, cx - r * 0.16f, cy - r * 0.64f, cx - r * 0.44f, cy - r * 0.92f);
    g.DrawLine(&pen, cx + r * 0.16f, cy - r * 0.64f, cx + r * 0.44f, cy - r * 0.92f);
    // Legs (3 pairs)
    g.DrawLine(&pen, cx - r * 0.44f, cy - r * 0.10f, cx - r * 0.82f, cy - r * 0.26f);
    g.DrawLine(&pen, cx + r * 0.44f, cy - r * 0.10f, cx + r * 0.82f, cy - r * 0.26f);
    g.DrawLine(&pen, cx - r * 0.46f, cy + r * 0.18f, cx - r * 0.86f, cy + r * 0.18f);
    g.DrawLine(&pen, cx + r * 0.46f, cy + r * 0.18f, cx + r * 0.86f, cy + r * 0.18f);
    g.DrawLine(&pen, cx - r * 0.40f, cy + r * 0.46f, cx - r * 0.78f, cy + r * 0.68f);
    g.DrawLine(&pen, cx + r * 0.40f, cy + r * 0.46f, cx + r * 0.78f, cy + r * 0.68f);
}

static void ClearMenuBinding() {
    g_bindAimKey = g_bindBtKey = g_bindRefillKey = g_bindTpKey = false;
    g_bindBlinkKey = g_bindVacuumKey = g_bindTimeScaleKey = g_bindBookmarkKey = false;
}

static HMODULE g_self = nullptr;
static HWND    g_ov   = nullptr;
static HWND    g_game = nullptr;
static std::atomic<bool> g_running{true};

static FILE* g_logFile = nullptr;
static void LogInit() {
    wchar_t dir[MAX_PATH]{};
    GetTempPathW(MAX_PATH, dir);
    std::wstring p = std::wstring(dir) + L"deadsector";
    CreateDirectoryW(p.c_str(), nullptr);
    p += L"\\DeadSectorMod.log";
    g_logFile = _wfsopen(p.c_str(), L"w", _SH_DENYNO);
}
static void LogMsg(const char* fmt, ...) {
    if (!g_logFile) return;
    va_list ap; va_start(ap, fmt);
    fprintf(g_logFile, "[%lu] ", (unsigned long)GetTickCount());
    vfprintf(g_logFile, fmt, ap);
    fprintf(g_logFile, "\n");
    fflush(g_logFile);
    va_end(ap);
}

static HWND FindDeadSectorWindow() {
    HWND best = nullptr;
    DWORD selfPid = GetCurrentProcessId();
    struct Ctx { DWORD pid; HWND out; } ctx{ selfPid, nullptr };
    EnumWindows([](HWND hw, LPARAM lp) -> BOOL {
        auto* c = (Ctx*)lp;
        if (!IsWindowVisible(hw)) return TRUE;
        DWORD wp = 0; GetWindowThreadProcessId(hw, &wp);
        if (wp != c->pid) return TRUE;
        wchar_t cls[64]{}; GetClassNameW(hw, cls, 64);
        if (wcscmp(cls, L"DeadSectorModOverlay") == 0) return TRUE;
        if (wcscmp(cls, L"UnrealWindow") == 0) { c->out = hw; return FALSE; }
        RECT r{}; GetClientRect(hw, &r);
        if ((r.right - r.left) >= 640 && (r.bottom - r.top) >= 360) c->out = hw;
        return TRUE;
    }, (LPARAM)&ctx);
    best = ctx.out;
    return best;
}

static LRESULT CALLBACK OverlayProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_NCHITTEST) return HTTRANSPARENT;
    if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (m == WM_ERASEBKGND) return 1;
    return DefWindowProcW(h, m, wp, lp);
}

// ---- Dark-Glass Menu Shell (Mouse-only interaction; keyboard menu navigation disabled) ----
static void DrawMenu(Graphics& g, int w, int h, bool forDragCache = false) {
    g_rowCounter = 0;
    bool hadClick = !forDragCache && g_clickLatch;
    if (!forDragCache) {
        g_tooltipText = nullptr;
        g_editClickedThisFrame = false;
    }

    float mw = std::min(1040.f, (float)w - 60.f);
    float mh = std::min(900.f,  (float)h - 60.f);
    if (g_menuX < 0.f || g_menuY < 0.f) {
        g_menuX = (w - mw) * 0.5f;
        g_menuY = (h - mh) * 0.5f;
    }
    if (g_menuDragging && g_mdown) {
        g_menuX = (float)g_mx - g_menuDragOffX;
        g_menuY = (float)g_my - g_menuDragOffY;
    } else if (!g_mdown) {
        g_menuDragging = false;
    }
    g_menuX = std::max(8.f, std::min((float)w - mw - 8.f, g_menuX));
    g_menuY = std::max(8.f, std::min((float)h - mh - 8.f, g_menuY));
    float x = g_menuX, y = g_menuY;

    // Outer 8px soft shadow + charcoal slate panel
    FillRound(g, RectF(x - 8, y - 8, mw + 16, mh + 16), 18, Color(95, 0, 0, 0));
    FillRound(g, RectF(x, y, mw, mh), 12, Panel(250));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, mw - 1, mh - 1), 12, Color(195, 42, 47, 58), 1.f);

    // Top 62px calm graphite header (entire header draggable EXCEPT links & language pill)
    float hh = 62.f;
    LinearGradientBrush grad(PointF(x, y), PointF(x, y + hh), Color(255, 26, 29, 36), Color(255, 20, 23, 29));
    {
        GraphicsPath p; float d = 24.f;
        p.AddArc(x, y, d, d, 180, 90);
        p.AddArc(x + mw - d, y, d, d, 270, 90);
        p.AddLine(x + mw, y + hh, x, y + hh);
        p.CloseFigure();
        g.FillPath(&grad, &p);
    }
    FillRound(g, RectF(x + 1, y + hh - 1, mw - 2, 1), 0.5f, Color(180, 38, 43, 54));
    Text(g, L"DEAD SECTOR MOD", RectF(x + 22, y + 6, 236, 50), TextC(), g_fontB);

    // Free open-source badge + GitHub Repo icon + Bug Report button (excluded from header drag)
    float freeX = x + 260.f, freeY = y + 17.f, freeW = 166.f, freeH = 28.f;
    {
        FillRound(g, RectF(freeX, freeY, freeW, freeH), 14.f, Color(230, 20, 38, 32));
        StrokeRound(g, RectF(freeX + 0.5f, freeY + 0.5f, freeW - 1.f, freeH - 1.f), 14.f, Color(150, 76, 195, 138), 1.f);
        Text(g, T(L"免费开源 · 严禁倒卖", L"免費開源 · 嚴禁倒賣", L"FREE · NO RESALE"),
             RectF(freeX + 4.f, freeY, freeW - 8.f, freeH), Color(255, 114, 214, 166), g_fontXS, true);
    }
    float ghX = freeX + freeW + 10.f, ghY = y + 13.f, ghW = 36.f, ghH = 36.f;
    {
        bool hov = !forDragCache && MouseIn(ghX, ghY, ghW, ghH);
        FillRound(g, RectF(ghX, ghY, ghW, ghH), 9.f, hov ? Color(255, 40, 46, 58) : Color(255, 28, 32, 40));
        StrokeRound(g, RectF(ghX + 0.5f, ghY + 0.5f, ghW - 1.f, ghH - 1.f), 9.f,
                    hov ? Accent(210) : Color(150, 50, 57, 72), 1.f);
        DrawGitHubIcon(g, ghX + ghW * 0.5f, ghY + ghH * 0.5f, 9.5f, hov ? ValueC() : Color(255, 206, 214, 228));
        if (hov) { g_tooltipText = T(L"打开 GitHub 项目仓库", L"開啟 GitHub 專案倉庫", L"Open GitHub Repository"); g_tooltipX = ghX; g_tooltipY = ghY + ghH + 6.f; }
        if (!forDragCache && Clicked(ghX, ghY, ghW, ghH)) OpenExternalUrl(L"https://github.com/cxk-web/dead-sector-mod");
    }
    float bugX = ghX + ghW + 8.f, bugY = y + 13.f, bugW = 114.f, bugH = 36.f;
    {
        bool hov = !forDragCache && MouseIn(bugX, bugY, bugW, bugH);
        FillRound(g, RectF(bugX, bugY, bugW, bugH), 9.f, hov ? Color(255, 50, 34, 40) : Color(255, 28, 32, 40));
        StrokeRound(g, RectF(bugX + 0.5f, bugY + 0.5f, bugW - 1.f, bugH - 1.f), 9.f,
                    hov ? Color(195, 224, 108, 117) : Color(150, 50, 57, 72), 1.f);
        DrawBugIcon(g, bugX + 18.f, bugY + bugH * 0.5f, 7.2f, hov ? Color(255, 232, 132, 140) : Color(255, 198, 178, 186));
        Text(g, T(L"反馈 Bug", L"回報 Bug", L"Report Bug"), RectF(bugX + 28.f, bugY, bugW - 34.f, bugH),
             hov ? Color(255, 242, 210, 214) : Color(255, 206, 214, 228), g_fontXS, true);
        if (hov) { g_tooltipText = T(L"前往 GitHub 意见区提交 Bug 或建议", L"前往 GitHub 意見區提交 Bug 或建議", L"Submit a bug report or feedback on GitHub Issues"); g_tooltipX = bugX; g_tooltipY = bugY + bugH + 6.f; }
        if (!forDragCache && Clicked(bugX, bugY, bugW, bugH)) OpenExternalUrl(L"https://github.com/cxk-web/dead-sector-mod/issues");
    }

    // Top segmented language capsule: [ 简 | 繁 | EN ] (excluded from drag)
    float lw = 156.f, lh = 34.f;
    float lx = x + mw - 420.f, ly = y + (hh - lh) * 0.5f;
    {
        FillRound(g, RectF(lx, ly, lw, lh), 9.f, Color(255, 20, 23, 30));
        StrokeRound(g, RectF(lx + 0.5f, ly + 0.5f, lw - 1.f, lh - 1.f), 9.f, Color(150, 48, 55, 69), 1.f);
        static const wchar_t* kLangs[3] = { L"简", L"繁", L"EN" };
        float pad = 3.f, swSeg = (lw - pad * 2.f) / 3.f;
        for (int i = 0; i < 3; ++i) {
            float sxSeg = lx + pad + i * swSeg, sySeg = ly + pad, shSeg = lh - pad * 2.f;
            bool act = (C.uiLang == i), hov = MouseIn(sxSeg, sySeg, swSeg, shSeg);
            if (act)      FillRound(g, RectF(sxSeg, sySeg, swSeg, shSeg), 7.f, Color(255, 42, 54, 76));
            else if (hov) FillRound(g, RectF(sxSeg, sySeg, swSeg, shSeg), 7.f, Color(255, 32, 37, 48));
            Text(g, kLangs[i], RectF(sxSeg, sySeg, swSeg, shSeg),
                 act ? ValueC() : (hov ? TextC() : DimC()),
                 act ? g_fontSB : g_fontS, true);
            if (Clicked(sxSeg, sySeg, swSeg, shSeg)) C.uiLang = i;
        }
    }

    WorldSnap ws;
    int liveEnemyCnt = 0;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        ws = g_worldSnap;
        liveEnemyCnt = (int)g_enemySnap.size();
    }
    wchar_t vbuf[64];
    swprintf(vbuf, 64, T(L"v1.9.1 UE5  |  目标 %d", L"v1.9.1 UE5  |  目標 %d", L"v1.9.1 UE5  |  Targets %d"), liveEnemyCnt);
    Text(g, vbuf, RectF(x + mw - 256, y + 6, 232, 50), DimC(), g_fontSB, false, true);

    // Header drag trigger (explicitly excluding GitHub/Bug buttons & language capsule)
    {
        bool inLang = (g_clickX >= lx - 2.f && g_clickX <= lx + lw + 2.f && g_clickY >= ly - 2.f && g_clickY <= ly + lh + 2.f);
        bool inLinks = (g_clickX >= ghX - 2.f && g_clickX <= bugX + bugW + 2.f && g_clickY >= ghY - 2.f && g_clickY <= ghY + ghH + 2.f);
        if (!inLang && !inLinks && g_clickLatch && g_clickX >= x && g_clickX <= x + mw && g_clickY >= y && g_clickY <= y + hh) {
            g_clickLatch = false;
            g_menuDragging = true;
            g_menuDragOffX = (float)g_clickX - g_menuX;
            g_menuDragOffY = (float)g_clickY - g_menuY;
        }
    }

    // ---- 2-Level Navigation (6 Left Categories + Top Horizontal Sub-Tabs) ----
    struct SubDef { const wchar_t* sc; const wchar_t* tc; const wchar_t* en; int pageId; };
    struct CatDef { const wchar_t* sc; const wchar_t* tc; const wchar_t* en; int subCnt; SubDef subs[6]; };
    static const CatDef kNav[6] = {
        { L"透视战斗", L"透視戰鬥", L"Combat", 6, {
            { L"敌人 ESP", L"敵人 ESP", L"Enemy ESP",   PAGE_ESP_ENEMY  },
            { L"枪械 ESP", L"槍械 ESP", L"Weapon ESP",  PAGE_ESP_WEAPON },
            { L"道具 ESP", L"道具 ESP", L"Prop ESP",    PAGE_ESP_PROP   },
            { L"战术 HUD", L"戰術 HUD", L"Tactical HUD",PAGE_TACTICAL   },
            { L"自瞄",     L"自瞄",     L"Aimbot",      PAGE_AIM        },
            { L"子弹追踪", L"子彈追蹤", L"Bullet Trk",  PAGE_BT         }
        }},
        { L"武器装备", L"武器裝備", L"Loadout", 4, {
            { L"武器调校", L"武器調校", L"Weapon",         PAGE_WEAPON      },
            { L"深度改装", L"深度改裝", L"Weapon Mods",    PAGE_WEAPON_MODS },
            { L"战地升级", L"戰地升級", L"Field Upgrades", PAGE_UPGRADES    },
            { L"枪械库",   L"槍械庫",   L"Armory",         PAGE_ARMORY      },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }},
        { L"敌人管理", L"敵人管理", L"Enemies", 2, {
            { L"敌人属性", L"敵人屬性", L"Attributes", PAGE_ENEMY_ATTR },
            { L"敌人召唤", L"敵人召喚", L"Spawner",    PAGE_ENEMY_SUMM },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }, { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }},
        { L"玩家状态", L"玩家狀態", L"Player", 3, {
            { L"状态与行动", L"狀態與行動", L"Status & World", PAGE_PLAYER   },
            { L"移动控制",   L"移動控制",   L"Movement",       PAGE_MOVE     },
            { L"传送与书签", L"傳送與書籤", L"Teleport",       PAGE_TELEPORT },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }},
        { L"联机整活", L"連線整活", L"Co-op", 3, {
            { L"玩家列表", L"玩家列表", L"Players",      PAGE_COOP_LIST  },
            { L"房主守护", L"房主守護", L"Host Guard",   PAGE_COOP_GUARD },
            { L"第三视角", L"第三視角", L"Third Person", PAGE_COOP_FUN   },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }},
        { L"配置颜色", L"設定顏色", L"Config", 2, {
            { L"配置管理", L"設定管理", L"Config",     PAGE_CONFIG },
            { L"ESP 颜色", L"ESP 顏色", L"ESP Colors", PAGE_COLORS },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }, { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }}
    };

    if (g_mainCat < 0 || g_mainCat >= 6) g_mainCat = 0;
    if (g_catSub[g_mainCat] < 0 || g_catSub[g_mainCat] >= kNav[g_mainCat].subCnt) g_catSub[g_mainCat] = 0;
    g_tab = kNav[g_mainCat].subs[g_catSub[g_mainCat]].pageId;

    // Left Primary Sidebar (158px)
    float sx = x, sy = y + hh, sw = 158.f, sh = mh - hh;
    SolidBrush sb(Color(255, 15, 17, 22));
    g.FillRectangle(&sb, (REAL)(sx + 1), (REAL)sy, (REAL)(sw - 1), (REAL)(sh - 12));
    FillRound(g, RectF(sx + 1, sy, sw - 1, sh - 1), 12, Color(255, 15, 17, 22));
    g.FillRectangle(&sb, (REAL)(sx + sw - 12), (REAL)sy, (REAL)12, (REAL)sh);
    SolidBrush div(Color(160, 35, 40, 51));
    g.FillRectangle(&div, (REAL)(sx + sw), (REAL)sy, (REAL)1, (REAL)sh);

    for (int i = 0; i < 6; ++i) {
        float iy = sy + 18.f + i * 50.f;
        bool act = (g_mainCat == i), hover = MouseIn(sx + 10.f, iy, sw - 20.f, 42.f);
        if (act) {
            FillRound(g, RectF(sx + 10.f, iy, sw - 20.f, 42.f), 8.f, Color(255, 32, 38, 52));
            FillRound(g, RectF(sx + 12.f, iy + 8.f, 3.f, 26.f), 1.5f, Accent(255));
        } else if (hover) {
            FillRound(g, RectF(sx + 10.f, iy, sw - 20.f, 42.f), 8.f, Color(255, 24, 28, 37));
        }
        Text(g, T(kNav[i].sc, kNav[i].tc, kNav[i].en), RectF(sx + 14.f, iy, sw - 28.f, 42.f),
             act ? TextC() : (hover ? Color(255, 212, 218, 232) : DimC()), act ? g_fontSB : g_font, true);
        if (Clicked(sx + 10.f, iy, sw - 20.f, 42.f)) {
            g_mainCat = i;
            g_tab = kNav[g_mainCat].subs[g_catSub[g_mainCat]].pageId;
            g_sel = -1;
            ClearMenuBinding();
            g_colorDragMode = 0; CommitNumericEdit();
        }
    }

    // Sidebar keybind legend (Mouse-only controls)
    FillRound(g, RectF(sx + 14, sy + sh - 96, sw - 28, 1), 0.5f, Color(140, 38, 44, 56));
    Text(g, T(L"INSERT 开关", L"INSERT 開關", L"INS  Menu"),      RectF(sx + 14, sy + sh - 84, sw - 20, 22), Color(255, 176, 184, 200), g_fontS);
    Text(g, T(L"END    卸载", L"END    卸載", L"END  Unload"),    RectF(sx + 14, sy + sh - 60, sw - 20, 22), Color(255, 176, 184, 200), g_fontS);
    Text(g, T(L"鼠标   点选", L"滑鼠   點選", L"Mouse Click"),    RectF(sx + 14, sy + sh - 36, sw - 20, 22), DimC(), g_fontS);

    // Top Horizontal Sub-Tab Bar (46px)
    float subX = x + sw + 1.f, subY = sy, subW = mw - sw - 2.f, subH = 46.f;
    SolidBrush subBg(Color(255, 20, 23, 29));
    g.FillRectangle(&subBg, (REAL)subX, (REAL)subY, (REAL)subW, (REAL)subH);
    FillRound(g, RectF(subX, subY + subH - 1.f, subW, 1.f), 0.5f, Color(160, 35, 40, 51));
    {
        const auto& cat = kNav[g_mainCat];
        float curX = subX + 18.f;
        for (int i = 0; i < cat.subCnt; ++i) {
            const wchar_t* lb = T(cat.subs[i].sc, cat.subs[i].tc, cat.subs[i].en);
            float tw = std::max(98.f, EstTextWidth(lb, 9.2f) + 26.f);
            bool act = (g_catSub[g_mainCat] == i), hov = MouseIn(curX, subY + 4.f, tw, subH - 8.f);
            if (hov && !act) FillRound(g, RectF(curX, subY + 6.f, tw, subH - 12.f), 6.f, Color(255, 30, 35, 45));
            Text(g, lb, RectF(curX, subY, tw, subH - 2.f), act ? TextC() : (hov ? Color(255, 206, 214, 228) : DimC()), act ? g_fontSB : g_fontS, true);
            if (act) FillRound(g, RectF(curX + 12.f, subY + subH - 3.f, tw - 24.f, 2.5f), 1.2f, Accent(255));
            if (Clicked(curX, subY, tw, subH)) {
                g_catSub[g_mainCat] = i;
                g_tab = cat.subs[i].pageId;
                g_sel = -1; ClearMenuBinding(); g_colorDragMode = 0; CommitNumericEdit();
            }
            curX += tw + 10.f;
        }
    }

    // Content Area
    float contentX = subX + 16.f;
    float contentY = subY + subH + 14.f;
    float contentW = subW - 32.f;
    float contentH = mh - hh - subH - 24.f;
    DrawPageContent(g, g_tab, contentX, contentY, contentW, contentH, ws);

    // Floating Toast Banner (bottom center of menu)
    std::wstring activeToast;
    if (ReadActiveToast(activeToast)) {
        float tw = std::max(200.f, EstTextWidth(activeToast, 9.f) + 40.f);
        float tx = x + (mw - tw) * 0.5f, ty = y + mh - 48.f;
        FillRound(g, RectF(tx, ty, tw, 34.f), 17.f, Color(245, 26, 32, 44));
        StrokeRound(g, RectF(tx + 0.5f, ty + 0.5f, tw - 1.f, 33.f), 17.f, Accent(210), 1.1f);
        Text(g, activeToast.c_str(), RectF(tx, ty, tw, 34.f), TextC(), g_fontS, true);
    }

    // Tooltip Bubble
    if (!forDragCache && g_tooltipText) {
        float tw = 260.f, th = 56.f;
        float tx = std::min((float)w - tw - 12.f, g_tooltipX);
        float ty = std::max(12.f, std::min((float)h - th - 12.f, g_tooltipY));
        FillRound(g, RectF(tx, ty, tw, th), 8.f, Color(250, 22, 26, 35));
        StrokeRound(g, RectF(tx + 0.5f, ty + 0.5f, tw - 1.f, th - 1.f), 8.f, Color(190, 62, 72, 90), 1.f);
        TextWrap(g, g_tooltipText, RectF(tx + 10.f, ty + 8.f, tw - 20.f, th - 16.f), TextC(), g_fontS);
    }

    // Commit and unfocus numeric edit box when clicking anywhere else on the menu
    if (hadClick && !g_editClickedThisFrame && g_editFloatPtr != nullptr) {
        CommitNumericEdit();
    }
}

// Offscreen pixel cache for zero-lag menu dragging (avoids full GDI+ redraw every drag frame)
static std::vector<uint32_t> g_dragCache;
static int  g_dragCacheW = 0, g_dragCacheH = 0;
static bool g_dragCacheValid = false;

static void RenderFrame() {
    if (!g_ov || !g_game) return;
    RECT cr{}; GetClientRect(g_game, &cr);
    POINT tl{ 0, 0 }; ClientToScreen(g_game, &tl);
    int w = cr.right - cr.left, h = cr.bottom - cr.top;
    if (w <= 0 || h <= 0) return;

    static int s_ovX = -99999, s_ovY = -99999, s_ovW = 0, s_ovH = 0;
    static ULONGLONG s_lastZTick = 0;
    ULONGLONG zNow = GetTickCount64();
    if (tl.x != s_ovX || tl.y != s_ovY || w != s_ovW || h != s_ovH || zNow - s_lastZTick >= 2000) {
        SetWindowPos(g_ov, HWND_TOPMOST, tl.x, tl.y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        s_ovX = tl.x; s_ovY = tl.y; s_ovW = w; s_ovH = h; s_lastZTick = zNow;
    }
    if (!EnsureSurface(w, h)) return;
    if (g_bits) memset(g_bits, 0, (size_t)w * (size_t)h * 4);

    Graphics g(g_mdc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.SetCompositingMode(CompositingModeSourceOver);

    // Read LIVE camera directly right before projecting ESP (eliminates player-movement ESP drift!)
    ue5::CamView cam{};
    uintptr_t localPC = g_localPCAtom.load(std::memory_order_relaxed);
    if (!localPC) {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        localPC = g_worldSnap.localPC;
    }
    if (localPC) cam = ReadCameraLive(localPC, w, h);
    if (!cam.valid) g_cam.Read(cam);

    // Render all 4 mutually independent ESP layers (each gated strictly by its own master toggle!)
    DrawPropESP(g, w, h, cam);
    DrawWeaponESP(g, w, h, cam);
    DrawTeammateESP(g, w, h, cam);
    DrawEnemyESP(g, w, h, cam);

    g.SetSmoothingMode(SmoothingModeAntiAlias);
    DrawCombatVisuals(g, w, h);

    float mw = std::min(1040.f, (float)w - 60.f);
    float mh = std::min(900.f,  (float)h - 60.f);
    int cacheW = (int)mw + 16;
    int cacheH = (int)mh + 16;
    bool useDragBlit = (g_menuOpen && g_menuDragging && g_mdown && g_dragCacheValid &&
                        g_dragCacheW == cacheW && g_dragCacheH == cacheH);
    if (!g_menuOpen || !g_menuDragging || !g_mdown) {
        g_dragCacheValid = false;
    }

    if (g_menuOpen) {
        if (useDragBlit) {
            g_menuX = std::max(8.f, std::min((float)w - mw - 8.f, (float)g_mx - g_menuDragOffX));
            g_menuY = std::max(8.f, std::min((float)h - mh - 8.f, (float)g_my - g_menuDragOffY));
        } else {
            DrawMenu(g, w, h);
        }
    }

    // 64-bit vectorized DIB alpha normalization for UpdateLayeredWindow(ULW_ALPHA)
    if (g_bits) {
        uint64_t* p64 = (uint64_t*)g_bits;
        int totalPx = w * h, n64 = totalPx / 2;
        for (int i = 0; i < n64; ++i) {
            uint64_t v = p64[i];
            if (v == 0) continue;
            if (v & 0x00FFFFFFULL)           v |= 0xFF000000ULL;
            if (v & 0x00FFFFFF00000000ULL)   v |= 0xFF00000000000000ULL;
            p64[i] = v;
        }
        if (totalPx & 1) {
            auto* p32 = (uint32_t*)g_bits;
            if (p32[totalPx - 1] & 0x00FFFFFFu) p32[totalPx - 1] |= 0xFF000000u;
        }

        // Capture clean menu-only offscreen pixels on drag start (no ESP bleed / no edge clip), or fast-blit while dragging
        if (g_menuOpen && g_menuDragging && g_mdown) {
            int bx = (int)g_menuX - 8;
            int by = (int)g_menuY - 8;
            int x0 = std::max(0, bx), y0 = std::max(0, by);
            int x1 = std::min(w, bx + cacheW), y1 = std::min(h, by + cacheH);
            auto* fb = reinterpret_cast<uint32_t*>(g_bits);
            if (!useDragBlit) {
                g_dragCache.assign((size_t)cacheW * (size_t)cacheH, 0u);
                g_dragCacheW = cacheW;
                g_dragCacheH = cacheH;
                Bitmap capBmp(cacheW, cacheH, PixelFormat32bppARGB);
                {
                    Graphics gCap(&capBmp);
                    gCap.SetSmoothingMode(SmoothingModeAntiAlias);
                    gCap.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
                    gCap.SetCompositingMode(CompositingModeSourceOver);
                    gCap.TranslateTransform(-(float)bx, -(float)by);
                    DrawMenu(gCap, w, h, true);
                }
                BitmapData bd{};
                Rect capRc(0, 0, cacheW, cacheH);
                if (capBmp.LockBits(&capRc, ImageLockModeRead, PixelFormat32bppARGB, &bd) == Ok) {
                    for (int yy = 0; yy < cacheH; ++yy) {
                        const uint32_t* srcRow = (const uint32_t*)((const BYTE*)bd.Scan0 + yy * bd.Stride);
                        uint32_t* dstRow = g_dragCache.data() + (size_t)yy * (size_t)cacheW;
                        for (int xx = 0; xx < cacheW; ++xx) {
                            uint32_t px = srcRow[xx];
                            if (px & 0x00FFFFFFu) px |= 0xFF000000u;
                            dstRow[xx] = px;
                        }
                    }
                    capBmp.UnlockBits(&bd);
                    g_dragCacheValid = true;
                }
            } else if (x1 > x0 && y1 > y0) {
                for (int yy = y0; yy < y1; ++yy) {
                    const uint32_t* srcRow = g_dragCache.data() + (size_t)(yy - by) * (size_t)cacheW + (size_t)(x0 - bx);
                    uint32_t* dstRow = fb + (size_t)yy * (size_t)w + (size_t)x0;
                    int cnt = x1 - x0;
                    for (int xx = 0; xx < cnt; ++xx) {
                        uint32_t px = srcRow[xx];
                        if (px) dstRow[xx] = px;
                    }
                }
            }
        }
    }

    POINT dst{ tl.x, tl.y };
    SIZE  sz{ w, h };
    POINT src{ 0, 0 };
    BLENDFUNCTION bf{ AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    BOOL ulw = UpdateLayeredWindow(g_ov, nullptr, &dst, &sz, g_mdc, &src, 0, &bf, ULW_ALPHA);
    static bool s_loggedFirstFrame = false;
    if (!s_loggedFirstFrame) {
        s_loggedFirstFrame = true;
        LogMsg("First RenderFrame: game=%p ov=%p size=%dx%d pos=(%ld,%ld) ulw=%d err=%lu",
               (void*)g_game, (void*)g_ov, w, h, tl.x, tl.y, ulw ? 1 : 0, ulw ? 0UL : GetLastError());
    }
}

static DWORD WINAPI WorkerThread(LPVOID) {
    // Singleton guard: if an older instance is still running, signal it to unload and wait up to 2.5s
    HANDLE hUnloadEv = CreateEventW(nullptr, TRUE, FALSE, L"Local\\DeadSectorMod_Unload");
    HANDLE hAliveMtx = CreateMutexW(nullptr, TRUE, L"Local\\DeadSectorMod_Alive");
    if (hAliveMtx && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (hUnloadEv) SetEvent(hUnloadEv);
        WaitForSingleObject(hAliveMtx, 2500);
    }
    if (hUnloadEv) ResetEvent(hUnloadEv);

    LogInit();
    LogMsg("DeadSectorMod starting...");

    // Enable Per-Monitor-V2 DPI awareness on overlay thread
    {
        typedef HANDLE(WINAPI* pfnSetCtx)(HANDLE);
        auto setCtx = (pfnSetCtx)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetThreadDpiAwarenessContext");
        if (setCtx) setCtx((HANDLE)-4);
    }

    if (!ue5::InitBase()) {
        LogMsg("InitBase failed");
        return 0;
    }
    LogMsg("Module base=0x%llX size=0x%llX", (unsigned long long)ue5::g_base, (unsigned long long)ue5::g_imgSize);

    LoadConfig();

    GdiplusStartupInput gsi{};
    GdiplusStartup(&g_gdiplus, &gsi, nullptr);
    InitFonts();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = OverlayProc;
    wc.hInstance = g_self;
    wc.lpszClassName = L"DeadSectorModOverlay";
    RegisterClassExW(&wc);
    g_ov = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
        L"DeadSectorModOverlay", L"", WS_POPUP, 0, 0, 100, 100, nullptr, nullptr, g_self, nullptr);
    ShowWindow(g_ov, SW_SHOWNOACTIVATE);

    // Install all 7 prologue-guarded UE5 hooks:
    // 1) ZCharacter::Tick (Game Thread gameplay tuning, auto-clear, fly/noclip, bounds & aspect calibration)
    // 2) APlayerController::TickActor (Non-pausing Game Thread job drain — instant Field Upgrades even under ESC!)
    // 3) ZWeaponComponent::FireOneShot (True Silent Bullet Tracking BEFORE client raycast!)
    // 4) ZPlayerState::ApplyDamage (Custom Max HP scaling & bulletproof God Mode)
    // 5) ZPlayerState::SetHealth01 (Catches ALL direct Boss/Hazard HP drops for Custom Max HP & God Mode!)
    // 6) ZCharacterMovementComponent::GetMaxSpeed (True Walk/Sprint/Crouch/Fly speed multiplier)
    // 7) ZEnemyBodyVoxel::ApplyHit (True Enemy HP Multiplier & One-Hit Kill across Body HP + Part HP + Voxel Carving)
    g_mtAimTickFn = &TickAimAssistMT;
    bool tickOk  = InstallGameTickHook();
    bool pcOk    = InstallPCTickHook();
    bool fireOk  = InstallFireOneShotHook();
    bool dmgOk   = InstallPSApplyDamageHook();
    bool hp01Ok  = InstallPSSetHealth01Hook();
    bool speedOk = InstallMoveMaxSpeedHook();
    bool bodyOk  = InstallBodyApplyHitHook();
    bool cheatOk = InstallCheatGuardHook();
    LogMsg("Hooks installed: ZCharTick=%d PCTick=%d FireOneShot=%d PSApplyDmg=%d PSSetHp01=%d MoveMaxSpd=%d BodyHit=%d CheatGuard=%d",
           tickOk ? 1 : 0, pcOk ? 1 : 0, fireOk ? 1 : 0, dmgOk ? 1 : 0, hp01Ok ? 1 : 0, speedOk ? 1 : 0, bodyOk ? 1 : 0, cheatOk ? 1 : 0);

    ULONGLONG lastScanEnemy = 0, lastScanStatic = 0, lastRender = 0, lastCombat = 0, lastStatLog = 0;
    while (g_running) {
        ULONGLONG now = GetTickCount64();

        // Pump overlay window messages
        if (g_ov) {
            MSG msg{};
            while (PeekMessageW(&msg, g_ov, 0, 0, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }

        // Check named unload event & END key BEFORE waiting on game window
        if (hUnloadEv && WaitForSingleObject(hUnloadEv, 0) == WAIT_OBJECT_0) {
            LogMsg("Unload event signaled — initiating safe unload");
            g_running = false;
            break;
        }
        SHORT sEnd = GetAsyncKeyState(VK_END);
        int kEnd = (sEnd & 0x8000) != 0;
        if ((kEnd && !g_hotkeyPrev[VK_END]) || ((sEnd & 1) && !kEnd && !g_hotkeyPrev[VK_END])) {
            LogMsg("END pressed — initiating safe unload");
            g_running = false;
            break;
        }
        g_hotkeyPrev[VK_END] = kEnd;

        g_game = FindDeadSectorWindow();
        if (!g_game) { Sleep(100); continue; }

        // Input latching (every 4ms, edge check BEFORE overwriting mprev!)
        POINT pt{}; GetCursorPos(&pt);
        RECT wr{}; GetWindowRect(g_ov, &wr);
        g_mx = pt.x - wr.left; g_my = pt.y - wr.top;
        g_mprev = g_mdown;
        SHORT lbtn = GetAsyncKeyState(VK_LBUTTON);
        g_mdown = (lbtn & 0x8000) != 0;
        if (!g_mdown) { g_dragRow = -1; g_colorDragMode = 0; g_menuDragging = false; }

        // INSERT toggle menu
        SHORT sIns = GetAsyncKeyState(VK_INSERT);
        int kIns = (sIns & 0x8000) != 0;
        if ((kIns && !g_hotkeyPrev[VK_INSERT]) || ((sIns & 1) && !kIns && !g_hotkeyPrev[VK_INSERT])) {
            g_menuOpen = !g_menuOpen;
            if (!g_menuOpen) { ClearMenuBinding(); CommitNumericEdit(); g_menuDragging = false; g_colorDragMode = 0; }
            g_clickLatch = false; g_dragRow = -1;
            memset(g_keyLatch, 0, sizeof(g_keyLatch));
        }
        g_hotkeyPrev[VK_INSERT] = kIns;

        // Global custom hotkeys (work even when menu is closed; sample each VK once per tick!)
        bool anyBind = g_bindRefillKey || g_bindTpKey || g_bindAimKey || g_bindBtKey ||
                       g_bindBlinkKey || g_bindVacuumKey || g_bindTimeScaleKey || g_bindBookmarkKey || (g_editFloatPtr != nullptr);
        bool keySampled[256]{};
        bool keyFired[256]{};
        auto checkGlobalKey = [&](int vk) -> bool {
            if (vk <= 0 || vk >= 255 || anyBind) return false;
            if (!keySampled[vk]) {
                keySampled[vk] = true;
                SHORT s = GetAsyncKeyState(vk);
                int k = (s & 0x8000) != 0;
                keyFired[vk] = (k && !g_hotkeyPrev[vk]) || ((s & 1) && !k && !g_hotkeyPrev[vk]);
                g_hotkeyPrev[vk] = k;
            }
            return keyFired[vk];
        };
        if (checkGlobalKey(C.refillKey))    QueueJob(JOB_REFILL_AMMO);
        if (checkGlobalKey(C.tpKey))        C.thirdPerson = !C.thirdPerson;
        if (checkGlobalKey(C.blinkKey))     QueueJob(JOB_BLINK_CROSSHAIR);
        if (checkGlobalKey(C.vacuumKey)) {
            C.vacuumEnemies = !C.vacuumEnemies;
            ShowToast(C.vacuumEnemies ? T(L"吸怪聚怪：已开启", L"吸怪聚怪：已開啟", L"Enemy Vacuum: ON")
                                      : T(L"吸怪聚怪：已关闭", L"吸怪聚怪：已關閉", L"Enemy Vacuum: OFF"), 1500);
        }
        if (checkGlobalKey(C.timeScaleKey)) {
            C.timeScaleOn = !C.timeScaleOn;
            ShowToast(C.timeScaleOn ? T(L"世界时间缩放：已开启", L"世界時間縮放：已開啟", L"Time Scale: ON")
                                    : T(L"世界时间缩放：已关闭", L"世界時間縮放：已關閉", L"Time Scale: OFF"), 1500);
        }
        if (checkGlobalKey(C.bookmarkKey))  QueueJob(JOB_TP_BOOKMARK, g_activeBookmark);

        bool forceRender = false;
        static int s_lastDragMx = -99999, s_lastDragMy = -99999;
        if (g_menuOpen) {
            if (g_colorDragMode != 0 && g_mdown) forceRender = true;
            if (g_menuDragging && g_mdown && (g_mx != s_lastDragMx || g_my != s_lastDragMy)) {
                s_lastDragMx = g_mx; s_lastDragMy = g_my;
                forceRender = true;
            }
            // Keybind capture
            bool waitingBind = g_bindAimKey || g_bindBtKey || g_bindRefillKey || g_bindTpKey ||
                               g_bindBlinkKey || g_bindVacuumKey || g_bindTimeScaleKey || g_bindBookmarkKey;
            if (waitingBind && !g_mdown) {
                for (int vk = 2; vk < 254; ++vk) {
                    if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || vk == VK_LWIN || vk == VK_RWIN) continue;
                    if (GetAsyncKeyState(vk) & 0x8000) {
                        if (vk != VK_ESCAPE) {
                            int assign = (vk == VK_DELETE || vk == VK_BACK) ? 0 : vk;
                            if (g_bindAimKey && assign) C.aimKey = assign;
                            if (g_bindBtKey  && assign) C.btKey  = assign;
                            if (g_bindRefillKey)    C.refillKey    = assign;
                            if (g_bindTpKey)        C.tpKey        = assign;
                            if (g_bindBlinkKey)     C.blinkKey     = assign;
                            if (g_bindVacuumKey)    C.vacuumKey    = assign;
                            if (g_bindTimeScaleKey) C.timeScaleKey = assign;
                            if (g_bindBookmarkKey)  C.bookmarkKey  = assign;
                        }
                        ClearMenuBinding();
                        g_hotkeyPrev[vk] = 1;
                        forceRender = true;
                        break;
                    }
                }
            }
            if ((g_mdown && !g_mprev) || ((lbtn & 1) && !g_mdown && !g_mprev)) {
                g_clickLatch = true; g_clickX = g_mx; g_clickY = g_my; forceRender = true;
            }
            if (g_editFloatPtr) {
                auto edge = [&](int vk) {
                    SHORT ks = GetAsyncKeyState(vk); bool nk = (ks & 0x8000) != 0;
                    bool fire = (nk && !g_keyPrev[vk]) || ((ks & 1) && !nk && !g_keyPrev[vk]);
                    g_keyPrev[vk] = nk; return fire;
                };
                for (int d = 0; d <= 9; ++d) {
                    if ((edge('0' + d) || edge(VK_NUMPAD0 + d)) && g_editBuf.size() < 12) { g_editBuf.push_back((char)('0' + d)); ApplyLiveNumericBuf(); forceRender = true; }
                }
                if ((edge(VK_OEM_PERIOD) || edge(VK_DECIMAL)) && g_editBuf.find('.') == std::string::npos && g_editBuf.size() < 12) { g_editBuf.push_back('.'); ApplyLiveNumericBuf(); forceRender = true; }
                if (edge(VK_BACK) && !g_editBuf.empty()) { g_editBuf.pop_back(); ApplyLiveNumericBuf(); forceRender = true; }
                if (edge(VK_ESCAPE)) { CancelNumericEdit(); forceRender = true; }
                else if (edge(VK_RETURN)) { CommitNumericEdit(); forceRender = true; }
            }
        }

        // Throttled Actor scanning: Enemies every 50ms, Static Weapon/Prop spots every 300ms
        RECT cr{}; GetClientRect(g_game, &cr);
        int cw = cr.right - cr.left, ch = cr.bottom - cr.top;
        if (cw > 0 && ch > 0 && now - lastScanEnemy >= 50) {
            bool scanStatic = (now - lastScanStatic >= 300);
            lastScanEnemy = now;
            if (scanStatic) lastScanStatic = now;
            ScanWorldActors(cw, ch, scanStatic);
            if (now - lastStatLog >= 5000) {
                lastStatLog = now;
                int nE = 0, nSL = 0, nW = 0, nGS = 0, nLC = 0, nArm = 0;
                {
                    std::lock_guard<std::mutex> lk(g_snapMtx);
                    nE = (int)g_enemySnap.size();
                    for (const auto& e : g_enemySnap) if (e.isShortLeg) ++nSL;
                    nW = (int)g_weaponSpotSnap.size();
                    for (const auto& p : g_propSpotSnap) {
                        if (p.kind == PSK_GUNSMITH) ++nGS;
                        else if (p.kind == PSK_CACHE) ++nLC;
                    }
                    nArm = (int)g_armoryDefs.size();
                }
                LogMsg("Live status: mtTicks=%llu enemies=%d(shortLeg=%d) wepSpots=%d gunsmith=%d caches=%d armory=%d",
                       (unsigned long long)g_mtTickCount.load(), nE, nSL, nW, nGS, nLC, nArm);
            }
        }

        // Combat assist (~125Hz for crisp fast-target tracking, reading LIVE camera right before aiming!)
        if (now - lastCombat >= 8) {
            float combatDt = (lastCombat > 0) ? ((float)(now - lastCombat) * 0.001f) : 0.008f;
            lastCombat = now;
            ue5::CamView cam{};
            uintptr_t localPC = g_localPCAtom.load(std::memory_order_relaxed);
            if (localPC && cw > 0 && ch > 0) cam = ReadCameraLive(localPC, cw, ch);
            if (cam.valid || g_cam.Read(cam)) {
                TickAimAssist(cam, combatDt);
                TickBtIndicator(cam);
            }
        }

        // Render throttle: 60fps (16ms) when menu or aimbot active; ~120fps (8ms) during drag/click; ~45fps (22ms) for pure ESP
        ULONGLONG frameInterval = forceRender ? 8 : ((g_menuOpen || C.aimEnabled || C.btEnabled) ? 16 : 22);
        if (now - lastRender >= frameInterval) {
            lastRender = now;
            RenderFrame();
        }
        Sleep((C.aimEnabled && !g_menuOpen) ? 2 : 4);
    }

    // ---- Ordered Safe Unload Sequence ----
    // 1) Disable all active toggles & wait for Game Thread restoration
    g_mtAimTickFn = nullptr;
    C.espEnemy = C.espWeapon = C.espProp = C.espOffscreen = C.espCrosshair = C.espTeammate = C.aimEnabled = C.btEnabled = false;
    C.godMode = C.skillNoCooldown = C.infStamina = C.infGrenades = C.infMag = C.infReserve = C.noRecoil = C.noSpread = false;
    C.wepFullAuto = C.wepNoFalloff = C.wepInstantBall = C.wepFreeShop = false;
    C.wepForceElement = 0; C.wepElemPowerMul = 1.f; C.wepBulletSpdMul = 1.f; C.wepPierceBonus = 0; C.wepPelletMul = 1; C.wepMaxCarry = 0;
    C.freezeEnemies = C.oneHitKill = C.vacuumEnemies = C.supplyMagnet = C.timeScaleOn = C.flyMode = C.noclipMode = C.thirdPerson = C.infPoints = false;
    C.coopAllGod = C.coopAutoRevive = C.coopAllInfAmmo = C.hostAntiFly = C.hostAntiCrash = false;
    C.jumpMul = C.gravityScale = C.timeScale = 1.f;
    g_wantUnloadRestore.store(true);
    for (int i = 0; i < 100 && !g_unloadRestoreDone.load(); ++i) Sleep(10);
    Sleep(50);

    // 2) Restore inline hooks, drain every in-flight hook call, then free caves
    ue5::RemoveInlineHook(g_charTickHook);
    ue5::RemoveInlineHook(g_pcTickHook);
    ue5::RemoveInlineHook(g_fireOneShotHook);
    ue5::RemoveInlineHook(g_psApplyDamageHook);
    ue5::RemoveInlineHook(g_psSetHealth01Hook);
    ue5::RemoveInlineHook(g_moveMaxSpeedHook);
    ue5::RemoveInlineHook(g_bodyApplyHitHook);
    ue5::RemoveInlineHook(g_cheatGuardHook);
    ue5::WaitInlineHookIdle(g_charTickHook, 1500);
    ue5::WaitInlineHookIdle(g_pcTickHook, 1500);
    ue5::WaitInlineHookIdle(g_fireOneShotHook, 1500);
    ue5::WaitInlineHookIdle(g_psApplyDamageHook, 1500);
    ue5::WaitInlineHookIdle(g_psSetHealth01Hook, 1500);
    ue5::WaitInlineHookIdle(g_moveMaxSpeedHook, 1500);
    ue5::WaitInlineHookIdle(g_bodyApplyHitHook, 1500);
    ue5::WaitInlineHookIdle(g_cheatGuardHook, 1500);
    Sleep(60);
    ue5::FreeInlineHook(g_charTickHook);
    ue5::FreeInlineHook(g_pcTickHook);
    ue5::FreeInlineHook(g_fireOneShotHook);
    ue5::FreeInlineHook(g_psApplyDamageHook);
    ue5::FreeInlineHook(g_psSetHealth01Hook);
    ue5::FreeInlineHook(g_moveMaxSpeedHook);
    ue5::FreeInlineHook(g_bodyApplyHitHook);
    ue5::FreeInlineHook(g_cheatGuardHook);

    // 3) Destroy overlay & GDI+
    if (g_ov) { DestroyWindow(g_ov); g_ov = nullptr; }
    UnregisterClassW(L"DeadSectorModOverlay", g_self);
    ShutdownGdi();
    if (g_gdiplus) { GdiplusShutdown(g_gdiplus); g_gdiplus = 0; }
    LogMsg("Clean unload complete.");
    if (g_logFile) { fclose(g_logFile); g_logFile = nullptr; }
    if (hAliveMtx) { ReleaseMutex(hAliveMtx); CloseHandle(hAliveMtx); }
    if (hUnloadEv) CloseHandle(hUnloadEv);

    FreeLibraryAndExitThread(g_self, 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hMod, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = hMod;
        DisableThreadLibraryCalls(hMod);
        HANDLE th = CreateThread(nullptr, 0, WorkerThread, nullptr, 0, nullptr);
        if (th) CloseHandle(th);
    }
    return TRUE;
}
