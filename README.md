# Xiaomi Pad 6 ACK 6.12 external drivers

2026-12-03 source checkpoint for external pipa drivers. The main kernel is
https://github.com/mengguizzz/xiaomi-pipa-mainline-android_ack6.12.x .

## camera/

Complete tracked camera-kernel source used by camera0504, including its
FD empty-plane cleanup and ICP stop-before-reload fixes. Preserves43 real
adaptation commits with original author/date/message and original hashes
in docs/checkpoint.json. Exporting under camera/ changes commit hashes.
The source initially came from KONA-DEVS/vendor_opensource_camera-kernel-sm8250
reference d50b305f7da9; the import commit records that provenance. Existing
Qualcomm and other copyright/SPDX notices remain intact.

Build against the matching kernel output/configuration. See the main
kernel docs/pipa/BUILDING.md. No camera.ko, vendor binaries, private firmware,
device backups, temporary logs or credentials are included. This is not
a standalone HAL or a complete camera userspace implementation.

The camera operates in tested scenarios but some capture/video/shutdown
and stress paths still require validation. This checkpoint is not a claim
of fully stable hardware support.

## Scope and licensing

Only current independent kernel driver sources belong here. Drivers built
inside the kernel (KGSL, USB, UFS, Venus, audio, etc.) stay in the main
kernel tree. Discarded VIDC experiments and userspace packaging/policy
helper repositories are not mixed into this driver checkpoint. Additional
independent drivers can be added under their own named directories later.
Licensing follows each original file's SPDX/copyright/license text.
