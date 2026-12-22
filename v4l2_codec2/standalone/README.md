# Standalone pipa Codec2 build

From `v4l2_codec2`, run `bash standalone/build.sh` to build or `bash standalone/build.sh --test` to also run the device checks. The default output is `out-pipa/codec-build`. Set `BUILD_DIR` to select another cache and output directory.

The first build uses `adb.exe` from WSL and one connected pipa running OS4.0.8.0.XPZCNXM. For Linux adb set `ADB=adb`. Use NDK 29.0.13113456 under `~/Android/Sdk/ndk` or set `ANDROID_NDK_HOME`. The scripts use Bash, GNU make, binutils, curl, tar and xargs. Set `JOBS` to adjust parallel compilation.

The build copies `/vendor/lib64/pipa-codec` into the output directory once. Keep that copy for rollback. Use a new `BUILD_DIR` when changing devices. The Makefile reads the original library's dependency list, compiles the four source directories together and links against the device libraries and NDK system stubs. It selects the platform libc++ namespace `__1` and links the device's `libc++.so`. AOSP headers use `android-17.0.0_r1` with generated interface headers from VNDK 34 and the C2 HIDL headers from VNDK 30. These headers do not guarantee identical C++ layouts across ROMs.

On December 22, 2026 the clean build and cached build produced SHA-256 `c6620177dce717e5a22cfedfd8f94fd1682c15a514a2bc13e000b1989282aa97`. The hash can change with source paths or toolchains. The original SHA-256 is `4281dc5a5e7afe1981f29741698f8e6e548c72b00387b4cc92ea1c099c94d99b`. The current `pipa-video` allowlist accepts only the original.

`--test` stages files under `/data/local/tmp/pipa-c2-check`, checks hashes and runs both binaries with a process-local library path. The HEVC test calls the new library's parser. The smoke test constructs `DecodeInterface` with synthetic profiles. Both original and new component stores returned `C2_NOT_FOUND` for HEVC in the shell environment. Verify the live service's profile 4096 and actual playback separately. The scripts leave the installed vendor library and services untouched.

## Temporary live trial

From `v4l2_codec2/standalone` run `bash trial.sh check`. This queries the running service's library mapping and uses a temporary Java probe to print HEVC profiles. The baseline on this device was `[1, 2]`. The probe needs a JDK and Android SDK platform 36 with build-tools 36.0.0. Root must share the init mount namespace. The trial is pinned to the device, ROM and hashes above.

Stop playback, recording and calls. Keep ADB connected. Run `bash trial.sh apply` only when ready to interrupt media services. This makes a read-only tmpfs copy, verifies its hash, bind mounts just the file and restarts the Codec2 HAL and media service. It leaves the installed extractor and boot configuration unchanged. The script attempts rollback on service refresh failure or a failed post-switch profile check. A disconnected host or a later crash may still require manual recovery.

Run `bash trial.sh check` again. Look for `Temporary decoder` and profile `4096` on the non-secure decoder. Compare secure profiles if listed. Reopen the player and follow the playback checks in `../HDR10-TODO.md`.

Run `bash trial.sh rollback` to unmount and refresh the services, then `bash trial.sh check` to confirm `Stock decoder` and the baseline profiles. If ADB or the services fail, reboot the tablet. The trial has no boot hook. Do not rerun the extractor installer or change its stock allowlist during the trial.
