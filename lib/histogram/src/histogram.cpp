#include "histogram/histogram.h"

#include <algorithm>
#include <cstdint>

namespace
{

constexpr int failureResult = -1;

enum class EventPosition
{
    beforeRotation,
    insideRotation,
    afterRotation
};

EventPosition classify(std::uint64_t eventTime, std::uint64_t start, std::uint64_t end)
{
    if (eventTime < start)
    {
        return EventPosition::beforeRotation;
    }

    if (eventTime >= end)
    {
        return EventPosition::afterRotation;
    }

    return EventPosition::insideRotation;
}

bool inputIsValid(
    const std::uint8_t* eventsData,
    const std::uint8_t* histogramData,
    std::uint16_t bins,
    std::uint64_t rotationStart,
    std::uint64_t rotationEnd
)
{
    return eventsData != nullptr
        && histogramData != nullptr
        && bins > 0U
        && rotationEnd > rotationStart;
}

std::uint16_t clampBin(std::uint64_t bin, std::uint16_t binCount)
{
    const std::uint64_t maxBin = static_cast<std::uint64_t>(binCount - 1U);

    return static_cast<std::uint16_t>(bin > maxBin ? maxBin : bin);
}

class TimeBinMapper
{
public:
    TimeBinMapper(std::uint64_t rotationStart, std::uint64_t rotationDuration, std::uint16_t binCount)
        : m_start(rotationStart)
        , m_duration(rotationDuration)
        , m_bins(binCount)
    {
    }

    std::uint16_t map(const EventRecord& event) const
    {
        const std::uint64_t offset = event.timestamp - m_start;

#if defined(__SIZEOF_INT128__)
        const auto bin = static_cast<std::uint64_t>(
            (static_cast<__uint128_t>(offset) * m_bins) / m_duration
        );
#else
        const auto bin = static_cast<std::uint64_t>(
            (static_cast<long double>(offset) * m_bins) / m_duration
        );
#endif

        return clampBin(bin, m_bins);
    }

private:
    std::uint64_t m_start;
    std::uint64_t m_duration;
    std::uint16_t m_bins;
};

class EnergyBinMapper
{
public:
    EnergyBinMapper(std::uint16_t energyMin, std::uint16_t energyMax, std::uint16_t binCount)
        : m_minEnergy(energyMin)
        , m_energySpan(static_cast<std::uint32_t>(energyMax) - energyMin)
        , m_bins(binCount)
    {
    }

    bool inRange(const EventRecord& event) const
    {
        return event.energy >= m_minEnergy && event.energy < m_minEnergy + m_energySpan;
    }

    std::uint16_t map(const EventRecord& event) const
    {
        const std::uint32_t offset = static_cast<std::uint32_t>(event.energy) - m_minEnergy;

        return clampBin((offset * m_bins) / m_energySpan, m_bins);
    }

private:
    std::uint16_t m_minEnergy;
    std::uint32_t m_energySpan;
    std::uint16_t m_bins;
};

template <typename BinMapper, typename BinFilter>
int buildHistogram(
    const EventRecord* events,
    std::uint32_t* histogram,
    std::uint16_t binCount,
    std::uint64_t rotationStart,
    std::uint64_t rotationEnd,
    const BinMapper& mapper,
    const BinFilter& filter
)
{
    std::fill(histogram, histogram + binCount, 0U);

    int usedEvents = 0;

    while (true)
    {
        const EventPosition position = classify(events->timestamp, rotationStart, rotationEnd);

        if (position == EventPosition::afterRotation)
        {
            return usedEvents;
        }

        if (position == EventPosition::insideRotation && filter(*events))
        {
            ++histogram[mapper.map(*events)];
            ++usedEvents;
        }

        ++events;
    }
}

struct AcceptAll
{
    bool operator()(const EventRecord&) const { return true; }
};

} // namespace

extern "C"
{

int science_make_histogram( // NOLINT(readability-identifier-naming)
    std::uint8_t* events_data,
    std::uint8_t* histogram,
    std::uint16_t bins,
    std::uint64_t rotation_start,
    std::uint64_t rotation_end
)
{
    if (!inputIsValid(events_data, histogram, bins, rotation_start, rotation_end))
    {
        return failureResult;
    }

    const TimeBinMapper mapper(rotation_start, rotation_end - rotation_start, bins);

    return buildHistogram(
        reinterpret_cast<const EventRecord*>(events_data),
        reinterpret_cast<std::uint32_t*>(histogram),
        bins,
        rotation_start,
        rotation_end,
        mapper,
        AcceptAll{}
    );
}

int science_make_energy_histogram( // NOLINT(readability-identifier-naming)
    std::uint8_t* events_data,
    std::uint8_t* histogram,
    std::uint16_t bins,
    std::uint64_t rotation_start,
    std::uint64_t rotation_end,
    std::uint16_t energy_min,
    std::uint16_t energy_max
)
{
    if (!inputIsValid(events_data, histogram, bins, rotation_start, rotation_end)
        || energy_max <= energy_min)
    {
        return failureResult;
    }

    const EnergyBinMapper mapper(energy_min, energy_max, bins);

    return buildHistogram(
        reinterpret_cast<const EventRecord*>(events_data),
        reinterpret_cast<std::uint32_t*>(histogram),
        bins,
        rotation_start,
        rotation_end,
        mapper,
        [&mapper](const EventRecord& event) { return mapper.inRange(event); }
    );
}

} // extern "C"
