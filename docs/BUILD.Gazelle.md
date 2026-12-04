# Gazelle APK provenance

The experimental APK starts from djnice's VLC FEL **v0.2.10-poc** ARM32 APK
(SHA-256 `9bf7578ab9be9a088474be0e030c3a4b42d1ecbc13a81401b5672e08f2224f7a`).
It replaces `libdvfelplay.so` with this release's Gazelle library and applies:

- Gazelle AudioTrack selection and HDMI-device reapplication, represented in
  `vlc/android-patches/0003-*` and `vlc/jni-patches/0002-*`.
- HTTPS connection-close correction, `vlc/patches/0021-*`.

`tools/prepare-prebuilt.py` reproduces that packaging path using the pinned APK,
a built ARM32 library, and apktool 3.0.3. Its smali patch is the equivalent of
the Java/Kotlin audio patches. The HTTP adapter checks the original ELF hash and
each instruction before patching. This is a patched upstream APK, not a claim
that the full Android app was rebuilt from source for this release.

Build `libdvfelplay/` with Android NDK 28.2.13676358, API 26, `armeabi-v7a`,
`c++_static`, libdovi 3.3.2 for `armv7-linux-androideabi`, and both `DVFEL_KO`
and `DVFEL_KO_SC2` empty. This VLC build includes djnice's v0.2.16 frame-pacing
fix. Strip the resulting shared library with the NDK's `llvm-strip`.
The Magisk module supplies the kernel helper; do not embed a Dune helper.

The packaging script sets Android version code `13070131` for the v0.1.1
experimental release. Run `tools/prepare-prebuilt.py --help`, then zipalign
and sign the resulting APK.
The public release certificate is `release/certificate.pem`. Private signing
material is not distributed. Signing changes do not alter DEX/native payloads.

For full source builds, `vlc/build-in-docker.sh` pins VLC Android and libvlcjni
commits and applies the app, JNI and VLC patch series. It retains upstream
non-Gazelle implementation paths for reference. The original VLC, libdovi and
other dependency licenses continue to apply.
