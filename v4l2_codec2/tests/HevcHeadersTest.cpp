// SPDX-License-Identifier: BSD-3-Clause
// Standalone test. Link common/{NalParser,HEVCNalParser}.cpp and libstagefright_foundation.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>

#include "../components/HevcHeaders.h"
#include <v4l2_codec2/common/HEVCNalParser.h>

namespace {
struct Metadata {
    struct {
        struct { float x, y; } red, green, blue, white;
        float maxLuminance, minLuminance;
    } mastering;
    float maxCll, maxFall;
};

void checkSps(const char* hex, unsigned primaries, unsigned transfer) {
    std::vector<uint8_t> csd{0, 0, 0, 1, 64, 1, 128, 0, 0};
    std::vector<uint8_t> frame{1};
    while (*hex) {
        unsigned byte;
        assert(sscanf(hex, "%2x", &byte) == 1);
        frame.push_back(byte);
        hex += 2;
    }
    frame.insert(frame.end(), {0, 0, 1, 38, 1, 0, 0, 1, 78, 1});
    csd.insert(csd.end(), frame.begin(), frame.end());
    int count = 0;
    android::hevc::visitHeaders(csd.data(), csd.size(),
            [&](unsigned type, const uint8_t* start, const uint8_t* end) {
        assert(type == 33);
        android::HEVCNalParser parser(start, end - start);
        android::NalParser::ColorAspects color{};
        assert(parser.locateSPS() && parser.findCodedColorAspects(&color));
        assert(color.primaries == primaries && color.coeffs == primaries);
        assert(color.transfer == transfer && !color.fullRange);
        ++count;
    });
    assert(count == 1);
}
}  // namespace

int main() {
    std::shared_ptr<Metadata> current;
    auto create = [] { return std::make_shared<Metadata>(); };
    android::hevc::updateStaticInfo(current, true, true, create);
    auto queued = current;
    android::hevc::updateStaticInfo(current, true, false, create);
    assert(queued && current == queued);
    android::hevc::updateStaticInfo(current, true, true, create);
    assert(current && current != queued);
    android::hevc::updateStaticInfo(current, false, true, create);
    assert(!current && queued);

    checkSps("420101022000000300900000030000030099a001e02002207c4b6599d29084646fd43016a122012080000003008000001e04", 9, 16);
    checkSps("420101016000000300900000030000030096a003c08010e5967284649126bc05a80808082000007d00000ea5a1", 1, 1);
    checkSps("420103222000000300b000000300000300990000a001e02002207c4b65b56b726455525e552ea6a12241205da14250", 9, 18);
    const uint8_t sei[] = {0, 0, 0, 1, 78, 1, 255, 1, 1, 42,
                           137, 24, 0x21, 0x34, 0x9b, 0xaa, 0x19, 0x96, 8, 0xfc,
                           0x8a, 0x48, 0x39, 8, 0x3d, 0x13, 0x40, 0x42,
                           0, 0x98, 0x96, 0x80, 0, 0, 3, 0, 1,
                           144, 4, 3, 232, 1, 144, 128};
    for (size_t n = 0; n <= sizeof(sei); ++n) {
        Metadata info{};
        android::hevc::visitHeaders(sei, n, [&](unsigned type, auto start, auto end) {
            assert(type == 39);
            android::hevc::readStaticInfo(start + 5, end, info);
        });
        if (n < sizeof(sei) - 1) assert(info.maxCll == 0);
        if (n == sizeof(sei)) {
            assert(info.maxCll == 1000 && info.maxFall == 400);
            assert(info.mastering.red.x == 0.708f && info.mastering.green.x == 0.17f);
            assert(info.mastering.maxLuminance == 1000 && info.mastering.minLuminance == 0.0001f);
        }
    }
}
