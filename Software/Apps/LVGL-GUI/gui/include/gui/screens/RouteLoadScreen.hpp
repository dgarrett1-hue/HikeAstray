/**
 ******************************************************************************
 * @file    RouteLoadScreen.hpp
 * @brief   What became of the route just chosen: loading, its length, or why
 *          it can't be used. Success leads back to the main screen by itself.
 ******************************************************************************
 */

#ifndef ROUTE_LOAD_SCREEN_HPP
#define ROUTE_LOAD_SCREEN_HPP

#include <memory>

#include "gui/screens/Screen.hpp"
#include "gui/widgets/Widgets.hpp"

class RouteLoadScreen : public Screen
{
public:
    explicit RouteLoadScreen(Model& model);
    ~RouteLoadScreen() override;

    void onShow() override;
    void onKey(uint8_t code) override;
    void onRouteLoad() override;

protected:
    void build() override;

private:
    static void dismissCb(lv_timer_t* t);

    lv_obj_t*   mHeading = nullptr;
    lv_obj_t*   mIcon    = nullptr;
    lv_obj_t*   mText    = nullptr;
    lv_timer_t* mDismiss = nullptr;
    std::unique_ptr<Widgets::Buttons> mButtons;
    std::unique_ptr<Widgets::Title>   mTitle;
};

#endif // ROUTE_LOAD_SCREEN_HPP
