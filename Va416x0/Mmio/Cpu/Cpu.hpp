// Copyright 2025 California Institute of Technology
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
// \title  Cpu.hpp
// \brief  hpp file for Cpu library implementation
// ======================================================================

#ifndef Components_Va416x0_Cpu_HPP
#define Components_Va416x0_Cpu_HPP

#include "Fw/Types/BasicTypes.h"

namespace Va416x0Mmio {
namespace Cpu {

void nop();
void waitForInterrupt();

void disable_interrupts();
void enable_interrupts();

// Save primask and disable interrupts
U32 save_disable_interrupts();
// Restore primask state, possibly enabling interrupts
void restore_interrupts(U32 primask);

// Delay a given number of cycles. This is accurate to within 1 cycle of the given number
void delay_cycles(U32 cycles);

// Enable the free-running DWT cycle counter (counts CPU clock cycles). Safe to call repeatedly.
void enable_cycle_counter();

// Read the DWT cycle counter. Wraps at 2^32, so differences should be computed with unsigned
// subtraction. Only meaningful after enable_cycle_counter() has been called.
U32 read_cycle_counter();

// Used for bootloaders to jump to application space.
// Switch to a new stack and branch to an application image's reset handler.
[[noreturn]] void jump_application(U32 initial_sp, U32 reset_handler);

}  // namespace Cpu
}  // namespace Va416x0Mmio

#endif
