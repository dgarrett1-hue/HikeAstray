/**
 ******************************************************************************
 * @file    Format.cpp
 * @brief   The longer route texts of Format.hpp.
 ******************************************************************************
 */

#include "gui/Format.hpp"

#include <cstring>

namespace
{

constexpr const char kEllipsis[] = "\xE2\x80\xA6";

/// Bytes of the UTF-8 character at @p s, and its code point.
size_t decode(const char* s, uint32_t& code)
{
    const auto c = static_cast<unsigned char>(*s);
    const size_t len = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    code = len == 1 ? c : c & (0x7F >> len);
    for (size_t i = 1; i < len; ++i) {
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) {
            code = '?';   // cut short or not UTF-8
            return i;
        }
        code = (code << 6) | (static_cast<unsigned char>(s[i]) & 0x3F);
    }
    return len;
}

} // namespace

const char* Fmt::routeDistance(char* buf, size_t n, float metres, bool imperial)
{
    const float small = imperial ? SDK::Utils::metersToFeet(metres) : metres;
    if (small < 9999.5f) {
        fixed(buf, n, small, 0);
        return elevationUnits(imperial);
    }
    distanceTotal(buf, n, distUnits(metres, imperial));
    return units(imperial);
}

void Fmt::routeName(char* buf, size_t n, const char* file, const lv_font_t* font, int32_t width, int lines)
{
    const char* const end = file + strlen(file) - (strlen(file) > 4 ? 4 : 0);   // without .gpx
    const int32_t ellipsisW = lv_font_get_glyph_width(font, 0x2026, 0);
    size_t out = 0;
    const char* p = file;

    for (int line = 1; p < end; ++line) {
        const bool  last       = line == lines;
        const char* lineEnd    = p;         // what fits
        const char* breakAt    = nullptr;   // after the last separator that fits
        const char* withDots   = p;         // what fits with an ellipsis after it
        int32_t     w          = 0;
        while (lineEnd < end) {
            uint32_t code = 0;
            const size_t len = decode(lineEnd, code);
            w += lv_font_get_glyph_width(font, code, 0);
            if (w > width) {
                break;
            }
            lineEnd += len;
            if (w + ellipsisW <= width) {
                withDots = lineEnd;
            }
            if (code == ' ' || code == '-' || code == '_') {
                breakAt = lineEnd;
            }
        }
        const bool cut = last && lineEnd < end;
        if (cut) {
            lineEnd = withDots;
        } else if (lineEnd < end && breakAt != nullptr) {
            lineEnd = breakAt;
        }
        if (lineEnd == p && !cut) {
            break;   // not even one character fits
        }
        const auto   bytes = static_cast<size_t>(lineEnd - p);
        const size_t room  = bytes + (cut ? sizeof(kEllipsis) - 1 : 1) + 1;
        if (out + room > n) {
            break;
        }
        memcpy(buf + out, p, bytes);
        out += bytes;
        p = lineEnd;
        if (cut) {
            memcpy(buf + out, kEllipsis, sizeof(kEllipsis) - 1);
            out += sizeof(kEllipsis) - 1;
            break;
        }
        if (p < end) {
            buf[out++] = '\n';
        }
    }
    buf[out] = '\0';
}

void Fmt::routeChoice(char* buf, size_t n, const Model& model, const lv_font_t* font, int32_t width)
{
    const char* text = nullptr;
    switch (model.getRouteLoad()) {
        case RouteLoad::None:     text = "None"; break;
        case RouteLoad::Loading:  text = "Loading\xE2\x80\xA6"; break;
        case RouteLoad::Ready:    break;
        case RouteLoad::NotFound: text = "File is gone"; break;
        default:                  text = "Can't use file"; break;
    }
    if (text) {
        snprintf(buf, n, "%s", text);
    } else {
        routeName(buf, n, model.getSettings().routeFile, font, width, 1);
    }
}
