/**
 ******************************************************************************
 * @file    TrackScreen.hpp
 * @brief   The live activity screen: the totals, overview, elevation, status
 *          and map faces. L1/L2 page faces, R1 opens the action menu, R2 marks a lap.
 *
 * Port of the Hiking app's TrackView/TrackPresenter and its TrackFace*
 * containers.
 * The map face is this app's own. On it R2 opens the zoom controls instead of
 * marking a lap: L1 zooms in, L2 out, and R2 closes them.
 * An off-route warning opens the map face from any other. While the hiker is
 * off the route it says so across the top, and R1 mutes the reminders; once
 * they are muted, R1 opens the pause menu as on the other faces.
 ******************************************************************************
 */

#ifndef TRACK_SCREEN_HPP
#define TRACK_SCREEN_HPP

#include <memory>

#include "gui/screens/Screen.hpp"
#include "gui/widgets/RouteMap.hpp"
#include "gui/widgets/Widgets.hpp"

class TrackScreen : public Screen
{
public:
    explicit TrackScreen(Model& model);

    // Screen
    void onShow() override;
    void onHide() override;
    void onKey(uint8_t code) override;

    // ModelListener
    void onTrackData(const Track::Data& data) override;
    void onBatteryLevel(uint8_t level) override;
    void onTime(uint8_t hour, uint8_t minute, uint8_t sec) override;
    void onLapChanged(uint8_t lapEnd) override;
    void onRouteAlert() override;
    void onMapView() override;
    void onGpsFix(bool acquired) override;
    void onAccessoryStatus(uint8_t state, const char* name) override;

protected:
    void build() override;

private:
    using FaceId = App::MenuNav::TrackView;

    void buildFaceTotal();
    void buildFaceOverview();
    void buildFaceElevation();
    void buildFaceStatus();
    void buildFaceMap();
    void setZooming(bool zooming);
    void updateMap();
    void updateRouteStatus();
    bool canMute() const;
    void showFace(uint16_t id);
    void setTime(uint8_t h, uint8_t m);
    void updateHrIcon();

    // Face containers (240 x 240, one visible at a time), by FaceId
    lv_obj_t* mFaces[FaceId::ID_COUNT] = {};

    // Totals face
    lv_obj_t* mStepsValue    = nullptr;
    lv_obj_t* mDistanceValue = nullptr;
    lv_obj_t* mDistanceUnits = nullptr;
    lv_obj_t* mTimerValue    = nullptr;

    // Overview face
    lv_obj_t* mHrValue           = nullptr;
    lv_obj_t* mAvgPaceValue      = nullptr;
    lv_obj_t* mOverviewElev      = nullptr;
    lv_obj_t* mOverviewElevUnits = nullptr;
    std::unique_ptr<Widgets::HeartRateZone> mHrZone;

    // Elevation face
    lv_obj_t* mLapAscentValue   = nullptr;
    lv_obj_t* mLapAscentUnits   = nullptr;
    lv_obj_t* mTotalAscentValue = nullptr;
    lv_obj_t* mTotalAscentUnits = nullptr;
    lv_obj_t* mElevationValue   = nullptr;
    lv_obj_t* mElevationUnits   = nullptr;

    // Status face
    lv_obj_t* mDayTime  = nullptr;
    lv_obj_t* mMeridiem = nullptr;
    lv_obj_t* mPercent  = nullptr;
    std::unique_ptr<Widgets::Battery>         mBattery;
    std::unique_ptr<Widgets::SensorStatusRow> mSensorRow;

    // Map face
    std::unique_ptr<Widgets::RouteMap> mMap;
    lv_obj_t* mIndicatorBox = nullptr;   ///< Hides the page indicator while zooming
    lv_obj_t* mMapWaiting = nullptr;
    lv_obj_t* mZoomHint   = nullptr;   ///< By R2: opens or closes the zoom controls
    lv_obj_t* mZoomIn     = nullptr;
    lv_obj_t* mZoomOut    = nullptr;
    lv_obj_t* mOffRoute   = nullptr;   ///< The band across the top while off route
    lv_obj_t* mOffRouteDistance = nullptr;
    lv_obj_t* mMuteHint   = nullptr;   ///< By R1, while there are reminders to mute
    bool      mMapShown   = false;
    bool      mZooming    = false;

    std::unique_ptr<Widgets::Buttons>         mButtons;
    std::unique_ptr<Widgets::ScrollIndicator> mIndicator;

    uint16_t mFaceId        = FaceId::ID_TRACK1;
    bool     mIsImperial    = false;
    bool     mIs12Hour      = false;
    uint8_t  mHrThresholds[App::Config::kHrThresholdsCount] = {};
    uint8_t  mHrThresholdCount = 0;
    uint8_t  mAccessoryState   = 0;
    uint8_t  mHrSource         = 0;
};

#endif // TRACK_SCREEN_HPP
