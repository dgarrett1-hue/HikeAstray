/**
 ******************************************************************************
 * @file    AboutScreen.hpp
 * @brief   Settings > About: the version and the licence notices.
 *
 * L1 and L2 scroll the text.
 ******************************************************************************
 */

#ifndef ABOUT_SCREEN_HPP
#define ABOUT_SCREEN_HPP

#include <memory>

#include "gui/screens/Screen.hpp"
#include "gui/widgets/Widgets.hpp"

class AboutScreen : public Screen
{
public:
    explicit AboutScreen(Model& model);

    void onShow() override;
    void onKey(uint8_t code) override;
    void onIdleTimeout() override { mModel.exitApp(); }

protected:
    void build() override;

private:
    void updateButtons();

    lv_obj_t* mView = nullptr;   ///< Shows a part of the text
    std::unique_ptr<Widgets::Title>   mTitle;
    std::unique_ptr<Widgets::Buttons> mButtons;
};

#endif // ABOUT_SCREEN_HPP
