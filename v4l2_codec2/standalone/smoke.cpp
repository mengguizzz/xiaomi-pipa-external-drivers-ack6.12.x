#include <C2Config.h>
#include <cstdio>
#include <dlfcn.h>
#include <v4l2_codec2/components/DecodeInterface.h>
#include <v4l2_codec2/v4l2/V4L2ComponentStore.h>

static bool check(bool main10, bool secure) {
    android::SupportedCapabilities caps{};
    caps.codec = android::VideoCodec::HEVC;
    caps.defaultProfile = C2Config::PROFILE_HEVC_MAIN;
    caps.defaultLevel = C2Config::LEVEL_HEVC_MAIN_5_1;
    caps.supportedLevels = {caps.defaultLevel};
    caps.supportedProfiles.push_back({caps.defaultProfile, {64, 64}, {3840, 2160}, 60, 1});
    if (main10) {
        caps.supportedProfiles.push_back({C2Config::PROFILE_HEVC_MAIN_10, {64, 64}, {3840, 2160}, 60, 1});
    }
    auto reflector = std::make_shared<C2ReflectorHelper>();
    android::DecodeInterface decoder(secure ? "c2.v4l2.hevc.decoder.secure" : "c2.v4l2.hevc.decoder",
                                     reflector, caps);
    std::vector<std::shared_ptr<C2ParamDescriptor>> params;
    if (decoder.status() != C2_OK || decoder.querySupportedParams(&params) != C2_OK || params.empty())
        return false;
    bool hdr = false;
    for (const auto& param : params) {
        if (param->name() == C2_PARAMKEY_HDR_STATIC_INFO) hdr = true;
    }
    printf("synthetic main10=%d secure=%d staticHDR=%d\n", main10, secure, hdr);
    return hdr == (main10 && !secure);
}

int main() {
    Dl_info info{};
    if (!dladdr(reinterpret_cast<void*>(&android::V4L2ComponentStore::Create), &info)) return 1;
    printf("loaded %s\n", info.dli_fname);
    auto store = android::V4L2ComponentStore::Create();
    if (!store) return 2;
    return check(true, false) && check(true, true) && check(false, false) ? 0 : 3;
}
