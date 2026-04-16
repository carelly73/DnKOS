/* 
    [ DnKOS ]
    
    Only ANSI-C Used
    Non-Preemptive Cooperative Multi-Tasking OS
    http://blog.naver.com/ascbbs
    2014/8/12
    version 2.4.5

    history:
        v1.0    initial released
        v1.1    zero delay allowed 
        v1.2    optimization & CS bug fixed
        v1.3    support os function callable subroutine
        v1.4    support dedicated task scheduler
        v1.5    support individual timer object &  optimization      
        v1.6    top level scheduling
        v1.7    task suspend/resume bug fixed
        v1.8    event timout bug fixed
        v1.9    OS profiler added
        v2.0    support multiple stack, (single stack for previous version)
                stack profiler added
        v2.1    added option for single/multiple stack
                stack usage bug fix                
        v2.2    support 16bit timer & dsPIC33EP
        v2.3    os profiler bug fixed
        v2.3.1  mutex & semphore bug fixed
        v2.3.2  support priority based task scheduling 
        v2.3.3  support ARM926EJ-S
        v2.3.4  OS_SET_PC bug fixed for dsPIC33E
        v2.3.5  OS Delay Time bug fixed
        v2.3.6  overall os upgrade
        v2.3.7  task resume bug fixed
        v2.3.8  msq Q / timer / scheduler optimization
        v2.4.0  remove macro functions / stack pointer bug fixed
        v2.4.1. timer bug fixed
        v2.4.2  support STM32 
        v2.4.3  single stack bug fixed
        v2.4.4  support C51(8051) uVision4
        v2.4.5  event bug fixed
*/

#ifndef __DNKOS_PORT_C51_H__
#define __DNKOS_PORT_C51_H__

/* enable priority based task scheduling (otherwise round robin)
 *  range 1~127, 129~255 
 *  timer    : 0
 *  profiler : 128
 */
#define FEATURE_OS_ENA_PRIORITY     1

/* enable OS profiler */
#define FEATURE_OS_PROFILER         0

/* enable OS timer */
#define FEATURE_OS_TIMER            0

/* enable msg q */
#define FEATURE_OS_MSGQ             0

#define FEATURE_OS_EVENT            0

#define FEATURE_OS_SEMAPHORE        0

#define FEATURE_OS_MUTEX            0

#define SYSTEM_CLOCK                25000000UL
#define TIMER_RESOLUTION_ONE_MS     (SYSTEM_CLOCK/256UL/1000UL)

/* for sysTimer */
#define MS2TIMER_SYS(a)             ((T_TIME)(a)*TIMER_RESOLUTION_ONE_MS/256)

/* for OS_TIME_GET */
#define MS2TIMER(a)                 ((T_TIME)(a)*TIMER_RESOLUTION_ONE_MS)
#define US2TIMER(a)                 ((T_TIME)(a)*TIMER_RESOLUTION_ONE_MS/1000)

/* if you use os functions in ISR */
#define FEATURE_OS_ENA_HW_INTERRUPT 1

/* minimum interval for timer scheduling */
#define FEATURE_TIMER_UNIT_MS       MS2TIMER(1)

/* 32bit Free-Run HW timer */
extern UINT32 sysTimer;
//#define OS_TIME_GET32()             ((sysTimer << 8)|TH0)
#define OS_TIME_GET32()             sysTimer

#endif /* __DNKOS_PORT_C51_H__ */

