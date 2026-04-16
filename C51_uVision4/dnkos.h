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
        
#ifndef __DNKOS_H__
#define __DNKOS_H__

typedef unsigned char   UINT8;
typedef   signed char   INT8;
typedef unsigned short  UINT16;
typedef   signed short  INT16;

#ifndef WIN32
typedef unsigned long   UINT32;
typedef  signed long    INT32;
typedef unsigned char   BOOL;
#else
typedef int             BOOL;
#endif

#include "dnkos_port_c51.h"

#define T_TIME              UINT32
#define T_EVENT             UINT8
#define T_LINE              UINT16
#define OS_TIME_GET()       OS_TIME_GET32()

#define STACK_INIT_PATTERN  0xFDB97531

typedef enum
{
    TASK_PRIO_TIMER     = 0, 
    TASK_PRIO_MAIL,        
    TASK_PRIO_UART,    
    TASK_PRIO_PROTO,    
    TASK_PRIO_SHELL,        
    TASK_PRIO_PROFILER,
    
    /* add user tasks from here */
    TASK_PRIO_APP,     

    TASK_PRIO_NVMAN
}
TASK_PRIORITY;

typedef enum
{
    TS_RUN,
    TS_DELAY,
    TS_EVENT,
    TS_EVENT_DELAY,
    TS_SEMA,
    TS_MUTX,
    TS_MSG_WAIT_NOFUL,
    TS_MSG_WAIT_NOEMP,
    TS_SUSPEND,
    TS_END
}
TASK_STS;

typedef struct OS_TCB_TAG
{
    T_LINE      line;
    TASK_STS    status;
    TASK_STS    preStatus;
    T_TIME      waitTime;
    T_TIME      preTime;
    void        *waitObj;
    void        (*task)(void);
    struct      OS_TCB_TAG  *next;
#if (FEATURE_OS_PROFILER==1)
    T_TIME      runTime;
    const char* pTaskName;
#endif    
#if (FEATURE_OS_ENA_PRIORITY==1)
    UINT8       priority;
#endif
}
OS_TCB;

typedef struct
{
    T_LINE      line;
}
OS_STCB;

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

#define OS_INT_ENA()    
#define OS_INT_DIS()    

#if (FEATURE_OS_ENA_HW_INTERRUPT==1)

/*  case 1: not support nested call (compact but use carefully)
    case 2: support nested call 
    case 3: the same as case2 and protect error case (most safty but slow)
*/
#define CS_METHOD       1

#if CS_METHOD==1
#define OS_CS_ENTER()   OS_INT_DIS()
#define OS_CS_EXIT()    OS_INT_ENA()

#elif CS_METHOD==2

extern idata UINT8  ___cs_count;

#define OS_CS_ENTER()\
    {\
        OS_INT_DIS();\
        ___cs_count++;\
    }

#define OS_CS_EXIT()\
    {\
        ___cs_count--;\
        if (!___cs_count) OS_INT_ENA();\
    }

#elif CS_METHOD==3

extern idata UINT8  ___cs_count;

#define OS_CS_ENTER()\
    {\
        OS_INT_DIS();\
        ___cs_count++;\
    }

#define OS_CS_EXIT()\
    {\
        if (___cs_count)\
        {\
            ___cs_count--;\
            if (!___cs_count) OS_INT_ENA();\
        }\
        else\
        {\
            ASSERT (0);\
        }\
    }
#endif
#else
#define OS_CS_ENTER()
#define OS_CS_EXIT()
#endif

/*-----------------------------------------------------------------------------
    void OS_TASK_BEGIN (void)   
-----------------------------------------------------------------------------*/
#define OS_TASK_BEGIN()\
    OS_TCB *__pTcb = ___pCurTcb;\
    switch (__pTcb->line)\
    {\
    case 0:

/*-----------------------------------------------------------------------------
    void OS_TASK_END ()
-----------------------------------------------------------------------------*/
#define OS_TASK_END()   }

/*-----------------------------------------------------------------------------
    OS_TCB *OS_TASK_GET_CUR_TCB (void)
-----------------------------------------------------------------------------*/
#define OS_TASK_GET_CUR_TCB()   ___pCurTcb

/*-----------------------------------------------------------------------------
    void OS_TASK_YIELD ()
-----------------------------------------------------------------------------*/
#define OS_TASK_YIELD()\
    __pTcb->line = (T_LINE)__LINE__;\
    return;\
    case (__LINE__):\

/*-----------------------------------------------------------------------------
    void OS_TASK_SUSPEND (OS_TCB *tcb)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_TASK_SUSPEND(__tcb)\
{\
    if ((__tcb)->status != TS_SUSPEND)\
    {\
        (__tcb)->preStatus = (__tcb)->status;\
        (__tcb)->status = TS_SUSPEND;\
    }\
}

/*-----------------------------------------------------------------------------
    void OS_TASK_RESUME (OS_TCB *tcb)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_TASK_RESUME(__tcb)\
{\
    if ((__tcb)->status == TS_SUSPEND)\
    {\
        (__tcb)->status = (__tcb)->preStatus;\
    }\
}

/*-----------------------------------------------------------------------------
    void OS_DELAY_COND (CONDITION))
        Must not be called in ISR
-----------------------------------------------------------------------------*/    
#define OS_DELAY_COND(___cond)\
    __pTcb->line = (T_LINE)__LINE__;\
    case (__LINE__):\
        if (!___cond)\
        {\
            return;\
        }

/*-----------------------------------------------------------------------------
    void OS_DELAY (T_TIME time)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_DELAY(__timeOut)\
    __pTcb->line = (T_LINE)__LINE__;\
    __pTcb->preTime = OS_TIME_GET();\
    __pTcb->waitTime = (T_TIME)(__timeOut);\
    __pTcb->status   = TS_DELAY;\
    return;\
    case (__LINE__):

/*-----------------------------------------------------------------------------
    void OS_EVT_SET_IN_ISR(OS_EVT *evt, T_EVENT eventBit)
-----------------------------------------------------------------------------*/
#define OS_EVT_SET_IN_ISR(___evt, ___val)  {(___evt)->flag |= (___val);}

/*-----------------------------------------------------------------------------
    void OS_EVT_CLR_IN_ISR(OS_EVT *evt, T_EVENT eventBit)
-----------------------------------------------------------------------------*/
#define OS_EVT_CLR_IN_ISR(___evt, ___val)  {(___evt)->flag &= ~(___val);}

/*-----------------------------------------------------------------------------
    void OS_EVT_SET(OS_EVT *evt, T_EVENT eventBit)
-----------------------------------------------------------------------------*/
#define OS_EVT_SET(__evt, __eventBit)\
{\
    OS_CS_ENTER();\
    (__evt)->flag |= (__eventBit);\
    OS_CS_EXIT();\
}

/*-----------------------------------------------------------------------------
    void OS_EVT_CLR(OS_EVT *evt, T_EVENT eventBit)
-----------------------------------------------------------------------------*/
#define OS_EVT_CLR(__evt, __eventBit)\
{\
    OS_CS_ENTER();\
    (__evt)->flag &= ~(__eventBit);\
    OS_CS_EXIT();\
}

/*-----------------------------------------------------------------------------
    T_EVENT OS_EVT_WAIT(OS_EVT *evt, T_EVENT compareMask)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_EVT_WAIT(__evt, __compareMask)\
    (__evt)->mask = __compareMask;\
    __pTcb->status = TS_EVENT;\
    __pTcb->waitObj = (void*)(__evt);\
    __pTcb->line = (T_LINE)__LINE__;\
    return;\
    case (__LINE__):

/*-----------------------------------------------------------------------------
    T_EVENT OS_EVT_WAIT_TIME(OS_EVT *evt, T_EVENT cmpMask, T_TIME timeout, T_EVENT outMask)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_EVT_WAIT_TIME(___evt, ___mask, ___timeout)\
    (___evt)->mask = ___mask;\
    __pTcb->status = TS_EVENT_DELAY;\
    __pTcb->waitObj = (void*)(___evt);\
    __pTcb->waitTime = (T_TIME)(___timeout);\
    __pTcb->preTime = OS_TIME_GET();\        
    __pTcb->line = (T_LINE)__LINE__;\
    return;\
    case (__LINE__):

        
/*-----------------------------------------------------------------------------
    BOOL OS_MSG_EMPTY (OS_MSG_Q *pOsMsgQ)
-----------------------------------------------------------------------------*/
#define OS_MSG_EMPTY(___osMsgQ) ((___osMsgQ)->msgUsedSize == 0)

/*-----------------------------------------------------------------------------
    BOOL OS_MSG_FULL (OS_MSG_Q osMsgQ)
-----------------------------------------------------------------------------*/
#define OS_MSG_FULL(___osMsgQ) ((___osMsgQ)->msgUsedSize == (___osMsgQ)->msgTotalSize)
 
/*-----------------------------------------------------------------------------
    void OS_MSG_SEND (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg)
        can be used with full/empty check function
-----------------------------------------------------------------------------*/
#define OS_MSG_SEND(___osMsgQ, ___msg)\
    __pTcb->line = (T_LINE)__LINE__;\
    __pTcb->status = TS_MSG_WAIT_NOFUL;\
    __pTcb->waitObj = (void*)(___osMsgQ);\
    case (__LINE__):\
        if (__OS_MSG_SEND (___osMsgQ, ___msg))\
        {\
            return;\
        }


/*-----------------------------------------------------------------------------
    void OS_MSG_RCV (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_MSG_RCV(__pOsMsgQ, __pMsg)\
    __pTcb->line = (T_LINE)__LINE__;\
    __pTcb->status = TS_MSG_WAIT_NOEMP;\
    __pTcb->waitObj = (void*)(__pOsMsgQ);\
    case (__LINE__):\
        if (__OS_MSG_RCV (__pOsMsgQ, __pMsg))\
        {\
            return;\
        }

/*-----------------------------------------------------------------------------
    void OS_SEM_INIT(OS_SEM *sema, UINT32 maxCount, UINT8 initCount)
-----------------------------------------------------------------------------*/
#define OS_SEM_INIT(__sema, __maxCount, __initCount)\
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
#define OS_SEM_GET(__sema)\
    OS_CS_ENTER ();\
    if ((__sema)->count)\
    {\
        (__sema)->count--;\
        OS_CS_EXIT();\
    }\
    else\
    {\
        OS_CS_EXIT();\
        __pTcb->line = (T_LINE)__LINE__;\
        __pTcb->status = TS_SEMA;\
        __pTcb->waitObj = (void*)(__sema);\
        return;\
    }\
    case (__LINE__):

/*-----------------------------------------------------------------------------
    void OS_SEM_REL_IN_ISR(OS_SEM *sema)
-----------------------------------------------------------------------------*/
#define OS_SEM_REL_IN_ISR(__sema)\
{\
    if ((__sema)->count == (__sema)->maxCount)\
    {\
        ASSERT(0);\
    }\
    (__sema)->count++;\
}

/*-----------------------------------------------------------------------------
    void OS_SEM_REL(OS_SEM *sema)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_SEM_REL(__sema)\
    OS_CS_ENTER ();\
    if ((__sema)->count == (__sema)->maxCount) \
    {\
        ASSERT(0);\
    }\
    (__sema)->count++;\
    OS_CS_EXIT ();\
    __pTcb->line = (T_LINE)__LINE__;\
    return;\
    case (__LINE__): 

/*-----------------------------------------------------------------------------
    void OS_MUT_INIT(OS_MUT *mut)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_MUT_INIT(__mut)\
{\
    (__mut)->pOwner = 0;\
    (__mut)->flag = 0;\
}

/*-----------------------------------------------------------------------------
    void OS_MUT_GET (OS_MUT *mut)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
#define OS_MUT_GET(__mut)\
    if (((__mut)->pOwner == __pTcb) || !(__mut)->flag)\
    {\
        (__mut)->pOwner = __pTcb;\
        (__mut)->flag++;\
    }\
    else\
    {\
        __pTcb->line = (T_LINE)__LINE__;\
        __pTcb->status = TS_MUTX;\
        __pTcb->waitObj = (void*)(__mut);\
        return;\
    }\
    case (__LINE__):

/*-----------------------------------------------------------------------------
    void OS_MUT_REL (OS_MUT *mut)
        Must not be called in ISR
-----------------------------------------------------------------------------*/        
#define OS_MUT_REL(__mut)\
    if ((__mut)->pOwner != __pTcb)\
    {\
        ASSERT (0);\
    }\
    if ((__mut)->flag == 0)\
    {\
        ASSERT (0);\
    }\
    (__mut)->flag--;\
    if ((__mut)->flag == 0) (__mut)->pOwner = 0;\
    __pTcb->line = (T_LINE)__LINE__;\
    return;\
    case (__LINE__):
 
#define ASSERT(expr)        if(!(expr)) while (1);

#define ERR_TIMEOUT         0
#define ERR_OK              1

#define TASK_ALL            0xFFFF

#ifdef __cplusplus       
extern "C"  {
#endif

extern xdata OS_TCB   *___pCurTcb;

void    OS_INIT (void);
void    OS_TASK_SCHEDULE (void);
void    OS_TASK_INIT (OS_TCB *pTcb, void (*task)(void), const char *pTaskName, UINT8 priority);

void    OS_MSG_INIT (OS_MSG_Q *pOsMsgQ, OS_MSG *pOsMsgBase, UINT8 osMsgQSize);
void    OS_TMR_INIT (OS_TMR *pTmr, BOOL bOneShot, OS_TMR_CB timerCb);
void    OS_TMR_START (OS_TMR *pTmr, T_TIME interval, OS_TMR_CB timerCb);
void    OS_TMR_STOP (OS_TMR *pTmr);
BOOL    __OS_MSG_SEND (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg);
BOOL    __OS_MSG_RCV (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg);

#ifdef __cplusplus       
}
#endif

#endif /* __DNKOS_H__*/

