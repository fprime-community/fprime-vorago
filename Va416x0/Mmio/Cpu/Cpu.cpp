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
// \title  Cpu.cpp
// \brief  cpp file for Cpu library implementation
// ======================================================================

#include "Cpu.hpp"

#include <arm_acle.h>

namespace Va416x0Mmio {
namespace Cpu {

void nop() {
    __nop();
}

void waitForInterrupt() {
    __wfi();
}

void disable_interrupts() {
    // Equivalent to "cpsid i"
    __arm_wsr("primask", 1);
}

void enable_interrupts() {
    // Equivalent to "cpsie i"
    __arm_wsr("primask", 0);
}

U32 save_disable_interrupts() {
    U32 primask;

    // Save PRIMASK state and disable interrupts
    // Note: There appears to be a race condition here where
    // in IRQ fires after saving the primask but there isn't an
    // issue as long as an IRQ routine restore primask to 0 prior to exit
    // Consider the following cases
    // A. primask is already 1:
    //    IRQs are already disabled. No chance for a race condition
    // B. primask is 0 and an IRQ fires after "mrs" be before "cpsid"
    //    An ISR is required to restore primask to 0 before returning.
    asm volatile(
        "mrs %0, primask\n"
        "cpsid i"
        : "=r"(primask)::"memory");
    return primask;
}

void restore_interrupts(U32 primask) {
    asm volatile("msr primask, %0" : : "r"(primask) : "memory");
}

void delay_cycles(U32 cycles) {
    // Each loop iteration takes approximately 3 cycles: 1 cycle for SUBS and 2 cycles for BNE with
    // the branch being taken (this could be longer but in practice this is pipelined efficiently
    // in this tight loop). Additional overhead comes from the `iterations` calculation, which the
    // compiler can do in 3 cycles
    U32 iterations = cycles / 3;
    asm volatile(
        // Skip the loop if the iteration count is 0, otherwise this will underflow
        "cbz %[iter], 2f \n"
        "1: \n"
        "subs %[iter], #1 \n"
        "bne 1b \n"
        "2: \n"
        : [iter] "+r"(iterations)
        :
        : "cc"  // Modifies condition-code flags
    );
}

void enable_cycle_counter() {
    constexpr U32 DEMCR_ADDR = 0xE000EDFC;
    constexpr U32 DEMCR_TRCENA = 1U << 24;
    constexpr U32 DWT_CTRL_ADDR = 0xE0001000;
    constexpr U32 DWT_CTRL_CYCCNTENA = 1U << 0;
    volatile U32* demcr = reinterpret_cast<volatile U32*>(DEMCR_ADDR);
    volatile U32* dwtCtrl = reinterpret_cast<volatile U32*>(DWT_CTRL_ADDR);
    *demcr |= DEMCR_TRCENA;
    *dwtCtrl |= DWT_CTRL_CYCCNTENA;
}

U32 read_cycle_counter() {
    constexpr U32 DWT_CYCCNT_ADDR = 0xE0001004;
    return *reinterpret_cast<volatile U32*>(DWT_CYCCNT_ADDR);
}

[[noreturn]]
void jump_application(U32 initial_sp, U32 reset_handler) {
    // Must be one asm block bc once MSP changes, any stack access would read the new stack instead of ours.
    asm volatile(
        "msr msp, %[sp]\n\t"  // main Stack Pointer == application image's initial SP
        "bx  %[entry]"        // jump to the application image's ResetHandler
        :
        : [sp] "r"(initial_sp), [entry] "r"(reset_handler)
        : "memory");
    __builtin_unreachable();
}

}  // namespace Cpu
}  // namespace Va416x0Mmio
