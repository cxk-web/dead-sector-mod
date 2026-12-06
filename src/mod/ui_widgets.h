#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cstdio>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
#include "scanner.h"

namespace ds_mod {

using namespace Gdiplus;

// ---- Shared UI & Input State ----
inline ULONG_PTR g_gdiplus = 0;
inline HDC       g_mdc = nullptr;
inline HBITMAP   g_dib = nullptr;
inline void*     g_bits = nullptr;
inline int       g_bw = 0, g_bh = 0;

inline FontFamily* g_ff     = nullptr;
inline Font*       g_fontB  = nullptr; // 23.5px Bold
inline Font*       g_font   = nullptr; // 16.5px Bold
inline Font*       g_fontSB = nullptr; // 15.5px Bold
inline Font*       g_fontS  = nullptr; // 14.5px Bold
inline Font*       g_fontXS = nullptr; // 13.0px Bold (ESP tags)

inline Bitmap* g_colorSvBmp  = nullptr;
inline float   g_colorSvHue  = -999.f;
inline Bitmap* g_colorHueBmp = nullptr;
inline int     g_colorSelIdx = 0;
inline int     g_colorDragMode = 0; // 0=none, 1=SV, 2=Hue

inline int   g_mx = 0, g_my = 0;
inline bool  g_mdown = false, g_mprev = false;
inline bool  g_clickLatch = false;
inline int   g_clickX = 0, g_clickY = 0;
inline int   g_dragRow = -1;
inline bool  g_keyLatch[256]{};
inline bool  g_keyPrev[256]{};
inline int   g_hotkeyPrev[256]{};

inline bool  g_menuOpen = true;
inline float g_menuX = -1.f, g_menuY = -1.f;
inline bool  g_menuDragging = false;
inline float g_menuDragOffX = 0.f, g_menuDragOffY = 0.f;

inline int   g_mainCat = 0;
inline int   g_catSub[6]{};
inline int   g_tab = 0;
inline int   g_sel = 0;

inline bool  g_bindAimKey = false;
inline bool  g_bindBtKey = false;
inline bool  g_bindRefillKey = false;
inline bool  g_bindTpKey = false;

inline float*      g_editFloatPtr = nullptr;
inline float       g_editLo = 0.1f, g_editHi = 9999999.f;
inline std::string g_editBuf;

inline const wchar_t* g_tooltipText = nullptr;
inline float          g_tooltipX = 0.f, g_tooltipY = 0.f;

inline std::wstring g_toastMsg;
inline ULONGLONG    g_toastUntil = 0;

inline bool  g_aimHasLock = false;
inline float g_aimLockX = 0.f, g_aimLockY = 0.f;
inline bool  g_btHasLock = false;
inline float g_btLockX = 0.f, g_btLockY = 0.f;

inline void ShowToast(const wchar_t* msg, DWORD ms = 2500) {
    g_toastMsg = msg ? msg : L"";
    g_toastUntil = GetTickCount64() + ms;
}

// ---- Standard MortuusMod v3.5 Dark-Glass Palette ----
inline Color Accent(int a = 255) { return Color(a, 0x8B, 0x6C, 0xFF); }
inline Color Panel(int a = 248)  { return Color(a, 0x12, 0x14, 0x1D); }
inline Color CardBg(int a = 255) { return Color(a, 0x18, 0x1B, 0x26); }
inline Color TextC(int a = 255)  { return Color(a, 255, 255, 255); }
inline Color DimC(int a = 255)   { return Color(a, 0xE2, 0xE4, 0xF4); }
inline Color ValueC(int a = 255) { return Color(a, 0x76, 0xEB, 0xFF); }
inline Color SecC(int a = 255)   { return Color(a, 0xC6, 0xB2, 0xFF); }
inline Color RgbColor(int rgb, BYTE a = 255) {
    return Color(a, (BYTE)((rgb >> 16) & 0xFF), (BYTE)((rgb >> 8) & 0xFF), (BYTE)(rgb & 0xFF));
}

inline void DestroySurface() {
    if (g_mdc && g_dib) { SelectObject(g_mdc, GetStockObject(NULL_BRUSH)); DeleteObject(g_dib); }
    if (g_mdc) DeleteDC(g_mdc);
    g_mdc = nullptr; g_dib = nullptr; g_bits = nullptr; g_bw = g_bh = 0;
}

inline bool EnsureSurface(int w, int h) {
    if (w <= 0 || h <= 0) return false;
    if (g_mdc && g_bw == w && g_bh == h) return true;
    DestroySurface();
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    g_mdc = CreateCompatibleDC(nullptr);
    g_dib = CreateDIBSection(g_mdc, &bi, DIB_RGB_COLORS, &g_bits, nullptr, 0);
    if (!g_dib) { DestroySurface(); return false; }
    SelectObject(g_mdc, g_dib);
    g_bw = w; g_bh = h;
    return true;
}

inline void InitFonts() {
    if (g_ff) return;
    g_ff = new FontFamily(L"Microsoft YaHei");
    if (!g_ff->IsAvailable()) { delete g_ff; g_ff = new FontFamily(L"Segoe UI"); }
    g_fontB  = new Font(g_ff, 23.5f, FontStyleBold, UnitPixel);
    g_font   = new Font(g_ff, 16.5f, FontStyleBold, UnitPixel);
    g_fontSB = new Font(g_ff, 15.5f, FontStyleBold, UnitPixel);
    g_fontS  = new Font(g_ff, 14.5f, FontStyleBold, UnitPixel);
    g_fontXS = new Font(g_ff, 13.0f, FontStyleBold, UnitPixel);
}

inline void ShutdownGdi() {
    DestroySurface();
    delete g_colorSvBmp;  g_colorSvBmp = nullptr;
    delete g_colorHueBmp; g_colorHueBmp = nullptr;
    delete g_fontB;  g_fontB = nullptr;
    delete g_font;   g_font = nullptr;
    delete g_fontSB; g_fontSB = nullptr;
    delete g_fontS;  g_fontS = nullptr;
    delete g_fontXS; g_fontXS = nullptr;
    delete g_ff;     g_ff = nullptr;
}

// ---- Drawing Primitives ----
inline void FillRound(Graphics& g, RectF r, float rad, Color c) {
    GraphicsPath p;
    float d = rad * 2.f;
    if (d > r.Width) d = r.Width;
    if (d > r.Height) d = r.Height;
    if (d < 1.f) { SolidBrush b(c); g.FillRectangle(&b, r); return; }
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    p.CloseFigure();
    SolidBrush b(c);
    g.FillPath(&b, &p);
}

inline void StrokeRound(Graphics& g, RectF r, float rad, Color c, float w = 1.f) {
    GraphicsPath p;
    float d = rad * 2.f;
    if (d > r.Width) d = r.Width;
    if (d > r.Height) d = r.Height;
    if (d < 1.f) { Pen pen(c, w); g.DrawRectangle(&pen, r); return; }
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    p.CloseFigure();
    Pen pen(c, w);
    g.DrawPath(&pen, &p);
}

inline void Text(Graphics& g, const wchar_t* s, RectF r, Color c, Font* f, bool center = false, bool right = false) {
    StringFormat sf;
    sf.SetLineAlignment(StringAlignmentCenter);
    sf.SetAlignment(center ? StringAlignmentCenter : (right ? StringAlignmentFar : StringAlignmentNear));
    sf.SetTrimming(StringTrimmingEllipsisCharacter);
    sf.SetFormatFlags(StringFormatFlagsNoWrap);
    SolidBrush b(c);
    g.DrawString(s, -1, f, r, &sf, &b);
}

inline void TextWrap(Graphics& g, const wchar_t* s, RectF r, Color c, Font* f) {
    StringFormat sf;
    sf.SetLineAlignment(StringAlignmentNear);
    sf.SetAlignment(StringAlignmentNear);
    sf.SetTrimming(StringTrimmingEllipsisWord);
    SolidBrush b(c);
    g.DrawString(s, -1, f, r, &sf, &b);
}

inline void TextOutlined(Graphics& g, const wchar_t* s, RectF r, Color c, Font* f, bool center = false, bool right = false) {
    Text(g, s, RectF(r.X + 1.f, r.Y + 1.f, r.Width, r.Height), Color(220, 0, 0, 0), f, center, right);
    Text(g, s, r, c, f, center, right);
}

inline float EstTextWidth(const std::wstring& s, float charPx = 8.2f) {
    float w = 0.f;
    for (wchar_t ch : s) w += (ch > 127) ? (charPx * 1.75f) : charPx;
    return w;
}

// ---- Immediate-mode Widgets & Keyboard Navigation ----
struct RowRef { int kind; bool* b; float* f; float lo, hi; };
inline std::vector<RowRef> g_rows;

inline bool MouseIn(float x, float y, float w, float h) {
    return g_mx >= x && g_mx <= x + w && g_my >= y && g_my <= y + h;
}
inline bool Clicked(float x, float y, float w, float h) {
    if (g_clickLatch && g_clickX >= x && g_clickX <= x + w && g_clickY >= y && g_clickY <= y + h) {
        g_clickLatch = false;
        return true;
    }
    return false;
}
inline bool KeyOnce(int vk) {
    if (vk < 0 || vk > 255) return false;
    if (g_keyLatch[vk]) { g_keyLatch[vk] = false; return true; }
    return false;
}
inline int RegisterRow(int kind, bool* b, float* f, float lo, float hi) {
    int idx = (int)g_rows.size();
    g_rows.push_back({ kind, b, f, lo, hi });
    return idx;
}

inline void CommitNumericEdit() {
    if (!g_editFloatPtr) return;
    if (!g_editBuf.empty()) {
        float nv = (float)atof(g_editBuf.c_str());
        if (nv < g_editLo) nv = g_editLo;
        if (nv > g_editHi) nv = g_editHi;
        *g_editFloatPtr = nv;
    }
    g_editFloatPtr = nullptr;
    g_editBuf.clear();
}
inline void CancelNumericEdit() { g_editFloatPtr = nullptr; g_editBuf.clear(); }

inline std::wstring VkDisplayName(int vk) {
    if (vk <= 0) return T(L"未绑定", L"未綁定", L"None");
    switch (vk) {
        case VK_LBUTTON: return L"LMB";
        case VK_RBUTTON: return L"RMB";
        case VK_MBUTTON: return L"MMB";
        case VK_XBUTTON1: return L"X1";
        case VK_XBUTTON2: return L"X2";
        case VK_SPACE: return L"SPACE";
        case VK_TAB: return L"TAB";
        case VK_CAPITAL: return L"CAPS";
        default: break;
    }
    if (vk >= '0' && vk <= '9') return std::wstring(1, (wchar_t)vk);
    if (vk >= 'A' && vk <= 'Z') return std::wstring(1, (wchar_t)vk);
    if (vk >= VK_F1 && vk <= VK_F12) { wchar_t b[8]; swprintf(b, 8, L"F%d", vk - VK_F1 + 1); return b; }
    wchar_t b[16]; swprintf(b, 16, L"VK_%d", vk); return b;
}

inline void SectionTitle(Graphics& g, float x, float y, float w, const wchar_t* title) {
    Text(g, title, RectF(x + 2.f, y, w - 4.f, 24.f), SecC(), g_fontSB);
    FillRound(g, RectF(x, y + 24.f, w, 1.f), 0.5f, Color(55, 198, 178, 255));
}

inline void Toggle(Graphics& g, float x, float y, float w, const wchar_t* label, bool* v) {
    int row = RegisterRow(1, v, nullptr, 0.f, 0.f);
    float h = 38.f;
    bool hover = MouseIn(x, y, w, h), sel = (row == g_sel);
    FillRound(g, RectF(x, y, w, h), 8, sel ? Color(255, 58, 46, 102) : (hover ? Color(255, 42, 46, 66) : Color(255, 30, 33, 46)));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1, h - 1), 8, sel ? Color(255, 180, 158, 255) : Color(70, 255, 255, 255), sel ? 1.5f : 1.f);
    Text(g, label, RectF(x + 14, y, w - 92, h), TextC(), g_font);
    float sx = x + w - 66.f, sy = y + 7.f;
    RectF track(sx, sy, 52, 24);
    FillRound(g, track, 12, *v ? Accent(255) : Color(255, 74, 78, 100));
    if (!*v) StrokeRound(g, track, 12, Color(140, 200, 204, 224), 1.f);
    float knob = *v ? sx + 31.f : sx + 3.f;
    SolidBrush kb(Color(255, 255, 255, 255));
    g.FillEllipse(&kb, (REAL)knob, (REAL)(sy + 3), (REAL)18, (REAL)18);
    if (Clicked(x, y, w, h)) { g_sel = row; *v = !*v; }
}

inline void Slider(Graphics& g, float x, float y, float w, const wchar_t* label, float* v, float lo, float hi, const wchar_t* fmt) {
    float h = 48.f;
    int row = RegisterRow(2, nullptr, v, lo, hi);
    bool hover = MouseIn(x, y, w, h), sel = (row == g_sel);
    FillRound(g, RectF(x, y, w, h), 8, sel ? Color(255, 52, 42, 92) : (hover ? Color(255, 40, 44, 62) : Color(255, 30, 33, 46)));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1, h - 1), 8, sel ? Color(255, 180, 158, 255) : Color(70, 255, 255, 255), sel ? 1.5f : 1.f);
    Text(g, label, RectF(x + 14, y + 4, w - 140, 22), TextC(), g_fontS);
    wchar_t val[64]; swprintf(val, 64, fmt, *v);
    Text(g, val, RectF(x, y + 4, w - 14, 22), ValueC(), g_fontSB, false, true);
    RectF track(x + 14, y + 32, w - 28, 7);
    FillRound(g, track, 3.5f, Color(255, 68, 72, 96));
    float t = (hi > lo) ? ((*v - lo) / (hi - lo)) : 0.f;
    t = std::max(0.f, std::min(1.f, t));
    if (t > 0.01f) FillRound(g, RectF(x + 14, y + 32, (w - 28) * t, 7), 3.5f, Accent(255));
    SolidBrush kb(Color(255, 255, 255, 255));
    g.FillEllipse(&kb, (REAL)(x + 14 + (w - 28) * t - 6.5f), (REAL)(y + 29.f), (REAL)13, (REAL)13);
    if (Clicked(x, y, w, h) || (MouseIn(x, y, w, h) && g_mdown)) { g_dragRow = row; g_sel = row; }
    if (g_dragRow == row && g_mdown) {
        float nt = std::max(0.f, std::min(1.f, (g_mx - (x + 14)) / (w - 28)));
        *v = lo + nt * (hi - lo);
    }
}

inline void SliderReset(Graphics& g, float x, float y, float w, const wchar_t* label, float* v, float lo, float hi, const wchar_t* fmt, float resetVal = 1.f) {
    const float bw = 64.f;
    Slider(g, x, y, w - bw - 8.f, label, v, lo, hi, fmt);
    float rx = x + w - bw;
    bool hov = MouseIn(rx, y, bw, 48.f);
    FillRound(g, RectF(rx, y, bw, 48.f), 8, hov ? Accent(255) : Color(255, 40, 44, 64));
    StrokeRound(g, RectF(rx + 0.5f, y + 0.5f, bw - 1.f, 47.f), 8, hov ? Color(255, 236, 232, 255) : Color(120, 155, 136, 255), hov ? 1.5f : 1.f);
    Text(g, T(L"重置", L"重置", L"Reset"), RectF(rx, y, bw, 48.f), TextC(), g_fontSB, true);
    if (Clicked(rx, y, bw, 48.f) && v) { if (g_editFloatPtr == v) CancelNumericEdit(); *v = resetVal; }
}

inline void NumericInputReset(Graphics& g, float x, float y, float w, const wchar_t* label, float* v, float editLo, float editHi, float resetVal = 1.f, const wchar_t* prefix = L"x") {
    const float bw = 64.f, cardW = w - bw - 8.f, h = 48.f;
    int row = RegisterRow(2, nullptr, v, editLo, std::min(editHi, 100.f));
    bool editing = (g_editFloatPtr == v), hover = MouseIn(x, y, cardW, h), sel = (row == g_sel);
    FillRound(g, RectF(x, y, cardW, h), 8, (sel || editing) ? Color(255, 52, 42, 92) : (hover ? Color(255, 40, 44, 62) : Color(255, 30, 33, 46)));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, cardW - 1.f, h - 1.f), 8, (sel || editing) ? Color(255, 180, 158, 255) : Color(70, 255, 255, 255), (sel || editing) ? 1.5f : 1.f);
    Text(g, label, RectF(x + 14.f, y, cardW - 185.f, h), TextC(), g_font);
    const float iw = 154.f;
    float ix = x + cardW - iw - 10.f, iy = y + 7.f, ih = 34.f;
    bool ihov = MouseIn(ix, iy, iw, ih);
    FillRound(g, RectF(ix, iy, iw, ih), 7.f, editing ? Color(255, 44, 36, 82) : (ihov ? Color(255, 36, 40, 58) : Color(255, 20, 22, 34)));
    StrokeRound(g, RectF(ix + 0.5f, iy + 0.5f, iw - 1.f, ih - 1.f), 7.f, editing ? Accent(255) : (ihov ? ValueC() : Color(120, 150, 175, 210)), editing ? 1.8f : 1.1f);
    wchar_t disp[64];
    if (editing) swprintf(disp, 64, L"%ls%ls_", prefix, ue5::Utf8ToWide(g_editBuf).c_str());
    else if (*v >= 100.f || prefix[0] == 0) swprintf(disp, 64, L"%ls%.0f", prefix, *v);
    else swprintf(disp, 64, L"%ls%.2f", prefix, *v);
    Text(g, disp, RectF(ix + 6.f, iy, iw - 12.f, ih), editing ? TextC() : ValueC(), g_fontSB, true);
    if (Clicked(x, y, cardW, h)) {
        g_sel = row;
        if (editing) CommitNumericEdit();
        else {
            CommitNumericEdit();
            g_editFloatPtr = v; g_editLo = editLo; g_editHi = editHi;
            char tmp[32];
            if (*v >= 100.f) snprintf(tmp, sizeof(tmp), "%.0f", *v);
            else snprintf(tmp, sizeof(tmp), "%.2f", *v);
            g_editBuf = tmp;
        }
    }
    float bx = x + w - bw;
    bool bhov = MouseIn(bx, y, bw, h);
    FillRound(g, RectF(bx, y, bw, h), 8, bhov ? Accent(255) : Color(255, 40, 44, 64));
    StrokeRound(g, RectF(bx + 0.5f, y + 0.5f, bw - 1.f, h - 1.f), 8, bhov ? Color(255, 236, 232, 255) : Color(120, 155, 136, 255), bhov ? 1.5f : 1.f);
    Text(g, T(L"重置", L"重置", L"Reset"), RectF(bx, y, bw, h), TextC(), g_fontSB, true);
    if (Clicked(bx, y, bw, h) && v) { if (g_editFloatPtr == v) CancelNumericEdit(); *v = resetVal; }
}

inline bool Button(Graphics& g, float x, float y, float w, const wchar_t* label, float h = 38.f) {
    bool fire = false;
    int row = RegisterRow(3, nullptr, nullptr, 0.f, 0.f);
    bool hover = MouseIn(x, y, w, h) || (row == g_sel);
    FillRound(g, RectF(x, y, w, h), 8, hover ? Accent(255) : Color(255, 42, 46, 66));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1, h - 1), 8, hover ? Color(255, 236, 232, 255) : Color(120, 155, 136, 255), hover ? 1.5f : 1.f);
    Text(g, label, RectF(x + 8, y, w - 16, h), TextC(), g_fontSB, true);
    if (Clicked(x, y, w, h)) { g_sel = row; fire = true; }
    return fire;
}

inline bool SelectButton(Graphics& g, float x, float y, float w, const wchar_t* label, bool selected, float h = 34.f) {
    bool hover = MouseIn(x, y, w, h);
    Color bg = selected ? Color(255, 68, 54, 128) : (hover ? Color(255, 48, 52, 76) : Color(255, 34, 38, 54));
    Color bd = selected ? Color(255, 198, 178, 255) : (hover ? Color(220, 210, 200, 255) : Color(100, 145, 136, 220));
    FillRound(g, RectF(x, y, w, h), 7, bg);
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1, h - 1), 7, bd, selected ? 1.8f : 1.f);
    if (selected) FillRound(g, RectF(x + 4.f, y + 6.f, 4.f, h - 12.f), 2.f, ValueC());
    Text(g, label, RectF(x + 14.f, y, w - 20.f, h), selected ? TextC() : DimC(), selected ? g_fontSB : g_fontS, false);
    return Clicked(x, y, w, h);
}

inline void SegmentedRow(Graphics& g, float x, float y, float w, const wchar_t* const* items, int count, int* sel, float h = 34.f) {
    float gap = 6.f;
    float bw = (w - gap * (float)(count - 1)) / (float)count;
    for (int i = 0; i < count; ++i) {
        float bx = x + i * (bw + gap);
        bool act = (*sel == i), hov = MouseIn(bx, y, bw, h);
        FillRound(g, RectF(bx, y, bw, h), 7, act ? Accent(255) : (hov ? Color(255, 52, 56, 80) : Color(255, 36, 40, 58)));
        StrokeRound(g, RectF(bx + 0.5f, y + 0.5f, bw - 1.f, h - 1.f), 7, act ? TextC(230) : Color(100, 145, 150, 185), act ? 1.5f : 1.f);
        Text(g, items[i], RectF(bx + 3.f, y, bw - 6.f, h), TextC(), g_fontS, true);
        if (Clicked(bx, y, bw, h)) *sel = i;
    }
}

inline void DrawHelpBadge(Graphics& g, float bx, float by, const wchar_t* tip) {
    bool hov = MouseIn(bx, by, 26.f, 26.f);
    FillRound(g, RectF(bx, by, 26.f, 26.f), 13.f, hov ? Accent(255) : Color(255, 46, 50, 74));
    StrokeRound(g, RectF(bx + 0.5f, by + 0.5f, 25.f, 25.f), 13.f, hov ? TextC(240) : Color(160, 178, 160, 255), 1.2f);
    Text(g, L"?", RectF(bx, by, 26.f, 26.f), TextC(), g_fontSB, true);
    if (hov && tip) { g_tooltipText = tip; g_tooltipX = bx + 32.f; g_tooltipY = by - 4.f; }
}

inline void HotkeyBar(Graphics& g, float x, float y, float w, const wchar_t* label, int vk, bool* binding) {
    float h = 38.f;
    bool hov = MouseIn(x, y, w, h);
    FillRound(g, RectF(x, y, w, h), 8, *binding ? Color(255, 64, 46, 118) : (hov ? Color(255, 42, 46, 66) : Color(255, 30, 33, 46)));
    StrokeRound(g, RectF(x + 0.5f, y + 0.5f, w - 1, h - 1), 8, *binding ? Accent(255) : Color(80, 255, 255, 255), *binding ? 1.6f : 1.f);
    Text(g, label, RectF(x + 14.f, y, w - 150.f, h), TextC(), g_fontS);
    std::wstring val = *binding ? T(L"请按键 (DEL清除)...", L"請按鍵 (DEL清除)...", L"Press key...") : VkDisplayName(vk);
    Text(g, val.c_str(), RectF(x + 14.f, y, w - 28.f, h), *binding ? Color(255, 255, 220, 110) : ValueC(), g_fontSB, false, true);
    if (Clicked(x, y, w, h)) *binding = !*binding;
}

// ---- HSV Color Picker Helpers ----
inline void RgbToHsv(int rgb, float& h, float& s, float& v) {
    float r = ((rgb >> 16) & 0xFF) / 255.f, g = ((rgb >> 8) & 0xFF) / 255.f, b = (rgb & 0xFF) / 255.f;
    float mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b)), d = mx - mn;
    v = mx; s = (mx > 1e-5f) ? (d / mx) : 0.f;
    if (d < 1e-5f) { h = 0.f; return; }
    if (mx == r)      h = 60.f * fmodf((g - b) / d + 6.f, 6.f);
    else if (mx == g) h = 60.f * ((b - r) / d + 2.f);
    else              h = 60.f * ((r - g) / d + 4.f);
    if (h < 0.f) h += 360.f;
    if (h >= 360.f) h -= 360.f;
}

inline int HsvToRgb(float h, float s, float v) {
    h = fmodf(h, 360.f); if (h < 0.f) h += 360.f;
    s = std::max(0.f, std::min(1.f, s)); v = std::max(0.f, std::min(1.f, v));
    float c = v * s, x = c * (1.f - fabsf(fmodf(h / 60.f, 2.f) - 1.f)), m = v - c;
    float r = 0, g = 0, b = 0;
    if (h < 60.f)       { r = c; g = x; }
    else if (h < 120.f) { r = x; g = c; }
    else if (h < 180.f) { g = c; b = x; }
    else if (h < 240.f) { g = x; b = c; }
    else if (h < 300.f) { r = x; b = c; }
    else                { r = c; b = x; }
    int ri = std::max(0, std::min(255, (int)roundf((r + m) * 255.f)));
    int gi = std::max(0, std::min(255, (int)roundf((g + m) * 255.f)));
    int bi = std::max(0, std::min(255, (int)roundf((b + m) * 255.f)));
    return (ri << 16) | (gi << 8) | bi;
}

inline void EnsureColorPickerBitmaps(float hue) {
    if (!g_colorHueBmp) {
        g_colorHueBmp = new Bitmap(180, 1, PixelFormat32bppARGB);
        for (int i = 0; i < 180; ++i) g_colorHueBmp->SetPixel(i, 0, RgbColor(HsvToRgb((float)i * 2.f, 1.f, 1.f), 255));
    }
    if (!g_colorSvBmp) { g_colorSvBmp = new Bitmap(140, 100, PixelFormat32bppARGB); g_colorSvHue = -999.f; }
    if (fabsf(hue - g_colorSvHue) > 0.25f) {
        g_colorSvHue = hue;
        BitmapData bd{}; Rect rc(0, 0, 140, 100);
        if (g_colorSvBmp->LockBits(&rc, ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Ok) {
            for (int yy = 0; yy < 100; ++yy) {
                float vv = 1.f - (float)yy / 99.f;
                UINT* row = (UINT*)((BYTE*)bd.Scan0 + yy * bd.Stride);
                for (int xx = 0; xx < 140; ++xx) row[xx] = 0xFF000000u | (UINT)HsvToRgb(hue, (float)xx / 139.f, vv);
            }
            g_colorSvBmp->UnlockBits(&bd);
        }
    }
}

// =========================================================================
// 3 MUTUALLY INDEPENDENT ESP RENDERERS (Zero per-entity GDI+ allocations!)
// =========================================================================

// ---- 1. Enemy ESP (Dynamic Short-Leg 11-Part Head + ZHitBoxComponent OBB + Zero-Lag Live Refresh) ----
inline void DrawEnemyESP(Graphics& g, int w, int h, const ue5::CamView& cam) {
    if (!C.espEnemy) return;
    std::vector<EnemySnap> snap;
    int remTotal = 0;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        remTotal = g_worldSnap.enemiesLeft;
    }
    if (cam.valid) {
        RefreshEnemiesForFrame(snap, cam.loc);
    } else {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        snap = g_enemySnap;
    }

    // Dynamic Island (top center)
    if (C.espIsland) {
        int liveCnt = (int)snap.size();
        wchar_t txt[64];
        if (remTotal > liveCnt)
            swprintf(txt, 64, T(L"剩余敌人 %d (场上 %d)", L"剩餘敵人 %d (場上 %d)", L"Enemies %d (Live %d)"), remTotal, liveCnt);
        else
            swprintf(txt, 64, T(L"剩余敌人 %d", L"剩餘敵人 %d", L"Enemies %d"), std::max(remTotal, liveCnt));
        float iw = std::max(210.f, EstTextWidth(txt, 9.5f) + 64.f), ih = 44.f;
        float ix = (w - iw) * 0.5f, iy = 14.f;
        FillRound(g, RectF(ix - 3, iy - 3, iw + 6, ih + 6), 23, Color(140, 0, 0, 0));
        FillRound(g, RectF(ix, iy, iw, ih), 21, Color(248, 14, 15, 22));
        StrokeRound(g, RectF(ix + 0.5f, iy + 0.5f, iw - 1, ih - 1), 21, Accent(210), 1.4f);
        SolidBrush dot(ValueC());
        g.FillEllipse(&dot, (REAL)(ix + 16), (REAL)(iy + ih * 0.5f - 4.5f), (REAL)9, (REAL)9);
        TextOutlined(g, txt, RectF(ix + 16.f, iy, iw - 24.f, ih), TextC(), g_fontB, true);
    }

    if (!cam.valid || snap.empty()) return;
    g.SetSmoothingMode(SmoothingModeHighSpeed);

    // Pre-allocated brushes/pens/formats (zero heap churn per enemy)
    Pen penBox(RgbColor(C.colEnemyBox, 240), 1.7f);
    Pen penVis(RgbColor(C.colEnemyVis, 240), 1.7f);
    Pen penOcc(RgbColor(C.colEnemyOcc, 240), 1.7f);
    Pen penOutline(Color(210, 0, 0, 0), 3.2f);
    Pen penRay(RgbColor(C.colEnemyRays, 200), 1.5f);
    SolidBrush brHead(RgbColor(C.colEnemyHead, 255));
    SolidBrush brHeadOut(Color(230, 0, 0, 0));
    SolidBrush brName(RgbColor(C.colEnemyName, 255));
    SolidBrush brShadow(Color(220, 0, 0, 0));
    SolidBrush brHpBg(Color(200, 12, 14, 20));
    SolidBrush brHpFill(RgbColor(C.colEnemyHpBar, 255));
    SolidBrush brHpLow(Color(255, 255, 85, 85));
    SolidBrush brShortTag(Color(255, 255, 210, 80));

    StringFormat sfCenter;
    sfCenter.SetAlignment(StringAlignmentCenter);
    sfCenter.SetLineAlignment(StringAlignmentCenter);
    sfCenter.SetFormatFlags(StringFormatFlagsNoWrap);

    float rayOx = w * 0.5f;
    float rayOy = C.espIsland ? 58.f : 10.f;

    static const int kEdges[12][2] = {
        {0,1},{1,3},{3,2},{2,0}, {4,5},{5,7},{7,6},{6,4}, {0,4},{1,5},{2,6},{3,7}
    };

    for (const auto& e : snap) {
        if (e.distM > C.espEnemyMaxDist) continue;

        // Project all 8 corners of the live ZHitBoxComponent OBB!
        // Because ZHitBoxComponent automatically shrinks from 90cm -> 36cm on short-leg crawlers,
        // both 2D and 3D boxes tightly track standing, hunched, AND leg-dismembered crawlers.
        PointF c2d[8];
        bool cOk[8];
        int okCnt = 0;
        float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;

        for (int ci = 0; ci < 8; ++ci) {
            ue5::Vec3 local{
                (ci & 1) ? e.boxExtent.x : -e.boxExtent.x,
                (ci & 2) ? e.boxExtent.y : -e.boxExtent.y,
                (ci & 4) ? e.boxExtent.z : -e.boxExtent.z
            };
            ue5::Vec3 wp = e.boxCenter + ue5::RotateByQuat(e.boxRot, local);
            float sx = 0.f, sy = 0.f;
            cOk[ci] = ue5::ProjectW2S(cam, wp, sx, sy);
            c2d[ci] = PointF(sx, sy);
            if (cOk[ci]) {
                ++okCnt;
                if (sx < minX) minX = sx;
                if (sx > maxX) maxX = sx;
                if (sy < minY) minY = sy;
                if (sy > maxY) maxY = sy;
            }
        }

        // Also include exact Part[1] head point in 2D bounding envelope so low/forward crawler heads never poke out!
        float hx = 0.f, hy = 0.f;
        bool headOk = ue5::ProjectW2S(cam, e.headPos, hx, hy);
        if (headOk) {
            float hPad = std::max(4.f, std::min(16.f, 220.f / std::max(3.f, e.distM)));
            if (hx - hPad < minX) minX = hx - hPad;
            if (hx + hPad > maxX) maxX = hx + hPad;
            if (hy - hPad < minY) minY = hy - hPad;
            if (hy + hPad > maxY) maxY = hy + hPad;
        }
        if (okCnt < 2 && !headOk) continue;
        if (maxX < -60.f || minX > (float)w + 60.f || maxY < -60.f || minY > (float)h + 60.f) continue;

        float bw = std::max(8.f, maxX - minX);
        float bh = std::max(8.f, maxY - minY);
        Pen* usePen = C.espVisCheck ? (e.visible ? &penVis : &penOcc) : &penBox;

        // Rays
        if (C.espRays && headOk) {
            g.DrawLine(&penRay, (REAL)rayOx, (REAL)rayOy, (REAL)hx, (REAL)hy);
        }

        // 3D OBB Box
        if (C.espBox3D && okCnt == 8) {
            for (int ei = 0; ei < 12; ++ei) {
                const PointF& a = c2d[kEdges[ei][0]];
                const PointF& b = c2d[kEdges[ei][1]];
                g.DrawLine(&penOutline, a, b);
                g.DrawLine(usePen, a, b);
            }
        }

        // 2D Box
        if (C.espBox2D) {
            g.DrawRectangle(&penOutline, minX, minY, bw, bh);
            g.DrawRectangle(usePen, minX, minY, bw, bh);
        }

        // Exact Head Dot (Part[1] world pos — tracks standing & short-leg crawlers!)
        if (C.espHeadDot && headOk) {
            float hr = std::max(2.5f, std::min(6.5f, 90.f / std::max(4.f, e.distM)));
            g.FillEllipse(&brHeadOut, hx - hr - 1.f, hy - hr - 1.f, (hr + 1.f) * 2.f, (hr + 1.f) * 2.f);
            g.FillEllipse(&brHead, hx - hr, hy - hr, hr * 2.f, hr * 2.f);
        }

        // Adaptive HP Bar (3D Box -> bottom horizontal centered; 2D/no box -> left vertical)
        float hpFrac = (e.maxHp > 0.01f) ? std::max(0.f, std::min(1.f, e.hp / e.maxHp)) : 0.f;
        if (C.espHpBar) {
            SolidBrush* fillBr = (hpFrac > 0.35f) ? &brHpFill : &brHpLow;
            if (C.espBox3D) {
                float barW = std::max(28.f, std::min(90.f, bw));
                float barX = (minX + maxX - barW) * 0.5f;
                float barY = maxY + 4.f;
                g.FillRectangle(&brHpBg, barX - 1.f, barY - 1.f, barW + 2.f, 6.f);
                if (hpFrac > 0.005f) g.FillRectangle(fillBr, barX, barY, barW * hpFrac, 4.f);
            } else {
                float barH = std::max(14.f, bh);
                float barX = minX - 7.f;
                float barY = minY;
                g.FillRectangle(&brHpBg, barX - 1.f, barY - 1.f, 6.f, barH + 2.f);
                float fh = barH * hpFrac;
                if (fh > 0.5f) g.FillRectangle(fillBr, barX, barY + (barH - fh), 4.f, fh);
            }
        }

        // Top Label: Name + [Short-Leg]
        float cx = (minX + maxX) * 0.5f;
        if (C.espName) {
            RectF tr(cx - 95.f, minY - 18.f, 190.f, 16.f);
            RectF sr(tr.X + 1.f, tr.Y + 1.f, tr.Width, tr.Height);
            g.DrawString(e.label.c_str(), -1, g_fontXS, sr, &sfCenter, &brShadow);
            g.DrawString(e.label.c_str(), -1, g_fontXS, tr, &sfCenter, e.isShortLeg ? &brShortTag : &brName);
        }

        // Bottom Label: HP Text + Distance
        if (C.espHpText || C.espDist) {
            wchar_t bot[64]{};
            if (C.espHpText && C.espDist)
                swprintf(bot, 64, L"%.0f/%.0f HP  %.0fm", e.hp, e.maxHp, e.distM);
            else if (C.espHpText)
                swprintf(bot, 64, L"%.0f/%.0f HP", e.hp, e.maxHp);
            else
                swprintf(bot, 64, L"%.0fm", e.distM);
            float botY = (C.espHpBar && C.espBox3D) ? (maxY + 12.f) : (maxY + 3.f);
            RectF tr(cx - 95.f, botY, 190.f, 16.f);
            RectF sr(tr.X + 1.f, tr.Y + 1.f, tr.Width, tr.Height);
            g.DrawString(bot, -1, g_fontXS, sr, &sfCenter, &brShadow);
            g.DrawString(bot, -1, g_fontXS, tr, &sfCenter, &brName);
        }
    }
}

// ---- 2. Weapon ESP (Independent! All pickup spots + 9-category Family filter) ----
inline void DrawWeaponESP(Graphics& g, int w, int h, const ue5::CamView& cam) {
    if (!C.espWeapon || !cam.valid) return;
    std::vector<WeaponSpotSnap> snap;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        snap = g_weaponSpotSnap;
    }
    if (snap.empty()) return;

    g.SetSmoothingMode(SmoothingModeHighSpeed);
    SolidBrush brPill(Color(195, 14, 16, 24));
    SolidBrush brShadow(Color(220, 0, 0, 0));
    SolidBrush brWhite(Color(255, 255, 255, 255));
    SolidBrush brWall(RgbColor(C.colWepWall, 255));
    SolidBrush brDrop(RgbColor(C.colWepDrop, 255));
    SolidBrush brCrate(RgbColor(C.colWepCrate, 255));
    SolidBrush brMkt(RgbColor(C.colWepMarket, 255));
    Pen penWall(RgbColor(C.colWepWall, 230), 1.4f);
    Pen penDrop(RgbColor(C.colWepDrop, 230), 1.4f);
    Pen penCrate(RgbColor(C.colWepCrate, 230), 1.4f);
    Pen penMkt(RgbColor(C.colWepMarket, 230), 1.4f);

    StringFormat sfCenter;
    sfCenter.SetAlignment(StringAlignmentCenter);
    sfCenter.SetLineAlignment(StringAlignmentCenter);
    sfCenter.SetFormatFlags(StringFormatFlagsNoWrap);

    for (const auto& s : snap) {
        if (s.distM > C.espWeaponDist) continue;
        if (s.kind == WSK_WALLBUY && !C.espWepWallBuy) continue;
        if (s.kind == WSK_GUNDROP && !C.espWepDrop)    continue;
        if (s.kind == WSK_CRATE   && !C.espWepCrate)   continue;
        if (s.kind == WSK_MARKET  && !C.espWepMarket)  continue;

        // Category filter applies to weapon-bearing spots (WallBuy & GunDrop)
        if ((s.kind == WSK_WALLBUY || s.kind == WSK_GUNDROP) &&
            (s.famIdx >= 0 && s.famIdx < ds_i18n::WF_COUNT) && !C.espWepFam[s.famIdx]) {
            continue;
        }

        float sx = 0.f, sy = 0.f;
        if (!ue5::ProjectW2S(cam, s.pos, sx, sy)) continue;
        if (sx < -80.f || sx > (float)w + 80.f || sy < -40.f || sy > (float)h + 40.f) continue;

        SolidBrush* dotBr = &brWall;
        Pen* rimPen = &penWall;
        if (s.kind == WSK_GUNDROP) { dotBr = &brDrop;  rimPen = &penDrop; }
        else if (s.kind == WSK_CRATE)  { dotBr = &brCrate; rimPen = &penCrate; }
        else if (s.kind == WSK_MARKET) { dotBr = &brMkt;   rimPen = &penMkt; }

        // Diamond marker
        PointF dia[4] = { {sx, sy - 5.f}, {sx + 5.f, sy}, {sx, sy + 5.f}, {sx - 5.f, sy} };
        g.FillPolygon(dotBr, dia, 4);

        // Build concise label
        std::wstring line;
        if (C.espWepShowFam && (s.kind == WSK_WALLBUY || s.kind == WSK_GUNDROP)) {
            line += L"[";
            line += ds_i18n::FamilyLabel(s.famIdx, C.uiLang);
            line += L"] ";
        }
        if (C.espWepShowName) line += s.name;
        if (C.espWepShowPrice && s.price > 0) {
            wchar_t pb[24]; swprintf(pb, 24, L" $%d", s.price);
            line += pb;
        }
        if (C.espWepShowDist) {
            wchar_t db[24]; swprintf(db, 24, L" %.0fm", s.distM);
            line += db;
        }
        if (line.empty()) continue;

        float pw = std::max(72.f, EstTextWidth(line, 7.6f) + 14.f);
        float px = sx - pw * 0.5f, py = sy - 27.f;
        g.FillRectangle(&brPill, px, py, pw, 19.f);
        g.DrawRectangle(rimPen, px, py, pw, 19.f);
        RectF tr(px, py, pw, 19.f);
        g.DrawString(line.c_str(), -1, g_fontXS, RectF(tr.X + 1.f, tr.Y + 1.f, tr.Width, tr.Height), &sfCenter, &brShadow);
        g.DrawString(line.c_str(), -1, g_fontXS, tr, &sfCenter, dotBr);
    }
}

// ---- 3. Prop ESP (Independent! Gunsmith Bench + Hidden Stashes / Loot Caches) ----
inline void DrawPropESP(Graphics& g, int w, int h, const ue5::CamView& cam) {
    if (!C.espProp || !cam.valid) return;
    std::vector<PropSpotSnap> snap;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        snap = g_propSpotSnap;
    }
    if (snap.empty()) return;

    g.SetSmoothingMode(SmoothingModeHighSpeed);
    SolidBrush brPill(Color(195, 14, 16, 24));
    SolidBrush brShadow(Color(220, 0, 0, 0));
    SolidBrush brSmith(RgbColor(C.colPropGunsmith, 255));
    SolidBrush brCache(RgbColor(C.colPropCache, 255));
    SolidBrush brLooted(Color(180, 150, 155, 168));
    SolidBrush brExtra(RgbColor(C.colPropExtra, 255));
    Pen penSmith(RgbColor(C.colPropGunsmith, 235), 1.5f);
    Pen penCache(RgbColor(C.colPropCache, 235), 1.4f);
    Pen penLooted(Color(150, 130, 134, 148), 1.2f);
    Pen penExtra(RgbColor(C.colPropExtra, 235), 1.4f);

    StringFormat sfCenter;
    sfCenter.SetAlignment(StringAlignmentCenter);
    sfCenter.SetLineAlignment(StringAlignmentCenter);
    sfCenter.SetFormatFlags(StringFormatFlagsNoWrap);

    for (const auto& s : snap) {
        if (s.distM > C.espPropDist) continue;
        if (s.kind == PSK_GUNSMITH && !C.espPropGunsmith) continue;
        if (s.kind == PSK_CACHE) {
            if (!C.espPropCache) continue;
            if (C.espPropHideLoot && s.bLooted) continue;
            if (C.espPropWallOnly && !s.bWallCache) continue;
        }
        if (s.kind == PSK_GEN      && !C.espPropGen)      continue;
        if (s.kind == PSK_AIRCRATE && !C.espPropAirCrate) continue;

        float sx = 0.f, sy = 0.f;
        if (!ue5::ProjectW2S(cam, s.pos, sx, sy)) continue;
        if (sx < -80.f || sx > (float)w + 80.f || sy < -40.f || sy > (float)h + 40.f) continue;

        SolidBrush* colBr = &brExtra;
        Pen* rimPen = &penExtra;
        std::wstring label;

        if (s.kind == PSK_GUNSMITH) {
            colBr = &brSmith; rimPen = &penSmith;
            label = T(L"枪匠工作台", L"槍匠工作台", L"Gunsmith");
        } else if (s.kind == PSK_CACHE) {
            colBr = s.bLooted ? &brLooted : &brCache;
            rimPen = s.bLooted ? &penLooted : &penCache;
            label = s.bWallCache
                ? T(L"墙面暗格", L"牆面暗格", L"Wall Stash")
                : T(L"暗格",     L"暗格",     L"Hidden Stash");
            if (s.bLooted) label += T(L" [已开]", L" [已開]", L" [Looted]");
        } else if (s.kind == PSK_GEN) {
            label = T(L"发电机", L"發電機", L"Generator");
        } else {
            label = T(L"空投箱", L"空投箱", L"Air Crate");
        }

        if (C.espPropShowDist) {
            wchar_t db[24]; swprintf(db, 24, L" %.0fm", s.distM);
            label += db;
        }

        // Square marker for Props (visually distinct from Weapon diamonds & Enemy boxes)
        g.FillRectangle(colBr, sx - 4.f, sy - 4.f, 8.f, 8.f);

        float pw = std::max(68.f, EstTextWidth(label, 7.6f) + 14.f);
        float px = sx - pw * 0.5f, py = sy - 27.f;
        g.FillRectangle(&brPill, px, py, pw, 19.f);
        g.DrawRectangle(rimPen, px, py, pw, 19.f);
        RectF tr(px, py, pw, 19.f);
        g.DrawString(label.c_str(), -1, g_fontXS, RectF(tr.X + 1.f, tr.Y + 1.f, tr.Width, tr.Height), &sfCenter, &brShadow);
        g.DrawString(label.c_str(), -1, g_fontXS, tr, &sfCenter, colBr);
    }
}

// ---- Aim & Trajectory Visuals ----
inline void DrawCombatVisuals(Graphics& g, int w, int h) {
    float cx = w * 0.5f, cy = h * 0.5f;
    if (C.aimEnabled) {
        if (C.aimDrawFov) {
            Pen p(Color(165, 198, 178, 255), 1.4f);
            g.DrawEllipse(&p, cx - C.aimFov, cy - C.aimFov, C.aimFov * 2.f, C.aimFov * 2.f);
        }
        if (C.aimDrawLine && g_aimHasLock) {
            Pen p(Color(220, 210, 185, 255), 1.6f);
            g.DrawLine(&p, cx, cy, g_aimLockX, g_aimLockY);
            SolidBrush dot(Color(255, 255, 110, 160));
            g.FillEllipse(&dot, g_aimLockX - 3.5f, g_aimLockY - 3.5f, 7.f, 7.f);
        }
    }
    if (C.btEnabled) {
        if (C.btDrawFov) {
            Pen p(Color(165, 118, 235, 255), 1.4f);
            g.DrawEllipse(&p, cx - C.btFov, cy - C.btFov, C.btFov * 2.f, C.btFov * 2.f);
        }
        if (C.btDrawLine && g_btHasLock) {
            Pen p(Color(220, 118, 235, 255), 1.6f);
            g.DrawLine(&p, cx, cy, g_btLockX, g_btLockY);
            SolidBrush dot(ValueC());
            g.FillEllipse(&dot, g_btLockX - 3.5f, g_btLockY - 3.5f, 7.f, 7.f);
        }
    }
}

} // namespace ds_mod
