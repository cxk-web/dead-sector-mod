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
#include <vector>
#include "menu_pages.h"

using namespace ds_mod;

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

// ---- Keyboard Navigation (TAB cycles all 16 sub-tabs cleanly) ----
static void ApplyKeyboardNav() {
    if (g_editFloatPtr) return;
    if (KeyOnce(VK_TAB)) {
        static const int kOrder[16][3] = {
            {0,0,PAGE_ESP_ENEMY}, {0,1,PAGE_ESP_WEAPON}, {0,2,PAGE_ESP_PROP}, {0,3,PAGE_AIM}, {0,4,PAGE_BT},
            {1,0,PAGE_WEAPON},    {1,1,PAGE_UPGRADES},   {1,2,PAGE_ARMORY},
            {2,0,PAGE_ENEMY_ATTR},{2,1,PAGE_ENEMY_SUMM},
            {3,0,PAGE_PLAYER},    {3,1,PAGE_MOVE},
            {4,0,PAGE_COOP_LIST}, {4,1,PAGE_COOP_FUN},
            {5,0,PAGE_CONFIG},    {5,1,PAGE_COLORS}
        };
        int cur = 0;
        for (int i = 0; i < 16; ++i) if (kOrder[i][2] == g_tab) { cur = i; break; }
        int nxt = (cur + 1) % 16;
        g_mainCat = kOrder[nxt][0];
        g_catSub[g_mainCat] = kOrder[nxt][1];
        g_tab = kOrder[nxt][2];
        g_sel = 0;
        g_bindAimKey = g_bindBtKey = g_bindRefillKey = g_bindTpKey = false;
        g_colorDragMode = 0;
        CancelNumericEdit();
    }
    int n = (int)g_rows.size();
    if (n <= 0) { g_sel = 0; return; }
    if (g_sel >= n) g_sel = n - 1;
    if (g_sel < 0) g_sel = 0;
    if (KeyOnce(VK_DOWN)) g_sel = (g_sel + 1) % n;
    if (KeyOnce(VK_UP))   g_sel = (g_sel - 1 + n) % n;
    RowRef& r = g_rows[g_sel];
    if (KeyOnce(VK_SPACE) || KeyOnce(VK_RETURN)) {
        if (r.kind == 1 && r.b) *r.b = !*r.b;
    }
    if (r.kind == 2 && r.f) {
        float step = (r.hi - r.lo) / 20.f;
        if (KeyOnce(VK_RIGHT)) *r.f = std::min(r.hi, *r.f + step);
        if (KeyOnce(VK_LEFT))  *r.f = std::max(r.lo, *r.f - step);
    }
}

// ---- Dark-Glass Menu Shell (MortuusMod v3.5.2 Standard) ----
static void DrawMenu(Graphics& g, int w, int h) {
    g_rows.clear();
    g_tooltipText = nullptr;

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

    // Outer 8px soft shadow + dark-glass panel
    FillRound(g, RectF(x - 8, y - 8, mw + 16, mh + 16), 18, Color(110, 0, 0, 0));
    FillRound(g, RectF(x, y, mw, mh), 12, Panel(248));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, mw - 1, mh - 1), 12, Color(160, 152, 130, 255), 1.5f);

    // Top 62px gradient header (entire header draggable EXCEPT language pill)
    float hh = 62.f;
    LinearGradientBrush grad(PointF(x, y), PointF(x + mw, y), Accent(110), Color(20, 139, 108, 255));
    {
        GraphicsPath p; float d = 24.f;
        p.AddArc(x, y, d, d, 180, 90);
        p.AddArc(x + mw - d, y, d, d, 270, 90);
        p.AddLine(x + mw, y + hh, x, y + hh);
        p.CloseFigure();
        g.FillPath(&grad, &p);
    }
    FillRound(g, RectF(x + 1, y + hh - 1, mw - 2, 1), 0.5f, Color(90, 255, 255, 255));
    Text(g, L"DEAD SECTOR MOD", RectF(x + 22, y + 6, 300, 50), TextC(), g_fontB);

    // Top segmented language capsule: [ 简 | 繁 | EN ] (excluded from drag)
    float lw = 156.f, lh = 36.f;
    float lx = x + mw - 420.f, ly = y + (hh - lh) * 0.5f;
    {
        FillRound(g, RectF(lx, ly, lw, lh), 11.f, Color(255, 26, 29, 42));
        StrokeRound(g, RectF(lx + 0.5f, ly + 0.5f, lw - 1.f, lh - 1.f), 11.f, Color(115, 165, 170, 215), 1.f);
        static const wchar_t* kLangs[3] = { L"简", L"繁", L"EN" };
        float pad = 3.f, swSeg = (lw - pad * 2.f) / 3.f;
        for (int i = 0; i < 3; ++i) {
            float sxSeg = lx + pad + i * swSeg, sySeg = ly + pad, shSeg = lh - pad * 2.f;
            bool act = (C.uiLang == i), hov = MouseIn(sxSeg, sySeg, swSeg, shSeg);
            if (act)      FillRound(g, RectF(sxSeg, sySeg, swSeg, shSeg), 8.f, Color(255, 244, 245, 252));
            else if (hov) FillRound(g, RectF(sxSeg, sySeg, swSeg, shSeg), 8.f, Color(90, 150, 156, 200));
            Text(g, kLangs[i], RectF(sxSeg, sySeg, swSeg, shSeg),
                 act ? Color(255, 22, 24, 36) : (hov ? TextC() : Color(255, 176, 182, 208)),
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
    swprintf(vbuf, 64, T(L"v1.1 UE5  |  目标 %d", L"v1.1 UE5  |  目標 %d", L"v1.1 UE5  |  Targets %d"), liveEnemyCnt);
    Text(g, vbuf, RectF(x + mw - 256, y + 6, 232, 50), TextC(), g_fontSB, false, true);

    // Header drag trigger (explicitly excluding language capsule)
    {
        bool inLang = (g_clickX >= lx - 2.f && g_clickX <= lx + lw + 2.f && g_clickY >= ly - 2.f && g_clickY <= ly + lh + 2.f);
        if (!inLang && g_clickLatch && g_clickX >= x && g_clickX <= x + mw && g_clickY >= y && g_clickY <= y + hh) {
            g_clickLatch = false;
            g_menuDragging = true;
            g_menuDragOffX = (float)g_clickX - g_menuX;
            g_menuDragOffY = (float)g_clickY - g_menuY;
        }
    }

    // ---- 2-Level Navigation (6 Left Categories + Top Horizontal Sub-Tabs) ----
    struct SubDef { const wchar_t* sc; const wchar_t* tc; const wchar_t* en; int pageId; };
    struct CatDef { const wchar_t* sc; const wchar_t* tc; const wchar_t* en; int subCnt; SubDef subs[5]; };
    static const CatDef kNav[6] = {
        { L"透视战斗", L"透視戰鬥", L"Combat", 5, {
            { L"敌人 ESP", L"敵人 ESP", L"Enemy ESP",  PAGE_ESP_ENEMY  },
            { L"枪械 ESP", L"槍械 ESP", L"Weapon ESP", PAGE_ESP_WEAPON },
            { L"道具 ESP", L"道具 ESP", L"Prop ESP",   PAGE_ESP_PROP   },
            { L"自瞄",     L"自瞄",     L"Aimbot",     PAGE_AIM        },
            { L"子弹追踪", L"子彈追蹤", L"Bullet Trk", PAGE_BT         }
        }},
        { L"武器装备", L"武器裝備", L"Loadout", 3, {
            { L"武器调校", L"武器調校", L"Weapon",         PAGE_WEAPON   },
            { L"战地升级", L"戰地升級", L"Field Upgrades", PAGE_UPGRADES },
            { L"枪械库",   L"槍械庫",   L"Armory",         PAGE_ARMORY   },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }},
        { L"敌人管理", L"敵人管理", L"Enemies", 2, {
            { L"敌人属性", L"敵人屬性", L"Attributes", PAGE_ENEMY_ATTR },
            { L"敌人召唤", L"敵人召喚", L"Spawner",    PAGE_ENEMY_SUMM },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }},
        { L"玩家状态", L"玩家狀態", L"Player", 2, {
            { L"状态与行动", L"狀態與行動", L"Status & World", PAGE_PLAYER },
            { L"移动控制",   L"移動控制",   L"Movement",       PAGE_MOVE   },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }},
        { L"联机整活", L"連線整活", L"Co-op", 2, {
            { L"玩家列表", L"玩家列表", L"Players",      PAGE_COOP_LIST },
            { L"第三视角", L"第三視角", L"Third Person", PAGE_COOP_FUN  },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }},
        { L"配置颜色", L"設定顏色", L"Config", 2, {
            { L"配置管理", L"設定管理", L"Config",     PAGE_CONFIG },
            { L"ESP 颜色", L"ESP 顏色", L"ESP Colors", PAGE_COLORS },
            { L"", L"", L"", -1 }, { L"", L"", L"", -1 }, { L"", L"", L"", -1 }
        }}
    };

    if (g_mainCat < 0 || g_mainCat >= 6) g_mainCat = 0;
    if (g_catSub[g_mainCat] < 0 || g_catSub[g_mainCat] >= kNav[g_mainCat].subCnt) g_catSub[g_mainCat] = 0;
    g_tab = kNav[g_mainCat].subs[g_catSub[g_mainCat]].pageId;

    // Left Primary Sidebar (158px)
    float sx = x, sy = y + hh, sw = 158.f, sh = mh - hh;
    SolidBrush sb(Color(255, 12, 13, 20));
    g.FillRectangle(&sb, (REAL)(sx + 1), (REAL)sy, (REAL)(sw - 1), (REAL)(sh - 12));
    FillRound(g, RectF(sx + 1, sy, sw - 1, sh - 1), 12, Color(255, 12, 13, 20));
    g.FillRectangle(&sb, (REAL)(sx + sw - 12), (REAL)sy, (REAL)12, (REAL)sh);
    SolidBrush div(Color(70, 255, 255, 255));
    g.FillRectangle(&div, (REAL)(sx + sw), (REAL)sy, (REAL)1, (REAL)sh);

    for (int i = 0; i < 6; ++i) {
        float iy = sy + 18.f + i * 52.f;
        bool act = (g_mainCat == i), hover = MouseIn(sx + 10.f, iy, sw - 20.f, 44.f);
        if (act) {
            FillRound(g, RectF(sx + 10.f, iy, sw - 20.f, 44.f), 8.f, Color(255, 42, 40, 76));
            FillRound(g, RectF(sx + sw - 4.f, iy + 6.f, 3.5f, 32.f), 1.5f, ValueC());
        } else if (hover) {
            FillRound(g, RectF(sx + 10.f, iy, sw - 20.f, 44.f), 8.f, Color(255, 28, 31, 44));
        }
        Text(g, T(kNav[i].sc, kNav[i].tc, kNav[i].en), RectF(sx + 14.f, iy, sw - 28.f, 44.f),
             act ? ValueC() : (hover ? TextC() : DimC()), act ? g_fontSB : g_font, true);
        if (Clicked(sx + 10.f, iy, sw - 20.f, 44.f)) {
            g_mainCat = i;
            g_tab = kNav[g_mainCat].subs[g_catSub[g_mainCat]].pageId;
            g_sel = 0; g_bindAimKey = g_bindBtKey = g_bindRefillKey = g_bindTpKey = false;
            g_colorDragMode = 0; CancelNumericEdit();
        }
    }

    // Sidebar keybind legend
    FillRound(g, RectF(sx + 14, sy + sh - 166, sw - 28, 1), 0.5f, Color(70, 255, 255, 255));
    Text(g, T(L"INSERT 开关", L"INSERT 開關", L"INS  Menu"),    RectF(sx + 14, sy + sh - 156, sw - 20, 22), Color(255, 235, 238, 255), g_fontS);
    Text(g, T(L"END    卸载", L"END    卸載", L"END  Unload"),  RectF(sx + 14, sy + sh - 132, sw - 20, 22), Color(255, 235, 238, 255), g_fontS);
    Text(g, T(L"TAB    换页", L"TAB    換頁", L"TAB  Next"),    RectF(sx + 14, sy + sh - 108, sw - 20, 22), Color(255, 214, 218, 240), g_fontS);
    Text(g, T(L"↑ ↓    选择", L"↑ ↓    選擇", L"↑ ↓  Select"),  RectF(sx + 14, sy + sh - 84,  sw - 20, 22), Color(255, 214, 218, 240), g_fontS);
    Text(g, T(L"← →    调值", L"← →    調值", L"← →  Adjust"),  RectF(sx + 14, sy + sh - 60,  sw - 20, 22), Color(255, 214, 218, 240), g_fontS);
    Text(g, T(L"SPACE  确认", L"SPACE  確認", L"SPC  Confirm"), RectF(sx + 14, sy + sh - 36,  sw - 20, 22), Color(255, 214, 218, 240), g_fontS);

    // Top Horizontal Sub-Tab Bar (46px)
    float subX = x + sw + 1.f, subY = sy, subW = mw - sw - 2.f, subH = 46.f;
    SolidBrush subBg(Color(255, 16, 18, 27));
    g.FillRectangle(&subBg, (REAL)subX, (REAL)subY, (REAL)subW, (REAL)subH);
    FillRound(g, RectF(subX, subY + subH - 1.f, subW, 1.f), 0.5f, Color(65, 255, 255, 255));
    {
        const auto& cat = kNav[g_mainCat];
        float curX = subX + 18.f;
        for (int i = 0; i < cat.subCnt; ++i) {
            const wchar_t* lb = T(cat.subs[i].sc, cat.subs[i].tc, cat.subs[i].en);
            float tw = std::max(98.f, EstTextWidth(lb, 9.2f) + 26.f);
            bool act = (g_catSub[g_mainCat] == i), hov = MouseIn(curX, subY + 4.f, tw, subH - 8.f);
            if (hov && !act) FillRound(g, RectF(curX, subY + 6.f, tw, subH - 12.f), 6.f, Color(255, 28, 32, 48));
            Text(g, lb, RectF(curX, subY, tw, subH - 2.f), act ? TextC() : (hov ? DimC() : Color(255, 152, 158, 186)), act ? g_fontSB : g_fontS, true);
            if (act) FillRound(g, RectF(curX + 10.f, subY + subH - 3.5f, tw - 20.f, 3.f), 1.5f, TextC());
            if (Clicked(curX, subY, tw, subH)) {
                g_catSub[g_mainCat] = i;
                g_tab = cat.subs[i].pageId;
                g_sel = 0; g_colorDragMode = 0; CancelNumericEdit();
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
    if (g_toastUntil > GetTickCount64() && !g_toastMsg.empty()) {
        float tw = std::max(200.f, EstTextWidth(g_toastMsg, 9.f) + 40.f);
        float tx = x + (mw - tw) * 0.5f, ty = y + mh - 48.f;
        FillRound(g, RectF(tx, ty, tw, 34.f), 17.f, Color(245, 34, 30, 62));
        StrokeRound(g, RectF(tx + 0.5f, ty + 0.5f, tw - 1.f, 33.f), 17.f, ValueC(), 1.3f);
        Text(g, g_toastMsg.c_str(), RectF(tx, ty, tw, 34.f), TextC(), g_fontS, true);
    }

    // Tooltip Bubble
    if (g_tooltipText) {
        float tw = 260.f, th = 56.f;
        float tx = std::min((float)w - tw - 12.f, g_tooltipX);
        float ty = std::max(12.f, std::min((float)h - th - 12.f, g_tooltipY));
        FillRound(g, RectF(tx, ty, tw, th), 8.f, Color(250, 22, 24, 38));
        StrokeRound(g, RectF(tx + 0.5f, ty + 0.5f, tw - 1.f, th - 1.f), 8.f, Accent(220), 1.2f);
        TextWrap(g, g_tooltipText, RectF(tx + 10.f, ty + 8.f, tw - 20.f, th - 16.f), TextC(), g_fontS);
    }
}

static void RenderFrame() {
    if (!g_ov || !g_game) return;
    RECT cr{}; GetClientRect(g_game, &cr);
    POINT tl{ 0, 0 }; ClientToScreen(g_game, &tl);
    int w = cr.right - cr.left, h = cr.bottom - cr.top;
    if (w <= 0 || h <= 0) return;

    SetWindowPos(g_ov, HWND_TOPMOST, tl.x, tl.y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    if (!EnsureSurface(w, h)) return;

    Graphics g(g_mdc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.SetCompositingMode(CompositingModeSourceCopy);
    g.Clear(Color(0, 0, 0, 0));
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

    // Render all 3 mutually independent ESP layers (each gated strictly by its own master toggle!)
    DrawPropESP(g, w, h, cam);
    DrawWeaponESP(g, w, h, cam);
    DrawEnemyESP(g, w, h, cam);

    g.SetSmoothingMode(SmoothingModeAntiAlias);
    DrawCombatVisuals(g, w, h);

    if (g_menuOpen) {
        DrawMenu(g, w, h);
        ApplyKeyboardNav();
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

    // Install all 4 prologue-guarded UE5 hooks:
    // 1) ZCharacter::Tick (Game Thread jobs, weapon/enemy tuning, fly/noclip, bounds & aspect calibration)
    // 2) ZWeaponComponent::FireOneShot (True Silent Bullet Tracking BEFORE client raycast!)
    // 3) ZPlayerState::ApplyDamage (Custom Max HP scaling & bulletproof God Mode)
    // 4) ZCharacterMovementComponent::GetMaxSpeed (True Walk/Sprint/Crouch/Fly speed multiplier)
    bool tickOk  = InstallGameTickHook();
    bool fireOk  = InstallFireOneShotHook();
    bool dmgOk   = InstallPSApplyDamageHook();
    bool speedOk = InstallMoveMaxSpeedHook();
    LogMsg("Hooks installed: ZCharTick=%d FireOneShot=%d PSApplyDmg=%d MoveMaxSpd=%d",
           tickOk ? 1 : 0, fireOk ? 1 : 0, dmgOk ? 1 : 0, speedOk ? 1 : 0);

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
            if (!g_menuOpen) { CommitNumericEdit(); g_menuDragging = false; }
            g_clickLatch = false; g_dragRow = -1;
            memset(g_keyLatch, 0, sizeof(g_keyLatch));
        }
        g_hotkeyPrev[VK_INSERT] = kIns;

        // Global custom hotkeys (work even when menu is closed!)
        if (C.refillKey > 0 && C.refillKey < 255 && !g_bindRefillKey && !g_bindTpKey && !g_bindAimKey && !g_bindBtKey && !g_editFloatPtr) {
            SHORT sr = GetAsyncKeyState(C.refillKey); int kr = (sr & 0x8000) != 0;
            if ((kr && !g_hotkeyPrev[C.refillKey]) || ((sr & 1) && !kr && !g_hotkeyPrev[C.refillKey])) QueueJob(JOB_REFILL_AMMO);
            g_hotkeyPrev[C.refillKey] = kr;
        }
        if (C.tpKey > 0 && C.tpKey < 255 && !g_bindTpKey && !g_bindRefillKey && !g_bindAimKey && !g_bindBtKey && !g_editFloatPtr) {
            SHORT st = GetAsyncKeyState(C.tpKey); int kt = (st & 0x8000) != 0;
            if ((kt && !g_hotkeyPrev[C.tpKey]) || ((st & 1) && !kt && !g_hotkeyPrev[C.tpKey])) C.thirdPerson = !C.thirdPerson;
            g_hotkeyPrev[C.tpKey] = kt;
        }

        bool forceRender = false;
        if (g_menuOpen) {
            if ((g_colorDragMode != 0 || g_menuDragging) && g_mdown) forceRender = true;
            // Keybind capture
            if ((g_bindAimKey || g_bindBtKey || g_bindRefillKey || g_bindTpKey) && !g_mdown) {
                for (int vk = 2; vk < 254; ++vk) {
                    if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || vk == VK_LWIN || vk == VK_RWIN) continue;
                    if (GetAsyncKeyState(vk) & 0x8000) {
                        if (vk != VK_ESCAPE) {
                            int assign = (vk == VK_DELETE || vk == VK_BACK) ? 0 : vk;
                            if (g_bindAimKey && assign) C.aimKey = assign;
                            if (g_bindBtKey  && assign) C.btKey  = assign;
                            if (g_bindRefillKey) C.refillKey = assign;
                            if (g_bindTpKey)     C.tpKey     = assign;
                        }
                        g_bindAimKey = g_bindBtKey = g_bindRefillKey = g_bindTpKey = false;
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
                    if ((edge('0' + d) || edge(VK_NUMPAD0 + d)) && g_editBuf.size() < 12) { g_editBuf.push_back((char)('0' + d)); forceRender = true; }
                }
                if ((edge(VK_OEM_PERIOD) || edge(VK_DECIMAL)) && g_editBuf.find('.') == std::string::npos && g_editBuf.size() < 12) { g_editBuf.push_back('.'); forceRender = true; }
                if (edge(VK_BACK) && !g_editBuf.empty()) { g_editBuf.pop_back(); forceRender = true; }
                if (edge(VK_RETURN)) { CommitNumericEdit(); forceRender = true; }
                if (edge(VK_ESCAPE)) { CancelNumericEdit(); forceRender = true; }
            } else {
                const int mkeys[] = { VK_TAB, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_SPACE, VK_RETURN };
                for (int vk : mkeys) {
                    SHORT ks = GetAsyncKeyState(vk); bool nk = (ks & 0x8000) != 0;
                    if ((nk && !g_keyPrev[vk]) || ((ks & 1) && !nk && !g_keyPrev[vk])) { g_keyLatch[vk] = true; forceRender = true; }
                    g_keyPrev[vk] = nk;
                }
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

        // Combat assist (~60Hz, reading LIVE camera right before aiming!)
        if (now - lastCombat >= 16) {
            lastCombat = now;
            ue5::CamView cam{};
            uintptr_t localPC = g_localPCAtom.load(std::memory_order_relaxed);
            if (localPC && cw > 0 && ch > 0) cam = ReadCameraLive(localPC, cw, ch);
            if (cam.valid || g_cam.Read(cam)) {
                TickAimAssist(cam);
                TickBtIndicator(cam);
            }
        }

        // Render throttle: 60fps (16ms) when menu or aimbot active; ~45fps (22ms) for pure ESP
        ULONGLONG frameInterval = (g_menuOpen || C.aimEnabled || C.btEnabled) ? 16 : 22;
        if (forceRender || (now - lastRender >= frameInterval)) {
            lastRender = now;
            RenderFrame();
        }
        Sleep(4);
    }

    // ---- Ordered Safe Unload Sequence ----
    // 1) Disable all active toggles & wait for Game Thread restoration
    C.espEnemy = C.espWeapon = C.espProp = C.aimEnabled = C.btEnabled = false;
    C.godMode = C.infMag = C.infReserve = C.noRecoil = C.noSpread = false;
    C.freezeEnemies = C.oneHitKill = C.flyMode = C.noclipMode = C.thirdPerson = C.infPoints = false;
    g_wantUnloadRestore.store(true);
    for (int i = 0; i < 20 && !g_unloadRestoreDone.load(); ++i) Sleep(10);
    Sleep(120);

    // 2) Restore inline hooks, sleep to let any in-flight call drain, then free caves
    ue5::RemoveInlineHook(g_charTickHook);
    ue5::RemoveInlineHook(g_fireOneShotHook);
    ue5::RemoveInlineHook(g_psApplyDamageHook);
    ue5::RemoveInlineHook(g_moveMaxSpeedHook);
    Sleep(120);
    ue5::FreeInlineHook(g_charTickHook);
    ue5::FreeInlineHook(g_fireOneShotHook);
    ue5::FreeInlineHook(g_psApplyDamageHook);
    ue5::FreeInlineHook(g_moveMaxSpeedHook);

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
