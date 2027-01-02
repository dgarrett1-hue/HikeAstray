/**
 ******************************************************************************
 * @file    TrackScreen.cpp
 * @brief   The live activity screen (see TrackScreen.hpp).
 ******************************************************************************
 */

#include "gui/screens/TrackScreen.hpp"
#include "gui/screens/ScreenManager.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/Assets.hpp"
#include "gui/Format.hpp"
#include "gui/Strings.hpp"

#include <cstring>

#include "SDK/Utils/ClockTime.hpp"

using namespace SDK::GUI;
using F = Theme::Font;

namespace
{
// Status face clock geometry (TrackFaceStatus.hpp).
constexpr int32_t kTimeY       = 63;
constexpr int32_t kMeridiemY   = 105;
constexpr int32_t kMeridiemGap = 5;

// Where heights have their units, unless the number is long.
constexpr int32_t kOverviewElevUnitsX = 165;
constexpr int32_t kLapAscentUnitsX    = 163;
constexpr int32_t kElevationUnitsX    = 160;
} // namespace

TrackScreen::TrackScreen(Model& model)
    : Screen(model)
{
}

void TrackScreen::build()
{
    buildFaceMap();   // it fills the screen: everything else goes on top
    mIndicatorBox = Theme::container(mRoot, 0, 0, 240, 240);
    mIndicator = std::make_unique<Widgets::ScrollIndicator>(mIndicatorBox, Widgets::ScrollIndicator::kSmall);
    mIndicator->setCount(FaceId::ID_COUNT);
    mButtons = std::make_unique<Widgets::Buttons>(mRoot);
    mButtons->set(Widgets::Buttons::NONE, Widgets::Buttons::NONE,
                  Widgets::Buttons::NONE, Widgets::Buttons::AMBER);

    buildFaceStatus();
    buildFaceElevation();
    buildFaceOverview();
    buildFaceTotal();
}

void TrackScreen::buildFaceTotal()
{
    lv_obj_t* f = mFaces[FaceId::ID_TRACK1] = Theme::container(mRoot, 0, 0, 240, 240);
    Theme::label(f, F::Italic18, "Steps", 0, 10, 240);
    mStepsValue = Theme::label(f, F::SemiBold40, "0", 40, 29, 160);
    Theme::hline(f, 35, 79, 170);
    Theme::label(f, F::Italic18, "Distance", 80, 88, 80);
    mDistanceValue = Theme::label(f, F::SemiBold35, Strings::kNoValue, 53, 111, 134);
    mDistanceUnits = Theme::label(f, F::Regular18, Strings::kKm, 178, 129, 45, LV_TEXT_ALIGN_LEFT);
    Theme::hline(f, 35, 159, 170);
    mTimerValue = Theme::label(f, F::SemiBold35, "0:00:00", 35, 162, 170);
    Theme::label(f, F::Italic18, "Timer", 90, 204, 60);
}

void TrackScreen::buildFaceOverview()
{
    lv_obj_t* f = mFaces[FaceId::ID_TRACK2] = Theme::container(mRoot, 0, 0, 240, 240);
    mHrZone  = std::make_unique<Widgets::HeartRateZone>(f, 15, 0);
    mHrValue = Theme::label(f, F::SemiBold40, Strings::kNoValue, 75, 29, 90);
    Theme::label(f, F::Regular18, "HR", 160, 50, 45, LV_TEXT_ALIGN_LEFT);
    Theme::hline(f, 35, 79, 170);
    Theme::label(f, F::Italic18, "Avg. Pace", 70, 88, 103);
    mAvgPaceValue = Theme::label(f, F::SemiBold35, Strings::kNoValue, 51, 111, 140);
    Theme::hline(f, 35, 159, 170);
    mOverviewElev      = Theme::label(f, F::SemiBold35, "0", 70, 165, 100);
    mOverviewElevUnits = Theme::label(f, F::Regular18, Strings::kM, kOverviewElevUnitsX, 183, 49, LV_TEXT_ALIGN_LEFT);
    Theme::label(f, F::Italic18, "Elevation", 75, 204, 91);
}

void TrackScreen::buildFaceElevation()
{
    lv_obj_t* f = mFaces[FaceId::ID_TRACK3] = Theme::container(mRoot, 0, 0, 240, 240);
    Theme::label(f, F::Italic18, "Lap Ascent", 60, 10, 120);
    mLapAscentValue = Theme::label(f, F::SemiBold40, "0", 70, 29, 100);
    mLapAscentUnits = Theme::label(f, F::Regular18, Strings::kM, kLapAscentUnitsX, 52, 45, LV_TEXT_ALIGN_LEFT);
    Theme::hline(f, 35, 79, 170);
    Theme::label(f, F::Italic18, "Total Ascent", 60, 88, 120);
    mTotalAscentValue = Theme::label(f, F::SemiBold35, "0", 70, 111, 100);
    mTotalAscentUnits = Theme::label(f, F::Regular18, Strings::kM, kElevationUnitsX, 128, 45, LV_TEXT_ALIGN_LEFT);
    Theme::hline(f, 35, 159, 170);
    mElevationValue = Theme::label(f, F::SemiBold35, "0", 70, 162, 100);
    mElevationUnits = Theme::label(f, F::Regular18, Strings::kM, kElevationUnitsX, 180, 45, LV_TEXT_ALIGN_LEFT);
    Theme::label(f, F::Italic18, "Elevation", 70, 204, 100);
}

void TrackScreen::buildFaceStatus()
{
    lv_obj_t* f = mFaces[FaceId::ID_TRACK4] = Theme::container(mRoot, 0, 0, 240, 240);
    mSensorRow = std::make_unique<Widgets::SensorStatusRow>(f, 0, 20, 240, 24);
    Theme::hline(f, 35, 62, 170);
    // Digits and AM/PM are sized to their text and centred as a group in setTime().
    mDayTime = Theme::label(f, F::SemiBold60, "--:--", 0, kTimeY, LV_SIZE_CONTENT, LV_TEXT_ALIGN_LEFT);
    mMeridiem = Theme::label(f, F::Medium18, "AM", 0, kMeridiemY, LV_SIZE_CONTENT, LV_TEXT_ALIGN_LEFT);
    lv_obj_add_flag(mMeridiem, LV_OBJ_FLAG_HIDDEN);
    Theme::hline(f, 35, 136, 170);
    mBattery = std::make_unique<Widgets::Battery>(f, 76, 153);
    mPercent = Theme::label(f, F::Medium25, "0%", 42, 187, 157);
}

namespace
{
/// A key hint readable on any map: white text on a black pill.
lv_obj_t* mapHint(lv_obj_t* parent, F font, const char* text, int32_t x, int32_t y, int32_t w, int32_t h)
{
    lv_obj_t* pill = Theme::box(parent, x, y, w, h, Color::BLACK, h / 2);
    lv_obj_t* text_ = Theme::label(pill, font, text, 0, 0, LV_SIZE_CONTENT);
    lv_obj_center(text_);
    return pill;
}
} // namespace

void TrackScreen::buildFaceMap()
{
    lv_obj_t* f = mFaces[FaceId::ID_MAP] = Theme::container(mRoot, 0, 0, 240, 240);
    mMap = std::make_unique<Widgets::RouteMap>(f, mModel.getMapFile());
    mMapWaiting = mapHint(f, F::Medium18, "Waiting for GPS", 40, 104, 160, 32);
    mZoomIn     = mapHint(f, F::SemiBold25, "+", 27, 52, 34, 34);
    mZoomOut    = mapHint(f, F::SemiBold25, "-", 27, 154, 34, 34);
    mZoomHint   = mapHint(f, F::Medium18, "Zoom", 142, 158, 64, 26);
    mMuteHint   = mapHint(f, F::Medium18, "Mute", 142, 56, 64, 26);

    // The top fifth of the screen
    mOffRoute = Theme::box(f, 0, 0, 240, 48, Color::BLACK, 0);
    mOffRouteDistance = Theme::label(mOffRoute, F::SemiBold20, "", 70, 2, 100);
    Theme::label(mOffRoute, F::SemiBold25, "Off route", 40, 19, 160, LV_TEXT_ALIGN_CENTER, Color::RED);
}

void TrackScreen::setZooming(bool zooming)
{
    mZooming = zooming;
    lv_label_set_text(lv_obj_get_child(mZoomHint, 0), zooming ? "Done" : "Zoom");
    updateMap();
}

void TrackScreen::updateMap()
{
    const bool onMap = mFaceId == FaceId::ID_MAP;
    if (onMap != mMapShown) {
        mMapShown = onMap;
        mModel.showMap(onMap);
    }

    // The page indicator gives way to the zoom keys beside L1 and L2.
    const uint8_t zoom = mModel.getMapZoom();
    const bool canZoomIn  = zoom > 0;
    const bool canZoomOut = zoom + 1 < MapZoom::kCount;
    Theme::setHidden(mZoomIn, !mZooming || !canZoomIn);
    Theme::setHidden(mZoomOut, !mZooming || !canZoomOut);
    mButtons->setL1(mZooming && canZoomIn ? Widgets::Buttons::AMBER : Widgets::Buttons::NONE);
    mButtons->setL2(mZooming && canZoomOut ? Widgets::Buttons::AMBER : Widgets::Buttons::NONE);
    mButtons->setR2(onMap ? Widgets::Buttons::WHITE : Widgets::Buttons::AMBER);
    Theme::setHidden(mIndicatorBox, mZooming);
    mIndicator->setActive(mFaceId);

    updateRouteStatus();
    if (onMap) {
        Theme::setHidden(mMapWaiting, mModel.getMapView().valid);
        mMap->show(mModel.getMapView(), MapZoom::kLevels[zoom], mIsImperial);
    }
}

bool TrackScreen::canMute() const
{
    const Track::Data& data = mModel.getTrackData();
    return mFaceId == FaceId::ID_MAP && data.routePosition == RoutePosition::OffRoute && !data.routeMuted;
}

void TrackScreen::updateRouteStatus()
{
    const Track::Data& data = mModel.getTrackData();
    const bool off = data.routePosition == RoutePosition::OffRoute;
    Theme::setHidden(mOffRoute, !off);
    if (off) {
        char buf[16];
        const char* units = Fmt::routeDistance(buf, sizeof(buf), data.routeDistance, mIsImperial);
        lv_label_set_text_fmt(mOffRouteDistance, "%s %s", buf, units);
    }
    Theme::setHidden(mMuteHint, !canMute());
    mButtons->setR1(canMute() ? Widgets::Buttons::AMBER : Widgets::Buttons::NONE);
}

void TrackScreen::onMapView()
{
    if (mFaceId == FaceId::ID_MAP) {
        updateMap();
    }
}

void TrackScreen::onShow()
{
    mIsImperial       = mModel.isUnitsImperial();
    mIs12Hour         = mModel.is12HourFormat();
    mHrThresholdCount = mModel.getHrThresholdsCount() < App::Config::kHrThresholdsCount
                            ? mModel.getHrThresholdsCount()
                            : static_cast<uint8_t>(App::Config::kHrThresholdsCount);
    memcpy(mHrThresholds, mModel.getHrThresholds(), mHrThresholdCount);

    mModel.menu().track.action.reset();
    showFace(mModel.menu().track.get());

    onTrackData(mModel.getTrackData());
    uint8_t h = 0, m = 0, s = 0;
    mModel.getTime(h, m, s);
    setTime(h, m);
    onBatteryLevel(mModel.getBatteryLevel());
    onGpsFix(mModel.hasGpsFix());
    onAccessoryStatus(mModel.getAccessoryState(), "");

    // An alert that came while another screen was open.
    if (mModel.getRouteAlert() != RouteEvent::None) {
        onRouteAlert();
    }
}

void TrackScreen::onHide()
{
    mModel.menu().track.set(mFaceId);
    if (mMapShown) {
        mModel.showMap(false);
    }
}

void TrackScreen::showFace(uint16_t id)
{
    if (id >= FaceId::ID_COUNT) {
        id = FaceId::ID_COUNT - 1;
    }
    mFaceId = id;
    for (uint16_t i = 0; i < FaceId::ID_COUNT; ++i) {
        Theme::setHidden(mFaces[i], i != id);
    }
    setZooming(false);
}

void TrackScreen::onKey(uint8_t code)
{
    namespace Btn = SDK::GUI::Button;
    if (mFaceId == FaceId::ID_MAP && (code == Btn::R2 || (mZooming && (code == Btn::L1 || code == Btn::L2)))) {
        if (code == Btn::R2) {
            setZooming(!mZooming);
        } else {
            mModel.zoomMap(code == Btn::L1 ? +1 : -1);
            updateMap();
        }
        return;
    }
    if (code == Btn::R1 && canMute()) {
        mModel.muteRoute(true);
        updateRouteStatus();
        return;
    }
    switch (code) {
        case Btn::L1:
            showFace(mFaceId == 0 ? FaceId::ID_COUNT - 1 : mFaceId - 1);
            break;
        case Btn::L2:
            showFace(mFaceId + 1 >= FaceId::ID_COUNT ? 0 : mFaceId + 1);
            break;
        case Btn::R1:
            ScreenManager::instance().goTo(ScreenId::TrackAction);
            break;
        case Btn::R2:
            mModel.saveLap();
            ScreenManager::instance().goTo(ScreenId::TrackLap);
            break;
        default:
            break;
    }
}

void TrackScreen::onTrackData(const Track::Data& data)
{
    char buf[16];

    // Totals face
    snprintf(buf, sizeof(buf), "%lu", static_cast<unsigned long>(data.steps));
    lv_label_set_text(mStepsValue, buf);
    Fmt::distanceTotal(buf, sizeof(buf), Fmt::distUnits(data.distance, mIsImperial));
    lv_label_set_text(mDistanceValue, buf);
    lv_label_set_text(mDistanceUnits, Fmt::units(mIsImperial));
    Fmt::hms(buf, sizeof(buf), data.totalTime);
    lv_label_set_text(mTimerValue, buf);

    // Overview face
    Fmt::heartRate(buf, sizeof(buf), data.hr);
    lv_label_set_text(mHrValue, buf);
    mHrZone->setHR(data.hr < App::Display::kMinHR ? 0.0f : data.hr, mHrThresholds, mHrThresholdCount);
    Fmt::pace(buf, sizeof(buf), Fmt::paceUnits(data.avgPace, mIsImperial));
    lv_label_set_text(mAvgPaceValue, buf);

    // Elevation, on the overview face too
    const char* units = Fmt::elevationUnits(mIsImperial);
    Fmt::elevation(buf, sizeof(buf), data.elevation, mIsImperial);
    Theme::setValue(mOverviewElev, buf, mOverviewElevUnits, units, kOverviewElevUnitsX);
    Theme::setValue(mElevationValue, buf, mElevationUnits, units, kElevationUnitsX);
    Fmt::elevation(buf, sizeof(buf), data.lapAscent, mIsImperial);
    Theme::setValue(mLapAscentValue, buf, mLapAscentUnits, units, kLapAscentUnitsX);
    Fmt::elevation(buf, sizeof(buf), data.ascent, mIsImperial);
    Theme::setValue(mTotalAscentValue, buf, mTotalAscentUnits, units, kElevationUnitsX);

    mHrSource = data.hrSource;
    updateHrIcon();
    updateRouteStatus();
}

void TrackScreen::onBatteryLevel(uint8_t level)
{
    mBattery->setLevel(level);
    lv_label_set_text_fmt(mPercent, "%u%%", level);
}

void TrackScreen::onTime(uint8_t hour, uint8_t minute, uint8_t /*sec*/)
{
    setTime(hour, minute);
}

void TrackScreen::setTime(uint8_t h, uint8_t m)
{
    const SDK::Clock::Hour12 civil = SDK::Clock::to12Hour(h);
    lv_label_set_text_fmt(mDayTime, "%u:%02u", mIs12Hour ? civil.hour : h, m);

    // Centre digits (+ suffix) as one group on the 240 px face, as the TouchGFX app does.
    lv_obj_update_layout(mDayTime);
    const int32_t timeW = lv_obj_get_width(mDayTime);
    int32_t groupW = timeW;
    int32_t merW   = 0;
    if (mIs12Hour) {
        lv_label_set_text(mMeridiem, civil.pm ? "PM" : "AM");
        lv_obj_remove_flag(mMeridiem, LV_OBJ_FLAG_HIDDEN);
        lv_obj_update_layout(mMeridiem);
        merW   = lv_obj_get_width(mMeridiem);
        groupW = timeW + kMeridiemGap + merW;
    } else {
        lv_obj_add_flag(mMeridiem, LV_OBJ_FLAG_HIDDEN);
    }
    const int32_t left = (240 - groupW) / 2;
    lv_obj_set_pos(mDayTime, left, kTimeY);
    if (mIs12Hour) {
        lv_obj_set_pos(mMeridiem, left + timeW + kMeridiemGap, kMeridiemY);
    }
}

void TrackScreen::onLapChanged(uint8_t /*lapEnd*/)
{
    ScreenManager::instance().goTo(ScreenId::TrackLap);
}

void TrackScreen::onRouteAlert()
{
    // Back on the route there is nothing to open: the band goes.
    const bool off = mModel.getRouteAlert() == RouteEvent::OffRoute;
    mModel.dismissRouteAlert();
    mModel.resetIdleTimer();
    if (off && mFaceId != FaceId::ID_MAP) {
        showFace(FaceId::ID_MAP);
    }
    updateRouteStatus();
}

void TrackScreen::onGpsFix(bool acquired)
{
    mSensorRow->setGps(Widgets::SensorStatusRow::gpsState(acquired));
}

void TrackScreen::onAccessoryStatus(uint8_t state, const char* /*name*/)
{
    mAccessoryState = state;
    updateHrIcon();
}

void TrackScreen::updateHrIcon()
{
    mSensorRow->setHr(Widgets::SensorStatusRow::hrStateFromSource(mAccessoryState, mHrSource));
}
