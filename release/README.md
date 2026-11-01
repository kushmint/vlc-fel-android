# Fire TV Cube 3 experimental release

Install Fire TV AV v0.2.0 through Magisk on a rooted Gazelle running
7.7.0.2 (PS7702.4965N) or 7.7.1.7 (PS7717.5741N), then reboot. Install the
VLC FEL APK before or after the module. The APK alone does not enable FEL.

Enable digital audio passthrough in VLC and use Fire OS **Best Available** audio.
The package is `org.videolan.vlc.fel`, separate from regular VLC. If an older
VLC FEL build has a different signature, uninstall it before installing this one.
The release key is retained privately for future updates.

24/25 fps FEL, audio and seeking have been tested. 4K60 FEL pacing remains
experimental. External-player launches have been tested from Emby, Jellyfin
and Plezy; the server must supply the original Dolby Vision stream.
This is experimental software. Use at your own risk.

See [the main README](../README.md) and [APK provenance](../docs/BUILD.Gazelle.md).
