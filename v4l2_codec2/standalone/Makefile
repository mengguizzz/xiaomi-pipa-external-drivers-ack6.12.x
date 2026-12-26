ANDROID_NDK_HOME ?= $(HOME)/Android/Sdk/ndk/29.0.13113456
llvm := $(ANDROID_NDK_HOME)/toolchains/llvm/prebuilt/linux-x86_64
CXX := $(llvm)/bin/aarch64-linux-android35-clang++
buildfile := $(abspath $(firstword $(MAKEFILE_LIST)))
standalone := $(dir $(buildfile))
root := $(abspath $(standalone)/..)
dirs := $(addprefix $(root)/,common components plugin_store v4l2)
objects := $(patsubst $(root)/%.cpp,obj/%.o,$(wildcard $(addsuffix /*.cpp,$(dirs))))
includes := $(addsuffix /include,$(dirs)) src/external/libchrome src/external/googletest/googletest/include src/hardware/libhardware/include_all \
  src/frameworks/av/media/codec2/vndk/internal src/frameworks/av/media/codec2/sfplugin/utils \
  src/frameworks/native/headers/media_plugin src/frameworks/native/headers/media_plugin/media/openmax \
  $(shell find src/system src/frameworks src/external/libyuv -type d -name 'include*' | sort) \
  src/system/libfmq/base $(shell find src/prebuilts -type d \( -name gen -o -path '*/gen/include' \) | sort -r)
flags := -std=gnu++20 -O2 -fPIC -fexceptions -fno-rtti -DNDEBUG -DANDROID -D__ANDROID_VENDOR__ \
  -D__STDC_FORMAT_MACROS -include $(standalone)abi.h $(addprefix -I,$(includes))
lib := libpipa_v4l2_codec2.so
libs := $(shell readelf -d pipa-codec/$(lib) | sed -n 's/.*NEEDED.*\[\(.*\)\]/-l:\1/p')
all: $(lib) pipa_hevc_headers_test smoke
smoke: $(standalone)smoke.cpp $(lib)
	@$(CXX) $(flags) -nostdlib++ $< -L. -l:$(lib) -Lpipa-codec $(libs) -o $@
obj/%.o: $(root)/%.cpp $(buildfile) $(standalone)abi.h
	@mkdir -p $(@D)
	@$(CXX) $(flags) -MD -MP -c $< -o $@
$(lib): $(objects) $(wildcard pipa-codec/*.so)
	@$(CXX) -nostdlib++ -shared -Wl,-z,defs,-soname,$@,-z,relro,-z,now -s $(objects) -Lpipa-codec $(libs) -o $@
pipa_hevc_headers_test: $(root)/tests/HevcHeadersTest.cpp $(root)/components/HevcHeaders.h $(lib)
	@$(CXX) $(flags) -nostdlib++ $< -L. -l:$(lib) -Lpipa-codec $(libs) -o $@
-include $(objects:.o=.d)
