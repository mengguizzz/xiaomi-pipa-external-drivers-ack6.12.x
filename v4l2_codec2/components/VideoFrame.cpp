// Copyright 2020 The Chromium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

//#define LOG_NDEBUG 0
#define LOG_TAG "VideoFrame"

#include <v4l2_codec2/components/VideoFrame.h>

#include <C2AllocatorGralloc.h>
#include <C2PlatformSupport.h>
#include <cstring>
#include <linux/dma-buf.h>
#include <sys/ioctl.h>
#include <libyuv/planar_functions.h>
#include <log/log.h>

namespace android {

// static
std::unique_ptr<VideoFrame> VideoFrame::Create(std::shared_ptr<C2GraphicBlock> block) {
    if (!block) return nullptr;

    std::vector<int> fds;
    const C2Handle* const handle = block->handle();
    for (int i = 0; i < handle->numFds; i++) {
        fds.emplace_back(handle->data[i]);
    }

    return std::unique_ptr<VideoFrame>(new VideoFrame(std::move(block), std::move(fds)));
}

VideoFrame::VideoFrame(std::shared_ptr<C2GraphicBlock> block, std::vector<int> fds)
      : mGraphicBlock(std::move(block)), mFds(fds) {}

VideoFrame::~VideoFrame() = default;

const std::vector<int>& VideoFrame::getFDs() const {
    return mFds;
}

bool VideoFrame::prepareLinearNV12(unsigned width, unsigned height) {
    if (!width || !height || width > 4096 || height > 4096) return false;
    const size_t stride = (width + 127u) & ~127u;
    const size_t lines = (height + 31u) & ~31u;
    const size_t uvLines = ((height + 1u) / 2u + 15u) & ~15u;
    const size_t bytes = (stride * (lines + uvLines) + 4095u) & ~4095u;
    std::shared_ptr<C2BlockPool> pool;
    if (GetCodec2BlockPool(C2BlockPool::BASIC_LINEAR, nullptr, &pool) != C2_OK ||
        pool->fetchLinearBlock(bytes, C2MemoryUsage(C2MemoryUsage::CPU_READ | C2MemoryUsage::CPU_WRITE),
                               &mLinearOutput) != C2_OK) return false;
    mLinearStride = stride;
    mLinearYSize = stride * lines;
    mLinearWidth = width;
    mLinearHeight = height;
    mFds = {mLinearOutput->handle()->data[0]};
    return true;
}

bool VideoFrame::finishLinearNV12() {
    if (!mLinearOutput) return true;
    const int fd = mLinearOutput->handle()->data[0];
    struct dma_buf_sync sync = {DMA_BUF_SYNC_START | DMA_BUF_SYNC_READ};
    if (ioctl(fd, DMA_BUF_IOCTL_SYNC, &sync) != 0) return false;
    struct EndRead {
        int fd;
        ~EndRead() {
            struct dma_buf_sync end = {DMA_BUF_SYNC_END | DMA_BUF_SYNC_READ};
            ioctl(fd, DMA_BUF_IOCTL_SYNC, &end);
        }
    } endRead{fd};
    C2ReadView src = mLinearOutput->share(0, mLinearOutput->capacity(), C2Fence()).map().get();
    C2GraphicView dst = mGraphicBlock->map().get();
    if (src.error() != C2_OK || dst.error() != C2_OK ||
        dst.width() < mLinearWidth || dst.height() < mLinearHeight) return false;
    const auto& layout = dst.layout();
    if (layout.numPlanes < 3 || layout.planes[0].colInc != 1 ||
        !dst.data()[0] || !dst.data()[1] || !dst.data()[2]) return false;
    // The hardware owns linear NV12. The consumer owns its allocator's layout.
    // Copy semantic planes; never infer chroma order or UV offset from width.
    libyuv::CopyPlane(src.data(), mLinearStride, dst.data()[0],
                      layout.planes[0].rowInc, mLinearWidth, mLinearHeight);
    const auto* uvBase = src.data() + mLinearYSize;
    const unsigned uvWidth = (mLinearWidth + 1) / 2;
    const unsigned uvHeight = (mLinearHeight + 1) / 2;
    if (layout.planes[1].colInc == 2 && layout.planes[2].colInc == 2 &&
        layout.planes[1].rowInc == layout.planes[2].rowInc) {
        if (dst.data()[2] == dst.data()[1] + 1) {
            libyuv::CopyPlane(uvBase, mLinearStride, dst.data()[1],
                              layout.planes[1].rowInc, uvWidth * 2, uvHeight);
            return true;
        }
        if (dst.data()[1] == dst.data()[2] + 1) {
            libyuv::SwapUVPlane(uvBase, mLinearStride, dst.data()[2],
                                layout.planes[2].rowInc, uvWidth, uvHeight);
            return true;
        }
    } else if (layout.planes[1].colInc == 1 && layout.planes[2].colInc == 1) {
        libyuv::SplitUVPlane(uvBase, mLinearStride, dst.data()[1], layout.planes[1].rowInc,
                             dst.data()[2], layout.planes[2].rowInc, uvWidth, uvHeight);
        return true;
    }
    for (unsigned y = 0; y < (mLinearHeight + 1) / 2; ++y) {
        const auto* uv = src.data() + mLinearYSize + y * mLinearStride;
        for (unsigned x = 0; x < (mLinearWidth + 1) / 2; ++x) {
            dst.data()[1][y * layout.planes[1].rowInc + x * layout.planes[1].colInc] = uv[2*x];
            dst.data()[2][y * layout.planes[2].rowInc + x * layout.planes[2].colInc] = uv[2*x+1];
        }
    }
    return true;
}

void VideoFrame::setVisibleRect(const Rect& visibleRect) {
    mVisibleRect = visibleRect;
}

const Rect& VideoFrame::getVisibleRect() const {
    return mVisibleRect;
}

void VideoFrame::setBitstreamId(int32_t bitstreamId) {
    mBitstreamId = bitstreamId;
}

int32_t VideoFrame::getBitstreamId() const {
    return mBitstreamId;
}

C2ConstGraphicBlock VideoFrame::getGraphicBlock() {
    return mGraphicBlock->share(C2Rect(mVisibleRect.width(), mVisibleRect.height()), C2Fence());
}

}  // namespace android
