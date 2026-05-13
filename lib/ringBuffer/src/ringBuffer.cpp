#include "ringBuffer/ringBuffer.h"

#include <cstddef>
#include <cstdint>
#include <new>

template <typename T>
RingBuffer<T>::RingBuffer(std::size_t capacity)
    : m_storage(capacity)
    , m_capacity(capacity)
{
}

template <typename T>
void RingBuffer<T>::push(const T& value)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_count < m_capacity)
    {
        m_storage[(m_startIndex + m_count) % m_capacity] = value;
        ++m_count;
    }
    else
    {
        m_storage[m_startIndex] = value;
        m_startIndex = (m_startIndex + 1U) % m_capacity;
    }
}

template <typename T>
void RingBuffer<T>::clear()
{
    std::lock_guard<std::mutex> lock(m_mutex);

    m_startIndex = 0U;
    m_count = 0U;
}

template <typename T>
std::size_t RingBuffer<T>::capacity() const noexcept
{
    return m_capacity;
}

template <typename T>
std::size_t RingBuffer<T>::count() const
{
    std::lock_guard<std::mutex> lock(m_mutex);

    return m_count;
}

template <typename T>
bool RingBuffer<T>::snapshot(T* output, std::size_t outputCapacity, std::size_t& outputCount) const
{
    std::lock_guard<std::mutex> lock(m_mutex);

    if (outputCapacity < m_count)
    {
        return false;
    }

    for (std::size_t elementOffset = 0U; elementOffset < m_count; ++elementOffset)
    {
        output[elementOffset] = m_storage[(m_startIndex + elementOffset) % m_capacity];
    }

    outputCount = m_count;

    return true;
}

template class RingBuffer<std::uint8_t>;
template class RingBuffer<std::uint16_t>;
template class RingBuffer<std::uint32_t>;
template class RingBuffer<std::uint64_t>;

struct RingBufferUINT8 : public RingBuffer<std::uint8_t>
{
    using RingBuffer<std::uint8_t>::RingBuffer;
};

struct RingBufferUINT16 : public RingBuffer<std::uint16_t>
{
    using RingBuffer<std::uint16_t>::RingBuffer;
};

struct RingBufferUINT32 : public RingBuffer<std::uint32_t>
{
    using RingBuffer<std::uint32_t>::RingBuffer;
};

struct RingBufferUINT64 : public RingBuffer<std::uint64_t>
{
    using RingBuffer<std::uint64_t>::RingBuffer;
};

namespace
{

template <typename Handle>
Handle* makeBufferImpl(std::size_t capacity)
{
    if (capacity == 0U)
    {
        return nullptr;
    }

    try
    {
        return new Handle(capacity);
    }
    catch (const std::bad_alloc&)
    {
        return nullptr;
    }
}

template <typename Handle, typename Value>
RingBufferStatus pushImpl(Handle* buffer, Value value)
{
    if (buffer == nullptr)
    {
        return ringBufferStatusErrorNullPointer;
    }

    buffer->push(value);

    return ringBufferStatusOk;
}

template <typename Handle>
RingBufferStatus clearImpl(Handle* buffer)
{
    if (buffer == nullptr)
    {
        return ringBufferStatusErrorNullPointer;
    }

    buffer->clear();

    return ringBufferStatusOk;
}

template <typename Handle>
std::size_t capacityImpl(const Handle* buffer)
{
    if (buffer == nullptr)
    {
        return 0U;
    }

    return buffer->capacity();
}

template <typename Handle>
std::size_t countImpl(const Handle* buffer)
{
    if (buffer == nullptr)
    {
        return 0U;
    }

    return buffer->count();
}

template <typename Handle, typename Value>
RingBufferStatus snapshotImpl(
    const Handle* buffer,
    Value* output,
    std::size_t outputCapacity,
    std::size_t* outputCount
)
{
    if (buffer == nullptr || output == nullptr || outputCount == nullptr)
    {
        return ringBufferStatusErrorNullPointer;
    }

    std::size_t copied = 0U;

    if (!buffer->snapshot(output, outputCapacity, copied))
    {
        return ringBufferStatusErrorOutputTooSmall;
    }

    *outputCount = copied;

    return ringBufferStatusOk;
}

} // namespace

extern "C"
{

RingBufferUINT8* makeBufferUINT8(std::size_t capacity)
{
    return makeBufferImpl<RingBufferUINT8>(capacity);
}

RingBufferUINT16* makeBufferUINT16(std::size_t capacity)
{
    return makeBufferImpl<RingBufferUINT16>(capacity);
}

RingBufferUINT32* makeBufferUINT32(std::size_t capacity)
{
    return makeBufferImpl<RingBufferUINT32>(capacity);
}

RingBufferUINT64* makeBufferUINT64(std::size_t capacity)
{
    return makeBufferImpl<RingBufferUINT64>(capacity);
}

void ringBufferDestroyUINT8(RingBufferUINT8* buffer)
{
    delete buffer;
}

void ringBufferDestroyUINT16(RingBufferUINT16* buffer)
{
    delete buffer;
}

void ringBufferDestroyUINT32(RingBufferUINT32* buffer)
{
    delete buffer;
}

void ringBufferDestroyUINT64(RingBufferUINT64* buffer)
{
    delete buffer;
}

RingBufferStatus ringBufferPushUINT8(RingBufferUINT8* buffer, std::uint8_t value)
{
    return pushImpl(buffer, value);
}

RingBufferStatus ringBufferPushUINT16(RingBufferUINT16* buffer, std::uint16_t value)
{
    return pushImpl(buffer, value);
}

RingBufferStatus ringBufferPushUINT32(RingBufferUINT32* buffer, std::uint32_t value)
{
    return pushImpl(buffer, value);
}

RingBufferStatus ringBufferPushUINT64(RingBufferUINT64* buffer, std::uint64_t value)
{
    return pushImpl(buffer, value);
}

RingBufferStatus ringBufferClearUINT8(RingBufferUINT8* buffer)
{
    return clearImpl(buffer);
}

RingBufferStatus ringBufferClearUINT16(RingBufferUINT16* buffer)
{
    return clearImpl(buffer);
}

RingBufferStatus ringBufferClearUINT32(RingBufferUINT32* buffer)
{
    return clearImpl(buffer);
}

RingBufferStatus ringBufferClearUINT64(RingBufferUINT64* buffer)
{
    return clearImpl(buffer);
}

std::size_t ringBufferGetCapacityUINT8(const RingBufferUINT8* buffer)
{
    return capacityImpl(buffer);
}

std::size_t ringBufferGetCapacityUINT16(const RingBufferUINT16* buffer)
{
    return capacityImpl(buffer);
}

std::size_t ringBufferGetCapacityUINT32(const RingBufferUINT32* buffer)
{
    return capacityImpl(buffer);
}

std::size_t ringBufferGetCapacityUINT64(const RingBufferUINT64* buffer)
{
    return capacityImpl(buffer);
}

std::size_t ringBufferGetCountUINT8(const RingBufferUINT8* buffer)
{
    return countImpl(buffer);
}

std::size_t ringBufferGetCountUINT16(const RingBufferUINT16* buffer)
{
    return countImpl(buffer);
}

std::size_t ringBufferGetCountUINT32(const RingBufferUINT32* buffer)
{
    return countImpl(buffer);
}

std::size_t ringBufferGetCountUINT64(const RingBufferUINT64* buffer)
{
    return countImpl(buffer);
}

RingBufferStatus ringBufferSnapshotUINT8(
    const RingBufferUINT8* buffer,
    std::uint8_t* output,
    std::size_t outputCapacity,
    std::size_t* outputCount
)
{
    return snapshotImpl(buffer, output, outputCapacity, outputCount);
}

RingBufferStatus ringBufferSnapshotUINT16(
    const RingBufferUINT16* buffer,
    std::uint16_t* output,
    std::size_t outputCapacity,
    std::size_t* outputCount
)
{
    return snapshotImpl(buffer, output, outputCapacity, outputCount);
}

RingBufferStatus ringBufferSnapshotUINT32(
    const RingBufferUINT32* buffer,
    std::uint32_t* output,
    std::size_t outputCapacity,
    std::size_t* outputCount
)
{
    return snapshotImpl(buffer, output, outputCapacity, outputCount);
}

RingBufferStatus ringBufferSnapshotUINT64(
    const RingBufferUINT64* buffer,
    std::uint64_t* output,
    std::size_t outputCapacity,
    std::size_t* outputCount
)
{
    return snapshotImpl(buffer, output, outputCapacity, outputCount);
}

} // extern "C"
