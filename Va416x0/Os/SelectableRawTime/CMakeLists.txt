# Copyright 2026 California Institute of Technology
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
        Va416x0_Os_SelectableRawTime_Implementation
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/SelectableRawTime.cpp"
    HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/SelectableRawTime.hpp"
    DEPENDS
        Os
)
# Linked as the implementations themselves link them: CMake rejects one library linked both with and without
# WHOLE_ARCHIVE in a single executable
foreach (HELD_IMPLEMENTATION IN ITEMS Va416x0_Os_TimerRawTime_Implementation Va416x0_Os_TimerSingleRawTime_Implementation)
    target_link_libraries(Va416x0_Os_SelectableRawTime_Implementation PUBLIC
        "$<LINK_LIBRARY:WHOLE_ARCHIVE,${HELD_IMPLEMENTATION}>")
    # Deployments recurse FPRIME_DEPENDENCIES to find their modules: the generator expression above is not one
    append_list_property("${HELD_IMPLEMENTATION}" TARGET Va416x0_Os_SelectableRawTime_Implementation
        PROPERTY FPRIME_DEPENDENCIES)
endforeach()

# Os::RawTime is selected at compile time for the whole build. Choosing this implementation places
# selection/RawTimeSelection.hpp at config/RawTimeSelection.hpp, which selects Va416x0Os::SelectableRawTime: each
# Os::RawTime is TimerRawTime or TimerSingleRawTime according to the RawTimeSource it is constructed on.
register_fprime_implementation(
        Va416x0_Os_SelectableRawTime
    IMPLEMENTS
        Os_RawTime
    INTERFACE
    CONFIGURATION_HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/selection/RawTimeSelection.hpp"
)
target_link_libraries(Va416x0_Os_SelectableRawTime INTERFACE
    "$<LINK_LIBRARY:WHOLE_ARCHIVE,Va416x0_Os_SelectableRawTime_Implementation>")

# The test names Os::RawTimeCommon<SelectableRawTime>, thus runs whatever Os::RawTime the build selects. It compiles
# the TimerRawTime test support, which implements the framework RawTime rules hook for TimerRawTime
if (NOT FPRIME_PLATFORM STREQUAL "va416x0-baremetal")
    register_fprime_ut(
            SelectableRawTimeTest
        SOURCES
            "${CMAKE_CURRENT_LIST_DIR}/test/ut/SelectableRawTimeTest.cpp"
            "${CMAKE_CURRENT_LIST_DIR}/../TimerRawTime/test/ut/TimerRawTimeTestSupport.cpp"
            "${CMAKE_CURRENT_LIST_DIR}/../TimerRawTime/test/ut/ClkTreeTestSupport.cpp"
        DEPENDS
            STest
    )
    target_compile_definitions(SelectableRawTimeTest PRIVATE
        OS_TEST_RAWTIME_HEADER="Va416x0/Os/TimerRawTime/TimerRawTime.hpp"
        OS_TEST_RAWTIME_IMPLEMENTATION=Va416x0Os::TimerRawTime
    )
endif()
