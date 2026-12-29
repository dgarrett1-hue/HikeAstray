/**
 ******************************************************************************
 * @file    GpxReader.cpp
 * @brief   Reads the route out of a GPX file (see GpxReader.hpp).
 ******************************************************************************
 */

#include "GpxReader.hpp"

#include <cstring>

namespace
{

bool isSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

bool isDigit(char c)
{
    return c >= '0' && c <= '9';
}

} // namespace

bool GpxReader::feed(const char* data, size_t size)
{
    for (size_t i = 0; i < size; ++i) {
        const char c = data[i];
        switch (mState) {
            case State::Text:
                if (c == '<') {
                    mState  = State::Tag;
                    mTagLen = 0;
                    mQuote  = 0;
                }
                break;

            case State::Tag:
                // A '>' inside a quoted value does not end the tag.
                if (mQuote != 0) {
                    if (c == mQuote) {
                        mQuote = 0;
                    }
                } else if (c == '"' || c == '\'') {
                    mQuote = c;
                } else if (c == '>') {
                    mState = State::Text;
                    mTag[mTagLen] = '\0';
                    if (!endTag()) {
                        return false;
                    }
                    break;
                }
                if (mTagLen < sizeof(mTag) - 1) {
                    mTag[mTagLen++] = c;
                }
                if (mTagLen == 3 && memcmp(mTag, "!--", 3) == 0) {
                    mState = State::Comment;
                } else if (mTagLen == 8 && memcmp(mTag, "![CDATA[", 8) == 0) {
                    mState = State::CData;
                }
                mLast[0] = mLast[1] = 0;
                break;

            case State::Comment:
            case State::CData: {
                const char closing = mState == State::Comment ? '-' : ']';
                if (c == '>' && mLast[0] == closing && mLast[1] == closing) {
                    mState = State::Text;
                }
                mLast[0] = mLast[1];
                mLast[1] = c;
                break;
            }
        }
    }
    return true;
}

bool GpxReader::endTag()
{
    char* name = mTag;
    const bool closing = *name == '/';
    if (closing) {
        ++name;
    }
    char* end = name;
    while (*end != '\0' && *end != '/' && !isSpace(*end)) {
        if (*end == ':') {
            name = end + 1;   // skip a namespace prefix
        }
        ++end;
    }
    const char* attributes = *end != '\0' ? end + 1 : end;
    *end = '\0';

    if (strcmp(name, "gpx") == 0) {
        mComplete = mComplete || closing;
        return true;
    }
    if (strcmp(name, "trkseg") == 0 || strcmp(name, "rte") == 0) {
        mStartsLine = true;
        return true;
    }
    if (closing) {
        return true;
    }
    if (strcmp(name, "trkpt") == 0) {
        if (!mInTrack) {
            // The track is the better line: drop any route points before it.
            mInTrack    = true;
            mStartsLine = true;
            mRoute.restart();
        }
        return addPoint(attributes);
    }
    if (strcmp(name, "rtept") == 0 && !mInTrack) {
        return addPoint(attributes);
    }
    return true;
}

bool GpxReader::addPoint(const char* attributes)
{
    double lat = 0.0;
    double lon = 0.0;
    if (!attribute(attributes, "lat", lat) || !attribute(attributes, "lon", lon) ||
        lat < -90.0 || lat > 90.0 || lon < -180.0 || lon > 180.0) {
        return true;   // not a position: leave the point out
    }
    if (!mRoute.add(Geo::point(lat, lon), mStartsLine)) {
        return false;
    }
    mStartsLine = false;
    return true;
}

bool GpxReader::attribute(const char* attributes, const char* name, double& value)
{
    const size_t nameLen = strlen(name);
    const char*  p = attributes;
    while (*p != '\0') {
        while (isSpace(*p) || *p == '/') {
            ++p;
        }
        const char* start = p;
        while (*p != '\0' && *p != '=' && !isSpace(*p)) {
            ++p;
        }
        const bool match = static_cast<size_t>(p - start) == nameLen && memcmp(start, name, nameLen) == 0;
        while (isSpace(*p)) {
            ++p;
        }
        if (*p != '=') {
            return false;
        }
        ++p;
        while (isSpace(*p)) {
            ++p;
        }
        const char quote = *p;
        if (quote != '"' && quote != '\'') {
            return false;
        }
        ++p;
        if (match) {
            return parseNumber(p, value);
        }
        while (*p != '\0' && *p != quote) {
            ++p;
        }
        if (*p != '\0') {
            ++p;
        }
    }
    return false;
}

bool GpxReader::parseNumber(const char* s, double& value)
{
    // By hand rather than strtod(), whose decimal point follows the locale.
    while (isSpace(*s)) {
        ++s;
    }
    const bool negative = *s == '-';
    if (*s == '-' || *s == '+') {
        ++s;
    }
    uint64_t digits   = 0;
    int      exponent = 0;
    bool     any      = false;
    bool     fraction = false;
    for (; isDigit(*s) || (*s == '.' && !fraction); ++s) {
        if (*s == '.') {
            fraction = true;
            continue;
        }
        any = true;
        if (digits < 100000000000000000ULL) {
            digits = digits * 10 + static_cast<unsigned>(*s - '0');
            exponent -= fraction ? 1 : 0;
        } else {
            exponent += fraction ? 0 : 1;   // more digits than matter
        }
    }
    if (!any) {
        return false;
    }
    if (*s == 'e' || *s == 'E') {
        ++s;
        const bool negativeExp = *s == '-';
        if (*s == '-' || *s == '+') {
            ++s;
        }
        if (!isDigit(*s)) {
            return false;
        }
        int e = 0;
        for (; isDigit(*s); ++s) {
            e = e < 1000 ? e * 10 + (*s - '0') : e;
        }
        exponent += negativeExp ? -e : e;
    }
    while (isSpace(*s)) {
        ++s;
    }
    if (*s != '"' && *s != '\'') {
        return false;   // something else in the value, or a tag cut short
    }
    double result = static_cast<double>(digits);
    for (; exponent < 0 && result != 0.0; ++exponent) {
        result /= 10.0;
    }
    for (; exponent > 0 && result < 1e6; --exponent) {
        if (result == 0.0) {
            break;
        }
        result *= 10.0;
    }
    value = negative ? -result : result;
    return true;
}
