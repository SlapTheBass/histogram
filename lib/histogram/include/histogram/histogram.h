#ifndef HISTOGRAM_H
#define HISTOGRAM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EventRecord
{
    uint64_t timestamp;
    uint16_t energy;
} EventRecord;

int science_make_histogram(
    uint8_t* events_data,
    uint8_t* histogram,
    uint16_t bins,
    uint64_t rotation_start,
    uint64_t rotation_end
);

int science_make_energy_histogram(
    uint8_t* events_data,
    uint8_t* histogram,
    uint16_t bins,
    uint64_t rotation_start,
    uint64_t rotation_end,
    uint16_t energy_min,
    uint16_t energy_max
);

#ifdef __cplusplus
}
#endif

#endif
