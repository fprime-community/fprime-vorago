// Copyright 2026 California Institute of Technology
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//
// SPDX-License-Identifier: Apache-2.0

// ======================================================================
// \title SelectableRawTimeTest.cpp
// \brief Unit tests of SelectableRawTime under Os::RawTimeCommon
//
// Names Os::RawTimeCommon<SelectableRawTime> directly, thus runs whatever Os::RawTime the build selects. Timer values
// are deserialized in: no timer is read.
// ======================================================================
#include <gtest/gtest.h>
#include "Fw/Types/SerialBuffer.hpp"
#include "Os/RawTime.hpp"
#include "Va416x0/Mmio/ClkTree/ClkTree.hpp"
#include "Va416x0/Mmio/Timer/Timer.hpp"
#include "Va416x0/Os/SelectableRawTime/SelectableRawTime.hpp"

namespace {

using RawTime = Os::RawTimeCommon<Va416x0Os::SelectableRawTime>;
using Status = Os::RawTimeInterface::Status;

constexpr U32 TIMER_HZ = 50U * 1000U * 1000U;
constexpr U32 TICKS_PER_USEC = TIMER_HZ / 1000000U;
constexpr U8 SINGLE_TIMER = 2;

// One implementation is held at a time: storage of the larger, the source, and the pointer to it
static_assert(sizeof(Va416x0Os::SelectableRawTime) <
                  sizeof(Va416x0Os::TimerRawTime) + sizeof(Va416x0Os::TimerSingleRawTime) + 2 * sizeof(void*),
              "SelectableRawTime must not hold both implementations");

//! Set the value of a RAWTIME_TIMER_SINGLE time, in ticks
void setSingle(RawTime& time, U32 ticks) {
    U8 data[sizeof(U32)];
    Fw::ExternalSerializeBuffer buffer(data, sizeof(data));
    ASSERT_EQ(buffer.serializeFrom(ticks), Fw::FW_SERIALIZE_OK);
    ASSERT_EQ(time.deserializeFrom(buffer), Fw::FW_SERIALIZE_OK);
}

//! Get the value of a RAWTIME_TIMER_SINGLE time, in ticks
U32 getSingle(const RawTime& time) {
    U8 data[sizeof(U32)];
    Fw::ExternalSerializeBuffer buffer(data, sizeof(data));
    EXPECT_EQ(time.serializeTo(buffer), Fw::FW_SERIALIZE_OK);
    U32 ticks = 0;
    EXPECT_EQ(buffer.deserializeTo(ticks), Fw::FW_SERIALIZE_OK);
    return ticks;
}

class SelectableRawTimeTest : public ::testing::Test {
  protected:
    void SetUp() override {
        // 100 MHz system clock: timers 0 to 15 tick at 50 MHz
        auto clktree = Va416x0Mmio::ClkTree::createClockTreeUnvalidated(
            TIMER_HZ * 2, 0, 0, 0, 0, 0, 1, Va416x0Mmio::SysclkSource::EXTERNAL_CLK, Va416x0Mmio::PllSource::NONE, 1);
        (void)clktree.applyClkTree();
        Va416x0Os::TimerRawTime::clearConfiguration();
        Va416x0Os::TimerRawTime::configure(0, 1, Va416x0Os::TimerRawTime::TIMER_BITS64);
        Va416x0Os::TimerSingleRawTime::configure(SINGLE_TIMER);
    }
};

}  // namespace

// The source passed at construction selects the implementation
TEST_F(SelectableRawTimeTest, SourceSelectsImplementation) {
    RawTime byDefault;
    RawTime defaultSource(Os::RAWTIME_DEFAULT);
    RawTime single(Os::RAWTIME_TIMER_SINGLE);
    EXPECT_EQ(byDefault.getSource(), Os::RAWTIME_DEFAULT);
    EXPECT_EQ(defaultSource.getSource(), Os::RAWTIME_DEFAULT);
    EXPECT_EQ(single.getSource(), Os::RAWTIME_TIMER_SINGLE);

    // TimerRawTime serializes its 64-bit count, TimerSingleRawTime its 32-bit count
    U8 data[2 * sizeof(U64)];
    Fw::ExternalSerializeBuffer defaultBuffer(data, sizeof(data));
    ASSERT_EQ(defaultSource.serializeTo(defaultBuffer), Fw::FW_SERIALIZE_OK);
    EXPECT_EQ(defaultBuffer.getSize(), sizeof(U64));
    Fw::ExternalSerializeBuffer singleBuffer(data, sizeof(data));
    ASSERT_EQ(single.serializeTo(singleBuffer), Fw::FW_SERIALIZE_OK);
    EXPECT_EQ(singleBuffer.getSize(), sizeof(U32));
}

// An unknown source is rejected
TEST_F(SelectableRawTimeTest, UnknownSourceAsserts) {
    ASSERT_DEATH(RawTime time(static_cast<Os::RawTimeSource>(1)), "");
}

// getDiffUsec and getTimeInterval on RAWTIME_TIMER_SINGLE are those of TimerSingleRawTime
TEST_F(SelectableRawTimeTest, SingleDifference) {
    RawTime start(Os::RAWTIME_TIMER_SINGLE);
    RawTime end(Os::RAWTIME_TIMER_SINGLE);
    setSingle(start, 1000);
    setSingle(end, 1000 + 3 * TICKS_PER_USEC);
    U32 usec = 0;
    ASSERT_EQ(end.getDiffUsec(start, usec), Status::OP_OK);
    EXPECT_EQ(usec, 3U);

    // The single timer wraps: a later time with a smaller count is still later, which the interval path of
    // Os::RawTime over TimerRawTime would not report
    setSingle(start, 0xFFFFFFFFU - (TICKS_PER_USEC - 1U));
    setSingle(end, TICKS_PER_USEC);
    ASSERT_EQ(end.getDiffUsec(start, usec), Status::OP_OK);
    EXPECT_EQ(usec, 2U);

    Fw::TimeInterval interval;
    ASSERT_EQ(end.getTimeInterval(start, interval), Status::OP_OK);
    EXPECT_EQ(interval.getSeconds(), 0U);
    EXPECT_EQ(interval.getUSeconds(), 2U);
}

// getDiffUsec on RAWTIME_DEFAULT is computed from the TimerRawTime interval
TEST_F(SelectableRawTimeTest, DefaultDifference) {
    RawTime start(Os::RAWTIME_DEFAULT);
    RawTime end(Os::RAWTIME_DEFAULT);
    static_cast<Va416x0Os::TimerRawTimeHandle*>(start.getHandle())->m_val = 5000;
    static_cast<Va416x0Os::TimerRawTimeHandle*>(end.getHandle())->m_val = 5000 + 2ULL * TIMER_HZ + 7 * TICKS_PER_USEC;
    U32 usec = 0;
    ASSERT_EQ(end.getDiffUsec(start, usec), Status::OP_OK);
    EXPECT_EQ(usec, 2000007U);

    Fw::TimeInterval interval;
    ASSERT_EQ(end.getTimeInterval(start, interval), Status::OP_OK);
    EXPECT_EQ(interval.getSeconds(), 2U);
    EXPECT_EQ(interval.getUSeconds(), 7U);
}

// Times read from different timers are not comparable
TEST_F(SelectableRawTimeTest, MixedSourcesRejected) {
    RawTime defaultSource(Os::RAWTIME_DEFAULT);
    RawTime single(Os::RAWTIME_TIMER_SINGLE);
    Fw::TimeInterval interval;
    U32 usec = 0;
    EXPECT_EQ(single.getTimeInterval(defaultSource, interval), Status::INVALID_PARAMS);
    EXPECT_EQ(defaultSource.getTimeInterval(single, interval), Status::INVALID_PARAMS);
    EXPECT_EQ(single.getDiffUsec(defaultSource, usec), Status::INVALID_PARAMS);
    EXPECT_EQ(defaultSource.getDiffUsec(single, usec), Status::INVALID_PARAMS);
}

// A copy takes the source and the value
TEST_F(SelectableRawTimeTest, CopyConstruction) {
    RawTime single(Os::RAWTIME_TIMER_SINGLE);
    setSingle(single, 0x12345678U);
    RawTime copy(single);
    EXPECT_EQ(copy.getSource(), Os::RAWTIME_TIMER_SINGLE);
    EXPECT_EQ(getSingle(copy), 0x12345678U);
    // The copy holds its own implementation
    setSingle(single, 1U);
    EXPECT_EQ(getSingle(copy), 0x12345678U);
}

// A copy of a RAWTIME_DEFAULT time takes the source and the value
TEST_F(SelectableRawTimeTest, DefaultCopyConstruction) {
    RawTime defaultSource(Os::RAWTIME_DEFAULT);
    static_cast<Va416x0Os::TimerRawTimeHandle*>(defaultSource.getHandle())->m_val = 0x123456789ABCDEF0ULL;
    RawTime copy(defaultSource);
    EXPECT_EQ(copy.getSource(), Os::RAWTIME_DEFAULT);
    EXPECT_EQ(static_cast<Va416x0Os::TimerRawTimeHandle*>(copy.getHandle())->m_val, 0x123456789ABCDEF0ULL);
    // The copy holds its own implementation
    static_cast<Va416x0Os::TimerRawTimeHandle*>(defaultSource.getHandle())->m_val = 1U;
    EXPECT_EQ(static_cast<Va416x0Os::TimerRawTimeHandle*>(copy.getHandle())->m_val, 0x123456789ABCDEF0ULL);
}

// Assignment takes the source and the value, including from the other source
TEST_F(SelectableRawTimeTest, CopyAssignment) {
    RawTime single(Os::RAWTIME_TIMER_SINGLE);
    setSingle(single, 0x0BADF00DU);
    RawTime assigned(Os::RAWTIME_DEFAULT);
    assigned = single;
    EXPECT_EQ(assigned.getSource(), Os::RAWTIME_TIMER_SINGLE);
    EXPECT_EQ(getSingle(assigned), 0x0BADF00DU);
    U32 usec = 1;
    EXPECT_EQ(assigned.getDiffUsec(single, usec), Status::OP_OK);
    EXPECT_EQ(usec, 0U);

    RawTime& self = assigned;
    assigned = self;
    EXPECT_EQ(getSingle(assigned), 0x0BADF00DU);

    RawTime defaultSource(Os::RAWTIME_DEFAULT);
    assigned = defaultSource;
    EXPECT_EQ(assigned.getSource(), Os::RAWTIME_DEFAULT);
    EXPECT_EQ(assigned.getDiffUsec(defaultSource, usec), Status::OP_OK);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
