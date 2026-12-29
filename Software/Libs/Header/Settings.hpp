/**
 ******************************************************************************
 * @file    Settings.hpp
 * @date    08-04-2025
 * @author  Denys Saienko <denys.saienko@droid-technologies.com>
 * @brief   Application settings structure and alert sub-types.
 ******************************************************************************
 *
 ******************************************************************************
 */

#ifndef SETTINGS_HPP
#define SETTINGS_HPP

#include <cstddef>
#include <cstdint>

/**
 * @brief Application settings persisted to storage.
 */
struct Settings {
    /// Settings version.
    static constexpr uint8_t kVersion = 1;

    struct Alerts {
        struct Distance {
            enum Id : uint8_t {
                ID_OFF = 0, ID_KM_MILL_1, ID_KM_MILL_2, ID_KM_MILL_3,
                ID_KM_MILL_4, ID_KM_MILL_5, ID_KM_MILL_10,
                ID_COUNT, ID_DEFAULT = ID_KM_MILL_1
            };
            static constexpr uint16_t kValues[ID_COUNT] = { 0, 1, 2, 3, 4, 5, 10 };

            static float toMeters(Id id, bool isImperial) {
                return kValues[id] * (isImperial ? 1609.34f : 1000.0f);
            }
        };

        struct Time {
            enum Id : uint8_t {
                ID_OFF = 0, ID_MIN_10, ID_MIN_20, ID_MIN_30, ID_MIN_60,
                ID_COUNT, ID_DEFAULT = ID_OFF
            };
            static constexpr uint16_t kValues[ID_COUNT] = { 0, 10, 20, 30, 60 };

            static constexpr uint32_t toSeconds(Id id) {
                return kValues[id] * 60u;
            }
        };
    };

    /// How far from the route the hiker may get before the off-route warning.
    struct OffRoute {
        enum Id : uint8_t {
            ID_OFF = 0, ID_1, ID_2, ID_3, ID_4, ID_5,
            ID_COUNT, ID_DEFAULT = ID_2
        };
        static constexpr uint16_t kMetres[ID_COUNT] = { 0, 25, 50, 100, 200, 500 };
        static constexpr uint16_t kFeet[ID_COUNT]   = { 0, 75, 150, 300, 600, 1500 };

        static float toMeters(Id id, bool isImperial) {
            return isImperial ? kFeet[id] * 0.3048f : kMetres[id];
        }
    };

    /// Room for a route's file name, with its .gpx and the terminator.
    static constexpr size_t kRouteFileSize = 100;

    // Fields
    uint32_t version = kVersion;    ///< Settings version.

    bool autoPauseEn = false; ///< Serialized only; not on settings wheel until auto-pause is implemented.
    bool     phoneNotifEn = true;   ///< Flag to enable receiving phone notification when app is run.
    Alerts::Distance::Id alertDistanceId = Alerts::Distance::ID_OFF;    ///< Distance alert option.
    Alerts::Time::Id     alertTimeId     = Alerts::Time::ID_OFF;        ///< Time alert option.
    OffRoute::Id offRouteId = OffRoute::ID_DEFAULT;     ///< Off-route warning distance.
    char routeFile[kRouteFileSize] = {};                ///< Chosen file in the Routes folder; empty: none.
};

#endif // SETTINGS_HPP
