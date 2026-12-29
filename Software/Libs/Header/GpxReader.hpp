/**
 ******************************************************************************
 * @file    GpxReader.hpp
 * @brief   Reads the route out of a GPX file fed to it in pieces.
 *
 * Takes the track points (trkpt) of every track and segment; a file without
 * any gives its route points (rtept) instead. Waypoints are ignored. The
 * reader keeps only the start of the tag it is in, so the file can be any
 * size and hold any other elements.
 ******************************************************************************
 */

#ifndef GPX_READER_HPP
#define GPX_READER_HPP

#include <cstddef>
#include <cstdint>

#include "Route.hpp"

class GpxReader
{
public:
    /// @p route receives the points; begin() has been called on it.
    explicit GpxReader(Route& route)
        : mRoute(route)
    {
    }

    /// Read the next piece of the file. False if the route can't be held.
    bool feed(const char* data, size_t size);

    /// The closing gpx tag has been read: the file is complete.
    bool isComplete() const { return mComplete; }

private:
    enum class State : uint8_t { Text, Tag, Comment, CData };

    bool endTag();
    bool addPoint(const char* attributes);
    static bool attribute(const char* attributes, const char* name, double& value);
    static bool parseNumber(const char* s, double& value);

    Route& mRoute;

    State  mState = State::Text;
    char   mTag[256] {};         ///< The tag's text after '<', cut if longer
    size_t mTagLen = 0;
    char   mQuote  = 0;          ///< The quote an attribute value is in, or 0
    char   mLast[2] {};          ///< The two characters before, for --> and ]]>

    bool mInTrack    = false;    ///< Points so far are track points
    bool mStartsLine = true;
    bool mComplete   = false;
};

#endif // GPX_READER_HPP
