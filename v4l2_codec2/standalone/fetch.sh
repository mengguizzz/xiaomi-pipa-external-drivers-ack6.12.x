#!/bin/bash
set -euo pipefail
mkdir -p "${BUILD_DIR:-$(dirname "$0")/../../../codec-build}"
cd "${BUILD_DIR:-$(dirname "$0")/../../../codec-build}"
fetch_headers() {
    local repo=$1 sub=$2 ref=${3:-refs/tags/android-17.0.0_r1}
    local dest=src/$repo/$sub
    if [[ -e $dest/.done ]]; then return; fi
    mkdir -p "$dest"
    curl --retry 2 -fsSL --max-time 180 "https://android.googlesource.com/platform/$repo/+archive/$ref/$sub.tar.gz" |
        tar -xzm -C "$dest" --no-same-owner && touch "$dest/.done" || { echo "failed $dest" >&2; return 1; }
}
export -f fetch_headers
xargs -P10 -L1 bash -c 'fetch_headers "$@"' bash <<'EOF'
external/libchrome base
external/libchrome build
external/libchrome testing
external/googletest googletest/include
system/libfmq include
system/libfmq base
frameworks/native libs/nativebase/include
external/libyuv include
system/core libcutils/include
system/core libutils/include
system/core libutils/binder/include
system/core libsystem/include
system/logging liblog/include
system/libbase include
system/libhidl base/include
hardware/libhardware include_all
frameworks/native libs/ui/include
frameworks/native libs/nativewindow/include
frameworks/native libs/arect/include
frameworks/native libs/math/include
frameworks/native libs/binder/include
frameworks/native libs/binder/ndk/include_cpp
frameworks/native libs/binder/ndk/include_ndk
frameworks/native libs/binder/ndk/include_platform
frameworks/native headers
frameworks/av media/codec2/core/include
frameworks/av media/codec2/vndk/include
frameworks/av media/codec2/vndk/internal
frameworks/av media/codec2/components/base/include
frameworks/av media/codec2/sfplugin/utils
frameworks/av media/codec2/hal/hidl/1.0/utils/include
frameworks/av media/module/foundation/include
frameworks/av media/libstagefright/include
frameworks/av media/module/bufferpool/2.0/include
prebuilts/vndk/v34 arm64/include/generated-headers/hardware/interfaces/graphics refs/heads/main
prebuilts/vndk/v34 arm64/include/generated-headers/hardware/interfaces/media refs/heads/main
prebuilts/vndk/v34 arm64/include/generated-headers/system/libhidl refs/heads/main
prebuilts/vndk/v30 arm64/include/generated-headers/hardware/interfaces/media/c2 refs/heads/main
EOF
