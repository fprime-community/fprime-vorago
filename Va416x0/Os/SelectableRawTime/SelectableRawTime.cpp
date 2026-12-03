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
// \title SelectableRawTime.cpp
// \brief RawTime that selects the VA416x0 timer implementation per instance
// ======================================================================
#include "SelectableRawTime.hpp"
#include <new>
#include "Fw/Types/Assert.hpp"

namespace Va416x0Os {

constexpr FwSizeType SelectableRawTime::STORAGE_SIZE;
constexpr FwSizeType SelectableRawTime::STORAGE_ALIGNMENT;

SelectableRawTime::SelectableRawTime() : SelectableRawTime(Os::RAWTIME_DEFAULT) {}

SelectableRawTime::SelectableRawTime(Os::RawTimeSource source)
    : m_storage(), m_source(source), m_delegate(this->construct(source, nullptr)) {}

SelectableRawTime::SelectableRawTime(const SelectableRawTime& other)
    : m_storage(), m_source(other.m_source), m_delegate(this->construct(other.m_source, other.m_delegate)) {}

SelectableRawTime& SelectableRawTime::operator=(const SelectableRawTime& other) {
    if (this != &other) {
        this->m_delegate->~RawTimeInterface();
        this->m_source = other.m_source;
        this->m_delegate = this->construct(other.m_source, other.m_delegate);
    }
    return *this;
}

SelectableRawTime::~SelectableRawTime() {
    this->m_delegate->~RawTimeInterface();
}

Os::RawTimeInterface* SelectableRawTime::construct(Os::RawTimeSource source, const Os::RawTimeInterface* to_copy) {
    Os::RawTimeInterface* delegate = nullptr;
    // to_copy, when supplied, was constructed for the same source and thus is of the type constructed here
    switch (source) {
        case Os::RAWTIME_TIMER_SINGLE:
            delegate = (to_copy == nullptr) ? new (this->m_storage) TimerSingleRawTime(source)
                                            : new (this->m_storage)
                                                  TimerSingleRawTime(*static_cast<const TimerSingleRawTime*>(to_copy));
            break;
        case Os::RAWTIME_DEFAULT:
            delegate = (to_copy == nullptr) ? new (this->m_storage) TimerRawTime(source)
                                            : new (this->m_storage)
                                                  TimerRawTime(*static_cast<const TimerRawTime*>(to_copy));
            break;
        default:
            FW_ASSERT(0, static_cast<FwAssertArgType>(source));
            break;
    }
    return delegate;
}

Os::RawTimeHandle* SelectableRawTime::getHandle() {
    return this->m_delegate->getHandle();
}

SelectableRawTime::Status SelectableRawTime::now() {
    return this->m_delegate->now();
}

SelectableRawTime::Status SelectableRawTime::getTimeInterval(const Os::RawTimeInterface& other,
                                                             Fw::TimeInterval& interval) const {
    // Os::RawTimeCommon<SelectableRawTime> only ever passes another SelectableRawTime
    const SelectableRawTime& selectable = static_cast<const SelectableRawTime&>(other);
    // Raw values read from different timers are not comparable
    if (this->m_source != selectable.m_source) {
        return Status::INVALID_PARAMS;
    }
    return this->m_delegate->getTimeInterval(*selectable.m_delegate, interval);
}

SelectableRawTime::Status SelectableRawTime::getDiffUsec(const Os::RawTimeInterface& other, U32& result) const {
    // Os::RawTimeCommon<SelectableRawTime> only ever passes another SelectableRawTime
    const SelectableRawTime& selectable = static_cast<const SelectableRawTime&>(other);
    // Raw values read from different timers are not comparable
    if (this->m_source != selectable.m_source) {
        return Status::INVALID_PARAMS;
    }
    // The fast TimerSingleRawTime override on RAWTIME_TIMER_SINGLE, the interval-based default otherwise
    return this->m_delegate->getDiffUsec(*selectable.m_delegate, result);
}

Fw::SerializeStatus SelectableRawTime::serializeTo(Fw::SerialBufferBase& buffer, Fw::Endianness mode) const {
    return this->m_delegate->serializeTo(buffer, mode);
}

Fw::SerializeStatus SelectableRawTime::deserializeFrom(Fw::SerialBufferBase& buffer, Fw::Endianness mode) {
    return this->m_delegate->deserializeFrom(buffer, mode);
}

Os::RawTimeSource SelectableRawTime::getSource() const {
    return this->m_source;
}

}  // namespace Va416x0Os
