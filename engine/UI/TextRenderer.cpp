#include "TextRenderer.h"

#define WIN32_LEAN_AND_MEAN   // 少引 windows 杂七杂八，避免和 std::byte 打架
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <unordered_map>

using namespace std;

// ============================================================
//  缓存
// ============================================================
namespace {

struct CachedText {
    SDL_Texture* tex = nullptr;
    int w = 0;
    int h = 0;
};

struct TextKey {
    string text;
    int size = 0;
    int maxWidth = 0;
    bool operator==(const TextKey& o) const {
        return size == o.size && maxWidth == o.maxWidth && text == o.text;
    }
};

struct TextKeyHash {
    size_t operator()(const TextKey& k) const {
        size_t h = std::hash<string>{}(k.text);
        h ^= (size_t)k.size * 0x9e3779b97f4a7c15ull;
        h ^= (size_t)k.maxWidth * 0x85ebca6b;
        return h;
    }
};

SDL_Renderer* g_renderer = nullptr;                              // 换渲染器 → 缓存全作废
unordered_map<TextKey, CachedText, TextKeyHash> g_textCache;     // 白字纹理（颜色后面染）
unordered_map<int, HFONT> g_fonts;                               // 字号 → 字体
unordered_map<TextKey, pair<int, int>, TextKeyHash> g_metrics;   // 量过的尺寸

constexpr size_t kMaxCachedTextures = 512;   // 飘字种类可能很多，设个上限防内存涨爆

HFONT fontForSize(int size) {
    auto it = g_fonts.find(size);
    if (it != g_fonts.end()) return it->second;
    HFONT f = CreateFontW(size, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                          ANTIALIASED_QUALITY,      // 灰度抗锯齿：alpha 好抠，不会出现彩边
                          DEFAULT_PITCH, L"微软雅黑");
    g_fonts[size] = f;
    return f;
}

void destroyCache() {
    for (auto& kv : g_textCache) {
        if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
    }
    g_textCache.clear();
    g_metrics.clear();
    for (auto& kv : g_fonts) DeleteObject(kv.second);
    g_fonts.clear();
}

// 词法：把 UTF-8 转 UTF-16（GDI 只吃宽字符）
wstring toWide(const string& utf8) {
    if (utf8.empty()) return L"";
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (wlen <= 1) return L"";
    wstring out((size_t)wlen, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &out[0], wlen);
    out.pop_back();   // 去掉 MultiByteToWideChar 补的结尾 0
    return out;
}

// 真正干活的：白字 + 透明底，像素 alpha = 覆盖率
SDL_Texture* buildTextTexture(SDL_Renderer* renderer, const string& text, int fontSize,
                              int maxWidth, int* outW, int* outH) {
    wstring wtext = toWide(text);
    if (wtext.empty()) return nullptr;

    HDC hdc = CreateCompatibleDC(nullptr);
    if (!hdc) return nullptr;
    HFONT font = fontForSize(fontSize);
    HGDIOBJ oldFont = SelectObject(hdc, font);

    // 1. 量尺寸
    RECT rc = {0, 0, maxWidth, 0};
    DWORD calcFmt = DT_CALCRECT;
    if (maxWidth > 0) calcFmt |= DT_WORDBREAK;
    DrawTextW(hdc, wtext.c_str(), (int)wtext.size(), &rc, calcFmt);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) { w = 1; h = fontSize; }

    // 2. 32 位自上而下的内存位图
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* pixels = nullptr;
    HBITMAP bmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!bmp || !pixels) {
        SelectObject(hdc, oldFont);
        DeleteDC(hdc);
        return nullptr;
    }
    HGDIOBJ oldBmp = SelectObject(hdc, bmp);

    // 3. 用白色写字（颜色留到贴图时染）
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    RECT rc2 = {0, 0, w, h};
    DWORD drawFmt = DT_LEFT | DT_TOP | DT_NOCLIP;
    if (maxWidth > 0) drawFmt |= DT_WORDBREAK;
    DrawTextW(hdc, wtext.c_str(), (int)wtext.size(), &rc2, drawFmt);

    // 4. 白字亮度 = 覆盖率 → 直接当 alpha；RGB 统一染成白色
    int pitch = w * 4;
    for (int y = 0; y < h; ++y) {
        Uint8* row = (Uint8*)pixels + (size_t)y * pitch;
        for (int x = 0; x < w; ++x) {
            Uint8* px = row + x * 4;   // BGRA
            Uint8 coverage = std::max(px[0], std::max(px[1], px[2]));
            px[0] = px[1] = px[2] = 255;
            px[3] = coverage;
        }
    }

    SDL_Surface* surf = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_BGRA32, pixels, pitch);
    SDL_Texture* tex = surf ? SDL_CreateTextureFromSurface(renderer, surf) : nullptr;
    if (tex) {
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_LINEAR);
    }
    if (surf) SDL_DestroySurface(surf);

    SelectObject(hdc, oldFont);
    SelectObject(hdc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(hdc);

    if (tex) { *outW = w; *outH = h; }
    return tex;
}

CachedText* getCached(SDL_Renderer* renderer, const string& text, int fontSize, int maxWidth) {
    if (g_renderer != renderer) {   // 换了渲染器：旧纹理不能再用
        destroyCache();
        g_renderer = renderer;
    }
    if (g_textCache.size() > kMaxCachedTextures) destroyCache();

    TextKey key{text, fontSize, maxWidth};
    auto it = g_textCache.find(key);
    if (it != g_textCache.end()) return &it->second;

    CachedText entry;
    entry.tex = buildTextTexture(renderer, text, fontSize, maxWidth, &entry.w, &entry.h);
    if (!entry.tex) return nullptr;
    auto res = g_textCache.emplace(key, entry);
    return &res.first->second;
}

} // namespace

// ============================================================
//  对外接口
// ============================================================
void drawTextAt(SDL_Renderer* renderer, const string& text, int x, int y, int fontSize,
                Uint8 r, Uint8 g, Uint8 b, int maxWidth, Uint8 alpha) {
    if (!renderer || text.empty() || alpha == 0) return;
    CachedText* c = getCached(renderer, text, fontSize, maxWidth);
    if (!c || !c->tex) return;

    SDL_SetTextureColorMod(c->tex, r, g, b);
    SDL_SetTextureAlphaMod(c->tex, alpha);
    SDL_FRect dst{(float)x, (float)y, (float)c->w, (float)c->h};
    SDL_RenderTexture(renderer, c->tex, nullptr, &dst);
}

void drawTextCentered(SDL_Renderer* renderer, const string& text, float centerX, float y,
                      int fontSize, Uint8 r, Uint8 g, Uint8 b, Uint8 alpha) {
    int w = 0, h = 0;
    measureText(text, fontSize, &w, &h);
    drawTextAt(renderer, text, (int)(centerX - w * 0.5f), (int)y, fontSize, r, g, b, 0, alpha);
}

void measureText(const string& text, int fontSize, int* outW, int* outH, int maxWidth) {
    if (outW) *outW = 0;
    if (outH) *outH = 0;
    if (text.empty()) return;

    TextKey key{text, fontSize, maxWidth};
    auto it = g_metrics.find(key);
    if (it != g_metrics.end()) {
        if (outW) *outW = it->second.first;
        if (outH) *outH = it->second.second;
        return;
    }

    wstring wtext = toWide(text);
    int w = 0, h = 0;
    HDC hdc = CreateCompatibleDC(nullptr);
    if (hdc) {
        HGDIOBJ oldFont = SelectObject(hdc, fontForSize(fontSize));
        RECT rc = {0, 0, maxWidth, 0};
        DWORD fmt = DT_CALCRECT;
        if (maxWidth > 0) fmt |= DT_WORDBREAK;
        DrawTextW(hdc, wtext.c_str(), (int)wtext.size(), &rc, fmt);
        w = rc.right - rc.left;
        h = rc.bottom - rc.top;
        SelectObject(hdc, oldFont);
        DeleteDC(hdc);
    }
    g_metrics[key] = {w, h};
    if (outW) *outW = w;
    if (outH) *outH = h;
}

void clearTextCache() {
    destroyCache();
    g_renderer = nullptr;
}
