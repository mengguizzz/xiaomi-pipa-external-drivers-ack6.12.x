# Standalone pipa Codec2 build

From `v4l2_codec2`, run `bash standalone/build.sh` to build or `bash standalone/build.sh --test` to also run the device checks. The default output is `out-pipa/codec-build`. Set `BUILD_DIR` to select another cache and output directory.

The first build uses `adb.exe` from WSL and one connected pipa running OS4.0.8.0.XPZCNXM. For Linux adb set `ADB=adb`. Use NDK 29.0.13113456 under `~/Android/Sdk/ndk` or set `ANDROID_NDK_HOME`. The scripts use Bash, GNU make, binutils, curl, tar and xargs. Set `JOBS` to adjust parallel compilation.

The build copies `/vendor/lib64/pipa-codec` into the output directory once. Keep that copy for rollback. Use a new `BUILD_DIR` when changing devices. The Makefile reads the original library's dependency list, compiles the four source directories together and links against the device libraries and NDK system stubs. It selects the platform libc++ namespace `__1` and links the device's `libc++.so`. AOSP headers use `android-17.0.0_r1` with generated interface headers from VNDK 34 and the C2 HIDL headers from VNDK 30. These headers do not guarantee identical C++ layouts across ROMs.

On December 22, 2026 the clean build and cached build produced SHA-256 `c6620177dce717e5a22cfedfd8f94fd1682c15a514a2bc13e000b1989282aa97`. The hash can change with source paths or toolchains. The original SHA-256 is `4281dc5a5e7afe1981f29741698f8e6e548c72b00387b4cc92ea1c099c94d99b`. The current `pipa-video` allowlist accepts only the original.

`--test` stages files under `/data/local/tmp/pipa-c2-check`, checks hashes and runs both binaries with a process-local library path. The HEVC test calls the library parser. The smoke test constructs `DecodeInterface` with synthetic profiles. Both original and new component stores returned `C2_NOT_FOUND` for HEVC in the shell environment, so verify the live service's advertised profile and playback separately. The scripts leave the installed vendor library and services untouched.

Reversible live replacement is maintained in the separate Pipa deployment repository. This project contains no boot-time module, Root installer or service-restart script.
