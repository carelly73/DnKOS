/* 
    [ DnKOS ]
    
    Only ANSI-C Used
    Non-Preemptive Cooperative Multi-Tasking OS
    http://blog.naver.com/ascbbs
    2015/9/23
    version 2.5.0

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
        v2.4.6  bug fixed for ARM7/9
        v2.4.7  message q upgraded
        v2.4.8  single/multiple stack runtime support
        v2.4.9  OS Profiler enhanced (context switching count and time)
        v2.5.0  event flag modified for fast context switching
*/

#ifndef __DNKOS_H__
#define __DNKOS_H__

#include <setjmp.h>

typedef unsigned char   UINT8;
typedef   signed char   INT8;
typedef unsigned short  UINT16;
typedef   signed short  INT16;

#ifndef WIN32
typedef unsigned long   UINT32;
typedef  signed long    INT32;
#ifndef __PIC32MX__
typedef unsigned char   BOOL;
#endif
#else
typedef int             BOOL;
#endif

#if defined(_MSC_VER)
#include "dnkos_port_x86.h"
#elif defined (__dsPIC33E__)
#include "dnkos_port_dspic33e.h" 
#elif defined (__18CXX)
#include "..\dnkos\dnkos_port_PIC18.h"  
#elif defined (__XTENSA__)
#include "dnkos_port_xtensa.h"
#elif defined (__ARMCC_VERSION)     /* for ADS1.2 or keil*/
  //#if 0//__TARGET_ARCH_ARM == 0
  //#include "dnkos_port_stm32_keil.h"
  //#elif __TARGET_ARCH_ARM == 5
  #include "dnkos_port_arm926.h"
  //#endif
#elif defined (__GNUC__) && defined(__AVR__)
#include "dnkos_port_atmega128.h"
#elif defined (__ICCARM__)          /* for IAR */
#include "dnkos_port_stm32.h"
#elif defined (__PIC32MX__)
#include "dnkos_port_pic32.h"
#else
#error not defined !!
#endif

#define T_TIME              UINT32
#define T_EVENT             UINT32
#define OS_TIME_GET()       OS_TIME_GET32()

#define STACK_INIT_PATTERN  0xFDB97531

typedef enum
{
    TS_RUN,
    TS_DELAY,
    TS_EVENT,
    TS_EVENT_DELAY,
    TS_SEMA,
    TS_SEMA_DELAY,
    TS_MUTX,
    TS_MUTX_DELAY,
    TS_MSG_WAIT_NOFUL,
    TS_MSG_WAIT_NOFUL_DELAY,
    TS_MSG_WAIT_NOEMP,
    TS_MSG_WAIT_NOEMP_DELAY,    
    TS_SUSPEND,    
    TS_END
}
TASK_STS;

typedef struct OS_TCB_TAG
{
    jmp_buf     cntx;
    TASK_STS    status;
    TASK_STS    preStatus;
    T_TIME      waitTime;
    T_TIME      preTime;
    void        *waitObj;
    void        (*task)(void);
    struct      OS_TCB_TAG  *next;
#if (FEATURE_OS_PROFILER==1)
    UINT32      runTime;
#if (FEATURE_OS_PROF_SCHD_TIME==1)
    int         bRunFirst;
    UINT32      runPreTime;
    UINT32      runDeltaMin;
    UINT32      runDeltaMax;
    UINT32      runDeltaAvg;
    UINT32      runCntxSWCnt;
#endif    
    const char* pTaskName;
#endif        
    UINT32      *pStackBase;
    UINT32      stackSize;    
#if (FEATURE_OS_ENA_PRIORITY==1)
    UINT8       priority;
#endif
}
OS_TCB;

typedef struct
{
    UINT8       count;
    UINT8       maxCount;
}
OS_SEM;

typedef struct
{
    OS_TCB      *pOwner;
    UINT8       flag;
}
OS_MUT;

typedef	void (*OS_TMR_CB)(void);

typedef struct OS_TMR_TAG
{
    OS_TMR_CB   timerCb;
    T_TIME      interval;
    T_TIME      preTime;
    BOOL        bPeriod;

    struct OS_TMR_TAG *next;
    struct OS_TMR_TAG *prev;
}
OS_TMR;

typedef struct
{
    UINT32      _code;
    void        *_data;
}
OS_MSG;

typedef struct tag_os_msg
{
    OS_MSG      *pBaseMsg;
    UINT8       msgUsedSize;
    UINT8       msgTotalSize;
    UINT8       msgPtrWr;
    UINT8       msgPtrRd;
}
OS_MSG_Q;

typedef struct
{
    T_EVENT     flag;
    T_EVENT     mask;
    T_EVENT     outMask;
}
OS_EVT;

#define VAR     static

#if (FEATURE_OS_ENA_HW_INTERRUPT==0)
#define OS_CS_ENTER()
#define OS_CS_EXIT()
#endif

/*-----------------------------------------------------------------------------
    void OS_TASK_YIELD (OS_TCB *tcb)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_TASK_YIELD(pTcb)     {if (!setjmp(pTcb->cntx)) longjmp (osSchedulerCntx, 1);}
#define OS_YIELD()              {if (!___cs_count && osSchedulerRun) OS_TASK_YIELD(___pCurTcb);}
#define OS_SS_TASK_YIELD(pTcb)  OS_TASK_YIELD(pTcb)
#define OS_SS_YIELD()           OS_YIELD()

/*-----------------------------------------------------------------------------
    OS_TCB *OS_TASK_GET_CUR_TCB (void)
-----------------------------------------------------------------------------*/
#define OS_TASK_GET_CUR_TCB()   ___pCurTcb
#define OS_SS_TASK_GET_CUR_TCB()    ___pCurTcb

/*-----------------------------------------------------------------------------
    void OS_TASK_SUSPEND (OS_TCB *tcb)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_SS_TASK_SUSPEND(__tcb)   OS_TASK_SUSPEND(__tcb)

/*-----------------------------------------------------------------------------
    void OS_TASK_RESUME (OS_TCB *tcb)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_SS_TASK_RESUME(__tcb)    OS_TASK_RESUME(__tcb)

#define OS_SS_TASK_INIT(pTcb, task, pTaskName, prio)\
                                    OS_TASK_INIT (pTcb, task, pTaskName, 0, 0, prio)
/*-----------------------------------------------------------------------------
    void OS_DELAY_COND (CONDITION))
        Must not be called in ISR
-----------------------------------------------------------------------------*/    
#define OS_DELAY_COND(___cond)      {if (!___cond) OS_TASK_YIELD (___pCurTcb;}
#define OS_SS_DELAY_COND(___cond)   OS_DELAY_COND(___cond)


/*-----------------------------------------------------------------------------
    void OS_DELAY (T_TIME time)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_SS_DELAY(__timeOut)\
{\
    OS_TCB *pTcb = ___pCurTcb;\
    pTcb->preTime = (T_TIME)OS_TIME_GET();\
    pTcb->waitTime = (T_TIME)(__timeOut);\
    pTcb->status   = TS_DELAY;\
    OS_SS_TASK_YIELD (___pCurTcb);\
}

/*-----------------------------------------------------------------------------
    void OS_EVT_SET_IN_ISR(OS_EVT *evt, T_EVENT eventBit)
-----------------------------------------------------------------------------*/
#define OS_SS_EVT_SET_IN_ISR(___evt, ___val)    {(___evt)->flag |= (___val);}

/*-----------------------------------------------------------------------------
    void OS_EVT_CLR_IN_ISR(OS_EVT *evt, T_EVENT eventBit)
-----------------------------------------------------------------------------*/
#define OS_SS_EVT_CLR_IN_ISR(___evt, ___val)    {(___evt)->flag &= ~(___val);}

/*-----------------------------------------------------------------------------
    void OS_EVT_SET(OS_EVT *evt, T_EVENT eventBit)
-----------------------------------------------------------------------------*/
#define OS_SS_EVT_SET(__evt, __eventBit)\
{\
    OS_CS_ENTER();\
    (__evt)->flag |= (__eventBit);\
    OS_CS_EXIT();\
}

/*-----------------------------------------------------------------------------
    void OS_EVT_CLR(OS_EVT *evt, T_EVENT eventBit)
-----------------------------------------------------------------------------*/
#define OS_SS_EVT_CLR(__evt, __eventBit)\
{\
    OS_CS_ENTER();\
    (__evt)->flag &= ~(__eventBit);\
    OS_CS_EXIT();\
}

/*-----------------------------------------------------------------------------
    T_EVENT OS_EVT_WAIT(OS_EVT *evt, T_EVENT compareMask)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_SS_EVT_WAIT(__evt, __compareMask)\
(\
{\
    OS_TCB *pTcb = ___pCurTcb;\
    (__evt)->mask = __compareMask;\
    pTcb->status = TS_EVENT;\
    pTcb->waitObj = (void*)(__evt);\
    OS_SS_TASK_YIELD (pTcb);\
}\
(__evt)->outMask;\
)

/*-----------------------------------------------------------------------------
    T_EVENT OS_EVT_WAIT_TIME(OS_EVT *evt, T_EVENT cmpMask, T_TIME timeout, T_EVENT outMask)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_SS_EVT_WAIT_TIME(__evt, __cmpMask, __timeout)\
{\
    OS_TCB *pTcb = ___pCurTcb;\
    pTcb->preTime = (T_TIME)OS_TIME_GET();\
    (__evt)->mask = (__cmpMask);\
    pTcb->status = TS_EVENT_DELAY;\
    pTcb->waitObj = (void*)(__evt);\
    pTcb->waitTime = (T_TIME)(__timeout);\
    OS_SS_TASK_YIELD (pTcb);\
}

/*-----------------------------------------------------------------------------
    BOOL OS_MSG_EMPTY (OS_MSG_Q *pOsMsgQ)
-----------------------------------------------------------------------------*/
#define OS_MSG_EMPTY(___osMsgQ)     ((___osMsgQ)->msgUsedSize == 0)
#define OS_SS_MSG_EMPTY(___osMsgQ)  OS_MSG_EMPTY(___osMsgQ)

/*-----------------------------------------------------------------------------
    BOOL OS_MSG_FULL (OS_MSG_Q osMsgQ)
-----------------------------------------------------------------------------*/
#define OS_MSG_FULL(___osMsgQ)      ((___osMsgQ)->msgUsedSize == (___osMsgQ)->msgTotalSize)
#define OS_SS_MSG_FULL(___osMsgQ)   OS_MSG_FULL(___osMsgQ)
 
/*-----------------------------------------------------------------------------
    void OS_MSG_SEND (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg)
        can be used with full/empty check function
-----------------------------------------------------------------------------*/
#define OS_SS_MSG_SEND(__pOsMsgQ, __pMsg)\
{\
    OS_TCB *pTcb = ___pCurTcb;\
    while (__OS_MSG_SEND (__pOsMsgQ, __pMsg))\
    {\
        pTcb->status = TS_MSG_WAIT_NOFUL;\
        pTcb->waitObj = (void*)(__pOsMsgQ);\
        OS_SS_TASK_YIELD (pTcb);\
    }\
}

/*-----------------------------------------------------------------------------
    void OS_MSG_RCV (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_SS_MSG_RCV(__pOsMsgQ, __pMsg)\
{\
    OS_TCB *pTcb = ___pCurTcb;\
    while (__OS_MSG_RCV (__pOsMsgQ, __pMsg))\
    {\
        pTcb->status = TS_MSG_WAIT_NOEMP;\
        pTcb->waitObj = (void*)(__pOsMsgQ);\
        OS_SS_TASK_YIELD (pTcb);\
    }\
}

/*-----------------------------------------------------------------------------
    void OS_SEM_INIT(OS_SEM *sema, UINT32 maxCount, UINT8 initCount)
-----------------------------------------------------------------------------*/
#define OS_SS_SEM_INIT(__sema, __maxCount, __initCount)\
{\
    OS_CS_ENTER ();\
    (__sema)->maxCount = (__maxCount);\
    (__sema)->count = (__initCount);\
    OS_CS_EXIT ();\
}

/*-----------------------------------------------------------------------------
    void OS_SEM_GET(OS_SEM *sema)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_SS_SEM_GET(__sema)\
{\
    OS_CS_ENTER ();\
    if ((__sema)->count)\
    {\
        (__sema)->count--;\
        OS_CS_EXIT();\
    }\
    else\
    {\
        OS_TCB *pTcb = ___pCurTcb;\
        OS_CS_EXIT();\
        pTcb->status = TS_SEMA;\
        pTcb->waitObj = (void*)(__sema);\
        OS_SS_TASK_YIELD (pTcb);\
    }\
}

/*-----------------------------------------------------------------------------
    void OS_SEM_REL_IN_ISR(OS_SEM *sema)
-----------------------------------------------------------------------------*/
#define OS_SS_SEM_REL_IN_ISR(__sema)\
{\
    DASSERT ((__sema)->count, (__sema)->count < (__sema)->maxCount));\
    (__sema)->count++;\
}

/*-----------------------------------------------------------------------------
    void OS_SEM_REL(OS_SEM *sema)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_SS_SEM_REL(__sema)\
{\
    OS_CS_ENTER ();\
    DASSERT ((__sema)->count, (__sema)->count < (__sema)->maxCount);\
    (__sema)->count++;\
    OS_CS_EXIT ();\
    OS_SS_TASK_YIELD (___pCurTcb);\
}

/*-----------------------------------------------------------------------------
    void OS_MUT_INIT(OS_MUT *mut)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_SS_MUT_INIT(__mut)\
{\
    (__mut)->pOwner = 0;\
    (__mut)->flag = 0;\
}

/*-----------------------------------------------------------------------------
    void OS_MUT_GET (OS_MUT *mut)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_SS_MUT_GET(__mut)\
{\
    OS_TCB *pTcb = ___pCurTcb;\
    if (((__mut)->pOwner == pTcb) || !(__mut)->flag)\
    {\
        (__mut)->pOwner = pTcb;\
        (__mut)->flag++;\
    }\
    else\
    {\
        pTcb->status = TS_MUTX;\
        pTcb->waitObj = (void*)(__mut);\
        OS_SS_TASK_YIELD (pTcb);\
    }\
}

/*-----------------------------------------------------------------------------
    void OS_MUT_REL (OS_MUT *mut)
        Must not be called in ISR
-----------------------------------------------------------------------------*/        
#define OS_SS_MUT_REL(__mut)\
{\
    OS_TCB *pTcb = ___pCurTcb;\
    DASSERT ((__mut)->pOwner, (__mut)->pOwner == pTcb);\
    DASSERT ((__mut)->flag, (__mut)->flag);\
    (__mut)->flag--;\
    if ((__mut)->flag == 0) (__mut)->pOwner = 0;\
    OS_SS_TASK_YIELD (pTcb);\
}

#define DASSERT(val, cond)  \
{\
    if (!(cond))\
    {\
        DPRINT("ASSERT: value=%d, line=%d, %s\n", val, __LINE__, __FILE__);\
        while(1);\
    }\
}
 
#define ERR_TIMEOUT         0
#define ERR_OK              1

#define TASK_ALL            0xFFFF

#ifdef __cplusplus       
extern "C"  {
#endif

extern OS_TCB   *___pCurTcb;
extern jmp_buf  osSchedulerCntx;
extern BOOL     osSchedulerRun;

void    DPRINT (const char *format, ...);
void    DPRINTX(int task, int x, int y, const char *format, ...);

#if (FEATURE_OS_ENA_HW_INTERRUPT==1)
extern UINT8    ___cs_count;
extern UINT32   ___cs_mask;
void    OS_CS_ENTER (void);
void    OS_CS_EXIT (void);
#endif

void    OS_INIT (void);

void    OS_TASK_SCHEDULE (void);
void    OS_TASK_INIT (OS_TCB *pTcb, void (*task)(void), const char *pTaskName, UINT32 *pStackBase, UINT32 stackSize, UINT8 priority);

void    OS_TASK_SUSPEND (OS_TCB *tcb);
void    OS_TASK_RESUME (OS_TCB *tcb);
void    OS_DELAY(T_TIME timeOut);

void    OS_MSG_INIT (OS_MSG_Q *pOsMsgQ, OS_MSG *pOsMsgBase, UINT8 osMsgQSize);

BOOL    __OS_MSG_SEND (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg);
BOOL    __OS_MSG_RCV (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg);
void    OS_MSG_SEND (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg);
void    OS_MSG_RCV (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg);
int     OS_MSG_SEND_WAIT (OS_MSG_Q *pOsMsgQ, OS_MSG *msg, T_TIME timeOut);
int     OS_MSG_RCV_WAIT (OS_MSG_Q *pOsMsgQ, OS_MSG *msg, T_TIME timeOut);

void    OS_EVT_SET(OS_EVT *evt, T_EVENT eventBit);
void    OS_EVT_CLR(OS_EVT *evt, T_EVENT eventBit);
T_EVENT OS_EVT_WAIT(OS_EVT *evt, T_EVENT compareMask);
T_EVENT OS_EVT_WAIT_TIME(OS_EVT *evt, T_EVENT cmpMask, T_TIME timeout);

void    OS_SEM_INIT (OS_SEM *sema, UINT32 maxCount, UINT8 initCount);
void    OS_SEM_GET (OS_SEM *sema);
int     OS_SEM_GET_WAIT (OS_SEM *sem, T_TIME timeOut);
void    OS_SEM_REL_IN_ISR(OS_SEM *sema);
void    OS_SEM_REL(OS_SEM *sema);

void    OS_MUT_INIT(OS_MUT *mut);
void    OS_MUT_GET (OS_MUT *mut);
void    OS_MUT_REL (OS_MUT *mut);
int     OS_MUT_GET_WAIT (OS_MUT *mut, T_TIME timeOut);

void    OS_TMR_INIT (OS_TMR *pTmr, BOOL bOneShot, OS_TMR_CB timerCb);
void    OS_TMR_START (OS_TMR *pTmr, T_TIME interval, OS_TMR_CB timerCb);
void    OS_TMR_STOP (OS_TMR *pTmr);

#ifdef __cplusplus       
}
#endif

#endif /* __DNKOS_H__*/

