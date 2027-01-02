/**
 ******************************************************************************
 * @file    Model.cpp
 * @brief   GUI-side state of the Hiking app and its link to the service process.
 ******************************************************************************
 */

#include "gui/model/Model.hpp"
#include "gui/model/ModelListener.hpp"
#include "gui/Strings.hpp"

#include <cctype>
#include <cstring>

#define LOG_MODULE_PRX      "Model"
#define LOG_MODULE_LEVEL    LOG_LEVEL_INFO
#include "SDK/UnaLogger/Logger.h"

#include "SDK/Kernel/KernelProviderGUI.hpp"
#include "SDK/Messages/MessageGuard.hpp"
#include "SDK/Port/LVGL/LvglPort.hpp"

Model::Model()
    : modelListener(nullptr)
    , mKernel(SDK::KernelProviderGUI::GetInstance().getKernel())
    , mVariant(mKernel)
    , mMapFile(mKernel)
{
    SDK::LVGL::Port::GetInstance().setAppLifeCycleCallback(this);
    SDK::LVGL::Port::GetInstance().setCustomMessageHandler(this);

    memcpy(mHrThresholds, CustomMessage::kHrThresholdsDefault, sizeof(mHrThresholds));

    // Screen titles show the variant's name in upper case.
    if (mVariant.isVariant()) {
        const char* name = mVariant.name("");
        size_t i = 0;
        for (; name[i] != '\0' && i < sizeof(mVariantTitle) - 1; ++i) {
            mVariantTitle[i] = static_cast<char>(toupper(static_cast<unsigned char>(name[i])));
        }
        mVariantTitle[i] = '\0';
    }
}

const char* Model::title() const
{
    return mVariantTitle[0] != '\0' ? mVariantTitle : Strings::kAppNameUc;
}

// Controls
void Model::handleKeyEvent(uint8_t key)
{
    LOG_DEBUG("key = %c\n", static_cast<char>(key));
    if (isClick(key)) {
        resetIdleTimer();
    }
}

void Model::resetIdleTimer()
{
    mIdleTimer = App::Config::kScreenTimeoutSteps;
}

void Model::exitApp()
{
    LOG_INFO("Manually exiting the application\n");
    SDK::LVGL::Port::GetInstance().setAppLifeCycleCallback(nullptr);
    SDK::LVGL::Port::GetInstance().setCustomMessageHandler(nullptr);
    mKernel.sys.exit();
}

// Date/Time
void Model::getTime(uint8_t& h, uint8_t& m, uint8_t& s) const
{
    h = static_cast<uint8_t>(mTime.tm_hour);
    m = static_cast<uint8_t>(mTime.tm_min);
    s = static_cast<uint8_t>(mTime.tm_sec);
}

// Power
uint8_t Model::getBatteryLevel() const
{
    return mBatteryLevel;
}

// Settings
bool Model::isUnitsImperial() const
{
    return mUnitsImperial;
}

bool Model::is12HourFormat() const
{
    return mTimeFormat12h;
}

const uint8_t* Model::getHrThresholds() const
{
    return mHrThresholds;
}

uint8_t Model::getHrThresholdsCount() const
{
    return mHrThresholdsCount;
}

const Settings& Model::getSettings() const
{
    return mSettings;
}

void Model::saveSettings(const Settings& sett)
{
    mSettings = sett;
    SDK::send_msg<CustomMessage::SettingsSave>(mKernel, mSettings);
}

// GPS
bool Model::hasGpsFix() const
{
    return mGpsFix;
}

uint8_t Model::getAccessoryState() const
{
    return mAccessoryState;
}

// Route
void Model::requestRouteList()
{
    mRouteList.clear();
    mRouteListReady = false;
    SDK::send_msg<CustomMessage::RouteListRequest>(mKernel, static_cast<uint16_t>(0));
}

void Model::selectRoute(const char* file)
{
    // file may be the settings' own name, when a route is loaded again.
    char name[sizeof(mSettings.routeFile)] {};
    strncpy(name, file, sizeof(name) - 1);
    memcpy(mSettings.routeFile, name, sizeof(name));
    mRouteLoad = name[0] != '\0' ? RouteLoad::Loading : RouteLoad::None;
    SDK::send_msg<CustomMessage::RouteSelect>(mKernel, name);
}

void Model::muteRoute(bool mute)
{
    mTrackData.routeMuted = mute;   // until the service's next data confirms it
    SDK::send_msg<CustomMessage::RouteMute>(mKernel, mute);
}

// Map
void Model::showMap(bool show)
{
    if (show) {
        mMapFile.open(mSettings.routeFile);
    }
    SDK::send_msg<CustomMessage::MapRequest>(mKernel, show ? MapZoom::kLevels[mMapZoom].radiusM : 0.0f);
}

void Model::zoomMap(int levels)
{
    const int zoom = mMapZoom - levels;   // the levels go from near to far
    if (zoom >= 0 && zoom < MapZoom::kCount) {
        mMapZoom = static_cast<uint8_t>(zoom);
        showMap(true);
    }
}

// Track
void Model::setHoldConfirmMode(HoldConfirmMode mode)
{
    mHoldConfirmMode = mode;
}

Model::HoldConfirmMode Model::getHoldConfirmMode() const
{
    return mHoldConfirmMode;
}

void Model::setLapFromPauseMenu(bool fromPauseMenu)
{
    mLapFromPauseMenu = fromPauseMenu;
}

bool Model::isLapFromPauseMenu() const
{
    return mLapFromPauseMenu;
}

bool Model::isPausedLapTaken() const
{
    return mPausedLapTaken;
}

bool Model::trackStart()
{
    // A screen switch waits for the next frame, so Start can be pressed again
    // before it. A second TrackStart would open a new activity over the first.
    if (mStartPending || isTrackActive()) {
        return true;
    }
    if (!SDK::send_msg<CustomMessage::TrackStart>(mKernel)) {
        LOG_ERROR("Can't send TrackStart\n");
        return false;
    }
    mStartPending = true;   // until the service reports the track's state
    mRouteAlert   = RouteEvent::None;
    mMapView.valid = false;
    mMapFile.close();   // the files may have changed since the last hike
    return true;
}

bool Model::isTrackActive() const
{
    return mTrackState != Track::State::INACTIVE;
}

void Model::trackPause()
{
    SDK::send_msg<CustomMessage::TrackPause>(mKernel);
}

void Model::trackResume()
{
    SDK::send_msg<CustomMessage::TrackResume>(mKernel);
}

bool Model::isTrackPaused() const
{
    return mTrackState == Track::State::PAUSED;
}

const Track::Data& Model::getTrackData() const
{
    return mTrackData;
}

void Model::saveLap()
{
    // The track faces open the lap screen now, before LAP_END comes back.
    keepLap();
    SDK::send_msg<CustomMessage::ManualLap>(mKernel);
}

void Model::saveTrack()
{
    mMapFile.close();
    SDK::send_msg<CustomMessage::TrackStop>(mKernel, false);
}

void Model::discardTrack()
{
    mMapFile.close();
    SDK::send_msg<CustomMessage::TrackStop>(mKernel, true);
}

bool Model::isTrackSummaryAvailable() const
{
    return mActivitySummary.time != 0;
}

const ActivitySummary& Model::getTrackSummary() const
{
    return mActivitySummary;
}

void Model::keepLap()
{
    // The track data still holds the lap that is ending.
    mLap.num      = mTrackData.lapNum;
    mLap.distance = mTrackData.lapDistance;
    mLap.time     = mTrackData.lapTime;
    mLap.steps    = mTrackData.lapSteps;
}

// Private
void Model::decIdleTimer()
{
    if (mIdleTimer > 0) {
        if (--mIdleTimer == 0 && modelListener) {
            modelListener->onIdleTimeout();
        }
    }
}

bool Model::isClick(uint8_t key)
{
    return key == SDK::GUI::Button::L1 ||
           key == SDK::GUI::Button::L2 ||
           key == SDK::GUI::Button::R1 ||
           key == SDK::GUI::Button::R2;
}

// IGuiLifeCycleCallback
void Model::onStart()
{
    LOG_INFO("Started\n");
}

void Model::onFrame()
{
    if (mIsRunning) {
        decIdleTimer();
    }
}

void Model::onResume()
{
    mIsRunning = true;
    resetIdleTimer();
}

void Model::onSuspend()
{
    mIsRunning = false;
    if (modelListener) {
        modelListener->onSuspend();
    }
}

void Model::onStop()
{
    LOG_INFO("Force exit from the application\n");
}

// ICustomMessageHandler
bool Model::customMessageHandler(SDK::MessageBase* message)
{
    // State is always updated; with no screen bound the notifications go to a
    // listener that ignores them.
    static ModelListener sNullListener;
    ModelListener* modelListener = this->modelListener ? this->modelListener : &sNullListener;

    switch (message->getType()) {
        case CustomMessage::SETTINGS_UPDATE: {
            LOG_DEBUG("SETTINGS_UPDATE\n");
            auto* msg          = static_cast<CustomMessage::SettingsUpd*>(message);
            mSettings          = msg->settings;
            mUnitsImperial     = msg->unitsImperial;
            mTimeFormat12h     = msg->timeFormat12h;
            memcpy(mHrThresholds, msg->hrThresholds, sizeof(mHrThresholds));
            mHrThresholdsCount = msg->hrThresholdsCount;
            modelListener->onSettings(mSettings);
        } break;

        case CustomMessage::LOCAL_TIME: {
            auto* msg = static_cast<CustomMessage::Time*>(message);
            std::tm newTime = msg->localTime;

            const bool dateChanged = newTime.tm_year  != mTime.tm_year  ||
                                     newTime.tm_mon   != mTime.tm_mon   ||
                                     newTime.tm_mday  != mTime.tm_mday;
            const bool timeChanged = newTime.tm_hour  != mTime.tm_hour  ||
                                     newTime.tm_min   != mTime.tm_min   ||
                                     newTime.tm_sec   != mTime.tm_sec;
            mTime = newTime;

            if (dateChanged) {
                modelListener->onDate(static_cast<uint16_t>(mTime.tm_year + 1900),
                                      static_cast<uint8_t>(mTime.tm_mon + 1),
                                      static_cast<uint8_t>(mTime.tm_mday),
                                      static_cast<uint8_t>(mTime.tm_wday));
            }
            if (timeChanged) {
                modelListener->onTime(static_cast<uint8_t>(mTime.tm_hour),
                                      static_cast<uint8_t>(mTime.tm_min),
                                      static_cast<uint8_t>(mTime.tm_sec));
            }
        } break;

        case CustomMessage::BATTERY: {
            auto* msg = static_cast<CustomMessage::Battery*>(message);
            if (mBatteryLevel != msg->level) {
                mBatteryLevel = msg->level;
                modelListener->onBatteryLevel(mBatteryLevel);
            }
        } break;

        case CustomMessage::GPS_FIX: {
            auto* msg = static_cast<CustomMessage::GpsFix*>(message);
            if (mGpsFix != msg->state) {
                mGpsFix = msg->state;
                modelListener->onGpsFix(mGpsFix);
            }
        } break;

        case CustomMessage::TRACK_STATE_UPDATE: {
            mStartPending = false;
            auto* msg = static_cast<CustomMessage::TrackStateUpd*>(message);
            if (mTrackState != msg->state) {
                mTrackState = msg->state;
                if (mTrackState != Track::State::PAUSED) {
                    mPausedLapTaken = false;
                }
                modelListener->onTrackState(mTrackState);
            }
        } break;

        case CustomMessage::TRACK_DATA_UPDATE: {
            auto* msg  = static_cast<CustomMessage::TrackDataUpd*>(message);
            mTrackData = msg->data;
            modelListener->onTrackData(mTrackData);
        } break;

        case CustomMessage::LAP_END: {
            auto* msg = static_cast<CustomMessage::LapEnded*>(message);
            if (mTrackState == Track::State::PAUSED) {
                mPausedLapTaken = true;
            }
            // The service sends the next lap's data only after this message.
            keepLap();
            modelListener->onLapChanged(static_cast<uint8_t>(msg->lapNum));
        } break;

        case CustomMessage::SUMMARY: {
            auto* msg = static_cast<CustomMessage::Summary*>(message);
            if (msg->summary) {
                // A copy: the message only lends the service's summary.
                mActivitySummary = *msg->summary;
                modelListener->onActivitySummary(mActivitySummary);
            }
        } break;

        case CustomMessage::SETTINGS_SAVE_FAILED: {
            LOG_ERROR("Settings not saved\n");
            // Not during a track, nor while one is starting: the notice
            // leads to the main screen.
            if (mTrackState == Track::State::INACTIVE && !mStartPending) {
                modelListener->onSettingsSaveFailed();
            }
        } break;

        case CustomMessage::TRACK_START_FAILED: {
            LOG_ERROR("Track not started\n");
            mStartPending = false;
            modelListener->onTrackStartFailed();
        } break;

        case CustomMessage::TRACK_SAVE_RESULT: {
            auto* msg = static_cast<CustomMessage::TrackSaveResult*>(message);
            modelListener->onTrackSaveResult(msg->result);
        } break;

        case CustomMessage::ROUTE_LIST_ITEM: {
            auto* msg = static_cast<CustomMessage::RouteListItem*>(message);
            if (mRouteListReady || msg->index != mRouteList.size()) {
                break;   // the answer to a request made anew since
            }
            if (msg->count > 0) {
                RouteName name;
                memcpy(name.text, msg->name, sizeof(name.text));
                mRouteList.push_back(name);
            }
            if (mRouteList.size() < msg->count) {
                SDK::send_msg<CustomMessage::RouteListRequest>(mKernel, static_cast<uint16_t>(mRouteList.size()));
            } else {
                mRouteListReady = true;
                modelListener->onRouteList();
            }
        } break;

        case CustomMessage::ROUTE_STATUS: {
            auto* msg    = static_cast<CustomMessage::RouteStatusUpd*>(message);
            mRouteLoad   = msg->state;
            mRouteLength = msg->lengthM;
            modelListener->onRouteLoad();
        } break;

        case CustomMessage::ROUTE_ALERT: {
            auto* msg = static_cast<CustomMessage::RouteAlert*>(message);
            mRouteAlert              = msg->event;
            mTrackData.routeDistance = msg->distanceM;
            mTrackData.routePosition = msg->event == RouteEvent::OffRoute ? RoutePosition::OffRoute
                                                                          : RoutePosition::OnRoute;
            modelListener->onRouteAlert();
        } break;

        case CustomMessage::MAP_UPDATE: {
            auto* msg = static_cast<CustomMessage::MapUpdate*>(message);
            if (msg->view) {
                // A copy: the message only lends the service's view.
                mMapView = *msg->view;
                modelListener->onMapView();
            }
        } break;

        case CustomMessage::ACCESSORY_STATUS: {
            auto* msg = static_cast<CustomMessage::AccessoryStatusUpd*>(message);
            if (mAccessoryState != msg->state) {
                mAccessoryState = msg->state;
                modelListener->onAccessoryStatus(msg->state, msg->name);
            }
        } break;

        default:
            break;
    }
    return true;
}
