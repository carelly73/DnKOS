/* 
    [ DnKOS ]
    
    Only ANSI-C Used
    Non-Preemptive Cooperative Multi-Tasking OS
    http://blog.naver.com/ascbbs

*/

#ifndef __DNKOS_PORT_DSPIC33E_H__
#define __DNKOS_PORT_DSPIC33E_H__

#include "p33exxxx.h"
#include <timer.h>

#define SYSTEM_CLOCK                (64000000L)
#define INSTRUCTION_CLOCK           (SYSTEM_CLOCK/4L)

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

#define TIMER_RESOLUTION_ONE_MS     (SYSTEM_CLOCK/256L/1000L)
#define MS2TIMER(a)                 ((T_TIME)(a)*TIMER_RESOLUTION_ONE_MS)
#define US2TIMER(a)                 ((T_TIME)(a)*TIMER_RESOLUTION_ONE_MS/1000L)

/* setjmp function disassembly for dsPIC33EP
   36
    mov.d 0x0000,[0x0000++]     0-1,    4   W0
    mov.d 0x0004,[0x0000++]     2-3,    8
    mov.d 0x0008,[0x0000++]     4-5,    12
    mov.d 0x000c,[0x0000++]     6,7,    16
    mov.d 0x0010,[0x0000++]     8-9,    20
    mov.d 0x0014,[0x0000++]     10-11,  24
    mov.d 0x0018,[0x0000++]     12-13,  28
    mov.w 0x001c,[0x0000++]     14,     30  W14
    sub.w 0x001e,#4,[0x0000++]  15,     32  W15; stack pointer
    mov.w [0x001e-4],0x0002                 PCL(16bit)
    mov.w 0x0002,[0x0000++]     16,     34  
    mov.w [0x001e-2],0x0002
    mov.w 0x0002,[0x0000++]     17,     36  PCH(16bit)
    retlw #0x0,0x0000
*/
typedef struct
{
    UINT16  W[15];
    void    *SP;
    UINT8   PC[3];
}
_JUMP_BUFFER;

/* change stack pointer register context
 *      set stack top address (base+size) for growing down stack 
 *      set stack bottom addreadd (base) for growing up stack
 */
#define FEATURE_STACK_GROWING_DOWN  0 

#if (FEATURE_STACK_GROWING_DOWN==1)
#define OS_SET_SP(cntx, base, size) ((_JUMP_BUFFER*)cntx)->SP = (void*)(base+size-4)
#else
#define OS_SET_SP(cntx, base, size) ((_JUMP_BUFFER*)cntx)->SP = (void*)(base)
#endif

/* change program counter context */
extern void GetRealAddressFromJumpTable (UINT8 retAddr[3], void (*func)(void));
#define OS_SET_PC(cntx, pc)         GetRealAddressFromJumpTable(((_JUMP_BUFFER*)cntx)->PC, pc)

/* if you use os functions in ISR */
#define FEATURE_OS_ENA_HW_INTERRUPT 0

/* minimum interval for timer scheduling */
#define FEATURE_TIMER_UNIT_MS       MS2TIMER(10)

/* 32bit Free-Run HW timer */
#define OS_TIME_GET32()             (T_TIME)((UINT32)TMR2|((UINT32)TMR3HLD)<<16)

#if (FEATURE_OS_ENA_HW_INTERRUPT)
#define OS_INT_DIS()                INTCON2bits.GIE = 0
#define OS_INT_ENA()                INTCON2bits.GIE = 1
#endif


#endif /* __DNKOS_PORT_DSPIC33E_H__*/

