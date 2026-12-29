/**
 ******************************************************************************
 * @file    TrackActionScreen.hpp
 * @brief   Paused-activity menu: Resume / Mute Route / Lap / Summary /
 *          Save & End / Discard, with a rotating stats panel above and the paused time
 *          below. Lap shows until a lap is taken in the pause, Mute Route (or
 *          Unmute) only off the route.
 *
 * Port of the Hiking app's TrackActionView/Presenter. Entering pauses the
 * track. Save & End and Discard start a hold-to-confirm on R1 press; Resume,
 * Lap and Summary act on a click. R2 takes a lap too, while Lap shows.
 ******************************************************************************
 */

#ifndef TRACK_ACTION_SCREEN_HPP
#define TRACK_ACTION_SCREEN_HPP

#include <memory>

#include "gui/screens/Screen.hpp"
#include "gui/widgets/Widgets.hpp"
#include "gui/widgets/WheelMenu.hpp"

class TrackActionScreen : public Screen
{
public:
    explicit TrackActionScreen(Model& model);

    // Screen
    void onShow() override;
    void onHide() override;
    void onKey(uint8_t code) override;

    // ModelListener
    void onTrackData(const Track::Data& data) override;
    void onLapChanged(uint8_t lapEnd) override;

protected:
    void build() override;

private:
    using Menu = App::MenuNav::TrackView::Action;

    static void carouselCb(void* user, int16_t index);
    void updateCarousel(int16_t index);
    void toggleMute();
    /// The item shown in row @p row.
    uint16_t itemAt(uint16_t row) const { return mRows[row]; }

    WheelMenu::Item mItems[Menu::ID_COUNT] {};
    uint16_t mRows[Menu::ID_COUNT] {};   ///< The items shown, by row
    bool     mLapShown   = true;
    bool     mIsImperial = false;
    float    mAvgPace    = 0.0f;   ///< s/km or s/mi
    float    mDistance   = 0.0f;   ///< km or mi
    float    mAvgHr      = 0.0f;
    float    mElevation  = 0.0f;   ///< m
    uint32_t mSteps      = 0;

    std::unique_ptr<WheelMenu>               mMenu;
    std::unique_ptr<Widgets::Buttons>        mButtons;
    std::unique_ptr<Widgets::PauseIndicator> mPause;
    std::unique_ptr<Widgets::InfoCarousel>   mCarousel;
};

#endif // TRACK_ACTION_SCREEN_HPP
