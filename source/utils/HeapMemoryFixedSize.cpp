#include "HeapMemoryFixedSize.h"

#include "logger.h"
#include "utils.h"

#include <algorithm>

HeapMemoryFixedSizePool::MemorySegmentInfo::MemorySegmentInfo(void *data, const size_t size) : mData(data),
                                                                                               mSize(size) {}

void *HeapMemoryFixedSizePool::MemorySegmentInfo::data() const {
    return mData;
}

size_t HeapMemoryFixedSizePool::MemorySegmentInfo::size() const {
    return mSize;
}

HeapMemoryFixedSizePool::HeapMemoryFixedSizePool() = default;

HeapMemoryFixedSizePool::HeapMemoryFixedSizePool(const std::initializer_list<MemorySegmentRequest> segments) : HeapMemoryFixedSizePool(std::span(segments.begin(), segments.size())) {}

HeapMemoryFixedSizePool::HeapMemoryFixedSizePool(std::span<const MemorySegmentRequest> segments) {
    assert(!segments.empty());
    size_t totalSize = 0;
    for (const auto &segment : segments) {
        const auto align = std::max<size_t>(segment.align, 0x40);
        if ((align & (align - 1)) != 0) {
            DEBUG_FUNCTION_LINE_ERR("Alignment %08X is not a power of 2", align);
            return;
        }
        // add "align" bytes overhead for each entry to ensure we can pad the segment to its alignment
        if (totalSize + segment.size + align < totalSize) {
            DEBUG_FUNCTION_LINE_ERR("Requested size overflows");
            return;
        }
        totalSize += segment.size + align;
    }

    mData      = make_unique_nothrow<uint8_t[]>(totalSize);
    mTotalSize = (mData ? totalSize : 0);
    if (mData) {
        auto address = reinterpret_cast<uint32_t>(mData.get());
        for (const auto &segment : segments) {
            const auto align = std::max<size_t>(segment.align, 0x40);
            address          = ROUNDUP(address, align);
            assert(address >= reinterpret_cast<uint32_t>(mData.get()) && address + segment.size <= reinterpret_cast<uint32_t>(mData.get()) + totalSize);
            mSegmentInfos.emplace_back(reinterpret_cast<void *>(address), segment.size);
            address += segment.size;
        }
    }
}

HeapMemoryFixedSizePool::HeapMemoryFixedSizePool(HeapMemoryFixedSizePool &&other) noexcept
    : mData(std::move(other.mData)), mTotalSize(other.mTotalSize), mSegmentInfos(std::move(other.mSegmentInfos)) {
    other.mTotalSize = 0;
}

HeapMemoryFixedSizePool &HeapMemoryFixedSizePool::operator=(HeapMemoryFixedSizePool &&other) noexcept {
    if (this != &other) {
        mData            = std::move(other.mData);
        mTotalSize       = other.mTotalSize;
        mSegmentInfos    = std::move(other.mSegmentInfos);
        other.mTotalSize = 0;
    }
    return *this;
}

uint32_t HeapMemoryFixedSizePool::numberOfSegments() const {
    return mSegmentInfos.size();
}

HeapMemoryFixedSizePool::operator bool() const {
    return mData != nullptr && mTotalSize > 0;
}

HeapMemoryFixedSizePool::MemorySegmentInfo HeapMemoryFixedSizePool::operator[](const int idx) const {
    if (idx < 0 || idx >= static_cast<int>(mSegmentInfos.size())) {
        DEBUG_FUNCTION_LINE_ERR("Out of bounce access (tried to access index %d; size is %d", idx, mSegmentInfos.size());
        return {nullptr, 0};
    }
    return mSegmentInfos[idx];
}

size_t HeapMemoryFixedSizePool::getMemoryFootprint() const {
    size_t totalSize = sizeof(*this);

    if (mData) {
        totalSize += mTotalSize;
    }

    totalSize += mSegmentInfos.capacity() * sizeof(MemorySegmentInfo);

    return totalSize;
}