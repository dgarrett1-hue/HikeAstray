/**
 ******************************************************************************
 * @file    TrackSummaryScreen.cpp
 * @brief   Activity summary (see TrackSummaryScreen.hpp).
 ******************************************************************************
 */

#include "gui/screens/TrackSummaryScreen.hpp"
#include "gui/screens/ScreenManager.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/Assets.hpp"
#include "gui/Format.hpp"
#include "gui/Strings.hpp"

using F = Theme::Font;

namespace
{
// Where the elevation gain has its units, unless the number is long.
constexpr int32_t kElevationUnitsX = 192;
} // namespace

TrackSummaryScreen::TrackSummaryScreen(Model& model)
    : Screen(model)
{
}

void TrackSummaryScreen::build()
{
    mButtons = std::make_unique<Widgets::Buttons>(mRoot);
    mButtons->set(Widgets::Buttons::NONE, Widgets::Buttons::NONE,
                  Widgets::Buttons::NONE, Widgets::Buttons::NONE);
    mIndicator = std::make_unique<Widgets::ScrollIndicator>(mRoot, Widgets::ScrollIndicator::kSmall);
    mIndicator->setCount(FACE_COUNT);

    buildFaceHeartRate();
    buildFaceOverview();
    buildFaceMap();
}

void TrackSummaryScreen::buildFaceMap()
{
    lv_obj_t* f = mFaces[FACE_MAP] = Theme::container(mRoot, 0, 0, 240, 240);
    mMapUnits    = Theme::label(f, F::Regular18, Strings::kKm, 178, 73, 45, LV_TEXT_ALIGN_LEFT);
    mMapDistance = Theme::label(f, F::SemiBold40, Strings::kNoValue, 60, 51, 120);
    mMap = std::make_unique<Widgets::Map>(f, 45, 90);
    mTitles[FACE_MAP] = std::make_unique<Widgets::Title>(f, "MAP");
    Theme::image(f, &img_walkingman_26x30, 35, 62);
}

void TrackSummaryScreen::buildFaceOverview()
{
    lv_obj_t* f = mFaces[FACE_OVERVIEW] = Theme::container(mRoot, 0, 0, 240, 240);
    mTimer = Theme::label(f, F::SemiBold25, "0:00:00", 87, 173, 117);
    Theme::label(f, F::Medium18, "TIMER", 34, 179, 51);
    Theme::hline(f, 25, 166, 190);
    mElevationUnits = Theme::label(f, F::Regular18, Strings::kM, kElevationUnitsX, 133, 45, LV_TEXT_ALIGN_LEFT);
    mElevation      = Theme::label(f, F::SemiBold25, "0", 126, 127, 78);
    Theme::label(f, F::Medium18, "ELEV. GAIN", 29, 133, 100);
    Theme::hline(f, 25, 120, 190);
    mOverviewUnits    = Theme::label(f, F::Regular18, Strings::kKm, 178, 73, 45, LV_TEXT_ALIGN_LEFT);
    mOverviewDistance = Theme::label(f, F::SemiBold40, Strings::kNoValue, 60, 51, 120);
    Theme::image(f, &img_walkingman_26x30, 35, 62);
    mTitles[FACE_OVERVIEW] = std::make_unique<Widgets::Title>(f, "SUMMARY");
}

void TrackSummaryScreen::buildFaceHeartRate()
{
    lv_obj_t* f = mFaces[FACE_HEARTRATE] = Theme::container(mRoot, 0, 0, 240, 240);
    Theme::label(f, F::SemiBold20, "MAX HR", 81, 118, 78);
    mMaxHr = Theme::label(f, F::SemiBold40, Strings::kNoValue, 70, 77, 100);
    Theme::hline(f, 25, 147, 190);
    Theme::label(f, F::SemiBold20, "AVG HR", 81, 191, 75);
    mAvgHr = Theme::label(f, F::SemiBold40, Strings::kNoValue, 70, 150, 100);
    Theme::image(f, &img_heart_30x30, 105, 48);
    mTitles[FACE_HEARTRATE] = std::make_unique<Widgets::Title>(f, "HEART RATE");
}

void TrackSummaryScreen::onShow()
{
    mModel.resetIdleTimer();
    mIsImperial = mModel.isUnitsImperial();
    mPaused     = mModel.isTrackPaused();
    if (mModel.isTrackSummaryAvailable()) {
        setSummary(mModel.getTrackSummary());
    }
    // While paused the way back is R2 (to the action menu); after a save R1 leaves.
    if (mPaused) {
        mButtons->setR2(Widgets::Buttons::AMBER);
    } else {
        mButtons->setR1(Widgets::Buttons::AMBER);
    }
    showFace(FACE_MAP);
}

void TrackSummaryScreen::onActivitySummary(const ActivitySummary& summary)
{
    // A summary that came after onShow().
    setSummary(summary);
}

void TrackSummaryScreen::setSummary(const ActivitySummary& s)
{
    char buf[16];
    Fmt::distanceTotal(buf, sizeof(buf), Fmt::distUnits(s.distance, mIsImperial));
    lv_label_set_text(mMapDistance, buf);
    lv_label_set_text(mOverviewDistance, buf);
    lv_label_set_text(mMapUnits, Fmt::units(mIsImperial));
    lv_label_set_text(mOverviewUnits, Fmt::units(mIsImperial));

    Fmt::elevation(buf, sizeof(buf), s.elevation, mIsImperial);
    Theme::setValue(mElevation, buf, mElevationUnits, Fmt::elevationUnits(mIsImperial), kElevationUnitsX);
    Fmt::hms(buf, sizeof(buf), s.time);
    lv_label_set_text(mTimer, buf);

    Fmt::heartRate(buf, sizeof(buf), s.hrMax);
    lv_label_set_text(mMaxHr, buf);
    Fmt::heartRate(buf, sizeof(buf), s.hrAvg);
    lv_label_set_text(mAvgHr, buf);

    mMap->setMap(s.map);
}

void TrackSummaryScreen::showFace(uint8_t face)
{
    mFace = face;
    for (uint8_t i = 0; i < FACE_COUNT; ++i) {
        Theme::setHidden(mFaces[i], i != face);
    }
    mIndicator->setActive(face);
}

void TrackSummaryScreen::onKey(uint8_t code)
{
    namespace Btn = SDK::GUI::Button;
    switch (code) {
        case Btn::L2:
            if (mFace + 1 < FACE_COUNT) {
                showFace(static_cast<uint8_t>(mFace + 1));
            }
            break;

        case Btn::L1:
            if (mFace > FACE_MAP) {
                showFace(static_cast<uint8_t>(mFace - 1));
            }
            break;

        case Btn::R1:
            if (!mPaused) {
                backToTrack();
            }
            break;

        case Btn::R2:
            if (mPaused) {
                backToTrack();
            }
            break;

        default:
            break;
    }
}

void TrackSummaryScreen::backToTrack()
{
    if (mModel.isTrackPaused()) {
        ScreenManager::instance().goTo(ScreenId::TrackAction);
    } else {
        mModel.exitApp();
    }
}
