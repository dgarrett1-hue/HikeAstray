/**
 ******************************************************************************
 * @file    RouteListScreen.hpp
 * @brief   Choose a route: None, then the GPX files of the Routes folder by
 *          name. With no files it says where to put them.
 ******************************************************************************
 */

#ifndef ROUTE_LIST_SCREEN_HPP
#define ROUTE_LIST_SCREEN_HPP

#include <memory>
#include <vector>

#include "gui/screens/Screen.hpp"
#include "gui/widgets/Widgets.hpp"
#include "gui/widgets/WheelMenu.hpp"

class RouteListScreen : public Screen
{
public:
    explicit RouteListScreen(Model& model);
    ~RouteListScreen() override;

    void onShow() override;
    void onKey(uint8_t code) override;
    /// Idle on a menu screen leaves the app, as on the settings.
    void onIdleTimeout() override { mModel.exitApp(); }
    void onRouteList() override;

protected:
    void build() override;

private:
    /// A file name fitted to the selected and the surrounding slot.
    struct Text {
        char center[112];
        char item[112];
    };

    static void retryCb(lv_timer_t* t);

    std::vector<Text>            mTexts;
    std::vector<WheelMenu::Item> mItems;   ///< None, then the files

    lv_obj_t*   mHint  = nullptr;
    lv_timer_t* mRetry = nullptr;
    size_t      mSeen  = 0;            ///< Files here at the last retry check
    std::unique_ptr<WheelMenu>        mMenu;
    std::unique_ptr<Widgets::Buttons> mButtons;
    std::unique_ptr<Widgets::Title>   mTitle;
};

#endif // ROUTE_LIST_SCREEN_HPP
