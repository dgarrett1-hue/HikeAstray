/**
 ******************************************************************************
 * @file    Theme.cpp
 * @brief   The Hiking app's fonts.
 ******************************************************************************
 */

#include "gui/theme/Theme.hpp"
#include "gui/Assets.hpp"

namespace Theme
{

const lv_font_t* font(Font f)
{
    switch (f) {
        case Font::Italic18:   return &poppins_italic_18;
        case Font::Medium18:   return &poppins_medium_18;
        case Font::Medium25:   return &poppins_medium_25;
        case Font::Regular18:  return &poppins_regular_18;
        case Font::SemiBold20: return &poppins_semibold_20;
        case Font::SemiBold25: return &poppins_semibold_25;
        case Font::SemiBold30: return &poppins_semibold_30;
        case Font::SemiBold35: return &poppins_semibold_35;
        case Font::SemiBold40: return &poppins_semibold_40;
        case Font::SemiBold60: return &poppins_semibold_60;
    }
    return &poppins_regular_18;
}

void setValue(lv_obj_t* value, const char* text, lv_obj_t* units, const char* unitsText, int32_t unitsX)
{
    constexpr int32_t kGap = 4;
    const lv_font_t* f = lv_obj_get_style_text_font(value, LV_PART_MAIN);
    int32_t length = 0;
    for (const char* p = text; *p != '\0'; ++p) {
        length += lv_font_get_glyph_width(f, static_cast<uint8_t>(p[0]), static_cast<uint8_t>(p[1]));
    }
    // A label narrower than its text would break it into two lines.
    const int32_t width  = lv_obj_get_style_width(value, LV_PART_MAIN);
    const int32_t centre = lv_obj_get_style_x(value, LV_PART_MAIN) + width / 2;
    if (length + 2 > width) {
        const int32_t wide = (length + 3) & ~1;
        lv_obj_set_width(value, wide);
        lv_obj_set_x(value, centre - wide / 2);
    }
    lv_label_set_text(value, text);
    lv_label_set_text(units, unitsText);
    lv_obj_set_x(units, LV_MAX(unitsX, centre + length / 2 + kGap));
}

} // namespace Theme
