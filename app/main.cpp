#include "ringBuffer/ringBuffer.h"
#include "histogram/histogram.h"

#include <cstdint>
#include <iostream>
#include <vector>

namespace
{

constexpr std::uint8_t timestampFractionBits = 32U;

constexpr std::size_t eventCapacity = 16U;
constexpr std::uint16_t histogramBins = 4U;

constexpr std::size_t rotationStartSeconds = 0U;
constexpr std::size_t rotationEndSeconds = 4U;

std::uint64_t secondsToTimestamp(std::uint64_t seconds)
{
    return seconds << timestampFractionBits;
}

} // namespace

int main()
{
    RingBufferUINT64* timestampBuffer = makeBufferUINT64(eventCapacity);
    RingBufferUINT16* energyBuffer = makeBufferUINT16(eventCapacity);

    if (timestampBuffer == nullptr || energyBuffer == nullptr)
    {
        std::cerr << "Failed to create ring buffers\n";
        ringBufferDestroyUINT64(timestampBuffer);
        ringBufferDestroyUINT16(energyBuffer);
        return 1;
    }

    for (std::uint64_t second = rotationStartSeconds; second < rotationEndSeconds; ++second)
    {
        const std::uint64_t timestamp = secondsToTimestamp(second);
        const std::uint16_t energy = static_cast<std::uint16_t>(second);

        if (ringBufferPushUINT64(timestampBuffer, timestamp) != ringBufferStatusOk
            || ringBufferPushUINT16(energyBuffer, energy) != ringBufferStatusOk)
        {
            std::cerr << "Failed to push event\n";
            ringBufferDestroyUINT64(timestampBuffer);
            ringBufferDestroyUINT16(energyBuffer);
            return 1;
        }
    }

    const std::size_t eventCount = ringBufferGetCountUINT64(timestampBuffer);

    std::vector<std::uint64_t> timestamps(eventCount);
    std::vector<std::uint16_t> energies(eventCount);
    std::size_t copiedTimestamps = 0U;
    std::size_t copiedEnergies = 0U;

    if (ringBufferSnapshotUINT64(timestampBuffer, timestamps.data(), timestamps.size(), &copiedTimestamps) != ringBufferStatusOk
        || ringBufferSnapshotUINT16(energyBuffer, energies.data(), energies.size(), &copiedEnergies) != ringBufferStatusOk)
    {
        std::cerr << "Failed to copy snapshot\n";
        ringBufferDestroyUINT64(timestampBuffer);
        ringBufferDestroyUINT16(energyBuffer);
        return 1;
    }

    std::vector<EventRecord> events(eventCount);

    for (std::size_t index = 0U; index < eventCount; ++index)
    {
        events[index] = EventRecord{timestamps[index], energies[index]};
    }

    std::vector<std::uint32_t> histogram(histogramBins);

    const int usedEvents = science_make_histogram(
        reinterpret_cast<std::uint8_t*>(events.data()),
        reinterpret_cast<std::uint8_t*>(histogram.data()),
        histogramBins,
        secondsToTimestamp(rotationStartSeconds),
        secondsToTimestamp(rotationEndSeconds)
    );

    std::cout << "Used events: " << usedEvents << '\n';

    for (std::uint16_t bin = 0U; bin < histogramBins; ++bin)
    {
        std::cout << "Bin " << bin << ": " << histogram[bin] << '\n';
    }

    ringBufferDestroyUINT64(timestampBuffer);
    ringBufferDestroyUINT16(energyBuffer);

    return 0;
}
