# Development

## Windows

You need the Visual Studio C++ build tools with CMake and Ninja, and Qt 6.8 or newer for MSVC 2022 64-bit (the base kit is enough). `tools\dev.ps1` finds Qt in `C:\Qt` or `%USERPROFILE%\deskbud-tools\Qt`; otherwise set `QT_ROOT` to the `msvc2022_64` folder.

```powershell
tools\dev.ps1 build
tools\dev.ps1 test
tools\dev.ps1 run
```

Add `-Config debug` for a debug build. Output goes to `build\<config>\bin`.

## Linux

On Ubuntu or Debian:

```sh
sudo apt install g++ cmake ninja-build pkg-config qt6-base-dev qt6-declarative-dev qt6-svg-dev qt6-svg-plugins \
    libqt6sql6-sqlite libxcb1-dev libxcb-shape0-dev libgl-dev \
    qml6-module-qtquick-{controls,dialogs,effects,layouts,shapes,templates,window} qml6-module-qtqml-workerscript \
    qml6-module-qtcore qml6-module-qt-labs-folderlistmodel
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build/release
QT_QPA_PLATFORM=offscreen ctest --test-dir build/release
```

A C++23 compiler with `std::expected` is required (GCC 13 or newer).

## Running without touching your own Buds

Set `DESKBUD_DATA_DIR` to a scratch folder. It separates settings, saved Buds, logs and the single-instance lock.

| Argument | Effect |
| --- | --- |
| `--stats` | Logs CPU, memory, update rate and vertex count every five seconds |
| `--spawn [id]` | Adds a Bud |
| `--hide`, `--show`, `--quit` | Control the running instance |

`DeskBudStudio` sits next to the runtime and starts it when needed. `--page <name>` opens `home`, `buds`, `editor`, `animation`, `workshop`, `active` or `settings`, and the path of a `.deskbud` or `.budanim` file opens that file.

Logs are in the `logs` folder of the data directory.

## Reviewing animation

`budsheet` draws clips to an image without opening a window:

```powershell
build\release\bin\budsheet.exe resources\characters\bub sheet.png clips walk wave
build\release\bin\budsheet.exe resources\characters\bub drag.png drag
```

`tools\readme-media.ps1` uses the same tool to film the README pictures in `docs/images`. The scenes are scripted in `tools/budsheet/Film.cpp`.

## Tests

Tests are in `tests/`, one executable per area. The engine has no dependency on a display, so a companion can be simulated for ten minutes in a fraction of a second; see `tst_companion.cpp`. Add a test there when fixing behaviour. `tst_studio.cpp` drives the character editor without its interface, `tst_animationeditor.cpp` does the same for the Animation Studio and the Workshop, `tst_package.cpp` feeds damaged and hostile archives to the package reader, and `tst_ipc.cpp` covers the connection between the two programs. Each suite also writes its results to `build/<config>/tests/<name>.txt`.

Things that need a real desktop are checked by hand before a release: transparency, clicks passing through around the character, focus staying where it was, crossing monitors, hiding for fullscreen applications, and menus on each monitor scale.

## Conventions

- QML files share one flat module. Colours, sizes and durations come from `Theme.qml`; animations use `Theme.quick` and `Theme.soft`, which are zero when the user turns animations off.
- A setting needs an entry in `Settings::forEach`, a row in `SettingsPage.qml` and its name in `Nav.settingNames` so that search finds it. Its default in `Settings` is also what the reset button goes back to.
- Hints use `Tip` with `shown`, not `visible`, so that they follow the user's tooltip settings.
- `engine/` must not include window or operating system headers; put those in `platform/`.
- Failures that can be recovered from return `Result<T>`. Messages are written for the person who will read them.
- Simulation code works in rig units and seconds; convert to pixels at the edge.
- Anything random takes a seeded `Random`, so tests are repeatable.
- The build is free of warnings on MSVC `/W4` and GCC `-Wall -Wextra`.
