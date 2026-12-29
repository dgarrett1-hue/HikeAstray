/**
 ******************************************************************************
 * @file    ScreenManager.hpp
 * @brief   Owns the active screen and switches between them.
 *
 * The LVGL counterpart of the TouchGFX FrontendApplication's goto*Screen()
 * calls. A switch is requested with goTo() and performed on the next
 * lv_timer_handler() pass, never inside the event or message callback that
 * asked for it, so the requesting screen is not deleted under its own feet.
 * Screens are built on entry and destroyed on exit, as TouchGFX views are.
 *
 * Every switch runs from one LVGL timer made at start-up, while the pool is
 * empty. Resuming it needs no memory, so a switch can't be refused when the
 * pool is full.
 ******************************************************************************
 */

#ifndef SCREEN_MANAGER_HPP
#define SCREEN_MANAGER_HPP

#include <cstdint>

typedef struct _lv_timer_t lv_timer_t;

class Model;
class Screen;

enum class ScreenId : uint8_t {
    Main,
    // Settings
    MenuSettings,
    MenuAlerts,
    MenuAlertDistance,
    MenuAlertTime,
    MenuAlertDistanceSaved,
    MenuAlertTimeSaved,
    MenuOffRoute,
    MenuOffRouteSaved,
    About,
    // Route
    RouteList,
    RouteLoad,
    // Activity
    TrackStartConfirm,
    Track,
    TrackAction,
    TrackHoldConfirm,
    TrackLap,
    TrackSaved,
    TrackDiscarded,
    TrackStartFailed,
    SettingsNotSaved,
    TrackSummary,
};

class ScreenManager
{
public:
    static ScreenManager& instance();

    /// Bind the model and show the first screen.
    void start(Model& model, ScreenId first);

    /// Request a switch; performed on the next frame. False only if start()
    /// had no room for the switch timer and LVGL has no room to schedule this
    /// switch either; the next goTo() then tries again.
    bool goTo(ScreenId id);

private:
    ScreenManager() = default;

    static void asyncCb(void* user);
    static void switchTimerCb(lv_timer_t* timer);
    void switchNow(ScreenId id);
    Screen* create(ScreenId id);

    Model*   mModel   = nullptr;
    Screen*  mCurrent = nullptr;
    ScreenId mPending = ScreenId::Main;
    bool     mPendingSet = false;
    lv_timer_t* mSwitchTimer = nullptr;  ///< Runs each switch; paused between them
};

#endif // SCREEN_MANAGER_HPP
