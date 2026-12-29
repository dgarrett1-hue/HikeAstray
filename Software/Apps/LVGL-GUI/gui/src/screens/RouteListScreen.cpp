/**
 ******************************************************************************
 * @file    RouteListScreen.cpp
 * @brief   Choose a route (see RouteListScreen.hpp).
 ******************************************************************************
 */

#include "gui/screens/RouteListScreen.hpp"
#include "gui/screens/ScreenManager.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/Assets.hpp"
#include "gui/Format.hpp"

#include <cstring>

namespace
{
constexpr uint32_t kRetryMs     = 2000;
constexpr int32_t  kCenterTextW = 180;   ///< Clear of the scroll arc and the lens's ends
constexpr int32_t  kItemTextW   = 140;   ///< The glass is narrower down there
} // namespace

RouteListScreen::RouteListScreen(Model& model)
    : Screen(model)
{
}

RouteListScreen::~RouteListScreen()
{
    if (mRetry) {
        lv_timer_delete(mRetry);
    }
}

void RouteListScreen::build()
{
    mHint    = Theme::label(mRoot, Theme::Font::Medium18, "Loading\xE2\x80\xA6", 30, 80, 180);
    mButtons = std::make_unique<Widgets::Buttons>(mRoot);
    mButtons->set(Widgets::Buttons::NONE, Widgets::Buttons::NONE,
                  Widgets::Buttons::NONE, Widgets::Buttons::WHITE);
    mTitle   = std::make_unique<Widgets::Title>(mRoot, "ROUTE");
}

void RouteListScreen::onShow()
{
    mModel.resetIdleTimer();
    mModel.requestRouteList();
    // A message can get lost when the pool is full: ask again.
    mRetry = lv_timer_create(&RouteListScreen::retryCb, kRetryMs, this);
}

void RouteListScreen::retryCb(lv_timer_t* t)
{
    auto* self = static_cast<RouteListScreen*>(lv_timer_get_user_data(t));
    const size_t seen = self->mModel.getRouteList().size();
    if (!self->mModel.isRouteListReady() && seen == self->mSeen) {
        self->mModel.requestRouteList();
    }
    self->mSeen = self->mModel.getRouteList().size();
}

void RouteListScreen::onRouteList()
{
    if (mMenu) {
        return;
    }
    const auto& files = mModel.getRouteList();
    if (files.empty()) {
        // R1 has nothing to offer, unless a route whose file is gone is to be dropped.
        lv_label_set_text(mHint, "No routes yet.\nCopy .gpx files to\nthis app's Routes\nfolder over USB.");
        if (mModel.getSettings().routeFile[0] != '\0') {
            mModel.selectRoute("");
        }
        return;
    }
    Theme::setHidden(mHint, true);

    mTexts.resize(files.size());
    mItems.resize(files.size() + 1);
    mItems[0] = { WheelMenu::Item::Style::Simple, "None" };
    uint16_t selected = 0;
    for (size_t i = 0; i < files.size(); ++i) {
        const char* file = files[i].text;
        Text& text = mTexts[i];
        Fmt::routeName(text.center, sizeof(text.center), file, &poppins_semibold_20, kCenterTextW, 2);
        Fmt::routeName(text.item, sizeof(text.item), file, &poppins_medium_18, kItemTextW, 1);
        mItems[i + 1] = { WheelMenu::Item::Style::Simple, text.center, text.item, &poppins_semibold_20 };
        if (strcmp(file, mModel.getSettings().routeFile) == 0) {
            selected = static_cast<uint16_t>(i + 1);
        }
    }
    mMenu = std::make_unique<WheelMenu>(mRoot, mItems.data(), static_cast<uint16_t>(mItems.size()));
    mMenu->select(selected);
    mButtons->setR1(Widgets::Buttons::AMBER);
}

void RouteListScreen::onKey(uint8_t code)
{
    namespace Btn = SDK::GUI::Button;
    if (code == Btn::R2) {
        ScreenManager::instance().goTo(ScreenId::Main);
        return;
    }
    if (!mMenu) {
        return;
    }
    switch (code) {
        case Btn::L1: mMenu->prev(); break;
        case Btn::L2: mMenu->next(); break;
        case Btn::R1: {
            const uint16_t row = mMenu->selected();
            mModel.selectRoute(row == 0 ? "" : mModel.getRouteList()[row - 1].text);
            ScreenManager::instance().goTo(row == 0 ? ScreenId::Main : ScreenId::RouteLoad);
        } break;
        default: break;
    }
}
