/**
 ******************************************************************************
 * @file    Format.hpp
 * @brief   Value formatting shared by the Hiking screens.
 *
 * The TouchGFX app formats through touchgfx::Unicode. Here every decimal is
 * produced with integer arithmetic, which keeps the output independent of
 * the float formatting in the kernel's C library export table.
 * Behaviour matches the TouchGFX Hiking app: "---" below the display minimums,
 * pace and elevation cut to whole units, and the same precision steps.
 ******************************************************************************
 */

#ifndef FORMAT_HPP
#define FORMAT_HPP

#include <cstdint>
#include <cstdio>
#include <ctime>

#include "SDK/Utils/Utils.hpp"
#include "lvgl.h"

#include "gui/Strings.hpp"
#include "gui/model/Model.hpp"

namespace Fmt
{

/// Write @p value with @p decimals digits after the point, rounded half-up.
inline void fixed(char* buf, size_t n, float value, int decimals)
{
    if (value < 0.0f) {
        value = 0.0f;
    }
    uint32_t scale = 1;
    for (int i = 0; i < decimals; ++i) {
        scale *= 10;
    }
    const uint32_t scaled = static_cast<uint32_t>(value * static_cast<float>(scale) + 0.5f);
    const uint32_t whole  = scaled / scale;
    const uint32_t frac   = scaled % scale;
    if (decimals == 0) {
        snprintf(buf, n, "%lu", static_cast<unsigned long>(whole));
    } else {
        snprintf(buf, n, "%lu.%0*lu", static_cast<unsigned long>(whole), decimals,
                 static_cast<unsigned long>(frac));
    }
}

/// Seconds per metre -> seconds per km or per mile. 0 stays 0.
inline float paceUnits(float secPerM, bool imperial)
{
    if (secPerM < 1e-6f) {
        return 0.0f;
    }
    const float secPerKm = secPerM * 1000.0f;
    return imperial ? secPerKm / SDK::Utils::kmToMiles(1.0f) : secPerKm;
}

/// Metres -> km or miles.
inline float distUnits(float metres, bool imperial)
{
    const float km = metres / 1000.0f;
    return imperial ? SDK::Utils::kmToMiles(km) : km;
}

/// "m:ss" for a pace already in display units.
inline void pace(char* buf, size_t n, float paceInUnits)
{
    if (paceInUnits < App::Display::kMinPace) {
        snprintf(buf, n, "---");
        return;
    }
    const auto hms = SDK::Utils::toHMS(static_cast<std::time_t>(paceInUnits));
    // Under an hour: the service sends no pace below 0.5 m/s.
    snprintf(buf, n, "%u:%02u", hms.m, hms.s);
}

/// Session distance: two decimals below 100, one above.
inline void distanceTotal(char* buf, size_t n, float distInUnits)
{
    if (distInUnits < App::Display::kMinDist) {
        snprintf(buf, n, "---");
    } else if (distInUnits < 100.0f) {
        fixed(buf, n, distInUnits, 2);
    } else {
        fixed(buf, n, distInUnits, 1);
    }
}

/// Lap distance: two decimals below 10, one below 100, none above.
inline void distanceLap(char* buf, size_t n, float distInUnits)
{
    if (distInUnits < App::Display::kMinDist) {
        snprintf(buf, n, "---");
    } else if (distInUnits < 10.0f) {
        fixed(buf, n, distInUnits, 2);
    } else if (distInUnits < 100.0f) {
        fixed(buf, n, distInUnits, 1);
    } else {
        fixed(buf, n, distInUnits, 0);
    }
}

/// "h:mm:ss".
inline void hms(char* buf, size_t n, std::time_t sec)
{
    const auto t = SDK::Utils::toHMS(sec);
    snprintf(buf, n, "%u:%02u:%02u", t.h, t.m, t.s);
}

/// "m:ss", or "h:mm" from one hour.
inline void shortTime(char* buf, size_t n, std::time_t sec)
{
    const auto t = SDK::Utils::toHMS(sec);
    if (t.h > 0) {
        snprintf(buf, n, "%u:%02u", t.h, t.m);
    } else {
        snprintf(buf, n, "%u:%02u", t.m, t.s);
    }
}

/// Whole beats per minute, or "---" below the physiological minimum.
inline void heartRate(char* buf, size_t n, float bpm)
{
    if (bpm < App::Display::kMinHR) {
        snprintf(buf, n, "---");
    } else {
        fixed(buf, n, bpm, 0);
    }
}

inline const char* units(bool imperial)
{
    return imperial ? Strings::kMi : Strings::kKm;
}

/// Metres of height -> metres or feet, as a whole number. May be negative.
inline void elevation(char* buf, size_t n, float metres, bool imperial)
{
    const float value = imperial ? SDK::Utils::metersToFeet(metres) : metres;
    snprintf(buf, n, "%d", static_cast<int>(value));
}

inline const char* elevationUnits(bool imperial)
{
    return imperial ? Strings::kFt : Strings::kM;
}


// --- Lap alert texts ---------------------------------------------------------

/// "OFF", "<n> km" or "<n> mile(s)".
inline void alertDistance(char* buf, size_t n, Settings::Alerts::Distance::Id id, bool imperial)
{
    if (id == Settings::Alerts::Distance::ID_OFF) {
        snprintf(buf, n, "OFF");
        return;
    }
    const unsigned v = Settings::Alerts::Distance::kValues[id];
    if (imperial) {
        snprintf(buf, n, "%u %s", v, v > 1 ? "miles" : "mile");
    } else {
        snprintf(buf, n, "%u km", v);
    }
}

/// "OFF", "<n> min", or with @p longForm "<n> minute(s)".
inline void alertTime(char* buf, size_t n, Settings::Alerts::Time::Id id, bool longForm)
{
    if (id == Settings::Alerts::Time::ID_OFF) {
        snprintf(buf, n, "OFF");
        return;
    }
    const unsigned v = Settings::Alerts::Time::kValues[id];
    if (longForm) {
        snprintf(buf, n, "%u %s", v, v > 1 ? "minutes" : "minute");
    } else {
        snprintf(buf, n, "%u min", v);
    }
}

// --- Route texts -------------------------------------------------------------

/// "OFF", "<n> m" or "<n> ft".
inline void offRouteLimit(char* buf, size_t n, Settings::OffRoute::Id id, bool imperial)
{
    if (id == Settings::OffRoute::ID_OFF) {
        snprintf(buf, n, "OFF");
    } else if (imperial) {
        snprintf(buf, n, "%u ft", Settings::OffRoute::kFeet[id]);
    } else {
        snprintf(buf, n, "%u m", Settings::OffRoute::kMetres[id]);
    }
}

/// Distance to the route: whole metres or feet, then km or miles once that
/// would take five digits. Returns the unit.
const char* routeDistance(char* buf, size_t n, float metres, bool imperial);

/// Fit a route's file name, without its .gpx, into @p lines lines of @p width
/// pixels. Breaks at a space, dash or underscore where it can, and ends in an
/// ellipsis if the name doesn't fit.
void routeName(char* buf, size_t n, const char* file, const lv_font_t* font, int32_t width, int lines);

/// The chosen route in one line: its name, "None", or why it can't be used.
void routeChoice(char* buf, size_t n, const Model& model, const lv_font_t* font, int32_t width);

} // namespace Fmt

#endif // FORMAT_HPP
