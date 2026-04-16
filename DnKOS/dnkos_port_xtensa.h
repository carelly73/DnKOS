/* 
    [ DnKOS ]
    
    Only ANSI-C Used
    Non-Preemptive Cooperative Multi-Tasking OS
    http://blog.naver.com/ascbbs

*/

#ifndef __DNKOS_PORT_XTENSA_H__
#define __DNKOS_PORT_XTENSA_H__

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

#define TIMER_RESOLUTION_ONE_MS     
#define MS2TIMER(a)                 ((T_TIME)(a)*TIMER_RESOLUTION_ONE_MS)
#define US2TIMER(a)                 ((T_TIME)(a)*TIMER_RESOLUTION_ONE_MS/1000)

/*
4007c50c <setjmp>:
4007c50c:	0209      	s32i.n	a0, a2, 0
4007c50e:	1219      	s32i.n	a1, a2, 4
4007c510:	22c9      	s32i.n	a12, a2, 8
4007c512:	32d9      	s32i.n	a13, a2, 12
4007c514:	42e9      	s32i.n	a14, a2, 16
4007c516:	52f9      	s32i.n	a15, a2, 20
4007c518:	020c      	movi.n	a2, 0
4007c51a:	f00d      	ret.n
*/

typedef struct
{
    UINT32  PC; /* a0 return address */
    UINT32  SP; /* a1 stack pointer */
    UINT32  a12,a13,a14,a15;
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
#define FEATURE_OS_ENA_HW_INTERRUPT 1

/* minimum interval for timer scheduling */
#define FEATURE_TIMER_UNIT_MS       MS2TIMER(10)

/* 32bit Free-Run HW timer */
#define OS_TIME_GET32()             

#endif /* __DNKOS_PORT_XTENSA_H__*/

