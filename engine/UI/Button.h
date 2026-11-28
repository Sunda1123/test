#pragma once
#include <SDL3/SDL.h>
#include <string>

// ============================================================
//  Button —— engine 层通用按钮（v2）
//  v2：圆角 + 投影 + 描边 + 悬停/按下三态 + 文字真正居中（用 GDI 量宽，不再数字节）
//  对外老接口一个没改，老代码零改动。
// ============================================================
class Button {
private:
    SDL_FRect rect_{0, 0, 0, 0};
    bool hovered_ = false;
    bool clicked_ = false;
    bool enabled_ = true;
    std::string label_;
    int fontSize_ = 18;
    float cornerRadius_ = 7.f;

    SDL_Color normalColor_ = {255, 110, 70, 255};
    SDL_Color hoverColor_ = {255, 140, 100, 255};
    SDL_Color pressColor_ = {200, 80, 60, 255};
    SDL_Color textColor_ = {90, 40, 20, 255};

    // 缓存的文字尺寸（SetLabel 时量一次，Render 每帧就不用再问 GDI）
    int labelW_ = 0;
    int labelH_ = 0;

    void remeasure();

public:
    Button() = default;
    explicit Button(const SDL_FRect& rect) : rect_(rect) {}

    void setRect(const SDL_FRect& r) { rect_ = r; }
    void SetLabel(const std::string& text, int size = 18);

    void SetColors(SDL_Color normal, SDL_Color hover, SDL_Color press) {
        normalColor_ = normal; hoverColor_ = hover; pressColor_ = press;
    }
    void SetTextColor(SDL_Color c) { textColor_ = c; }
    void SetCornerRadius(float r) { cornerRadius_ = r; }
    void SetEnabled(bool on) { enabled_ = on; if (!on) { hovered_ = false; clicked_ = false; } }
    bool IsEnabled() const { return enabled_; }
    bool IsHovered() const { return hovered_; }
    const std::string& GetLabel() const { return label_; }

    const SDL_FRect& GetRect() const { return rect_; }

    // 处理事件，返回是否被点击（只在左键"按下"那一帧返回 true）
    bool HandleEvent(const SDL_Event& e);
    // 画按钮（带投影/描边/三态）
    void Render(SDL_Renderer* r);
};
