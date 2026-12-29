/**
 ******************************************************************************
 * @file    Route.hpp
 * @brief   A route to follow, or the path hiked: one or more lines, in a
 *          fixed amount of memory.
 *
 * Points are added as they are read from a file of any length. Whenever the
 * memory fills up, points that hardly bend the line are dropped
 * (Douglas-Peucker), starting at a 2 m tolerance and doubling it only when
 * that does not free enough. A route that would need more than kMaxToleranceM
 * is refused rather than followed inaccurately. The hiker's own path is only
 * drawn, so it gets kAnyToleranceM and always fits.
 ******************************************************************************
 */

#ifndef ROUTE_HPP
#define ROUTE_HPP

#include <cstddef>
#include <cstdint>
#include <memory>

#include "GeoMath.hpp"

class Route
{
public:
    static constexpr size_t kCapacity      = 8192;   ///< Points; 12 bytes each
    static constexpr size_t kSmallCapacity = 4096;   ///< When there is no memory for kCapacity
    static constexpr float  kMinToleranceM   = 2.0f;
    static constexpr float  kMaxToleranceM   = 16.0f;
    static constexpr float  kAnyToleranceM   = 1.0e6f;

    /// Take the memory for a new, empty route. False if there is not enough.
    bool begin();
    bool begin(size_t capacity, float maxToleranceM = kMaxToleranceM);

    /// Drop the points added so far, but keep the memory.
    void restart();

    /// Add the next point. @p startsLine is true for the first point of a
    /// line: nothing joins it to the point before. False if the route is too
    /// complex to hold.
    bool add(const Geo::Point& p, bool startsLine);

    /// Free the memory.
    void clear();

    bool   isUsable() const { return mHasLine; }   ///< At least one line of two points
    size_t size() const { return mSize; }
    const Geo::Point& point(size_t i) const { return mNodes[i].point; }
    bool   startsLine(size_t i) const { return mNodes[i].startsLine; }
    float  lengthM() const { return mLengthM; }    ///< Of the route as added
    float  toleranceM() const { return mToleranceM; }

    /// Metres from @p p to the nearest point of the route. The route must be usable.
    float distanceFrom(const Geo::Point& p) const;

private:
    struct Node {
        Geo::Point point;
        uint16_t   stack;        ///< Scratch for simplify()
        bool       startsLine;
        bool       keep;         ///< Scratch for simplify()
    };

    bool makeRoom();
    /// Drop points from mNodes[from] on, within the tolerance.
    void simplify(size_t from);
    void markKept(size_t first, size_t last);

    std::unique_ptr<Node[]> mNodes;
    size_t mCapacity   = 0;
    size_t mSize       = 0;
    size_t mSimplified = 0;      ///< Points before this one are already simplified
    float  mToleranceM = kMinToleranceM;
    float  mMaxToleranceM = kMaxToleranceM;
    float  mLengthM    = 0.0f;
    bool   mHasLine    = false;
};

#endif // ROUTE_HPP
