/* 
    [ DnKOS ]
    
    Only ANSI-C Used
    Non-Preemptive Cooperative Multi-Tasking OS
    http://blog.naver.com/ascbbs
*/

#ifndef __DNKOS_PORT_PIC18_H__
#define __DNKOS_PORT_PIC18_H__

#include <p18cxxx.h>

#define SYSTEM_CLOCK                (40000000L)
#define INSTRUCTION_CLOCK           (SYSTEM_CLOCK/4L)

/* enable priority based task scheduling (otherwise round robin)
 *  range 1~127, 129~255 
 *  timer    : 0
 *  profiler : 128
 */
#define FEATURE_OS_ENA_PRIORITY     0

/* enable OS profiler */
#define FEATURE_OS_PROFILER         0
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

#define TIMER_RESOLUTION_ONE_MS     (INSTRUCTION_CLOCK/256L/1000L)
#define MS2TIMER(a)                 ((T_TIME)(a)*TIMER_RESOLUTION_ONE_MS)
#define US2TIMER(a)                 ((T_TIME)(a)/(1000L/TIMER_RESOLUTION_ONE_MS))

/* setjmp function disassembly for PIC18
  POSTINC0 = FSR1L;
  POSTINC0 = FSR1H;
  POSTINC0 = FSR2L;
  POSTINC0 = FSR2H;
  POSTINC0 = STKPTR;
  POSTINC0 = TOSL;
  POSTINC0 = TOSH;
  POSTINC0 = TOSU;
  PROD = 0;
*/
typedef struct
{
    UINT8   FSR[4];
    UINT8   SP;
    //void    (*PC)(void);
    UINT8   pc[3];
}
_JUMP_BUFFER;

/* change stack pointer register context
 *      set stack top address (base+size) for growing down stack 
 *      set stack bottom addreadd (base) for growing up stack
 */
#define FEATURE_STACK_GROWING_DOWN  0 

#if (FEATURE_STACK_GROWING_DOWN==1)
#define OS_SET_SP(cntx, base, size) cntx.SP = (unsigned)(base+size-4)
#else
#define OS_SET_SP(cntx, base, size) cntx.SP = (unsigned)(base)
#endif

/* change program counter context */
#define OS_SET_PC(cntx, pc)         cntx.TOS = (unsigned long short)pc;

/* if you use os functions in ISR */
#define FEATURE_OS_ENA_HW_INTERRUPT 1

/* minimum interval for timer scheduling */
#define FEATURE_TIMER_UNIT_MS       MS2TIMER(10)

/* 32bit Free-Run HW timer */
extern  UINT32                      sysTimer32;
#define OS_TIME_GET32()             (T_TIME)(sysTimer32)

#if (FEATURE_OS_ENA_HW_INTERRUPT==1)
#define OS_INT_DIS(a)               INTCONbits.GIE = 0
#define OS_INT_ENA(a)               INTCONbits.GIE = 1
#endif

#endif /* __DNKOS_PORT_PIC18_H__ */

