#!/system/bin/sh
set -eu
lib=libpipa_v4l2_codec2.so
target=/vendor/lib64/pipa-codec/$lib
stock=4281dc5a5e7afe1981f29741698f8e6e548c72b00387b4cc92ea1c099c94d99b
trial=c6620177dce717e5a22cfedfd8f94fd1682c15a514a2bc13e000b1989282aa97
hal=vendor-qti-media-c2-hal-1-0
matches() {
    echo "$1  $2" | sha256sum -c -
}
mapped() {
    pid=$(getprop "init.svc_debug_pid.$hal")
    [ -n "$pid" ] && [ "$(readlink "/proc/$pid/ns/mnt")" = "$namespace" ] &&
        awk -v inode="$(stat -c %i "$target")" -v name="$lib" \
            '$5 == inode && index($6, name) && $2 ~ /x/ {print; found=1} END {exit !found}' "/proc/$pid/maps"
}
restart() {
    previous=$(getprop "init.svc_debug_pid.$1")
    setprop ctl.restart "$1" || return 1
    for attempt in $(seq 1 15); do
        sleep 1
        current=$(getprop "init.svc_debug_pid.$1")
        if [ -n "$current" ] && [ "$current" != "$previous" ] && [ "$(getprop "init.svc.$1")" = running ]; then
            return 0
        fi
    done
    return 1
}
refresh() {
    restart "$hal" && sleep 2 && mapped && restart media && sleep 2 && mapped
}
mounted() {
    awk -v path="$target" '$5 == path {found=1} END {exit !found}' /proc/self/mountinfo
}
rollback() {
    if mounted; then
        matches "$trial" "$target" && umount -l "$target" || return 1
    fi
    matches "$stock" "$target" && refresh && echo "Stock restored"
}
finish() {
    result=$?
    trap - EXIT
    if [ "$bound" = yes ]; then
        rollback || echo "Rollback incomplete. Reboot the tablet." >&2
    fi
    if [ "$staged" = yes ]; then umount "$stage"; fi
    rmdir "$stage"
    exit "$result"
}
main() {
    [ "$(id -u)" = 0 ]
    [ "$(getprop ro.product.device)" = pipa ]
    [ "$(getprop ro.build.version.incremental)" = OS4.0.8.0.XPZCNXM ]
    namespace=$(readlink /proc/1/ns/mnt)
    [ "$(readlink /proc/self/ns/mnt)" = "$namespace" ]
    if [ "$1" = rollback ]; then
        if ! mounted && matches "$stock" "$target" && mapped; then echo "Already stock"; return; fi
        rollback
        return
    fi
    [ "$(getprop sys.boot_completed)" = 1 ]
    [ "$(getprop init.svc.media)" = running ]
    [ -n "$(getprop init.svc_debug_pid.media)" ]
    [ "$(getprop "init.svc.$hal")" = running ]
    mapped
    if [ "$1" = check ]; then
        if mounted; then
            matches "$trial" "$target"
            echo "Temporary decoder"
        else
            matches "$stock" "$target"
            echo "Stock decoder"
        fi
        echo "hdr10=$(getprop debug.pipa.hdr10) coalesce=$(getprop debug.pipa.hevc_coalesce_csd)"
        return
    fi
    [ "$1" = apply ]
    if mounted; then echo "Target already mounted" >&2; exit 1; fi
    matches "$stock" "$target"
    case "$(getprop debug.pipa.hdr10)" in ''|0|false) ;; *) exit 1 ;; esac
    case "$(getprop debug.pipa.hevc_coalesce_csd)" in ''|1|true) ;; *) exit 1 ;; esac
    [ -f "$2/$lib" ] && [ ! -L "$2/$lib" ] || exit 1
    bound=no
    staged=no
    stage=$(mktemp -d /data/adb/pipa-c2-trial.XXXXXX)
    trap finish EXIT
    mount -t tmpfs -o mode=700,nodev,nosuid,size=2m tmpfs "$stage"
    staged=yes
    cp "$2/$lib" "$stage/$lib"
    chmod 644 "$stage/$lib"
    chcon u:object_r:same_process_hal_file:s0 "$stage/$lib"
    mount -o remount,ro,nodev,nosuid "$stage"
    matches "$trial" "$stage/$lib"
    mount --bind "$stage/$lib" "$target"
    bound=yes
    matches "$trial" "$target"
    refresh || exit 1
    bound=no
    echo "Temporary decoder active"
}
main "$@"
