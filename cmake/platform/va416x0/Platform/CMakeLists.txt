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

register_fprime_config(
    AUTOCODER_INPUTS
        "${CMAKE_CURRENT_LIST_DIR}/PlatformTypes.fpp"
    HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/PlatformTypes.h"
    CHOOSES_IMPLEMENTATIONS
        Os_File_Stub
        Va416x0_Os_AtomicMutex
        Va416x0_Os_IsrSafeQueue
        Va416x0_Os_SeggerConsole
        Os_Task_Baremetal
        Os_Cpu_Stub
        Os_Memory_Stub
        Os_CountingSemaphore_Stub
        # Each Os::RawTime is TimerRawTime (RAWTIME_DEFAULT) or TimerSingleRawTime (RAWTIME_TIMER_SINGLE) according to
        # the source it is constructed on. TimerRawTime::now() takes approximately 160 CPU cycles: MainLoop therefore
        # constructs on RAWTIME_TIMER_SINGLE by default. A project using one timer only may instead choose
        # Va416x0_Os_TimerRawTime or Va416x0_Os_TimerSingleRawTime in its own configuration module
        Va416x0_Os_SelectableRawTime
        Fw_StringFormat_snprintf
        Fw_StringScan_sscanf
        Fw_AssertHook_fputs
    INTERFACE # No buildable files generated
)
