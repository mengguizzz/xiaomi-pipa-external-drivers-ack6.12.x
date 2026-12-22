#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
adb=${ADB:-adb.exe}
mode=${1:-check}
lib=libpipa_v4l2_codec2.so
device() {
    "$adb" shell -T "su -c '/system/bin/sh -s $1'" < "$here/trial-device.sh"
}
push() {
    local path=$1
    if [[ $adb == *.exe ]]; then path=$(wslpath -w "$path"); fi
    "$adb" push "$path" "$2"
}
case "$mode" in
    rollback) device rollback; exit ;;
    check|apply) device check ;;
    *) echo "Usage: bash trial.sh [check|apply|rollback]" >&2; exit 2 ;;
esac
sdk=${ANDROID_HOME:-$HOME/Android/Sdk}
jar=$sdk/platforms/android-36/android.jar
work=$(mktemp -d)
trap 'rm -f "$work/Profiles.class" "$work/classes.dex"; rmdir "$work"' EXIT
javac --release 11 -cp "$jar" -d "$work" "$here/Profiles.java"
"$sdk/build-tools/36.0.0/d8" --lib "$jar" --output "$work" "$work/Profiles.class"
remote=$("$adb" shell -T 'mktemp -d /data/local/tmp/pipa-trial.XXXXXX' | tr -d '\r')
[[ $remote =~ ^/data/local/tmp/pipa-trial\.[a-zA-Z0-9]+$ ]]
cleanup() {
    "$adb" shell "rm -f '$remote/classes.dex' '$remote/$lib'; rmdir '$remote'" || true
    rm -f "$work/Profiles.class" "$work/classes.dex"
    rmdir "$work"
}
trap cleanup EXIT
push "$work/classes.dex" "$remote/"
profiles() {
    "$adb" shell "cd '$remote' && chmod 444 classes.dex && CLASSPATH='$remote/classes.dex' timeout 20 app_process /system/bin Profiles ${1:-}"
}
profiles
if [[ $mode == apply ]]; then
    push "${BUILD_DIR:-$here/../../../codec-build}/$lib" "$remote/"
    "$adb" shell -T "su -c '/system/bin/sh -s apply $remote'" < "$here/trial-device.sh"
    if ! profiles require-hdr || ! device check; then
        echo "Post-switch check failed, restoring stock" >&2
        device rollback
        exit 1
    fi
fi
