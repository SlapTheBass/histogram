#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus

#include <cstddef>
#include <mutex>
#include <vector>

template <typename T>
class RingBuffer
{
public:
    explicit RingBuffer(std::size_t capacity);

    void push(const T& value);
    void clear();
    std::size_t capacity() const noexcept;
    std::size_t count() const;
    bool snapshot(T* output, std::size_t outputCapacity, std::size_t& outputCount) const;

private:
    std::vector<T> m_storage;
    std::size_t m_capacity;
    std::size_t m_startIndex = 0U;
    std::size_t m_count = 0U;
    mutable std::mutex m_mutex;
};

extern "C" {
#endif

typedef enum RingBufferStatus
{
    ringBufferStatusOk = 0,
    ringBufferStatusErrorNullPointer = -1,
    ringBufferStatusErrorInvalidArgument = -2,
    ringBufferStatusErrorNoMemory = -3,
    ringBufferStatusErrorOutputTooSmall = -4
} RingBufferStatus;

typedef struct RingBufferUINT8  RingBufferUINT8;
typedef struct RingBufferUINT16 RingBufferUINT16;
typedef struct RingBufferUINT32 RingBufferUINT32;
typedef struct RingBufferUINT64 RingBufferUINT64;

RingBufferUINT8*  makeBufferUINT8(size_t capacity);
RingBufferUINT16* makeBufferUINT16(size_t capacity);
RingBufferUINT32* makeBufferUINT32(size_t capacity);
RingBufferUINT64* makeBufferUINT64(size_t capacity);

void ringBufferDestroyUINT8(RingBufferUINT8* buffer);
void ringBufferDestroyUINT16(RingBufferUINT16* buffer);
void ringBufferDestroyUINT32(RingBufferUINT32* buffer);
void ringBufferDestroyUINT64(RingBufferUINT64* buffer);

RingBufferStatus ringBufferPushUINT8(RingBufferUINT8* buffer, uint8_t value);
RingBufferStatus ringBufferPushUINT16(RingBufferUINT16* buffer, uint16_t value);
RingBufferStatus ringBufferPushUINT32(RingBufferUINT32* buffer, uint32_t value);
RingBufferStatus ringBufferPushUINT64(RingBufferUINT64* buffer, uint64_t value);

RingBufferStatus ringBufferClearUINT8(RingBufferUINT8* buffer);
RingBufferStatus ringBufferClearUINT16(RingBufferUINT16* buffer);
RingBufferStatus ringBufferClearUINT32(RingBufferUINT32* buffer);
RingBufferStatus ringBufferClearUINT64(RingBufferUINT64* buffer);

size_t ringBufferGetCapacityUINT8(const RingBufferUINT8* buffer);
size_t ringBufferGetCapacityUINT16(const RingBufferUINT16* buffer);
size_t ringBufferGetCapacityUINT32(const RingBufferUINT32* buffer);
size_t ringBufferGetCapacityUINT64(const RingBufferUINT64* buffer);

size_t ringBufferGetCountUINT8(const RingBufferUINT8* buffer);
size_t ringBufferGetCountUINT16(const RingBufferUINT16* buffer);
size_t ringBufferGetCountUINT32(const RingBufferUINT32* buffer);
size_t ringBufferGetCountUINT64(const RingBufferUINT64* buffer);

RingBufferStatus ringBufferSnapshotUINT8(
    const RingBufferUINT8* buffer,
    uint8_t* output,
    size_t outputCapacity,
    size_t* outputCount
);
RingBufferStatus ringBufferSnapshotUINT16(
    const RingBufferUINT16* buffer,
    uint16_t* output,
    size_t outputCapacity,
    size_t* outputCount
);
RingBufferStatus ringBufferSnapshotUINT32(
    const RingBufferUINT32* buffer,
    uint32_t* output,
    size_t outputCapacity,
    size_t* outputCount
);
RingBufferStatus ringBufferSnapshotUINT64(
    const RingBufferUINT64* buffer,
    uint64_t* output,
    size_t outputCapacity,
    size_t* outputCount
);

#ifdef __cplusplus
}
#endif

#endif