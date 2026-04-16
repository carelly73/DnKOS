/* 
    [ DnKOS ]
    
    Only ANSI-C Used
    Non-Preemptive Cooperative Multi-Tasking OS
    http://blog.naver.com/ascbbs

*/

#ifndef __DNKOS_PORT_PIC32_H__
#define __DNKOS_PORT_PIC32_H__

#include <p32xxxx.h>
#include <plib.h>

#define GetSystemClock()            (80000000ul)             
#define GetInstructionClock()       (GetSystemClock()/1)
#define GetPeripheralClock()        (GetInstructionClock()/1)

/* enable priority based task scheduling (otherwise round robin)
 *  range 1~127, 129~255 
 *  timer    : 0
 *  profiler : 128
 */
#define FEATURE_OS_ENA_PRIORITY     0

/* enable OS profiler */
#define FEATURE_OS_PROFILER         1
#define FEATURE_OS_PROF_SCHD_TIME   0

/* enable OS timer */
#define FEATURE_OS_TIMER            1

/* enable os event */
#define FEATURE_OS_EVENT            1

/* enable os semaphore */
#define FEATURE_OS_SEMAPHORE        1

/* enable os mutex */
#define FEATURE_OS_MUTEX            1

/* enable os message queue */
#define FEATURE_OS_MSGQ             1

#define TIMER_RESOLUTION_ONE_MS     (GetSystemClock ()/2000)
#define MS2TIMER(a)                 ((T_TIME)(a)*TIMER_RESOLUTION_ONE_MS)
#define US2TIMER(a)                 ((T_TIME)(a)*TIMER_RESOLUTION_ONE_MS/1000)

typedef struct
{
	UINT32 PC; 
    UINT32 reg[1+9*2];
    UINT32 SP;
}
_JUMP_BUFFER;

/* change stack pointer register context
 *      set stack top address (base+size) for growing down stack 
 *      set stack bottom addreadd (base) for growing up stack
 */
#define FEATURE_STACK_GROWING_DOWN  1

#if (FEATURE_STACK_GROWING_DOWN==1)
#define OS_SET_SP(cntx, base, size) ((_JUMP_BUFFER*)cntx)->SP = (UINT32)((UINT32)base+size-4)
#else
#define OS_SET_SP(cntx, base, size) ((_JUMP_BUFFER*)cntx)->SP = (UINT32)((UINT32)base)
#endif

/* change program counter context */
#define OS_SET_PC(cntx, pc)         ((_JUMP_BUFFER*)cntx)->PC = (UINT32)(pc)

/* if you use os functions in ISR */
#define FEATURE_OS_ENA_HW_INTERRUPT 0

/* minimum interval for timer scheduling */
#define FEATURE_TIMER_UNIT_MS       MS2TIMER(10)

/* 32bit Free-Run HW timer */
#define OS_TIME_GET32()             ReadCoreTimer()
#endif /* __DNKOS_PORT_PIC32_H__*/

