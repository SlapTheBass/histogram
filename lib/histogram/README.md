# histogram

Generates a sky-map histogram (events vs. angular position, proxied by time) or an energy histogram for one rotation of a particle-detection instrument.

## CMake target

```cmake
target_link_libraries(your_target PRIVATE histogram::histogram)
```

## Event format

Events are a `uint64` timestamp followed by a `uint16` energy:

```c
typedef struct EventRecord {
    uint64_t timestamp;
    uint16_t energy;
} EventRecord;
```

The timestamp is a Q32.32 fixed-point seconds value — the upper 32 bits are integer seconds, the lower 32 bits are the fractional part where one tick equals `1 / 2^32` of a second. Convert seconds to a timestamp with `seconds << 32`.

`events_data` passed to the functions below is `(uint8_t*)events`, where `events` is a contiguous array of `EventRecord`.

## API

```c
#include "histogram/histogram.h"
```

### `science_make_histogram`

```c
int science_make_histogram(
    uint8_t* events_data,
    uint8_t* histogram,
    uint16_t bins,
    uint64_t rotation_start,
    uint64_t rotation_end);
```

Bins events from a single rotation by time (and therefore by angular position, assuming the rotation is linear in time).

- `events_data` — pointer to a contiguous `EventRecord[]`. May start before `rotation_start`; events with `timestamp < rotation_start` are skipped.
- `histogram` — pointer to an output buffer of **`bins * sizeof(uint32_t)`** bytes. Cleared at the start of every call.
- `bins` — number of bins; must be `> 0`.
- `rotation_start`, `rotation_end` — Q32.32 timestamps. `rotation_end` must be strictly greater than `rotation_start`.
- **Returns** the number of events that contributed to the histogram, or `-1` on invalid input.

### `science_make_energy_histogram`

```c
int science_make_energy_histogram(
    uint8_t* events_data,
    uint8_t* histogram,
    uint16_t bins,
    uint64_t rotation_start,
    uint64_t rotation_end,
    uint16_t energy_min,
    uint16_t energy_max);
```

Same iteration as `science_make_histogram`, but bins events by energy within the half-open range `[energy_min, energy_max)`. Events whose energy falls outside that range are skipped (and do not count toward the return value).

`energy_max` must be strictly greater than `energy_min`.

## Caller obligations

The events array **must** contain at least one event with `timestamp >= rotation_end` past the last event of interest. The function stops iterating only when it sees such an event; without one it walks off the end of the array. This matches the spec's guarantee that the source ring buffer holds more data than is required to build the histogram.

## Failure modes

`-1` is returned for any of:

- `events_data == NULL`
- `histogram == NULL`
- `bins == 0`
- `rotation_end <= rotation_start`
- (energy variant) `energy_max <= energy_min`

## Usage

```c
EventRecord events[N + 1];
fill_events(events);
events[N] = (EventRecord){ rotation_end, 0 };  // sentinel

uint32_t bins[360] = {0};
int used = science_make_histogram(
    (uint8_t*)events,
    (uint8_t*)bins,
    360,
    rotation_start,
    rotation_end);

if (used < 0) { /* invalid input */ }
```

## Tests

11 tests in [tests/histogramTest.cpp](../../tests/histogramTest.cpp) cover input validation, the inclusive-start/exclusive-end window, skipping events before the rotation, distribution across bins, a 2.1 M-event continuous 3-rotation scenario (with per-bin uniformity check), end-to-end integration with the ring buffer, and four energy-histogram cases.
