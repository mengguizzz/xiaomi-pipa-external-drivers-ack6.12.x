// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace android::hevc {

// Read prefix SEI directly from EBSP, retaining only the small fixed-size
// messages we understand. Unknown messages can contain large user data.
template <typename Metadata>
bool readStaticInfo(const uint8_t* p, const uint8_t* end, Metadata& info) {
    unsigned zeros = 0;
    auto read = [&](uint8_t& byte) {
        if (zeros == 2 && p != end && *p == 3) {
            ++p;
            zeros = 0;
        }
        if (p == end) return false;
        byte = *p++;
        zeros = byte ? 0 : zeros + 1;
        return true;
    };
    auto number = [&](uint64_t& value) {
        uint8_t byte;
        value = 0;
        do {
            if (!read(byte)) return false;
            value += byte;
        } while (byte == 255);
        return true;
    };
    bool changed = false;
    while (p != end) {
        uint64_t type, size;
        if (!number(type) || !number(size) || size > static_cast<uint64_t>(end - p)) break;
        uint8_t data[24];
        for (size_t i = 0; i < size; ++i) {
            uint8_t byte;
            if (!read(byte)) return changed;
            if (i < sizeof(data)) data[i] = byte;
        }
        auto word = [&](size_t i) -> uint32_t { return (data[i] << 8) | data[i + 1]; };
        if (type == 137 && size == 24) {
            // HEVC mastering_display_colour_volume uses G, B, R order.
            auto& m = info.mastering;
            m.green = {word(0) / 50000.f, word(2) / 50000.f};
            m.blue = {word(4) / 50000.f, word(6) / 50000.f};
            m.red = {word(8) / 50000.f, word(10) / 50000.f};
            m.white = {word(12) / 50000.f, word(14) / 50000.f};
            m.maxLuminance = ((word(16) << 16) | word(18)) / 10000.f;
            m.minLuminance = ((word(20) << 16) | word(22)) / 10000.f;
            changed = true;
        } else if (type == 144 && size == 4) {
            info.maxCll = word(0);
            info.maxFall = word(2);
            changed = true;
        }
    }
    return changed;
}

// Visit Annex B headers in decode order. Stop at the first slice without
// searching its payload for another start code.
template <typename Visitor>
void visitHeaders(const uint8_t* data, size_t size, Visitor visit) {
    constexpr uint8_t start[] = {0, 0, 1};
    const auto end = data + size;
    auto find = [&](const uint8_t* p) { return std::search(p, end, start, start + 3); };
    for (auto p = find(data); end - p >= 5;) {
        const unsigned type = (p[3] >> 1) & 63;
        if (type < 32) break;
        auto next = find(p + 5);
        if (type == 33 || type == 39) visit(type, p, next);
        p = next;
    }
}

// An SDR or HLG SPS supersedes any cached PQ metadata. Never mutate an
// object shared with an earlier picture awaiting display.
template <typename Ptr, typename Factory>
void updateStaticInfo(Ptr& current, bool allowPq, bool changed, Factory makeInfo) {
    if (!allowPq) {
        current.reset();
    } else if (changed) {
        current = makeInfo();
    }
}

}  // namespace android::hevc
