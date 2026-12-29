/**
 ******************************************************************************
 * @file    Route.cpp
 * @brief   A route to follow (see Route.hpp).
 ******************************************************************************
 */

#include "Route.hpp"

#include <cfloat>
#include <new>

bool Route::begin()
{
    return begin(kCapacity) || begin(kSmallCapacity);
}

bool Route::begin(size_t capacity, float maxToleranceM)
{
    clear();
    // Node::stack indexes the nodes.
    if (capacity < 8 || capacity > UINT16_MAX) {
        return false;
    }
    mNodes.reset(new (std::nothrow) Node[capacity]);
    if (!mNodes) {
        return false;
    }
    mCapacity      = capacity;
    mMaxToleranceM = maxToleranceM;
    return true;
}

void Route::clear()
{
    mNodes.reset();
    mCapacity = 0;
    restart();
}

void Route::restart()
{
    mSize       = 0;
    mSimplified = 0;
    mToleranceM = kMinToleranceM;
    mLengthM    = 0.0f;
    mHasLine    = false;
}

bool Route::add(const Geo::Point& p, bool startsLine)
{
    if (!mNodes) {
        return false;
    }
    if (mSize == 0) {
        startsLine = true;
    }
    if (!startsLine) {
        const Geo::Point& last = mNodes[mSize - 1].point;
        if (last == p) {
            return true;
        }
        mLengthM += Geo::Plane(last).distanceTo(p);
        mHasLine = true;
    } else if (mSize > 0 && mNodes[mSize - 1].startsLine) {
        --mSize;   // the line before had only one point: not a line
        mSimplified = std::min(mSimplified, mSize);
    }
    if (mSize == mCapacity && !makeRoom()) {
        return false;
    }
    mNodes[mSize++] = { p, 0, startsLine, true };
    return true;
}

bool Route::makeRoom()
{
    // Points already simplified are left alone until the tolerance changes, so
    // the error of a point stays below the sum of the tolerances used.
    simplify(mSimplified);
    while (mSize > mCapacity - mCapacity / 4) {
        if (mToleranceM * 2.0f > mMaxToleranceM) {
            return false;
        }
        mToleranceM *= 2.0f;
        simplify(0);
    }
    return true;
}

void Route::simplify(size_t from)
{
    // The last simplified point starts the first stretch.
    size_t first = from > 0 ? from - 1 : 0;
    const size_t begin = first;
    for (size_t i = first; i < mSize; ++i) {
        mNodes[i].keep = false;
    }
    while (first < mSize) {
        size_t last = first;
        while (last + 1 < mSize && !mNodes[last + 1].startsLine) {
            ++last;
        }
        markKept(first, last);
        first = last + 1;
    }

    size_t out = begin;
    for (size_t i = begin; i < mSize; ++i) {
        if (mNodes[i].keep) {
            mNodes[out++] = mNodes[i];
        }
    }
    mSize       = out;
    mSimplified = out;
}

void Route::markKept(size_t first, size_t last)
{
    mNodes[first].keep = true;
    const float limit = mToleranceM * mToleranceM;

    // Douglas-Peucker without recursion: the stack holds the ends of the
    // stretches still to do, each starting where the one above it ends.
    size_t depth = 0;
    if (last > first) {
        mNodes[depth++].stack = static_cast<uint16_t>(last);
    }
    while (depth > 0) {
        const size_t end = mNodes[depth - 1].stack;
        float  worst   = limit;
        size_t worstAt = 0;
        for (size_t i = first + 1; i < end; ++i) {
            const float d = Geo::Plane(mNodes[i].point)
                                .squaredDistanceTo(mNodes[first].point, mNodes[end].point);
            if (d > worst) {
                worst   = d;
                worstAt = i;
            }
        }
        if (worstAt != 0) {
            mNodes[depth++].stack = static_cast<uint16_t>(worstAt);
        } else {
            mNodes[end].keep = true;
            first = end;
            --depth;
        }
    }
}

float Route::distanceFrom(const Geo::Point& p) const
{
    const Geo::Plane plane(p);
    float nearest = FLT_MAX;
    for (size_t i = 1; i < mSize; ++i) {
        if (!mNodes[i].startsLine) {
            nearest = std::min(nearest, plane.squaredDistanceTo(mNodes[i - 1].point, mNodes[i].point));
        }
    }
    return sqrtf(nearest);
}
