# HikeAstray

A hiking app for the UNA Watch. Pick a GPX route on the watch, follow it on a
map, and be warned when you stray too far from it.

HikeAstray is not made or endorsed by UNA Watch Ltd.

## Adding routes

1. Connect the watch by USB, copy the folder `Output/HikeAstray` into `Apps/`
   on its drive, eject the drive and restart the watch. The app creates its
   `Routes` folder shortly after the watch starts.
2. Connect the watch by USB and copy your `.gpx` files to
   `Apps/HikeAstray/Routes/`.
3. Eject the drive, open the app and choose **Route**.

- Tracks are used first; a file with no track uses its route points. Waypoints
  are ignored.
- The list shows the first 50 files by name. Names can be up to 99 bytes long.
- Long routes are simplified to fit in memory, normally by 2 m and never by
  more than about 30 m. A route that would need more is refused.

## During a hike

- **Warning:** three falling notes and a vibration once three GPS positions in a
  row are further from the route than the limit. It repeats every 5 minutes.
  Each time, the map opens, with "Off route" and the distance to the route across
  the top for as long as you are off it.
- **Back on route:** two rising notes, once you are within 80% of the limit. The text goes.
- **Mute:** R1 on the map while you are off the route, or **Mute Route** in the pause menu. It lasts until
  you are back on the route; the next time you leave it, you are warned again.
- Nothing is checked while the hike is paused or GPS has no fix.
- A hike started away from the route warns straight away.

The limit is **Settings > Off Route**: off, 25, 50 (default), 100, 200 or 500 m
(75, 150, 300, 600 or 1500 ft).

## Map

The last of the hike pages (L1 from the first page) shows the route in blue and
your path in green. You are the red arrow in the middle, and your direction of
travel is up. Until you have walked about 10 m a dot is shown instead, with north
up; when you stand still the map keeps its last direction.

**Zoom** (R2) shows the zoom keys: L1 zooms in, L2 out, R2 closes them. There are
seven levels, from 50 m to 5 km around you. R2 marks laps on the other pages
only; on the map, use **Lap** in the pause menu.

To build on it:

- **Topographic colours:** write another `MapBackground`
  (`gui/widgets/MapBackground.hpp`) and give it to `RouteMap::setBackground()`.
  Its `draw()` gets the area to fill, the zoom level, and a projection that gives
  the coordinates under any pixel. The app has no elevation data yet.
- **Zoom levels:** edit the table in `gui/model/MapZoom.hpp`.

## Building

```bash
export UNA_SDK=/path/to/una-sdk
cmake -G Ninja -S Software/Apps/HikeAstray-CMake -B build && cmake --build build   # Output/HikeAstray/HikeAstray.uapp
cmake -S Tests -B build-tests && cmake --build build-tests && ctest --test-dir build-tests
```

The simulator is in `Software/Apps/LVGL-GUI/simulator`; `sample/off-route.txt`
there plays a hike that leaves its route and comes back.

`Resources/src/make_icons.py` draws the app's icons.

## Licence

[MIT](LICENSE). HikeAstray is based on the Hiking example of the
[UNA SDK](https://github.com/UNAWatch/una-sdk), Copyright (c) 2026 UNA Watch Ltd,
also under the MIT License. The other software and fonts it includes are listed in
[THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt). The watch shows the notices
under **Settings > About**.
