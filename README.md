# 🚀 DnKOS (DnK Operating System)
**The Ultimate 100% ANSI-C Cooperative Micro-OS for Extreme Embedded Environments.**

[![Version](https://img.shields.io/badge/version-2.5.0-blue.svg)]()
[![Language](https://img.shields.io/badge/language-ANSI--C-orange.svg)]()
[![License](https://img.shields.io/badge/license-MIT-green.svg)]()

## 💡 What is DnKOS?
DnKOS is a lightning-fast, highly portable, non-preemptive cooperative real-time operating system (RTOS) built entirely in standard **ANSI-C**. 

Most RTOS architectures rely heavily on architecture-specific assembly language (`.s` or `.asm`) for context switching. DnKOS breaks the mold. By utilizing a brilliant and highly optimized `setjmp` / `longjmp` mechanism, it delivers the flexibility of a multi-stack OS and the ultra-low memory footprint of a state-machine—**without a single line of assembly code.**

## ⚙️ Forged in the Hard Real-Time Trenches
DnKOS was not created just as an academic exercise; it was forged in the grueling, hard real-time environment of **LTE PHY chip development**. 

In physical-layer communication systems, preemptive RTOS jitter and wasteful 1ms timer-tick overheads are unacceptable—they mean the difference between a successful OFDM symbol and a dropped frame. You need a kernel that works *with* your Hardware Interrupts (ISRs), not against them. DnKOS was engineered to provide instantaneous, jitter-free cooperative scheduling that seamlessly bridges the gap between ultra-fast ISRs and application logic.

## 🔥 Key Features

* **Zero-Assembly Context Switching:** 100% ANSI C codebase. Porting to a new MCU takes minutes, not days.
* **Hybrid Stack Model (Mix & Match):** Choose your weapon. Operate in an ultra-low-RAM **Single-Stack** mode (`OS_SS_` APIs), or utilize isolated **Multi-Stack** tasks depending on your hardware constraints—all within the same application.
* **Deep-Blocking Capability:** In Multi-Stack mode, unlike traditional lightweight solutions (like Protothreads), DnKOS allows you to call OS blocking functions (`OS_DELAY`, `OS_SEM_GET`) deep within nested sub-functions. 
* **Tickless by Nature:** No wasteful system ticks. DnKOS calculates exact scheduling times using precision time getters, maximizing CPU efficiency and battery life.
* **Rich IPC ecosystem:** Built-in support for Mutexes, Semaphores, Message Queues, and Event Flags.
* **Built-in Profiler:** Real-time monitoring for CPU load, context switching times, and stack usage analytics.

## 🌍 Supported Architectures
Thanks to its pure C implementation, DnKOS runs on almost anything:
* ARM Cortex-M (STM32, etc.) / ARM7 / ARM926EJ-S
* Microchip PIC18 / PIC32 / dsPIC33E
* Atmel AVR (ATmega)
* Xtensa
* x86 (Windows Simulation/Port)
* 8051 (C51)

## 🚀 Quick Start: Multi-Stack vs. Single-Stack

DnKOS gives you the ultimate freedom to mix and match memory models. Use **Multi-Stack** for complex logic requiring deep sub-function calls, and **Single-Stack** (`OS_SS_`) for ultra-lightweight background tasks that share the system stack to save RAM.

```c
#include "dnkos.h"

OS_TCB tcb_multi, tcb_single;
UINT32 multi_stack_mem[1024];

// 1. Standard Multi-Stack Task
// Has its own memory buffer. Can block deep inside nested sub-functions.
void multi_stack_task(void) {
    while(1) {
        // Complex logic here...
        OS_DELAY(MS2TIMER(100)); 
    }
}

// 2. Ultra-Light Single-Stack Task
// Shares the main system stack. Zero dedicated RAM required.
void single_stack_task(void) {
    while(1) {
        // Simple periodic or event-driven logic
        OS_SS_DELAY(MS2TIMER(50)); // Notice the OS_SS_ prefix
    }
}

int main(void) {
    OS_INIT();
    
    // Init Multi-Stack Task (Requires dedicated stack memory, Priority 1)
    OS_TASK_INIT(&tcb_multi, multi_stack_task, "Task_M", multi_stack_mem, sizeof(multi_stack_mem), 1);
    
    // Init Single-Stack Task (No stack memory needed, Priority 2)
    OS_SS_TASK_INIT(&tcb_single, single_stack_task, "Task_S", 2);
    
    OS_TASK_SCHEDULE();
    
    return 0;
}
