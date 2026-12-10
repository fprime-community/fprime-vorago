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
// \title SelectableRawTime.hpp
// \brief RawTime that selects the VA416x0 timer implementation per instance
// ======================================================================
#ifndef Va416x0_SelectableRawTime_HPP
#define Va416x0_SelectableRawTime_HPP

#include <Os/Interfaces/RawTimeInterface.hpp>
#include "Va416x0/Os/TimerRawTime/TimerRawTime.hpp"
#include "Va416x0/Os/TimerSingleRawTime/TimerSingleRawTime.hpp"

namespace Va416x0Os {

//! \brief RawTime whose implementation is chosen by the RawTimeSource passed at construction
//!
//! Os::RawTime is selected at compile time for the whole build. A build that needs both VA416x0 timers at once
//! (e.g. MainLoop on RAWTIME_TIMER_SINGLE, everything else on RAWTIME_DEFAULT) selects this class: it holds storage
//! large enough for either TimerRawTime or TimerSingleRawTime, constructs the one matching the source in that
//! storage, and forwards every call to it.
//!
//! A build that needs one timer only selects TimerRawTime or TimerSingleRawTime directly and pays no dispatch.
class SelectableRawTime : public Os::RawTimeInterface {
  public:
    //! \brief Construct on RAWTIME_DEFAULT (TimerRawTime)
    SelectableRawTime();

    //! \brief Construct on the given source
    //! \param source RAWTIME_DEFAULT (TimerRawTime) or RAWTIME_TIMER_SINGLE (TimerSingleRawTime)
    explicit SelectableRawTime(Os::RawTimeSource source);

    //! \brief Copy constructor: takes the source and value of other
    SelectableRawTime(const SelectableRawTime& other);

    //! \brief Copy assignment: takes the source and value of other
    SelectableRawTime& operator=(const SelectableRawTime& other);

    ~SelectableRawTime() override;

    //! \brief Return the handle of the constructed implementation
    Os::RawTimeHandle* getHandle() override;

    //! \brief Get the current time from the constructed implementation
    Status now() override;

    //! \brief Calculate the interval between this and other
    //! \param other a SelectableRawTime; must have been constructed on the same source
    //! \param interval filled with the interval
    //! \return INVALID_PARAMS when the sources differ, otherwise the status of the implementation
    Status getTimeInterval(const Os::RawTimeInterface& other, Fw::TimeInterval& interval) const override;

    //! \brief Calculate the difference in microseconds between this and other
    //!
    //! On RAWTIME_TIMER_SINGLE this is the fast TimerSingleRawTime::getDiffUsec; on RAWTIME_DEFAULT it is computed
    //! from the interval.
    //! \param other a SelectableRawTime; must have been constructed on the same source
    //! \param result filled with the difference in microseconds
    //! \return INVALID_PARAMS when the sources differ, OP_OVERFLOW when the difference does not fit result
    Status getDiffUsec(const Os::RawTimeInterface& other, U32& result) const override;

    //! \brief Serialize the constructed implementation
    Fw::SerializeStatus serializeTo(Fw::SerialBufferBase& buffer,
                                    Fw::Endianness mode = Fw::Endianness::BIG) const override;

    //! \brief Deserialize into the constructed implementation
    Fw::SerializeStatus deserializeFrom(Fw::SerialBufferBase& buffer,
                                        Fw::Endianness mode = Fw::Endianness::BIG) override;

    //! \brief Source this object was constructed on
    Os::RawTimeSource getSource() const;

  private:
    //! Storage size: the larger of the two implementations
    static constexpr FwSizeType STORAGE_SIZE =
        (sizeof(TimerRawTime) > sizeof(TimerSingleRawTime)) ? sizeof(TimerRawTime) : sizeof(TimerSingleRawTime);
    //! Storage alignment: the stricter of the two implementations
    static constexpr FwSizeType STORAGE_ALIGNMENT =
        (alignof(TimerRawTime) > alignof(TimerSingleRawTime)) ? alignof(TimerRawTime) : alignof(TimerSingleRawTime);

    //! \brief Construct the implementation for source in the storage
    //! \param source source selecting the implementation
    //! \param to_copy implementation of the same source to copy-construct from, or nullptr to construct fresh
    //! \return the constructed implementation
    Os::RawTimeInterface* construct(Os::RawTimeSource source, const Os::RawTimeInterface* to_copy);

    alignas(STORAGE_ALIGNMENT) U8 m_storage[STORAGE_SIZE];  //!< Storage holding the constructed implementation
    Os::RawTimeSource m_source;                             //!< Source the implementation was constructed on
    Os::RawTimeInterface* m_delegate;                       //!< Implementation constructed in m_storage
};

}  // namespace Va416x0Os

#endif  // Va416x0_SelectableRawTime_HPP
