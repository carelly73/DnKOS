/* 
    [ DnKOS ]
    
    Only ANSI-C Used
    Non-Preemptive Cooperative Multi-Tasking OS
    http://blog.naver.com/ascbbs

*/

#ifndef __DNKOS_PORT_ATMEGA128_H__
#define __DNKOS_PORT_ATMEGA128_H__

/* enable priority based task scheduling (otherwise round robin)
 *  range 1~127, 129~255 
 *  timer    : 0
 *  profiler : 128
 */
#define FEATURE_OS_ENA_PRIORITY     0

/* enable OS profiler */
#define FEATURE_OS_PROFILER         0
#define FEATURE_OS_PROF_SCHD_TIME   0

#define TIMER_RESOLUTION_ONE_MS     // TODO:
#define MS2TIMER(a)                 ((T_TIME)(a)*TIMER_RESOLUTION_ONE_MS)
#define US2TIMER(a)                 ((T_TIME)(a)*TIMER_RESOLUTION_ONE_MS/1000)

typedef struct
{
    UINT8   r[16];  /* call-saved registers (r2-r17)*/
    UINT8   fp[2];  /* frame pointer (r29:r28) */
    UINT32  *_SP;   /* stack pointer (SPH:SPL) */
    UINT8   sreg;   /* status register (SREG) */
    void    *_PC;   /* address (PC) (2 bytes used for <=128Kw flash) */
}
_JUMP_BUFFER;

/* change stack pointer register context
 *      set stack top address (base+size) for growing down stack 
 *      set stack bottom addreadd (base) for growing up stack
 */
#define FEATURE_STACK_GROWING_DOWN  1

#if (FEATURE_STACK_GROWING_DOWN==1)
#define OS_SET_SP(cntx, base, size) ((_JUMP_BUFFER*)cntx)->_SP = &base[size/4-1]
#else
#define OS_SET_SP(cntx, base, size) ((_JUMP_BUFFER*)cntx)->_SP = &base[0]
#endif

/* change program counter context */
#define OS_SET_PC(cntx, pc)         ((_JUMP_BUFFER*)cntx)->_PC = (pc)

/* if you use os functions in ISR */
#define FEATURE_OS_ENA_HW_INTERRUPT 0

/* minimum interval for timer scheduling */
#define FEATURE_TIMER_UNIT_MS       MS2TIMER(10)

/* 32bit Free-Run HW timer */
#define OS_TIME_GET32()             // TODO:

#endif /* __DNKOS_PORT_ATMEGA128_H__*/

