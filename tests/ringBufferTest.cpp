#include "ringBuffer/ringBuffer.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace
{

constexpr std::size_t bufferCapacity = 3U;

constexpr std::uint32_t firstValue = 10U;
constexpr std::uint32_t secondValue = 20U;
constexpr std::uint32_t thirdValue = 30U;
constexpr std::uint32_t fourthValue = 40U;

template <typename T>
struct RingBufferTraits;

template <>
struct RingBufferTraits<std::uint8_t>
{
    using Handle = RingBufferUINT8;
    static Handle* make(std::size_t capacity) { return makeBufferUINT8(capacity); }
    static void destroy(Handle* buffer) { ringBufferDestroyUINT8(buffer); }
    static RingBufferStatus push(Handle* buffer, std::uint8_t value) { return ringBufferPushUINT8(buffer, value); }
    static std::size_t capacity(const Handle* buffer) { return ringBufferGetCapacityUINT8(buffer); }
    static std::size_t count(const Handle* buffer) { return ringBufferGetCountUINT8(buffer); }
    static RingBufferStatus snapshot(const Handle* buffer, std::uint8_t* output, std::size_t outputCapacity, std::size_t* outputCount)
    {
        return ringBufferSnapshotUINT8(buffer, output, outputCapacity, outputCount);
    }
};

template <>
struct RingBufferTraits<std::uint16_t>
{
    using Handle = RingBufferUINT16;
    static Handle* make(std::size_t capacity) { return makeBufferUINT16(capacity); }
    static void destroy(Handle* buffer) { ringBufferDestroyUINT16(buffer); }
    static RingBufferStatus push(Handle* buffer, std::uint16_t value) { return ringBufferPushUINT16(buffer, value); }
    static std::size_t capacity(const Handle* buffer) { return ringBufferGetCapacityUINT16(buffer); }
    static std::size_t count(const Handle* buffer) { return ringBufferGetCountUINT16(buffer); }
    static RingBufferStatus snapshot(const Handle* buffer, std::uint16_t* output, std::size_t outputCapacity, std::size_t* outputCount)
    {
        return ringBufferSnapshotUINT16(buffer, output, outputCapacity, outputCount);
    }
};

template <>
struct RingBufferTraits<std::uint32_t>
{
    using Handle = RingBufferUINT32;
    static Handle* make(std::size_t capacity) { return makeBufferUINT32(capacity); }
    static void destroy(Handle* buffer) { ringBufferDestroyUINT32(buffer); }
    static RingBufferStatus push(Handle* buffer, std::uint32_t value) { return ringBufferPushUINT32(buffer, value); }
    static std::size_t capacity(const Handle* buffer) { return ringBufferGetCapacityUINT32(buffer); }
    static std::size_t count(const Handle* buffer) { return ringBufferGetCountUINT32(buffer); }
    static RingBufferStatus snapshot(const Handle* buffer, std::uint32_t* output, std::size_t outputCapacity, std::size_t* outputCount)
    {
        return ringBufferSnapshotUINT32(buffer, output, outputCapacity, outputCount);
    }
};

template <>
struct RingBufferTraits<std::uint64_t>
{
    using Handle = RingBufferUINT64;
    static Handle* make(std::size_t capacity) { return makeBufferUINT64(capacity); }
    static void destroy(Handle* buffer) { ringBufferDestroyUINT64(buffer); }
    static RingBufferStatus push(Handle* buffer, std::uint64_t value) { return ringBufferPushUINT64(buffer, value); }
    static std::size_t capacity(const Handle* buffer) { return ringBufferGetCapacityUINT64(buffer); }
    static std::size_t count(const Handle* buffer) { return ringBufferGetCountUINT64(buffer); }
    static RingBufferStatus snapshot(const Handle* buffer, std::uint64_t* output, std::size_t outputCapacity, std::size_t* outputCount)
    {
        return ringBufferSnapshotUINT64(buffer, output, outputCapacity, outputCount);
    }
};

} // namespace

template <typename T>
class RingBufferTypedTest : public ::testing::Test
{
};

using RingBufferElementTypes = ::testing::Types<
    std::uint8_t,
    std::uint16_t,
    std::uint32_t,
    std::uint64_t
>;

TYPED_TEST_SUITE(RingBufferTypedTest, RingBufferElementTypes);

TYPED_TEST(RingBufferTypedTest, CreatesAndDestroysBuffer)
{
    using Traits = RingBufferTraits<TypeParam>;

    auto* buffer = Traits::make(bufferCapacity);

    ASSERT_NE(buffer, nullptr);

    EXPECT_EQ(Traits::capacity(buffer), bufferCapacity);
    EXPECT_EQ(Traits::count(buffer), 0U);

    Traits::destroy(buffer);
}

TYPED_TEST(RingBufferTypedTest, PushesElementsAndCopiesSnapshot)
{
    using Traits = RingBufferTraits<TypeParam>;

    auto* buffer = Traits::make(bufferCapacity);

    ASSERT_NE(buffer, nullptr);

    EXPECT_EQ(Traits::push(buffer, static_cast<TypeParam>(firstValue)), ringBufferStatusOk);
    EXPECT_EQ(Traits::push(buffer, static_cast<TypeParam>(secondValue)), ringBufferStatusOk);

    EXPECT_EQ(Traits::count(buffer), 2U);

    std::vector<TypeParam> snapshot(bufferCapacity);
    std::size_t copiedElements = 0U;

    EXPECT_EQ(
        Traits::snapshot(buffer, snapshot.data(), snapshot.size(), &copiedElements),
        ringBufferStatusOk
    );

    EXPECT_EQ(copiedElements, 2U);
    EXPECT_EQ(snapshot[0U], static_cast<TypeParam>(firstValue));
    EXPECT_EQ(snapshot[1U], static_cast<TypeParam>(secondValue));

    Traits::destroy(buffer);
}

TYPED_TEST(RingBufferTypedTest, OverwritesOldestElementWhenFull)
{
    using Traits = RingBufferTraits<TypeParam>;

    auto* buffer = Traits::make(bufferCapacity);

    ASSERT_NE(buffer, nullptr);

    EXPECT_EQ(Traits::push(buffer, static_cast<TypeParam>(firstValue)), ringBufferStatusOk);
    EXPECT_EQ(Traits::push(buffer, static_cast<TypeParam>(secondValue)), ringBufferStatusOk);
    EXPECT_EQ(Traits::push(buffer, static_cast<TypeParam>(thirdValue)), ringBufferStatusOk);
    EXPECT_EQ(Traits::push(buffer, static_cast<TypeParam>(fourthValue)), ringBufferStatusOk);

    std::vector<TypeParam> snapshot(bufferCapacity);
    std::size_t copiedElements = 0U;

    EXPECT_EQ(
        Traits::snapshot(buffer, snapshot.data(), snapshot.size(), &copiedElements),
        ringBufferStatusOk
    );

    EXPECT_EQ(copiedElements, bufferCapacity);
    EXPECT_EQ(snapshot[0U], static_cast<TypeParam>(secondValue));
    EXPECT_EQ(snapshot[1U], static_cast<TypeParam>(thirdValue));
    EXPECT_EQ(snapshot[2U], static_cast<TypeParam>(fourthValue));

    Traits::destroy(buffer);
}
