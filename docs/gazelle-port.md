# Gazelle FEL port

Forked from djnice/vlc-fel-android at `8a6fbbe37b4ce2b655954155fb50d5e20518c9fe` (VLC FEL v0.2.10-poc). `origin` is signde's fork; `upstream` is djnice's repository.

## Original port checkpoint

Cube 3, Fire OS 7.6.4.6 / PS7646/3550, kernel `5.4.125-ab23`. Original development checkpoint: helper `2026.10.26.30`, player trial v33. These internal checkpoint labels are not published release versions.

The APK was produced by replacing `lib/armeabi-v7a/libdvfelplay.so` in the upstream APK and signing the result. The upstream `vlc/patches` are unchanged; this was not a full VLC rebuild. VLC's `--no-drop-late-frames` option was used.

## Fire OS integration

`kernel/gazelle/` adapts the upstream SC2 helper to Gazelle's native enhancement frames and driver layouts. Guarded hooks correct enhancement-layer recognition, VD2 routing/canvas handling and composer mode. A separate guarded in-memory bypass handles the stock Dolby module's FEL residual rejection check. The stock `dovi_vs12.ko` file is unchanged.

The helper validates exact kernel functions, addresses and layout assumptions before installing hooks. A matching kernel version string or Dolby module hash alone does not establish compatibility. The source-level patch under `kernel/gazelle/reference/` is historical investigation material, not the complete live implementation.

The hooks are loaded for the session; FEL routing is activated for the cooperating player and restored on stop. Frame and fence references are retained until the display releases them. Never force-unload the helper while references remain.

## Seeking and buffer lifetime

The player keeps native enhancement images acquired until the kernel reports display completion. This avoids returning a still-displayed image to the decoder behind an unsignaled release fence. Queue registration is serialized with completion processing, and post-flush preroll is accounted separately from old display-owned frames.

Two retained images improved the diagnostic seek result but limited Art to roughly 30 fps. Three images are accepted by the stock decoder and restore approximately 60 paired frames per second. The user verified normal 4K60 playback and the diagnostic's FEL text staying visible through seeks. Final 24 fps pause/seek tests added no base-only fallbacks or enhancement wait timeouts; final stop reached zero queued/displayed frames and zero helper references.

Some earlier manual and 4K60 seek traces still show brief fallback events. Audio briefly stops and resynchronizes during seeking. Frame-perfect continuity across all files is not established.

## Current test configuration

Helper load parameters:

```
open_driver_fixed=1 debug=1 residual_bypass=1 fel_composer_mode=1
```

Runtime parameters:

```
wait_el=1 residual_unpaired=1 coherent_bl_fallback=1
blank_seek_gaps=0 seek_wait_ms=200
```

Player properties:

```
debug.dvfp.seek_drain_ms=180
debug.dvfp.sc2_buffers=7
debug.dvfp.sc2_images=2
debug.dvfp.seek_preroll=1
debug.dvfp.hold_images=1
debug.dvfp.hold_max=3
debug.dvfp.trace_pacing=0
```

With `hold_images=1`, `hold_max=3` selects the actual retained-image limit. These settings are now supplied by the Fire TV AV module. Its shared FEL device interface accepts compatible players without a package whitelist; ioctl validation and exclusive session ownership remain enforced.

## Current packaging

Fire TV AV v0.2.0 experimental supplies reboot-persistent helpers for PS7702.4965N
and PS7717.5741N. Its maintained helper sources are in `src/fel` in the
[Fire TV AV repository](https://github.com/signde/firetv-passthrough).
The module checks the kernel and stock Dolby binary, waits for the stock driver,
and loads the matching helper. Unsupported kernels stay audio-only.
The original PS7646 research helper here is not the current release payload.
Disable/remove the module and reboot to undo its changes. Never force-unload a
helper during playback.
