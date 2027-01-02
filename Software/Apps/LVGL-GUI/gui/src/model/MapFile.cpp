/**
 ******************************************************************************
 * @file    MapFile.cpp
 * @brief   Reads .hmap files (see MapFile.hpp).
 ******************************************************************************
 */

#include "gui/model/MapFile.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <new>

#define LOG_MODULE_PRX      "MapFile"
#define LOG_MODULE_LEVEL    LOG_LEVEL_INFO
#include "SDK/UnaLogger/Logger.h"

namespace
{

constexpr uint16_t kVersion       = 1;
constexpr size_t   kMaxLineBytes  = 4096;
constexpr size_t   kMaskBytes     = MapFile::kMask * MapFile::kMask / 8;
constexpr size_t   kHeightBytes   = MapFile::kSamples * MapFile::kSamples;
constexpr uint32_t kMaxTiles      = 65536;     // of a level: 250 x 250 km of the finest

// As in the file. The watch is little-endian too.
struct Header {
    char     magic[4];
    uint16_t version;
    uint16_t headerSize;
    uint32_t fileSize;
    uint32_t crc;
    int16_t  baseM;
    uint16_t step;
    uint8_t  levels;
    uint8_t  bands;
    uint8_t  cells;
    uint8_t  reserved;
    uint8_t  bandStart[8];
    uint8_t  reserved2[32];
};
static_assert(sizeof(Header) == 64, "Header must match the file");

struct LevelEntry {
    int32_t  lat, lon;
    uint32_t tileLat, tileLon;
    uint16_t cols, rows;
    uint16_t maxRadiusM, cellM;
    uint32_t index;
    uint32_t reserved;
};
static_assert(sizeof(LevelEntry) == 32, "LevelEntry must match the file");

struct IndexEntry {
    uint32_t offset, size;
};

struct TileHeader {
    uint32_t crc;
    uint16_t lines, points;
    uint8_t  hasWater;
    uint8_t  reserved[3];
};
static_assert(sizeof(TileHeader) == 12, "TileHeader must match the file");
static_assert(sizeof(TileHeader) + kMaxLineBytes + kMaskBytes + kHeightBytes <= MapFile::kMaxTileSize,
              "The largest tile must fit its buffer");

/// CRC-32 as in zip files.
uint32_t crc32(const void* data, size_t size, uint32_t crc = 0)
{
    static constexpr uint32_t kTable[16] = {
        0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
        0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C,
    };
    crc = ~crc;
    for (auto p = static_cast<const uint8_t*>(data); size > 0; --size, ++p) {
        crc ^= *p;
        crc = (crc >> 4) ^ kTable[crc & 15];
        crc = (crc >> 4) ^ kTable[crc & 15];
    }
    return ~crc;
}

/// From one coordinate to another, the short way round.
int32_t difference(int32_t to, int32_t from)
{
    return static_cast<int32_t>(static_cast<uint32_t>(to) - static_cast<uint32_t>(from));
}

int32_t floorDiv(int32_t a, uint32_t b)
{
    const auto d = static_cast<int32_t>(b);
    return a / d - (a % d < 0 ? 1 : 0);
}

} // namespace

bool MapFile::Level::has(int32_t col, int32_t row) const
{
    if (col < 0 || row < 0 || col >= cols || row >= rows) {
        return false;
    }
    const uint32_t i = static_cast<uint32_t>(row) * cols + static_cast<uint32_t>(col);
    return (present[i / 8] >> (i % 8) & 1) != 0;
}

bool MapFile::open(const char* routeFile)
{
    if (strncmp(routeFile, mRouteFile, sizeof(mRouteFile)) == 0) {
        return isOpen();
    }
    close();
    snprintf(mRouteFile, sizeof(mRouteFile), "%s", routeFile);
    const size_t len = strlen(mRouteFile);
    if (len < 5) {
        return false;   // no route
    }
    snprintf(mPath, sizeof(mPath), "Routes/%.*s.hmap", static_cast<int>(len - 4), mRouteFile);
    if (!mKernel.fs.exist(mPath)) {
        LOG_INFO("No map for this route\n");
        return false;
    }

    const bool ok = openFile() && readHeader();
    closeFile();
    if (!ok) {
        mLevelCount = 0;
        LOG_WARNING("Can't use %s\n", mPath);
        return false;
    }
    for (Slot& slot : mSlots) {
        slot.data.reset(new (std::nothrow) uint32_t[kMaxTileSize / 4]);
        if (!slot.data) {
            LOG_WARNING("No memory for the map\n");
            for (Slot& s : mSlots) {
                s.data.reset();
            }
            mLevelCount = 0;
            return false;
        }
    }
    LOG_INFO("Map ready: %s\n", mPath);
    return true;
}

void MapFile::close()
{
    closeFile();
    mRouteFile[0] = '\0';
    mLevelCount   = 0;
    for (Level& level : mLevels) {
        level.present.reset();
    }
    for (Slot& slot : mSlots) {
        slot = Slot();
    }
}

bool MapFile::openFile()
{
    mFile = mKernel.fs.file(mPath);
    if (!mFile || !mFile->open(false, false)) {
        mFile.reset();
        return false;
    }
    return true;
}

void MapFile::closeFile()
{
    if (mFile) {
        mFile->close();
        mFile.reset();
    }
}

bool MapFile::readAt(size_t offset, void* to, size_t size)
{
    size_t got = 0;
    return mFile->seek(offset) && mFile->read(static_cast<char*>(to), size, got) && got == size;
}

bool MapFile::readHeader()
{
    Header header;
    if (!readAt(0, &header, sizeof(header)) || memcmp(header.magic, "HMAP", 4) != 0) {
        return false;
    }
    if (header.version != kVersion || header.headerSize != sizeof(Header) || header.cells != kCells ||
        header.levels == 0 || header.levels > kMaxLevels || header.bands == 0 || header.bands > kMaxBands + 1) {
        LOG_WARNING("Map of an unknown version\n");
        return false;
    }
    mFileSize = mFile->size();
    if (header.fileSize != mFileSize) {
        LOG_WARNING("The map is incomplete\n");
        return false;
    }
    LevelEntry entries[kMaxLevels];
    const size_t tableSize = header.levels * sizeof(LevelEntry);
    if (!readAt(sizeof(header), entries, tableSize)) {
        return false;
    }
    const uint32_t crc = header.crc;
    header.crc = 0;
    if (crc32(entries, tableSize, crc32(&header, sizeof(header))) != crc) {
        LOG_WARNING("The map is damaged\n");
        return false;
    }
    mBandCount = static_cast<uint8_t>(header.bands - 1);
    memcpy(mBands, header.bandStart, sizeof(mBands));

    for (uint8_t i = 0; i < header.levels; ++i) {
        const LevelEntry& e = entries[i];
        Level& level = mLevels[i];
        level.origin     = { e.lat, e.lon };
        level.tileLat    = e.tileLat;
        level.tileLon    = e.tileLon;
        level.cols       = e.cols;
        level.rows       = e.rows;
        level.maxRadiusM = e.maxRadiusM;
        level.index      = e.index;
        // The sizes are limited so that view() cannot overflow.
        if (e.tileLat < kMask || e.tileLon < kMask || e.tileLat > (1u << 28) || e.tileLon > (1u << 28) ||
            !readIndex(level)) {
            return false;
        }
    }
    mLevelCount = header.levels;
    return true;
}

bool MapFile::readIndex(Level& level)
{
    const uint32_t count = static_cast<uint32_t>(level.cols) * level.rows;
    if (count == 0 || count > kMaxTiles) {
        return false;
    }
    level.present.reset(new (std::nothrow) uint8_t[(count + 7) / 8]());
    if (!level.present) {
        return false;
    }
    IndexEntry entries[64];
    for (uint32_t i = 0; i < count; i += 64) {
        const uint32_t n = std::min<uint32_t>(64, count - i);
        if (!readAt(level.index + i * sizeof(IndexEntry), entries, n * sizeof(IndexEntry))) {
            return false;
        }
        for (uint32_t k = 0; k < n; ++k) {
            if (entries[k].offset != 0) {
                level.present[(i + k) / 8] |= static_cast<uint8_t>(1u << ((i + k) % 8));
            }
        }
    }
    return true;
}

bool MapFile::readTile(Slot& slot)
{
    const Level& level = mLevels[slot.level];
    IndexEntry entry;
    const uint32_t i = static_cast<uint32_t>(slot.row) * level.cols + static_cast<uint32_t>(slot.col);
    if (!readAt(level.index + i * sizeof(entry), &entry, sizeof(entry)) ||
        entry.size < sizeof(TileHeader) || entry.size > kMaxTileSize ||
        !readAt(entry.offset, slot.data.get(), entry.size)) {
        return false;
    }
    const auto* bytes  = reinterpret_cast<const uint8_t*>(slot.data.get());
    const auto* header = reinterpret_cast<const TileHeader*>(bytes);
    if (crc32(bytes + 4, entry.size - 4) != header->crc) {
        return false;
    }
    const size_t pointsAt  = sizeof(TileHeader) + header->lines * sizeof(Line);
    const size_t waterAt   = pointsAt + header->points * sizeof(Point);
    const size_t heightsAt = waterAt + (header->hasWater ? kMaskBytes : 0);
    if (waterAt > sizeof(TileHeader) + kMaxLineBytes || heightsAt + kHeightBytes > entry.size) {
        return false;
    }
    Tile& tile = slot.tile;
    tile.lines     = reinterpret_cast<const Line*>(bytes + sizeof(TileHeader));
    tile.lineCount = header->lines;
    tile.points    = reinterpret_cast<const Point*>(bytes + pointsAt);
    tile.water     = header->hasWater ? bytes + waterAt : nullptr;
    tile.heights   = bytes + heightsAt;
    size_t points = 0;
    for (uint16_t k = 0; k < tile.lineCount; ++k) {
        points += tile.lines[k].points;
    }
    return points == header->points;
}

const MapFile::View* MapFile::view(const Geo::Point& centre, float radiusM)
{
    // The first level meant for this view that has the hiker's tile.
    int8_t  which = -1;
    int32_t dLat = 0, dLon = 0;
    for (uint8_t i = 0; i < mLevelCount && which < 0; ++i) {
        const Level& level = mLevels[i];
        dLat = difference(centre.lat, level.origin.lat);
        dLon = difference(centre.lon, level.origin.lon);
        if (static_cast<float>(level.maxRadiusM) >= radiusM &&
            level.has(floorDiv(dLon, level.tileLon), floorDiv(dLat, level.tileLat))) {
            which = static_cast<int8_t>(i);
        }
    }
    if (which < 0) {
        return nullptr;
    }

    const Level& level = mLevels[which];
    // The view's south-west corner, in units.
    const Geo::Plane  plane(centre);
    const Geo::Point  low = plane.fromPlane({ -radiusM, -radiusM });
    const int32_t     row0 = floorDiv(dLat + difference(low.lat, centre.lat), level.tileLat);
    const int32_t     col0 = floorDiv(dLon + difference(low.lon, centre.lon), level.tileLon);
    mView = View();
    mView.tileLat = level.tileLat;
    mView.tileLon = level.tileLon;
    mView.corner  = { static_cast<int32_t>(static_cast<uint32_t>(level.origin.lat) + static_cast<uint32_t>(row0) * level.tileLat),
                      static_cast<int32_t>(static_cast<uint32_t>(level.origin.lon) + static_cast<uint32_t>(col0) * level.tileLon) };

    // Keep what is in memory already, then read the rest in place of the others.
    Slot* found[kAcross][kAcross] = {};
    for (Slot& slot : mSlots) {
        const int32_t r = slot.row - row0;
        const int32_t c = slot.col - col0;
        slot.needed = slot.level == which && r >= 0 && r < kAcross && c >= 0 && c < kAcross;
        if (slot.needed) {
            found[r][c] = &slot;
        }
    }
    bool tried = false;
    for (int r = 0; r < kAcross; ++r) {
        for (int c = 0; c < kAcross; ++c) {
            if (!found[r][c] && level.has(col0 + c, row0 + r)) {
                Slot* slot = std::find_if(std::begin(mSlots), std::end(mSlots), [](const Slot& s) { return !s.needed; });
                slot->level  = which;
                slot->col    = col0 + c;
                slot->row    = row0 + r;
                slot->needed = true;
                if (!tried) {
                    tried = true;
                    if (openFile() && mFile->size() != mFileSize) {
                        closeFile();   // not the map that was opened
                    }
                }
                // One that can't be read stays blank until the hiker has left it.
                slot->good = mFile && readTile(*slot);
                if (!slot->good) {
                    LOG_WARNING("Can't read a map tile\n");
                }
                found[r][c] = slot;
            }
            mView.tiles[r][c] = found[r][c] && found[r][c]->good ? &found[r][c]->tile : nullptr;
        }
    }
    closeFile();
    return &mView;
}
