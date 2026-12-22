#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
export BUILD_DIR=${BUILD_DIR:-$here/../../../codec-build}
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"
export BUILD_DIR=$PWD
adb=${ADB:-adb.exe}
lib=libpipa_v4l2_codec2.so
if [[ ! -d pipa-codec ]]; then
    stage=$(mktemp -d)
    "$adb" exec-out tar -C /vendor/lib64 -cf - pipa-codec | tar -xf - -C "$stage"
    mv "$stage/pipa-codec" .
    rmdir "$stage"
fi
echo "4281dc5a5e7afe1981f29741698f8e6e548c72b00387b4cc92ea1c099c94d99b  pipa-codec/$lib" | sha256sum -c -
bash "$here/fetch.sh"
make -Otarget -j"${JOBS:-8}" -f "$here/Makefile"
diff <(readelf -d "pipa-codec/$lib" | grep -E 'NEEDED|SONAME') <(readelf -d "$lib" | grep -E 'NEEDED|SONAME')
missing=$(comm -23 <(nm -D --defined-only "pipa-codec/$lib" | awk '$2=="T"{print $3}' | sort) \
                   <(nm -D --defined-only "$lib" | awk '$2=="T"{print $3}' | sort))
if [[ -n $missing ]]; then
    echo "Missing exports: $missing" >&2
    exit 1
fi
files=("$lib" pipa_hevc_headers_test smoke)
sha256sum "${files[@]}"
if [[ ${1:-} == --test ]]; then
    remote=/data/local/tmp/pipa-c2-check
    "$adb" shell mkdir -p "$remote"
    for file in "${files[@]}"; do
        path=$PWD/$file
        if [[ $adb == *.exe ]]; then path=$(wslpath -w "$path"); fi
        "$adb" push "$path" "$remote/"
    done
    "$adb" shell "cd $remote && echo '$(sha256sum "${files[@]}")' | sha256sum -c - &&
        chmod 755 smoke pipa_hevc_headers_test &&
        export LD_LIBRARY_PATH=$remote:/vendor/lib64/pipa-codec &&
        ./pipa_hevc_headers_test && echo HEVC_PASS && ./smoke"
fi
