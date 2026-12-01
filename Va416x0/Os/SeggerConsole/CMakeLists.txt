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
        Va416x0_Os_SeggerConsole_Implementation
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/SeggerConsole.cpp"
    HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/SeggerConsole.hpp"
    DEPENDS
        Va416x0_Os_SeggerTerminal
        Os
        
)

# Os::Console is selected at compile time for the whole build. Choosing this implementation places its selection
# header in config/
register_fprime_implementation(
        Va416x0_Os_SeggerConsole
    IMPLEMENTS
        Os_Console
    INTERFACE
    CONFIGURATION_HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/selection/ConsoleSelection.hpp"
)
target_link_libraries(Va416x0_Os_SeggerConsole INTERFACE
    "$<LINK_LIBRARY:WHOLE_ARCHIVE,Va416x0_Os_SeggerConsole_Implementation>")
