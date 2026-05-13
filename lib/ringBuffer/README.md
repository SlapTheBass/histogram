# ringBuffer

A thread-safe, fixed-capacity ring buffer. When full, `push` overwrites the oldest element. `snapshot` produces an in-order copy of the currently-held elements.

Internally the buffer is a C++ class template `RingBuffer<T>`. The public C API exposes typed factories for the four standard-width unsigned integers: `uint8_t`, `uint16_t`, `uint32_t`, `uint64_t`.

## CMake target

```cmake
target_link_libraries(your_target PRIVATE ringBuffer::ringBuffer)
```

## C API

```c
#include "ringBuffer/ringBuffer.h"
```

For each element type `XX` in `{UINT8, UINT16, UINT32, UINT64}`:

| Function | Description |
|---|---|
| `RingBufferXX* makeBufferXX(size_t capacity)` | Allocate; returns `NULL` if `capacity == 0` or allocation fails. |
| `void ringBufferDestroyXX(RingBufferXX*)` | Free. Safe on `NULL`. |
| `RingBufferStatus ringBufferPushXX(RingBufferXX*, uintNN_t value)` | Append; overwrites the oldest element when full. |
| `RingBufferStatus ringBufferClearXX(RingBufferXX*)` | Reset count to zero. Storage is not freed. |
| `size_t ringBufferGetCapacityXX(const RingBufferXX*)` | Maximum element count. |
| `size_t ringBufferGetCountXX(const RingBufferXX*)` | Current element count. |
| `RingBufferStatus ringBufferSnapshotXX(const RingBufferXX*, uintNN_t* out, size_t outCapacity, size_t* outCount)` | Copy in-order to `out`. Returns `ringBufferStatusErrorOutputTooSmall` if `outCapacity < count`. |

### Status codes

```c
typedef enum RingBufferStatus {
    ringBufferStatusOk                    =  0,
    ringBufferStatusErrorNullPointer      = -1,
    ringBufferStatusErrorInvalidArgument  = -2,
    ringBufferStatusErrorNoMemory         = -3,
    ringBufferStatusErrorOutputTooSmall   = -4,
} RingBufferStatus;
```

### Usage

```c
RingBufferUINT64* buffer = makeBufferUINT64(16);

ringBufferPushUINT64(buffer, 42ULL);
ringBufferPushUINT64(buffer, 43ULL);

uint64_t out[16];
size_t copied = 0;
ringBufferSnapshotUINT64(buffer, out, 16, &copied);

ringBufferDestroyUINT64(buffer);
```

## C++ template

`RingBuffer<T>` itself is declared in the public header, but only the four `uint{8,16,32,64}_t` instantiations are linked in (explicit instantiations in `ringBuffer.cpp`). Instantiating with another type fails at link time. To support a new type, add an `extern template` line at the bottom of `ringBuffer.cpp` and expose a typed C wrapper.

```cpp
RingBuffer<std::uint32_t> buffer(8);
buffer.push(7U);

std::vector<std::uint32_t> out(buffer.capacity());
std::size_t copied = 0U;
buffer.snapshot(out.data(), out.size(), copied);
```

## Concurrency

All operations take an internal `std::mutex`. Push, clear, count, and snapshot are safe to call from multiple threads on the same instance. `capacity()` is `const` and lock-free (the capacity is fixed at construction).

## Tests

12 typed tests (one suite per element type × three scenarios) live in [tests/ringBufferTest.cpp](../../tests/ringBufferTest.cpp) and run as part of the project test target.
