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
    Va416x0_Os_IsrSafeQueue_Implementation
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/IsrSafeQueue.cpp"
    HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/IsrSafeQueue.hpp"
    DEPENDS
        Os_Generic_Types
        Os_Baremetal_OverrideNewDelete
)

# Os::Queue is selected at compile time for the whole build. Choosing this implementation places its selection
# header in config/
register_fprime_implementation(
        Va416x0_Os_IsrSafeQueue
    IMPLEMENTS
        Os_Queue
    INTERFACE
    CONFIGURATION_HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/selection/QueueSelection.hpp"
)
target_link_libraries(Va416x0_Os_IsrSafeQueue INTERFACE
    "$<LINK_LIBRARY:WHOLE_ARCHIVE,Va416x0_Os_IsrSafeQueue_Implementation>")
