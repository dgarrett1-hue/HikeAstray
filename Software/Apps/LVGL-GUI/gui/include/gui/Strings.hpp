/**
 ******************************************************************************
 * @file    Strings.hpp
 * @brief   User-visible strings shared by more than one screen.
 *
 * The TouchGFX Hiking app keeps these in texts.xml; here they are plain UTF-8
 * literals, which LVGL renders directly (every generated font covers ASCII).
 ******************************************************************************
 */

#ifndef STRINGS_HPP
#define STRINGS_HPP

namespace Strings
{
inline constexpr const char* kAppNameUc = "HIKE ASTRAY";
inline constexpr const char* kKm        = "km";
inline constexpr const char* kMi        = "mi";
inline constexpr const char* kM         = "m";
inline constexpr const char* kFt        = "ft";
inline constexpr const char* kNoValue   = "---";
} // namespace Strings

#endif // STRINGS_HPP
