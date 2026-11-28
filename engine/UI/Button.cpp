#include "Button.h"
#include "TextRenderer.h"
#include "../render/Shape.h"

void Button::remeasure() {
    measureText(label_, fontSize_, &labelW_, &labelH_);
}

void Button::SetLabel(const std::string& text, int size) {
    label_ = text;
    fontSize_ = size;
    remeasure();
}

bool Button::HandleEvent(const SDL_Event& e) {
    if (!enabled_) return false;

    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) {
        SDL_FPoint pt{e.button.x, e.button.y};
        if (SDL_PointInRectFloat(&pt, &rect_)) {
            clicked_ = true;
            return true;
        }
    }
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        clicked_ = false;
    }
    if (e.type == SDL_EVENT_MOUSE_MOTION) {
        SDL_FPoint pt{e.motion.x, e.motion.y};
        hovered_ = SDL_PointInRectFloat(&pt, &rect_);
    }
    return false;
}

void Button::Render(SDL_Renderer* r) {
    const bool active = enabled_;
    SDL_Color body = active
        ? (clicked_ ? pressColor_ : (hovered_ ? hoverColor_ : normalColor_))
        : SDL_Color{52, 57, 70, 255};

    // 1. 投影：往下偏 3 像素，营造"浮起来"的层次
    shape::fillRoundRect(r, rect_.x + 2, rect_.y + 3, rect_.w, rect_.h, cornerRadius_,
                         SDL_Color{0, 0, 0, 90});

    // 2. 悬停光晕（比按钮大一圈的透明描边）
    if (active && hovered_) {
        shape::roundRectOutline(r, rect_.x - 2, rect_.y - 2, rect_.w + 4, rect_.h + 4,
                                cornerRadius_ + 2, shape::withAlpha(hoverColor_, 130), 2.f);
    }

    // 3. 主体 + 顶部高光（上亮下暗，看起来是凸的）
    shape::fillRoundRect(r, rect_.x, rect_.y, rect_.w, rect_.h, cornerRadius_, body);
    shape::fillRoundRect(r, rect_.x + 2, rect_.y + 2, rect_.w - 4, rect_.h * 0.42f,
                         cornerRadius_ * 0.7f,
                         SDL_Color{255, 255, 255, (Uint8)(active ? 26 : 10)});

    // 4. 描边
    shape::roundRectOutline(r, rect_.x, rect_.y, rect_.w, rect_.h, cornerRadius_,
                            shape::shade(body, active ? 0.25f : 0.05f), 1.f);

    // 5. 文字：按实测尺寸居中（中英混排也不会歪）
    if (!label_.empty()) {
        int tx = (int)(rect_.x + (rect_.w - labelW_) * 0.5f);
        int ty = (int)(rect_.y + (rect_.h - labelH_) * 0.5f);
        SDL_Color tc = active ? textColor_ : SDL_Color{205, 210, 222, 255};
        drawTextAt(r, label_, tx, ty, fontSize_, tc.r, tc.g, tc.b);
    }
}
