/**
 ******************************************************************************
 * @file    RouteLibrary.cpp
 * @brief   The Routes folder (see RouteLibrary.hpp).
 ******************************************************************************
 */

#include "RouteLibrary.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <new>

#define LOG_MODULE_PRX      "RouteLibrary"
#define LOG_MODULE_LEVEL    LOG_LEVEL_INFO
#include "SDK/UnaLogger/Logger.h"

namespace
{

char lower(char c)
{
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

int compareNoCase(const char* a, const char* b)
{
    while (*a != '\0' && lower(*a) == lower(*b)) {
        ++a;
        ++b;
    }
    return static_cast<int>(static_cast<unsigned char>(lower(*a))) -
           static_cast<int>(static_cast<unsigned char>(lower(*b)));
}

bool isGpx(const SDK::Interface::IFileSystem::ObjectInfo& item)
{
    // Names with a leading dot include the "._name.gpx" files macOS leaves
    // beside each file it copies.
    const size_t len = strlen(item.name);
    return !item.isDir && !item.isHidden && item.name[0] != '.' && len > 4 &&
           compareNoCase(item.name + len - 4, ".gpx") == 0;
}

} // namespace

bool RouteLibrary::createFolder()
{
    if (!mKernel.fs.mkdir(kFolder)) {
        LOG_ERROR("Can't create the %s folder\n", kFolder);
        return false;
    }
    return true;
}

void RouteLibrary::scan()
{
    mNames.clear();
    std::unique_ptr<SDK::Interface::IDirectory> dir = mKernel.fs.dir(kFolder);
    if (!dir || !dir->open()) {
        LOG_WARNING("Can't open the %s folder\n", kFolder);
        return;
    }
    const auto before = [](const Name& a, const Name& b) { return compareNoCase(a.text, b.text) < 0; };

    SDK::Interface::IFileSystem::ObjectInfo item{};
    while (dir->readNext(item)) {
        if (!isGpx(item)) {
            continue;
        }
        Name name;
        if (strlen(item.name) >= sizeof(name.text)) {
            LOG_WARNING("File name too long: %s\n", item.name);
            continue;
        }
        strcpy(name.text, item.name);
        mNames.insert(std::upper_bound(mNames.begin(), mNames.end(), name, before), name);
        if (mNames.size() > kMaxFiles) {
            mNames.pop_back();
            LOG_WARNING("More than %u routes; the last are left out\n", static_cast<unsigned>(kMaxFiles));
        }
    }
    dir->close();
}

void RouteLibrary::startLoading(const char* name)
{
    finish(RouteLoad::None);
    if (name[0] == '\0') {
        return;
    }

    char path[Settings::kRouteFileSize + 16];
    snprintf(path, sizeof(path), "%s/%s", kFolder, name);
    if (!mKernel.fs.exist(path)) {
        LOG_WARNING("%s is gone\n", path);
        mState = RouteLoad::NotFound;
        return;
    }
    mLoader.reset(new (std::nothrow) Loader(mRoute));
    if (!mLoader || !mRoute.begin()) {
        finish(RouteLoad::NoMemory);
        return;
    }
    mLoader->file = mKernel.fs.file(path);
    if (!mLoader->file || !mLoader->file->open(false, false)) {
        finish(RouteLoad::ReadError);
        return;
    }
    mState = RouteLoad::Loading;
}

void RouteLibrary::continueLoading()
{
    if (mState != RouteLoad::Loading) {
        return;
    }
    size_t size = 0;
    if (!mLoader->file->read(mLoader->buffer, sizeof(mLoader->buffer), size)) {
        finish(RouteLoad::ReadError);
        return;
    }
    if (!mLoader->reader.feed(mLoader->buffer, size)) {
        finish(RouteLoad::TooComplex);
        return;
    }
    if (size == sizeof(mLoader->buffer)) {
        return;   // there may be more
    }
    finish(!mLoader->reader.isComplete() ? RouteLoad::Incomplete
           : !mRoute.isUsable()          ? RouteLoad::NoRoute
                                         : RouteLoad::Ready);
}

void RouteLibrary::finish(RouteLoad state)
{
    if (mLoader && mLoader->file && mLoader->file->isOpen()) {
        mLoader->file->close();
    }
    mLoader.reset();
    if (state != RouteLoad::Ready) {
        mRoute.clear();
    } else {
        LOG_INFO("Route ready: %.0f m, %u points, simplified to %.0f m\n", mRoute.lengthM(),
                 static_cast<unsigned>(mRoute.size()), mRoute.toleranceM());
    }
    if (state > RouteLoad::Ready) {
        LOG_WARNING("Route not loaded: %u\n", static_cast<unsigned>(state));
    }
    mState = state;
}
