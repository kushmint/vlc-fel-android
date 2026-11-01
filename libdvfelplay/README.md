# libdvfelplay on Gazelle

Player-side support for hardware Dolby Vision Profile 7 FEL composition on Fire TV Cube 3. Based on [djnice's library](https://github.com/djnice/vlc-fel-android/tree/main/libdvfelplay).

The VLC patches call the C API in [`include/dvfelplay.h`](include/dvfelplay.h). On Gazelle the library keeps the Profile 7 RPU, extracts the enhancement-layer access units, and decodes them through a second hardware HEVC decoder. Base-layer timestamps and RPU CRCs identify the matching native enhancement frames for the kernel helper.

The tested seek configuration retains native images until the display reports completion, with three acquired images available for 4K60 playback. Release fences and display-owned buffers survive decoder flushes. A short pre-flush drain and bounded frame waits handle the transition to the new playback position.

## Requirements

The matching [Gazelle helper](../kernel/gazelle/) must already be loaded, with access to `/dev/dvfel` granted to the player. The Gazelle path does not run the upstream firmware installer. Without an accessible helper, FEL composition is unavailable.

The test library is built for `armeabi-v7a` / Android API 26. The Cube uses 32-bit applications with an ARM64 kernel.

| Path | Purpose |
|---|---|
| `include/dvfelplay.h` | Player-facing C API |
| `src/dvfelplay.cpp` | Layer extraction, hardware decoder, matching and buffer lifetime |
| `src/module_install.cpp` | Detect the preloaded helper on Gazelle |
| `test/` | Minimal video-only test player and EL decoder probe |
| `tools/mkau.py` | Prepare access units for the minimal test player |

See the [port notes](../docs/gazelle-port.md) for the tested runtime configuration. The inherited build scripts and non-Gazelle paths are retained for reference; they are not Fire OS deployment instructions.

GPL-2.0-or-later.
