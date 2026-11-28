#pragma once
#include <SDL3/SDL.h>
#include <string>

// ============================================================
//  TextRenderer —— 通用画字（engine 层）
//  SDL3 本身不带字体，这里借系统"微软雅黑"（GDI）把字画到纹理上再贴。
//
//  ⚡ v2 重点优化：纹理缓存 + 尺寸缓存
//  旧版每帧每个字都要 CreateFont/CreateDIBSection/建纹理，一屏十几个按钮
//  就是每秒上千次 GDI 调用，帧率会被拖垮。现在同一段字只做一次纹理，
//  颜色用 SDL_SetTextureColorMod 在画的时候染（所以颜色不进缓存键）。
// ============================================================

// 在 (x,y) 画一段 UTF-8 文字；maxWidth>0 时自动折行；alpha 用于淡入淡出
void drawTextAt(SDL_Renderer* renderer, const std::string& text, int x, int y, int fontSize,
                Uint8 r, Uint8 g, Uint8 b, int maxWidth = 0, Uint8 alpha = 255);

// 以 centerX 为水平中心画（按钮/标题居中用，比自己数中文字节靠谱）
void drawTextCentered(SDL_Renderer* renderer, const std::string& text, float centerX, float y,
                      int fontSize, Uint8 r, Uint8 g, Uint8 b, Uint8 alpha = 255);

// 量文字尺寸（带缓存，按钮排版用）
void measureText(const std::string& text, int fontSize, int* outW, int* outH, int maxWidth = 0);

// 引擎关渲染器之前必须清掉缓存里的纹理，否则纹理晚于渲染器销毁会报错
void clearTextCache();
