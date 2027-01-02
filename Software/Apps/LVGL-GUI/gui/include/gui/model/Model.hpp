/**
 ******************************************************************************
 * @file    Model.hpp
 * @brief   GUI-side state of the Hiking app and its link to the service process.
 *
 * Ported from the TouchGFX Hiking app's Model. The service <-> GUI contract
 * (Commands.hpp) is unchanged; what differs is how the model plugs into the
 * toolkit: it registers with SDK::LVGL::Port for lifecycle and custom
 * messages, and screens are plain ModelListeners that own an LVGL screen.
 ******************************************************************************
 */

#ifndef MODEL_HPP
#define MODEL_HPP

#include <cstdint>
#include <ctime>
#include <vector>

#include "SDK/Kernel/Kernel.hpp"
#include "SDK/Variant/VariantConfig.hpp"
#include "SDK/Interfaces/IGuiLifeCycleCallback.hpp"
#include "SDK/Interfaces/ICustomMessageHandler.hpp"
#include "SDK/Utils/Utils.hpp"
#include "SDK/GUI/Config.hpp"
#include "SDK/GUI/Button.hpp"

#include "Commands.hpp"
#include "Settings.hpp"
#include "ActivitySummary.hpp"
#include "Track.hpp"
#include "gui/model/AppMenu.hpp"
#include "gui/model/MapFile.hpp"
#include "gui/model/MapZoom.hpp"

// ---------------------------------------------------------------------------
// App::Config -- application-level constants (timing, frame rate).
// ---------------------------------------------------------------------------
namespace App::Config
{
constexpr uint32_t kFrameRate = SDK::GUI::Config::kFrameRate;

constexpr uint32_t kMenuAnimationMs    = 400;                                    // wheel slide
constexpr uint32_t kScreenTimeoutSteps = SDK::Utils::secToTicks(30, kFrameRate);  // 30 s

// HR thresholds
constexpr uint8_t kHrThresholdsCount = CustomMessage::kHrThresholdsCount;
} // namespace App::Config

// ---------------------------------------------------------------------------
// App::Display -- minimum valid values for on-screen display.
// Below these thresholds the widget shows "---" instead of a number.
// ---------------------------------------------------------------------------
namespace App::Display
{
constexpr float kMinDist = 0.0f;   ///< km or mi  -- negative = no data
constexpr float kMinPace = 30.0f;  ///< sec/km or sec/mi -- below any human hiking pace
constexpr float kMinHR   = 20.0f;  ///< bpm -- below physiological minimum
} // namespace App::Display


class ModelListener;

class Model : public SDK::Interface::IGuiLifeCycleCallback,
              public SDK::Interface::ICustomMessageHandler
{
public:
    Model();

    /// The screen that receives model events. Exactly one is bound at a time.
    void bind(ModelListener* listener) { modelListener = listener; }

    /// Remembered menu / face positions, so a screen reopens where it was left.
    App::MenuNav::Nav& menu() { return mMenu; }

    /// The app's name for screen titles, in upper case: the variant's when
    /// this binary runs as one, else the app's own.
    const char* title() const;

    // Controls
    void handleKeyEvent(uint8_t key);
    void resetIdleTimer();
    void exitApp();

    // Date/Time
    void getTime(uint8_t& h, uint8_t& m, uint8_t& s) const;

    // Power
    uint8_t getBatteryLevel() const;

    // Settings
    bool isUnitsImperial() const;
    bool is12HourFormat() const;
    const uint8_t* getHrThresholds() const;
    uint8_t        getHrThresholdsCount() const;
    const Settings& getSettings() const;
    void saveSettings(const Settings& sett);

    // GPS
    bool hasGpsFix() const;

    // Latest external-HR link status (SDK::Accessory::State); the kernel only
    // sends on change, so screens read this on activate to show the current icon.
    uint8_t getAccessoryState() const;

    // Route
    struct RouteName { char text[Settings::kRouteFileSize]; };
    /// Ask for the files of the Routes folder; onRouteList() says when they are here.
    void requestRouteList();
    bool isRouteListReady() const { return mRouteListReady; }
    const std::vector<RouteName>& getRouteList() const { return mRouteList; }
    /// Choose a file of the Routes folder, or none with "".
    void selectRoute(const char* file);
    RouteLoad getRouteLoad() const { return mRouteLoad; }
    float     getRouteLength() const { return mRouteLength; }   ///< m
    /// Silence the off-route reminders until back on the route.
    void muteRoute(bool mute);
    /// The alert to show, until it is dismissed. An alert that comes while
    /// another pop-up is open waits here for the track faces.
    RouteEvent getRouteAlert() const { return mRouteAlert; }
    void       dismissRouteAlert() { mRouteAlert = RouteEvent::None; }

    // Map
    /// Start or stop the map's updates, as it comes on screen and leaves it.
    void showMap(bool show);
    /// Zoom in by one level (+1) or out (-1); at the last level nothing changes.
    void zoomMap(int levels);
    uint8_t getMapZoom() const { return mMapZoom; }
    const MapView& getMapView() const { return mMapView; }
    /// The chosen route's map file; open from the map's first showing in a hike
    /// to the hike's end, if there is one.
    MapFile& getMapFile() { return mMapFile; }

    // Hold-to-confirm: which action the shared TrackHoldConfirm screen performs.
    enum class HoldConfirmMode { Finish, Discard };
    void setHoldConfirmMode(HoldConfirmMode mode);
    HoldConfirmMode getHoldConfirmMode() const;

    // A lap taken on the pause menu returns there from the lap screen.
    void setLapFromPauseMenu(bool fromPauseMenu);
    bool isLapFromPauseMenu() const;

    // The Service takes one lap per pause; once it has, the pause
    // menu leaves Lap out until the activity resumes.
    bool isPausedLapTaken() const;

    // Track
    /// False if the start could not be sent: nothing started, and Start can
    /// be chosen again. The service may still fail to start the track; it
    /// then says so (ModelListener::onTrackStartFailed()).
    bool trackStart();
    bool isTrackActive() const;
    void trackPause();
    void trackResume();
    bool isTrackPaused() const;
    const Track::Data& getTrackData() const;
    void saveLap();
    void saveTrack();
    void discardTrack();
    bool isTrackSummaryAvailable() const;
    const ActivitySummary& getTrackSummary() const;

    /// The lap a lap pop-up shows, as it stood when the lap ended: a screen
    /// opens on the next frame, by when the track data may have moved on.
    struct LapInfo {
        uint32_t    num      = 0;     ///< Track::Data::lapNum
        float       distance = 0.0f;  ///< m
        std::time_t time     = 0;     ///< s
        uint32_t    steps    = 0;
    };
    const LapInfo& getLap() const { return mLap; }

private:
    // Fields required for GUI <-> Service communication
    ModelListener*       modelListener;
    const SDK::Kernel&   mKernel;
    SDK::Variant::Config mVariant;
    char                 mVariantTitle[16] {};

    // IGuiLifeCycleCallback
    void onStart()   override;
    void onFrame()   override;
    void onResume()  override;
    void onSuspend() override;
    void onStop()    override;

    // ICustomMessageHandler
    bool customMessageHandler(SDK::MessageBase* message) override;

    void decIdleTimer();
    void keepLap();
    static bool isClick(uint8_t key);

    // State
    bool     mIsRunning  = false;
    uint32_t mIdleTimer  = 0;

    App::MenuNav::Nav mMenu {};
    std::tm           mTime {};

    // Settings (mirrored from Service)
    bool mUnitsImperial = false;
    bool mTimeFormat12h = false;
    uint8_t mHrThresholds[App::Config::kHrThresholdsCount] = {};
    uint8_t mHrThresholdsCount = App::Config::kHrThresholdsCount;
    Settings mSettings {};

    // Kernel state
    bool    mGpsFix         = false;
    uint8_t mBatteryLevel   = 0;
    uint8_t mAccessoryState = 0;   // SDK::Accessory::State (0 = UNAVAILABLE)

    // Track
    HoldConfirmMode mHoldConfirmMode  = HoldConfirmMode::Discard;
    bool            mLapFromPauseMenu = false;
    bool            mPausedLapTaken   = false;
    bool            mStartPending     = false;  ///< A start was sent; its state hasn't come
    Track::State    mTrackState       {};
    ActivitySummary mActivitySummary  {};       ///< Copied from the last SUMMARY
    Track::Data     mTrackData        {};
    LapInfo         mLap              {};

    // Route
    std::vector<RouteName> mRouteList;
    bool       mRouteListReady = false;
    RouteLoad  mRouteLoad      = RouteLoad::None;
    float      mRouteLength    = 0.0f;
    RouteEvent mRouteAlert     = RouteEvent::None;

    // Map
    MapView mMapView {};
    MapFile mMapFile;
    uint8_t mMapZoom = MapZoom::kDefault;
};

#endif // MODEL_HPP
