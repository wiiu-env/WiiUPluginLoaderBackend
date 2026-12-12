#pragma once

#include <memory>
#include <span>
#include <vector>

#include <cstdint>

class HeapMemoryFixedSizePool {
public:
    struct MemorySegmentRequest {
        size_t size;
        size_t align = 0x40; // has to be a power of 2. Values below 0x40 will be rounded up to 0x40
    };

    class MemorySegmentInfo {
    public:
        MemorySegmentInfo(void *data, size_t size);

        [[nodiscard]] void *data() const;
        [[nodiscard]] size_t size() const;

    private:
        void *mData;
        size_t mSize;
    };
    HeapMemoryFixedSizePool();

    HeapMemoryFixedSizePool(std::initializer_list<MemorySegmentRequest> segments);
    HeapMemoryFixedSizePool(std::span<const MemorySegmentRequest> segments);

    // Delete the copy constructor and copy assignment operator
    HeapMemoryFixedSizePool(const HeapMemoryFixedSizePool &) = delete;
    HeapMemoryFixedSizePool &operator=(const HeapMemoryFixedSizePool &) = delete;

    HeapMemoryFixedSizePool(HeapMemoryFixedSizePool &&other) noexcept;

    HeapMemoryFixedSizePool &operator=(HeapMemoryFixedSizePool &&other) noexcept;

    [[nodiscard]] uint32_t numberOfSegments() const;

    explicit operator bool() const;

    MemorySegmentInfo operator[](int idx) const;

private:
    [[nodiscard]] size_t getMemoryFootprint() const;

    std::unique_ptr<uint8_t[]> mData{};
    std::size_t mTotalSize{};
    std::vector<MemorySegmentInfo> mSegmentInfos;

    friend class PluginLinkInformation;
};
