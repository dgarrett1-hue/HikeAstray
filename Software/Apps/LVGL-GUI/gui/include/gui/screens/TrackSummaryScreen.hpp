/**
 ******************************************************************************
 * @file    TrackSummaryScreen.hpp
 * @brief   Activity summary: map, overview and heart rate, browsed with L1/L2.
 *
 * Port of the Hiking app's TrackSummaryView and its SummaryFace* containers.
 * Reached from the action menu while paused (R2 returns there) or after a
 * save (R1 leaves the app).
 ******************************************************************************
 */

#ifndef TRACK_SUMMARY_SCREEN_HPP
#define TRACK_SUMMARY_SCREEN_HPP

#include <memory>

#include "gui/screens/Screen.hpp"
#include "gui/widgets/Widgets.hpp"

class TrackSummaryScreen : public Screen
{
public:
    explicit TrackSummaryScreen(Model& model);

    void onShow() override;
    void onActivitySummary(const ActivitySummary& summary) override;
    void onKey(uint8_t code) override;

protected:
    void build() override;

private:
    enum Face : uint8_t { FACE_MAP = 0, FACE_OVERVIEW, FACE_HEARTRATE, FACE_COUNT };

    void buildFaceMap();
    void buildFaceOverview();
    void buildFaceHeartRate();

    void setSummary(const ActivitySummary& s);
    void showFace(uint8_t face);
    void backToTrack();

    lv_obj_t* mFaces[FACE_COUNT] = {};

    // Map + overview headers
    lv_obj_t* mMapDistance      = nullptr;
    lv_obj_t* mMapUnits         = nullptr;
    lv_obj_t* mOverviewDistance = nullptr;
    lv_obj_t* mOverviewUnits    = nullptr;
    lv_obj_t* mElevation        = nullptr;
    lv_obj_t* mElevationUnits   = nullptr;
    lv_obj_t* mTimer            = nullptr;
    std::unique_ptr<Widgets::Map> mMap;

    // Heart rate
    lv_obj_t* mMaxHr = nullptr;
    lv_obj_t* mAvgHr = nullptr;

    std::unique_ptr<Widgets::Buttons>         mButtons;
    std::unique_ptr<Widgets::ScrollIndicator> mIndicator;
    std::unique_ptr<Widgets::Title>           mTitles[FACE_COUNT];

    uint8_t mFace       = FACE_MAP;
    bool    mIsImperial = false;
    bool    mPaused     = false;
};

#endif // TRACK_SUMMARY_SCREEN_HPP
