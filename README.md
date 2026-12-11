# SimpleTools for OBS Studio

[Italiano](README.it.md)

Simple tools for clean layouts in OBS Studio: one filter, **Style**, for rounded corners, stroke, shadow, glow and blur, and a small panel that aligns, distributes and arranges the elements of a scene, copies their style and transform, and draws rulers, a grid and guides in the preview.

- **Style filter**: blur, rounded corners (one radius for all, or one per corner), stroke (outside, centre or inside), drop shadow (colour, distance, angle, softness, spread), outer glow and inner glow. One filter for everything, computed on the GPU. For sources and scenes.
- **The content stays where it is.** Stroke, shadow and glow need room outside the source: the filter grows the source by that room and moves its scene items back by the same amount, so the content does not move. Turning the filter off or removing it puts everything back.
- **SimpleTools panel**: four buttons, **Align**, **Arrange**, **Copy and paste** and **Guides**. Each opens its category's page inside the panel, which stays open while you work until you go back with its ×.
- **Align**: to the canvas, the selection or the canvas less a margin; left, centre, right, top, middle, bottom.
- **Arrange**: distribute horizontally or vertically, same width and same height, crop to proportions (16:9, 4:3, 1:1, 4:5, 9:16), and the layouts grid, in a row, in a column, main and column, column and main. Elements scale up or down without distortion.
- **Copy and paste**: an element's style, or its transform (position, size, rotation, crop), onto other elements.
- **Guides** in OBS's preview, never in the output: rulers beside the preview (they never cover any of it), guides dragged from the rulers, thirds, centre, safe areas and a grid; **Snap** puts the element you are dragging on the nearest line or on another element's edge or centre.
- Each panel command is one step of OBS's undo.
- Works with [FlyingLayers](https://github.com/YearNorth/flying-layers): it shows the sources with their filters, at the grown size.

Requires OBS Studio 33.0.1 on macOS (Apple Silicon) or Windows (x64, or ARM64 with native ARM64 OBS).

SimpleTools is **free and open source** (GPL-2.0-or-later), with no account or activation. If it is useful to you, you can support its development with an optional payment on [yearnorth.com](https://yearnorth.com/en/simple-tools#get-plugin) or on [Buy Me a Coffee](https://buymeacoffee.com/yearnorth): nothing changes in the plugin.

## Download

Get the latest version from [Releases](https://github.com/YearNorth/simple-tools/releases/latest):

| System | File |
| --- | --- |
| macOS, Apple Silicon | `SimpleTools-<version>-macOS-arm64.zip` |
| Windows x64 (also Windows on ARM with OBS x64) | `SimpleTools-<version>-Windows-x64.zip` |
| Windows on ARM with native ARM64 OBS | `SimpleTools-<version>-Windows-arm64.zip` |

`SHA256SUMS.txt` lists the checksums of the downloads; it is not a digital signature. There is no package for Intel Macs or Linux. What has been tried on which system: [COMPATIBILITY.md](docs/COMPATIBILITY.md).

## Install

**macOS.** Close OBS, then copy `simple-tools.plugin` into `~/Library/Application Support/obs-studio/plugins/`. The package has an ad hoc signature and is not notarized: if macOS blocks it, open **System Settings → Privacy & Security** and choose **Open Anyway**, or run `xattr -cr` on `simple-tools.plugin`.

**Windows.** Close OBS, then copy the `simple-tools` folder into `C:\ProgramData\obs-studio\plugins\`, so that `C:\ProgramData\obs-studio\plugins\simple-tools\bin\64bit\simple-tools.dll` exists. For portable OBS use the `plugins` folder in its root. The DLL has no Authenticode signature.

Restart OBS.

## Usage

1. **Style**: right click a source or a scene → **Filters** → **+** → **SimpleTools** (the Style filter's name in the list of filters). Turn on the groups you need: Rounded corners, Stroke, Shadow, Outer glow, Inner glow, Blur.
2. **Panel**: **Docks → SimpleTools**. Select one or more elements in the scene, open **Align**, choose what to align to and press a button.

The full guide is in [English](docs/GUIDE_EN.md) and [Italian](docs/GUIDA_IT.md).

The panel is small: one button per category opens its commands in a page in the buttons' place, which stays open until you go back with its ×. Hold the pointer over an icon to read its name.

| Panel | What it does |
| --- | --- |
| Align | Align to Canvas, Selection (one element alone goes to the canvas) or Margins (the canvas less a margin in pixels); left, centre horizontally, right, top, centre vertically, bottom |
| Arrange | Distribute horizontally or vertically with equal spacing; Same width, Same height (as the largest); Proportions: crop to 16:9, 4:3, 1:1, 4:5 or 9:16, or remove the crop; Grid, In a row, In a column, Main and column, Column and main, inside the Align to reference, with the **Spacing** between elements |
| Copy and paste | Style: Copy, Paste. Transform: Copy, Paste, as in OBS's menu |
| Guides | Show (the eye); Rulers (with the button that removes all guides), Thirds, Centre, Safe areas (93 % and 90 %), Grid (columns × rows), Snap while dragging |
| i | About |

| Style filter | |
| --- | --- |
| Rounded corners | Same radius for all corners, or one per corner |
| Stroke | Colour with opacity, width, position (outside, centre, inside) |
| Shadow | Colour with opacity, distance, angle of the light, softness, spread |
| Outer glow, Inner glow | Colour with opacity, radius, intensity |
| Blur | Radius from 0 to 200 px; the source stays solid to its edges |
| Grow the area… | On: the source grows so nothing is cut, the content stays in place. Off: the effects stay inside the source |

## Build from source

The release packages are built and checked by the maintainer, then published on [Releases](https://github.com/YearNorth/simple-tools/releases) with their checksums. The repository has no CI builds.

Everything builds from a Mac with the Command Line Tools (no Xcode): macOS against OBS 33.0.1 installed in `/Applications/OBS.app`, Windows as a cross build with clang-cl, lld and the Microsoft SDKs downloaded by xwin. Dependency hashes are pinned in the scripts.

```sh
python3 scripts/bootstrap-macos.py
cmake -S . -B build-release-mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0
cmake --build build-release-mac --parallel 6
ctest --test-dir build-release-mac
```

```sh
scripts/bootstrap-windows-cross.sh        # add "arm64" for Windows ARM64
cmake -S . -B build-release-win -DCMAKE_TOOLCHAIN_FILE=cmake/windows-clang-cl.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-release-win --parallel 6
scripts/check-windows-dll.sh build-release-win/simple-tools.dll
```

With `-DSIMPLETOOLS_RENDER_CHECK=ON` the Mac build also makes `st-render-check`, which draws the filters with the libobs of the installed OBS, without its window, and checks the pixels (`tests/render-check.cpp`).

`python3 scripts/package-release.py` builds the packages and `SHA256SUMS.txt` in `release/<version>`.

## License

GPL-2.0-or-later, see [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). SimpleTools is a YearNorth product, an independent project not affiliated with OBS Studio. OBS and related marks belong to their respective owners.
