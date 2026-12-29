/**
 ******************************************************************************
 * @file    Assets.hpp
 * @brief   Declarations of the generated fonts and images under assets/.
 *
 * The definitions are listed in assets/assets.json and generated from
 * assets/src with the SDK's Utilities/Scripts/lvgl_assets/lvgl_assets.py.
 ******************************************************************************
 */

#ifndef ASSETS_HPP
#define ASSETS_HPP

#include "lvgl.h"

// The generated definitions are C, so the names must not be mangled. GCC
// leaves global variables unmangled anyway; MSVC (the PC simulator) does not.
#ifdef __cplusplus
extern "C" {
#endif

// Fonts (Poppins, 2 bpp). The SemiBold 40 and 60 faces carry digits and
// punctuation only; the rest cover printable ASCII and the ellipsis (U+2026).
// Italic 18, Medium 18 and SemiBold 20 also show route file names, so they add
// the accented Latin letters (U+00A0 to U+017F).
LV_FONT_DECLARE(poppins_italic_18);
LV_FONT_DECLARE(poppins_medium_18);
LV_FONT_DECLARE(poppins_medium_25);
LV_FONT_DECLARE(poppins_regular_18);
LV_FONT_DECLARE(poppins_semibold_20);
LV_FONT_DECLARE(poppins_semibold_25);
LV_FONT_DECLARE(poppins_semibold_30);
LV_FONT_DECLARE(poppins_semibold_35);
LV_FONT_DECLARE(poppins_semibold_40);
LV_FONT_DECLARE(poppins_semibold_60);

// Images. Multi-colour icons are RGB565A8; single-colour ones (tick, cross,
// pause and sensor icons) are A8 alpha masks that the screens tint with
// Theme::imageTinted(), so one bitmap serves every colour variant.
LV_IMAGE_DECLARE(img_circlecross_50x50);
LV_IMAGE_DECLARE(img_circletick_50x50);
LV_IMAGE_DECLARE(img_heart_30x30);
LV_IMAGE_DECLARE(img_pause_14x14);
LV_IMAGE_DECLARE(img_sensorgpslight);
LV_IMAGE_DECLARE(img_sensorhrlight);
LV_IMAGE_DECLARE(img_tickgreen_22x17);
LV_IMAGE_DECLARE(img_walkingman_26x30);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // ASSETS_HPP
