/**
 ******************************************************************************
 * @file    RouteLibrary.hpp
 * @brief   The Routes folder: which GPX files it holds, and reading one.
 *
 * The folder is in the app's own folder on the watch, Apps/<app>/Routes, where
 * the user copies files over USB. Loading works in steps so that the service
 * keeps answering messages while it reads a large file.
 ******************************************************************************
 */

#ifndef ROUTE_LIBRARY_HPP
#define ROUTE_LIBRARY_HPP

#include <cstddef>
#include <memory>
#include <vector>

#include "SDK/Kernel/Kernel.hpp"

#include "GpxReader.hpp"
#include "Route.hpp"
#include "RouteStatus.hpp"
#include "Settings.hpp"

class RouteLibrary
{
public:
    static constexpr const char* kFolder   = "Routes";
    static constexpr size_t      kMaxFiles = 50;

    explicit RouteLibrary(const SDK::Kernel& kernel)
        : mKernel(kernel)
    {
    }

    /// Create the Routes folder if it is not there.
    bool createFolder();

    /// List the folder: the first kMaxFiles names in alphabetical order.
    void scan();
    size_t      count() const { return mNames.size(); }
    const char* name(size_t index) const { return mNames[index].text; }

    /// Start loading a file of the folder; an empty name unloads the route.
    void startLoading(const char* name);
    /// Read some more. Call while state() is Loading.
    void continueLoading();

    RouteLoad    state() const { return mState; }
    const Route& route() const { return mRoute; }

private:
    struct Name {
        char text[Settings::kRouteFileSize];
    };
    /// What is only needed while loading.
    struct Loader {
        explicit Loader(Route& route) : reader(route) {}
        std::unique_ptr<SDK::Interface::IFile> file;
        GpxReader reader;
        char      buffer[2048];
    };

    void finish(RouteLoad state);

    const SDK::Kernel&      mKernel;
    std::vector<Name>       mNames;
    Route                   mRoute;
    std::unique_ptr<Loader> mLoader;
    RouteLoad               mState = RouteLoad::None;
};

#endif // ROUTE_LIBRARY_HPP
