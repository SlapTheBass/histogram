#include "ringBuffer/ringBuffer.h"
#include "histogram/histogram.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace
{

constexpr std::uint8_t timestampFractionBits = 32U;

constexpr std::uint16_t smallBinCount = 4U;
constexpr std::uint16_t largeBinCount = 360U;

constexpr std::uint32_t eventsPerSecond = 100'000U;
constexpr std::uint32_t rotationDurationSeconds = 7U;
constexpr std::uint32_t rotationCount = 3U;
constexpr std::uint32_t simulationDurationSeconds = rotationDurationSeconds * rotationCount;
constexpr std::uint32_t expectedEventsPerRotation = eventsPerSecond * rotationDurationSeconds;
constexpr std::uint32_t expectedGeneratedEvents = expectedEventsPerRotation * rotationCount;

constexpr std::uint16_t energyValue = 100U;

std::uint64_t secondsToTimestamp(std::uint64_t seconds)
{
    return seconds << timestampFractionBits;
}

std::uint64_t makeEventTimestamp(std::uint64_t eventIndex)
{
    constexpr std::uint64_t timestampFractionScale = 1ULL << timestampFractionBits;

    return eventIndex * timestampFractionScale / eventsPerSecond;
}

EventRecord makeEvent(std::uint64_t timestamp, std::uint16_t energy = energyValue)
{
    return EventRecord{timestamp, energy};
}

} // namespace

TEST(Histogram, ReturnsFailureForInvalidInput)
{
    std::vector<std::uint32_t> histogram(smallBinCount);

    EXPECT_EQ(
        science_make_histogram(
            nullptr,
            reinterpret_cast<std::uint8_t*>(histogram.data()),
            smallBinCount,
            secondsToTimestamp(0U),
            secondsToTimestamp(1U)
        ),
        -1
    );

    std::vector<EventRecord> events = {
        makeEvent(secondsToTimestamp(0U))
    };

    EXPECT_EQ(
        science_make_histogram(
            reinterpret_cast<std::uint8_t*>(events.data()),
            nullptr,
            smallBinCount,
            secondsToTimestamp(0U),
            secondsToTimestamp(1U)
        ),
        -1
    );

    EXPECT_EQ(
        science_make_histogram(
            reinterpret_cast<std::uint8_t*>(events.data()),
            reinterpret_cast<std::uint8_t*>(histogram.data()),
            0U,
            secondsToTimestamp(0U),
            secondsToTimestamp(1U)
        ),
        -1
    );
}

TEST(Histogram, DistributesEventsAcrossBins)
{
    std::vector<EventRecord> events = {
        makeEvent(secondsToTimestamp(0U)),
        makeEvent(secondsToTimestamp(1U)),
        makeEvent(secondsToTimestamp(2U)),
        makeEvent(secondsToTimestamp(3U)),
        makeEvent(secondsToTimestamp(4U))
    };

    std::vector<std::uint32_t> histogram(smallBinCount);

    const int usedEvents = science_make_histogram(
        reinterpret_cast<std::uint8_t*>(events.data()),
        reinterpret_cast<std::uint8_t*>(histogram.data()),
        smallBinCount,
        secondsToTimestamp(0U),
        secondsToTimestamp(4U)
    );

    EXPECT_EQ(usedEvents, 4);
    EXPECT_EQ(histogram[0U], 1U);
    EXPECT_EQ(histogram[1U], 1U);
    EXPECT_EQ(histogram[2U], 1U);
    EXPECT_EQ(histogram[3U], 1U);
}

TEST(Histogram, UsesStartInclusiveEndExclusiveRange)
{
    std::vector<EventRecord> events = {
        makeEvent(secondsToTimestamp(1U)),
        makeEvent(secondsToTimestamp(2U)),
        makeEvent(secondsToTimestamp(3U)),
        makeEvent(secondsToTimestamp(4U))
    };

    std::vector<std::uint32_t> histogram(smallBinCount);

    const int usedEvents = science_make_histogram(
        reinterpret_cast<std::uint8_t*>(events.data()),
        reinterpret_cast<std::uint8_t*>(histogram.data()),
        smallBinCount,
        secondsToTimestamp(1U),
        secondsToTimestamp(3U)
    );

    EXPECT_EQ(usedEvents, 2);
}

TEST(Histogram, SkipsEventsBeforeRotationStart)
{
    std::vector<EventRecord> events = {
        makeEvent(secondsToTimestamp(0U)),
        makeEvent(secondsToTimestamp(1U)),
        makeEvent(secondsToTimestamp(2U)),
        makeEvent(secondsToTimestamp(3U)),
        makeEvent(secondsToTimestamp(4U)),
        makeEvent(secondsToTimestamp(5U)),
        makeEvent(secondsToTimestamp(6U))
    };

    std::vector<std::uint32_t> histogram(smallBinCount);

    const int usedEvents = science_make_histogram(
        reinterpret_cast<std::uint8_t*>(events.data()),
        reinterpret_cast<std::uint8_t*>(histogram.data()),
        smallBinCount,
        secondsToTimestamp(2U),
        secondsToTimestamp(6U)
    );

    EXPECT_EQ(usedEvents, 4);
    EXPECT_EQ(histogram[0U], 1U);
    EXPECT_EQ(histogram[1U], 1U);
    EXPECT_EQ(histogram[2U], 1U);
    EXPECT_EQ(histogram[3U], 1U);
}

TEST(Histogram, HandlesMoreThanTwoMillionEventsAcrossThreeRotations)
{
    std::vector<EventRecord> events;
    events.reserve(expectedGeneratedEvents + 1U);

    for (std::uint64_t eventIndex = 0U; eventIndex < expectedGeneratedEvents; ++eventIndex)
    {
        events.push_back(makeEvent(makeEventTimestamp(eventIndex)));
    }

    events.push_back(makeEvent(secondsToTimestamp(simulationDurationSeconds)));

    std::vector<std::uint32_t> histogram(largeBinCount);

    const std::uint32_t expectedEventsPerBin = expectedEventsPerRotation / largeBinCount;
    const std::uint32_t allowedBinDeviation = expectedEventsPerBin / 100U;

    for (std::uint32_t rotation = 0U; rotation < rotationCount; ++rotation)
    {
        const std::uint64_t rotationStart =
            secondsToTimestamp(rotation * rotationDurationSeconds);

        const std::uint64_t rotationEnd =
            secondsToTimestamp((rotation + 1U) * rotationDurationSeconds);

        const int usedEvents = science_make_histogram(
            reinterpret_cast<std::uint8_t*>(events.data()),
            reinterpret_cast<std::uint8_t*>(histogram.data()),
            largeBinCount,
            rotationStart,
            rotationEnd
        );

        EXPECT_EQ(usedEvents, static_cast<int>(expectedEventsPerRotation));

        std::uint64_t totalInBins = 0U;

        for (std::uint16_t bin = 0U; bin < largeBinCount; ++bin)
        {
            totalInBins += histogram[bin];

            EXPECT_NEAR(
                histogram[bin],
                expectedEventsPerBin,
                allowedBinDeviation
            ) << "rotation=" << rotation << " bin=" << bin;
        }

        EXPECT_EQ(totalInBins, expectedEventsPerRotation);
    }
}

TEST(HistogramIntegration, UsesRingBufferSnapshot)
{
    constexpr std::size_t bufferCapacity = 8U;
    constexpr std::uint16_t recordedEnergy = 42U;

    RingBufferUINT64* timestampBuffer = makeBufferUINT64(bufferCapacity);
    RingBufferUINT16* energyBuffer = makeBufferUINT16(bufferCapacity);

    ASSERT_NE(timestampBuffer, nullptr);
    ASSERT_NE(energyBuffer, nullptr);

    for (std::uint64_t second = 0U; second < smallBinCount; ++second)
    {
        EXPECT_EQ(
            ringBufferPushUINT64(timestampBuffer, secondsToTimestamp(second)),
            ringBufferStatusOk
        );
        EXPECT_EQ(
            ringBufferPushUINT16(energyBuffer, recordedEnergy),
            ringBufferStatusOk
        );
    }

    EXPECT_EQ(
        ringBufferPushUINT64(timestampBuffer, secondsToTimestamp(smallBinCount)),
        ringBufferStatusOk
    );
    EXPECT_EQ(
        ringBufferPushUINT16(energyBuffer, recordedEnergy),
        ringBufferStatusOk
    );

    const std::size_t eventCount = ringBufferGetCountUINT64(timestampBuffer);

    std::vector<std::uint64_t> timestamps(eventCount);
    std::vector<std::uint16_t> energies(eventCount);
    std::size_t copiedTimestamps = 0U;
    std::size_t copiedEnergies = 0U;

    EXPECT_EQ(
        ringBufferSnapshotUINT64(timestampBuffer, timestamps.data(), timestamps.size(), &copiedTimestamps),
        ringBufferStatusOk
    );
    EXPECT_EQ(
        ringBufferSnapshotUINT16(energyBuffer, energies.data(), energies.size(), &copiedEnergies),
        ringBufferStatusOk
    );

    std::vector<EventRecord> events(eventCount);

    for (std::size_t index = 0U; index < eventCount; ++index)
    {
        events[index] = makeEvent(timestamps[index], energies[index]);
    }

    std::vector<std::uint32_t> histogram(smallBinCount);

    const int usedEvents = science_make_histogram(
        reinterpret_cast<std::uint8_t*>(events.data()),
        reinterpret_cast<std::uint8_t*>(histogram.data()),
        smallBinCount,
        secondsToTimestamp(0U),
        secondsToTimestamp(4U)
    );

    EXPECT_EQ(usedEvents, 4);
    EXPECT_EQ(histogram[0U], 1U);
    EXPECT_EQ(histogram[1U], 1U);
    EXPECT_EQ(histogram[2U], 1U);
    EXPECT_EQ(histogram[3U], 1U);

    ringBufferDestroyUINT64(timestampBuffer);
    ringBufferDestroyUINT16(energyBuffer);
}

TEST(EnergyHistogram, ReturnsFailureForInvalidInput)
{
    std::vector<EventRecord> events = {
        makeEvent(secondsToTimestamp(0U), 50U)
    };

    std::vector<std::uint32_t> histogram(smallBinCount);

    EXPECT_EQ(
        science_make_energy_histogram(
            nullptr,
            reinterpret_cast<std::uint8_t*>(histogram.data()),
            smallBinCount,
            secondsToTimestamp(0U),
            secondsToTimestamp(1U),
            0U,
            100U
        ),
        -1
    );

    EXPECT_EQ(
        science_make_energy_histogram(
            reinterpret_cast<std::uint8_t*>(events.data()),
            reinterpret_cast<std::uint8_t*>(histogram.data()),
            smallBinCount,
            secondsToTimestamp(0U),
            secondsToTimestamp(1U),
            100U,
            100U
        ),
        -1
    );

    EXPECT_EQ(
        science_make_energy_histogram(
            reinterpret_cast<std::uint8_t*>(events.data()),
            reinterpret_cast<std::uint8_t*>(histogram.data()),
            smallBinCount,
            secondsToTimestamp(0U),
            secondsToTimestamp(1U),
            200U,
            100U
        ),
        -1
    );
}

TEST(EnergyHistogram, DistributesEventsAcrossEnergyBins)
{
    std::vector<EventRecord> events = {
        makeEvent(secondsToTimestamp(0U), 10U),
        makeEvent(secondsToTimestamp(0U), 30U),
        makeEvent(secondsToTimestamp(0U), 50U),
        makeEvent(secondsToTimestamp(0U), 70U),
        makeEvent(secondsToTimestamp(1U), 0U)
    };

    std::vector<std::uint32_t> histogram(smallBinCount);

    const int usedEvents = science_make_energy_histogram(
        reinterpret_cast<std::uint8_t*>(events.data()),
        reinterpret_cast<std::uint8_t*>(histogram.data()),
        smallBinCount,
        secondsToTimestamp(0U),
        secondsToTimestamp(1U),
        0U,
        80U
    );

    EXPECT_EQ(usedEvents, 4);
    EXPECT_EQ(histogram[0U], 1U);
    EXPECT_EQ(histogram[1U], 1U);
    EXPECT_EQ(histogram[2U], 1U);
    EXPECT_EQ(histogram[3U], 1U);
}

TEST(EnergyHistogram, FiltersEventsOutsideEnergyRange)
{
    std::vector<EventRecord> events = {
        makeEvent(secondsToTimestamp(0U), 5U),
        makeEvent(secondsToTimestamp(0U), 25U),
        makeEvent(secondsToTimestamp(0U), 50U),
        makeEvent(secondsToTimestamp(0U), 75U),
        makeEvent(secondsToTimestamp(0U), 200U),
        makeEvent(secondsToTimestamp(1U), 0U)
    };

    std::vector<std::uint32_t> histogram(smallBinCount);

    const int usedEvents = science_make_energy_histogram(
        reinterpret_cast<std::uint8_t*>(events.data()),
        reinterpret_cast<std::uint8_t*>(histogram.data()),
        smallBinCount,
        secondsToTimestamp(0U),
        secondsToTimestamp(1U),
        20U,
        100U
    );

    EXPECT_EQ(usedEvents, 3);
    EXPECT_EQ(histogram[0U], 1U);
    EXPECT_EQ(histogram[1U], 1U);
    EXPECT_EQ(histogram[2U], 1U);
    EXPECT_EQ(histogram[3U], 0U);
}

TEST(EnergyHistogram, SkipsEventsOutsideRotationWindow)
{
    std::vector<EventRecord> events = {
        makeEvent(secondsToTimestamp(0U), 50U),
        makeEvent(secondsToTimestamp(1U), 50U),
        makeEvent(secondsToTimestamp(2U), 50U),
        makeEvent(secondsToTimestamp(3U), 50U)
    };

    std::vector<std::uint32_t> histogram(smallBinCount);

    const int usedEvents = science_make_energy_histogram(
        reinterpret_cast<std::uint8_t*>(events.data()),
        reinterpret_cast<std::uint8_t*>(histogram.data()),
        smallBinCount,
        secondsToTimestamp(1U),
        secondsToTimestamp(3U),
        0U,
        100U
    );

    EXPECT_EQ(usedEvents, 2);
}

TEST(EnergyHistogram, BinsEventsByEnergyAcrossThreeRotations)
{
    std::vector<EventRecord> events;
    events.reserve(expectedGeneratedEvents + 1U);

    constexpr std::uint16_t energyRangeMin = 0U;
    constexpr std::uint16_t energyRangeMax = 4096U;
    constexpr std::uint16_t energyBinCount = 16U;

    for (std::uint64_t eventIndex = 0U; eventIndex < expectedGeneratedEvents; ++eventIndex)
    {
        const std::uint16_t energy = static_cast<std::uint16_t>(
            (eventIndex * energyRangeMax) / expectedGeneratedEvents
        );

        events.push_back(makeEvent(makeEventTimestamp(eventIndex), energy));
    }

    events.push_back(makeEvent(secondsToTimestamp(simulationDurationSeconds), 0U));

    std::vector<std::uint32_t> histogram(energyBinCount);

    for (std::uint32_t rotation = 0U; rotation < rotationCount; ++rotation)
    {
        const std::uint64_t rotationStart =
            secondsToTimestamp(rotation * rotationDurationSeconds);

        const std::uint64_t rotationEnd =
            secondsToTimestamp((rotation + 1U) * rotationDurationSeconds);

        const int usedEvents = science_make_energy_histogram(
            reinterpret_cast<std::uint8_t*>(events.data()),
            reinterpret_cast<std::uint8_t*>(histogram.data()),
            energyBinCount,
            rotationStart,
            rotationEnd,
            energyRangeMin,
            energyRangeMax
        );

        EXPECT_EQ(usedEvents, static_cast<int>(expectedEventsPerRotation));

        std::uint64_t totalInBins = 0U;

        for (std::uint16_t bin = 0U; bin < energyBinCount; ++bin)
        {
            totalInBins += histogram[bin];
        }

        EXPECT_EQ(totalInBins, expectedEventsPerRotation);
    }
}
