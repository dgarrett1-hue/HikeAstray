/**
 ******************************************************************************
 * @file    MapFile.hpp
 * @brief   The map of a route: the .hmap file beside the .gpx, and the tiles
 *          of it around the hiker.
 *
 * HikeAstray-Maps makes the files and describes them in docs/format.md. Only
 * the tiles on screen are in memory. The file is open only while tiles are
 * read, as the watch may lend its drive to a computer at any time.
 ******************************************************************************
 */

#ifndef MAP_FILE_HPP
#define MAP_FILE_HPP

#include <cstddef>
#include <cstdint>
#include <memory>

#include "SDK/Kernel/Kernel.hpp"

#include "GeoMath.hpp"
#include "Settings.hpp"

class MapFile
{
public:
    static constexpr int      kCells       = 64;      ///< Elevation cells along a tile
    static constexpr int      kSamples     = kCells + 1;
    static constexpr int      kMask        = 128;     ///< Water mask cells along a tile
    static constexpr int      kExtent      = 32768;   ///< Line coordinates along a tile
    static constexpr size_t   kMaxBands    = 8;       ///< Without the first
    static constexpr uint8_t  kMaxLevels   = 4;
    static constexpr int      kAcross      = 3;       ///< A view reaches into no more tiles than this, each way
    static constexpr size_t   kMaxTileSize = 10384;

    struct Line {
        uint8_t  kind;
        uint8_t  reserved;
        uint16_t points;
    };
    struct Point {
        uint16_t east, north;
    };

    /// A tile in memory. Rows go from the south, and each from the west.
    struct Tile {
        const Line*    lines     = nullptr;
        uint16_t       lineCount = 0;
        const Point*   points    = nullptr;
        const uint8_t* water     = nullptr;   ///< kMask x kMask bits, or null for a dry tile
        const uint8_t* heights   = nullptr;   ///< kSamples x kSamples
    };

    /// The tiles under a view: a block of kAcross x kAcross, some of them null.
    struct View {
        const Tile* tiles[kAcross][kAcross] = {};   ///< [row][column]
        Geo::Point  corner;                         ///< South-west corner of the block
        uint32_t    tileLat = 0;                    ///< Size of a tile, in coordinate units
        uint32_t    tileLon = 0;
    };

    explicit MapFile(const SDK::Kernel& kernel) : mKernel(kernel) {}

    /// Use the map of a route, by the name of its GPX file. Does nothing if it
    /// is the one in use, also when that has no map. False without a map.
    bool open(const char* routeFile);
    /// Forget the map and free its memory.
    void close();
    bool isOpen() const { return mLevelCount > 0; }

    /// Bring in the tiles around @p centre, from the level made for a view this
    /// wide. Null if the map does not reach here. Valid until the next call.
    const View* view(const Geo::Point& centre, float radiusM);

    uint8_t        bandCount() const { return mBandCount; }   ///< Without the first
    const uint8_t* bands() const { return mBands; }           ///< Where each starts, as a tile's heights

private:
    struct Level {
        Geo::Point origin;
        uint32_t   tileLat, tileLon;
        uint16_t   cols, rows;
        uint16_t   maxRadiusM;
        uint32_t   index;                      ///< Offset in the file
        std::unique_ptr<uint8_t[]> present;    ///< A bit for each tile
        bool has(int32_t col, int32_t row) const;
    };
    struct Slot {
        int8_t  level = -1;                    ///< -1: free
        int32_t col = 0, row = 0;
        bool    needed = false;
        bool    good   = false;                ///< False if the tile could not be read
        std::unique_ptr<uint32_t[]> data;
        Tile    tile;
    };
    static constexpr size_t kSlots = kAcross * kAcross;

    bool readHeader();
    bool readIndex(Level& level);
    bool readTile(Slot& slot);
    bool openFile();
    void closeFile();
    bool readAt(size_t offset, void* to, size_t size);

    const SDK::Kernel& mKernel;
    char     mRouteFile[Settings::kRouteFileSize] {};
    char     mPath[Settings::kRouteFileSize + 16] {};
    std::unique_ptr<SDK::Interface::IFile> mFile;
    size_t   mFileSize = 0;
    Level    mLevels[kMaxLevels];
    uint8_t  mLevelCount = 0;
    uint8_t  mBands[kMaxBands] {};
    uint8_t  mBandCount = 0;
    Slot     mSlots[kSlots];
    View     mView;
};

#endif // MAP_FILE_HPP
