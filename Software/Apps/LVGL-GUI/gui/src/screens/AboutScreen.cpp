/**
 ******************************************************************************
 * @file    AboutScreen.cpp
 * @brief   Version and licences (see AboutScreen.hpp).
 ******************************************************************************
 */

#include "gui/screens/AboutScreen.hpp"
#include "gui/screens/ScreenManager.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/AboutText.hpp"

namespace
{
constexpr int32_t kLinesShown  = 6;
constexpr int32_t kLinesScroll = 5;   // one line stays, to read on from
} // namespace

AboutScreen::AboutScreen(Model& model)
    : Screen(model)
{
}

void AboutScreen::build()
{
    const int32_t line = lv_font_get_line_height(Theme::font(Theme::Font::Medium18));
    mView = Theme::container(mRoot, 34, 50, 172, kLinesShown * line);
    lv_obj_add_flag(mView, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(mView, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
    lv_obj_set_scrollbar_mode(mView, LV_SCROLLBAR_MODE_OFF);
    lv_obj_t* text = Theme::label(mView, Theme::Font::Medium18, "", 0, 0, 172);
    lv_label_set_long_mode(text, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_height(text, LV_SIZE_CONTENT);
    lv_obj_set_style_text_line_space(text, 0, 0);
    lv_label_set_text_static(text, Strings::kAbout);   // too long to copy

    mButtons = std::make_unique<Widgets::Buttons>(mRoot);
    mTitle   = std::make_unique<Widgets::Title>(mRoot, "ABOUT");
}

void AboutScreen::onShow()
{
    mModel.resetIdleTimer();
    lv_obj_update_layout(mView);
    updateButtons();
}

void AboutScreen::onKey(uint8_t code)
{
    namespace Btn = SDK::GUI::Button;
    const int32_t step = kLinesScroll * lv_font_get_line_height(Theme::font(Theme::Font::Medium18));
    switch (code) {
        case Btn::L1: lv_obj_scroll_by_bounded(mView, 0, step, LV_ANIM_OFF); break;
        case Btn::L2: lv_obj_scroll_by_bounded(mView, 0, -step, LV_ANIM_OFF); break;
        case Btn::R2: ScreenManager::instance().goTo(ScreenId::MenuSettings); return;
        default: return;
    }
    updateButtons();
}

void AboutScreen::updateButtons()
{
    using B = Widgets::Buttons;
    mButtons->set(lv_obj_get_scroll_top(mView) > 0 ? B::WHITE : B::NONE,
                  lv_obj_get_scroll_bottom(mView) > 0 ? B::WHITE : B::NONE, B::NONE, B::WHITE);
}
