# Copyright 2025 California Institute of Technology
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#
# SPDX-License-Identifier: Apache-2.0


register_fprime_module(
        Va416x0_Os_TimerSingleRawTime_Implementation
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/TimerSingleRawTime.cpp"
    HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/TimerSingleRawTime.hpp"
    DEPENDS
        Os
        Va416x0_Mmio_Timer
        Va416x0_Mmio_ClkTree
)

# Os::RawTime is selected at compile time for the whole build. Choosing this implementation places
# selection/RawTimeSelection.hpp at config/RawTimeSelection.hpp, which selects Va416x0Os::TimerSingleRawTime: every
# Os::RawTime must then be constructed on RAWTIME_TIMER_SINGLE. A build that also constructs Os::RawTime on
# RAWTIME_DEFAULT (any default-constructed Os::RawTime) chooses Va416x0_Os_SelectableRawTime instead.
register_fprime_implementation(
        Va416x0_Os_TimerSingleRawTime
    IMPLEMENTS
        Os_RawTime
    INTERFACE
    CONFIGURATION_HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/selection/RawTimeSelection.hpp"
)
target_link_libraries(Va416x0_Os_TimerSingleRawTime INTERFACE
    "$<LINK_LIBRARY:WHOLE_ARCHIVE,Va416x0_Os_TimerSingleRawTime_Implementation>")
