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

### Map files

With a map file the ground is coloured by height, and lakes, streams, roads and trails
are drawn under the route. Make one
in your browser with the [map maker](https://dgarrett1-hue.github.io/HikeAstray-Maps/)
([source](https://github.com/dgarrett1-hue/HikeAstray-Maps)), and copy it to
`Apps/HikeAstray/Routes/` beside its route, under the same name: `My hike.gpx` and
`My hike.hmap`. Without one the background is plain.

- The map covers 1 km each side of the route at the three nearest zoom levels, 2 km at
  the next two and 6 km at the widest two. Further away, a nearer view uses the
  coarser map.
- The map is read when it is first shown in a hike. It needs about 95 KB of memory while
  the hike lasts; if there is not enough, the background is plain.

To build on it:

- **Colours and line widths:** the tables in `gui/src/widgets/MapPainter.cpp`. Keep
  HikeAstray-Maps' previews (`hikemap/preview.py`) in step.
- **Another background:** write a `MapBackground` (`gui/widgets/MapBackground.hpp`) and
  give it to `RouteMap::setBackground()`.
- **Zoom levels:** edit the table in `gui/model/MapZoom.hpp`, and the line widths with it.

## Store description

The text for the UNA Watch app store. Edit it here first, then paste it into the store.

```text
Follow a GPX route on your UNA Watch, and get a warning when you stray too far from it.

FEATURES
- Your route and the path you've walked, on a map that turns with you
- Seven zoom levels, from 50 m to 5 km around you
- A sound and vibration when you go off route, with the distance back to it. Choose a limit from 25 to 500 m, or turn it off.
- Optional background map: ground coloured by height, with lakes, streams, roads and trails

ADD A ROUTE
1. Install HikeAstray, then connect your watch to a computer by USB.
2. Copy your .gpx file to Apps/HikeAstray/Routes on the watch.
3. Eject the watch, open HikeAstray and choose Route.

ADD A MAP (OPTIONAL)
1. On your computer, open https://dgarrett1-hue.github.io/HikeAstray-Maps/
2. Choose your GPX file. Most maps take under a minute.
3. Look at the preview, then download the .hmap file.
4. Copy it to Apps/HikeAstray/Routes, next to your GPX file. The names must match: My hike.gpx and My hike.hmap.
5. Open the route in HikeAstray, start your hike and go to the map page.

It's free, and your GPX file is not uploaded. Without a map file, your route shows on a plain background.

Maps can be wrong or out of date, so don't rely on your watch alone for navigation.

ABOUT
Based on the Hiking app in the UNA SDK and inspired by X-Trail (https://hybridx.club/una). I built it with Claude, from prompts.

Source code: https://github.com/dgarrett1-hue/HikeAstray
Map data © OpenStreetMap contributors

HikeAstray is not made or endorsed by UNA Watch Ltd.
```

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
