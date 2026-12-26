# HEVC HDR10 on pipa

- [x] Preserve Venus CSD coalescing. Read SPS VUI from the combined Annex B access unit before submission.
- [x] Register static HDR metadata for non-secure HEVC Main 10. Forward prefix SEI 137 and 144 with the corresponding output picture.
- [x] Run host regression tests for BT.709, PQ, HLG, split headers, truncated SEI and metadata replacement.
- [x] Build the merged vendor library and `pipa_hevc_headers_test` with the [standalone build](standalone/README.md). The linked HEVC test passed on pipa. The synthetic interface test exposed static HDR only for non-secure Main 10.
- [x] Back up the original library and compare SHA-256 with `pipa-video/module/apply.sh`. Only the original matches.
- [ ] Review the new hash and coordinate the allowlist with a reversible deployment before switching the live service.
- [ ] With the HDR10 probe disabled and default CSD merging enabled, refresh the codec list and verify that `c2.v4l2.hevc.decoder` reports HEVCProfileMain10HDR10 (4096). Check that secure and Main-only profiles remain unchanged.
- [ ] On the same Bilibili clip, switch 1080p → HDR10 真彩 → 1080p. Verify BT.709 → BT.2020/PQ (Android standard 6, transfer 6) → BT.709 at decoder output and SurfaceFlinger. Check for stalls, stale HDR metadata and brightness recovery after seeking.
- [ ] Replay the camera HLG sample and check that it retains HLG. Check Douyin separately with a confirmed HDR stream.
