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


if (FPRIME_PLATFORM STREQUAL "va416x0-baremetal")
    register_fprime_module(
            Va416x0_Os_TimerRawTime_Implementation
        SOURCES
            "${CMAKE_CURRENT_LIST_DIR}/TimerRawTime.cpp"
            "${CMAKE_CURRENT_LIST_DIR}/TimerRawTimeVorago.cpp"
        HEADERS
            "${CMAKE_CURRENT_LIST_DIR}/TimerRawTime.hpp"
        DEPENDS
            Os
            Va416x0_Mmio_Amba
            Va416x0_Mmio_Lock
            Va416x0_Mmio_SysConfig
            Va416x0_Mmio_Timer
            Va416x0_Mmio_ClkTree

    )


else()
    register_fprime_module(
            Va416x0_Os_TimerRawTime_Implementation
        SOURCES
            "${CMAKE_CURRENT_LIST_DIR}/TimerRawTime.cpp"
        HEADERS
            "${CMAKE_CURRENT_LIST_DIR}/TimerRawTime.hpp"
        DEPENDS
            Os
            Va416x0_Mmio_ClkTree

    )

endif()

# Os::RawTime is selected at compile time for the whole build. Choosing this implementation places
# selection/RawTimeSelection.hpp at config/RawTimeSelection.hpp, which selects Va416x0Os::TimerRawTime: every
# Os::RawTime must then be constructed on RAWTIME_DEFAULT. A build that also constructs Os::RawTime on
# RAWTIME_TIMER_SINGLE (e.g. MainLoop's default) chooses Va416x0_Os_SelectableRawTime instead.
register_fprime_implementation(
        Va416x0_Os_TimerRawTime
    IMPLEMENTS
        Os_RawTime
    INTERFACE
    CONFIGURATION_HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/selection/RawTimeSelection.hpp"
)
target_link_libraries(Va416x0_Os_TimerRawTime INTERFACE
    "$<LINK_LIBRARY:WHOLE_ARCHIVE,Va416x0_Os_TimerRawTime_Implementation>")

# FIXME: If the FW_DIRECT_PORT_CALLS macro is set to 1 (used by 
# https://github.com/nasa/fpp/tree/topology-code-for-direct-port-calls), then only deployments can be built
# This if assumes projects are not setting FW_DIRECT_PORT_CALLS unless also setting a 
# cmake variable (CMAKE_FW_DIRECT_PORT_CALLS) to 1
# The long term solution to this issue is to convert the test/impl directory to be a full deployment, 
# see https://github.com/fprime-community/fprime-vorago/issues/15
if ((NOT DEFINED CMAKE_FW_DIRECT_PORT_CALLS) OR (NOT CMAKE_FW_DIRECT_PORT_CALLS EQUAL 1))
    add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/test/impl")
endif()

# The framework RawTime rules run on Os::RawTimeCommon<TimerRawTime>, named by the definitions below, whatever
# Os::RawTime the build selects
register_fprime_ut(
        TimerRawTimeTest
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/test/ut/TimerRawTimeTester.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/test/ut/TimerRawTimeTestSupport.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/test/ut/ClkTreeTestSupport.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/test/ut/CommonTests.cpp"
        "${FPRIME_FRAMEWORK_PATH}/Os/test/ut/rawtime/RawTimeRules.cpp"
    DEPENDS
        STest
)
if (TARGET TimerRawTimeTest)
    target_compile_definitions(TimerRawTimeTest PRIVATE
        OS_TEST_RAWTIME_HEADER="Va416x0/Os/TimerRawTime/TimerRawTime.hpp"
        OS_TEST_RAWTIME_IMPLEMENTATION=Va416x0Os::TimerRawTime
    )
endif()
