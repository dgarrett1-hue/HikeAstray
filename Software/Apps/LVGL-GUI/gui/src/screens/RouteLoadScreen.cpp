/**
 ******************************************************************************
 * @file    RouteLoadScreen.cpp
 * @brief   What became of the route just chosen (see RouteLoadScreen.hpp).
 ******************************************************************************
 */

#include "gui/screens/RouteLoadScreen.hpp"
#include "gui/screens/ScreenManager.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/Assets.hpp"
#include "gui/Format.hpp"

namespace
{
constexpr uint32_t kDismissMs = 2000;

const char* reason(RouteLoad state)
{
    switch (state) {
        case RouteLoad::NotFound:   return "The file is gone";
        case RouteLoad::Incomplete: return "File is damaged\nor not GPX";
        case RouteLoad::NoRoute:    return "No track or route\nin this file";
        case RouteLoad::TooComplex: return "The route is\ntoo long";
        case RouteLoad::NoMemory:   return "Not enough\nmemory";
        default:                    return "Can't read\nthe file";
    }
}
} // namespace

RouteLoadScreen::RouteLoadScreen(Model& model)
    : Screen(model)
{
}

RouteLoadScreen::~RouteLoadScreen()
{
    if (mDismiss) {
        lv_timer_delete(mDismiss);
    }
}

void RouteLoadScreen::build()
{
    mHeading = Theme::label(mRoot, Theme::Font::SemiBold30, "Loading\xE2\x80\xA6", 30, 47, 180);
    mIcon    = Theme::imageTinted(mRoot, &img_circletick_50x50, 95, 95, SDK::GUI::Color::YELLOW_DARK);
    lv_obj_add_flag(mIcon, LV_OBJ_FLAG_HIDDEN);
    mText    = Theme::label(mRoot, Theme::Font::Medium18, "", 30, 156, 180);
    mButtons = std::make_unique<Widgets::Buttons>(mRoot);
    mButtons->set(Widgets::Buttons::NONE, Widgets::Buttons::NONE,
                  Widgets::Buttons::NONE, Widgets::Buttons::WHITE);
    mTitle   = std::make_unique<Widgets::Title>(mRoot, "ROUTE");
}

void RouteLoadScreen::onShow()
{
    mModel.resetIdleTimer();
    onRouteLoad();
}

void RouteLoadScreen::onRouteLoad()
{
    const RouteLoad state = mModel.getRouteLoad();
    if (state == RouteLoad::Loading || state == RouteLoad::None) {
        return;
    }
    const bool ready = state == RouteLoad::Ready;
    lv_label_set_text(mHeading, ready ? "Ready" : "Failed");
    lv_image_set_src(mIcon, ready ? &img_circletick_50x50 : &img_circlecross_50x50);
    lv_obj_remove_flag(mIcon, LV_OBJ_FLAG_HIDDEN);
    if (!ready) {
        lv_label_set_text(mText, reason(state));   // stays until a button is pressed
        return;
    }
    const bool imperial = mModel.isUnitsImperial();
    char buf[16];
    Fmt::distanceTotal(buf, sizeof(buf), Fmt::distUnits(mModel.getRouteLength(), imperial));
    lv_label_set_text_fmt(mText, "%s %s", buf, Fmt::units(imperial));
    if (!mDismiss) {
        mDismiss = lv_timer_create(&RouteLoadScreen::dismissCb, kDismissMs, this);
        lv_timer_set_repeat_count(mDismiss, 1);
    }
}

void RouteLoadScreen::onKey(uint8_t code)
{
    if (code == SDK::GUI::Button::R2) {
        // Back to the list to pick another; a loading route carries on.
        ScreenManager::instance().goTo(mModel.getRouteLoad() > RouteLoad::Ready ? ScreenId::RouteList
                                                                                : ScreenId::Main);
    }
}

void RouteLoadScreen::dismissCb(lv_timer_t* t)
{
    auto* self = static_cast<RouteLoadScreen*>(lv_timer_get_user_data(t));
    self->mDismiss = nullptr;   // one-shot: LVGL deletes the timer after this call
    ScreenManager::instance().goTo(ScreenId::Main);
}
