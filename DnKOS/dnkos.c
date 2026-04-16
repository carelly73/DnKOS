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

#include "dnkos.h"
#include <string.h>

jmp_buf  osSchedulerCntx;
OS_TCB   *pOsTcbListHead = 0;
OS_TCB   *pOsTcbListTail = 0;
BOOL     osSchedulerRun = 0;

#if (FEATURE_OS_TIMER==1)
OS_TCB   osTmrTcb;
OS_TMR   *pOsTmrListHead = 0;
UINT8    osTmrActive = 0;
#endif

#if (FEATURE_OS_PROFILER==1) 
OS_TCB   osProfileTcb;
#endif

#if (FEATURE_OS_ENA_HW_INTERRUPT==1)
UINT8    ___cs_count;
UINT32   ___cs_mask;
#endif

OS_TCB   *___pCurTcb = 0;

#if defined (__dsPIC33E__)
void GetRealAddressFromJumpTable (UINT8 *retAddr, void (*func)(void))
{
    extern UINT32 MemRead (UINT16 TablePage, UINT16 TableOffset);
    
    UINT32 addr[2];    
    UINT16 funcAddr = (UINT16)func;
    UINT8  opCode;
    
    addr[0] = MemRead (0, funcAddr);
    addr[1] = MemRead (0, funcAddr+2);

    opCode = addr[0] >> 16;
    if (opCode == 0x04) /* if goto instruction */
    {
        retAddr[0] = addr[0] & 0xFF;
        retAddr[1] = (addr[0]>>8) & 0xFF;
        retAddr[2] = addr[1] & 0xFF;   
    }
    else
    {
        retAddr[0] = funcAddr & 0xFF;
        retAddr[1] = (funcAddr>>8) & 0xFF;
        retAddr[2] = 0;
    }
}
#endif


#if (FEATURE_OS_ENA_HW_INTERRUPT==1)
void OS_CS_ENTER (void)
{
    UINT32 mask;
    OS_INT_DIS(mask);
    if (!___cs_count) ___cs_mask = mask;
    ___cs_count++;
}

void OS_CS_EXIT (void)
{
    if (___cs_count) 
    {
        ___cs_count--;
        if (!___cs_count) OS_INT_ENA(___cs_mask);
    }
    else
    {
        DASSERT (0, 0);
    }
}
#endif

#if (FEATURE_OS_PROFILER==1) 

UINT8 CheckStackUsage (OS_TCB *pTcb)
{
    int i, sz = pTcb->stackSize / 4-1;

#if (FEATURE_STACK_GROWING_DOWN==1)
    for (i = 0; i < sz; i++)
    {
        if (pTcb->pStackBase[i+1] != STACK_INIT_PATTERN)
        {
            return (sz-i)*100/sz;
        }
    }
#else
    for (i = sz-1; i >= 0; i--)
    {
        if (pTcb->pStackBase[i+1] != STACK_INIT_PATTERN)
        {
            return i*100/sz;
        }
    }
#endif    
    return 0;
}

void OS_SS_PROFILE_TASK (void)
{
    VAR OS_TCB  *pTcb;
    VAR UINT32  total, per;
    VAR int     line;
	VAR T_TIME  pretime, curtime, diff;
    
    DPRINTX (TASK_ALL, 26, 10, "[PROF. CPU Load / Stack]");
            
    while (1)
    {
		pretime = OS_TIME_GET();
		OS_SS_DELAY (MS2TIMER(1000));
		curtime = OS_TIME_GET();
		diff = curtime - pretime;
        if (!diff) continue;
		pretime = curtime;

        pTcb = pOsTcbListHead;
        total = 0;
        line = 11;
        
        while (pTcb)
        {
            per = pTcb->runTime*100UL/diff;
#if (FEATURE_OS_PROF_SCHD_TIME==1)
            if (pTcb->runCntxSWCnt)
            {
                if (pTcb->pStackBase)
                {
                    DPRINTX (TASK_ALL, 24, line++, "%-8s%2ld/%3u(%d/%d/%d/%d)", 
                        pTcb->pTaskName, 
                        per, 
                        CheckStackUsage (pTcb),
                        pTcb->runCntxSWCnt,
                        pTcb->runDeltaAvg/pTcb->runCntxSWCnt,
                        pTcb->runDeltaMin,
                        pTcb->runDeltaMax);
                }
                else
                {
                    DPRINTX (TASK_ALL, 24, line++, "%-8s%2ld(%d/%d/%d/%d)", 
                        pTcb->pTaskName, 
                        per,
                        pTcb->runCntxSWCnt,
                        pTcb->runDeltaAvg/pTcb->runCntxSWCnt,
                        pTcb->runDeltaMin,
                        pTcb->runDeltaMax);
                }
            }
            else
            {
                line++;
            }            
            pTcb->runCntxSWCnt = 0;
            pTcb->runDeltaAvg = 0;            
#else            
            if (pTcb->pStackBase)
            {
                DPRINTX (TASK_ALL, 24, line++, "%-8s%2ld/%3u", 
                    pTcb->pTaskName, 
                    per, 
                    CheckStackUsage (pTcb));
            }
            else
            {
                DPRINTX (TASK_ALL, 24, line++, "%-8s%2ld", 
                    pTcb->pTaskName, 
                    per);
            }            
#endif
            total += pTcb->runTime;
            pTcb->runTime = 0;
            pTcb = pTcb->next;
        }
        per = (diff-total)*100UL/diff;
        DPRINTX (TASK_ALL, 24, line, "%-8s%2ld", "OS/IDLE", per);
    }
}
#endif

#if (FEATURE_OS_TIMER==1)
void OS_SS_TMR_TASK (void)
{
     while (1)
     {        
        OS_TMR  *pTmr = pOsTmrListHead;
        UINT8   no = osTmrActive;
        
        while (no--)
        {            
            T_TIME   curTime = OS_TIME_GET();
            
            if (curTime - pTmr->preTime >= pTmr->interval)
            {
                if (pTmr->bPeriod)
                {
                    pTmr->preTime = curTime;
                }
                else
                {
                    OS_TMR_STOP (pTmr);
                }
                if (pTmr->timerCb)
                {
                    (*pTmr->timerCb)();
                }
            }
            pTmr = pTmr->next;            
        }
            
        OS_SS_DELAY (FEATURE_TIMER_UNIT_MS);        
    }    
}

void __OS_TMR_ADD (OS_TMR **head, OS_TMR *newNode)
{
    if (*head)
    {
        newNode->prev       = (*head)->prev;
        newNode->prev->next = newNode;
        newNode->next       = *head;
        newNode->next->prev = newNode;
    }
    else
    {
        *head           = newNode;
        newNode->prev   = newNode;
        newNode->next   = newNode;
    }   
    osTmrActive++;
}

void __OS_TMR_DEL (OS_TMR **head, OS_TMR *node)
{    
    if (!node->prev)
    {
        return;
    }
    
    if (!osTmrActive)
    {
        DASSERT (0, 0);
    }
    
    if (node->prev == node)
    {
        *head = 0;
    }
    else
    {
        node->prev->next = node->next;
        node->next->prev = node->prev;

        if (node == *head)
        {
            *head = node->next;
        }
    }   
    node->prev = 0;
    osTmrActive--;
}

void OS_TMR_INIT (OS_TMR *pTmr, BOOL bOneShot, OS_TMR_CB timerCb)
{
    pTmr->timerCb = timerCb;
    pTmr->bPeriod = !bOneShot;
}

/*-----------------------------------------------------------------------------
    void OS_TMR_START (OS_TMR *pTmr, T_TIME interval, OS_TMR_CB timerCb)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
void OS_TMR_START (OS_TMR *pTmr, T_TIME interval, OS_TMR_CB timerCb)
{
    pTmr->interval  = interval;
    pTmr->preTime   = OS_TIME_GET ();
    
    if (timerCb)
    {
        pTmr->timerCb   = timerCb;
    }

    __OS_TMR_ADD (&pOsTmrListHead, pTmr);
}

/*-----------------------------------------------------------------------------
    void OS_TMR_STOP (OS_TMR *pTmr)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
void OS_TMR_STOP (OS_TMR *pTmr)
{
    __OS_TMR_DEL (&pOsTmrListHead, pTmr);
}
#endif /* #if (FEATURE_OS_TIMER==1) */

/*-----------------------------------------------------------------------------
    void OS_DELAY (T_TIME time)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
void OS_DELAY(T_TIME timeOut)
{
    OS_TCB *pTcb = ___pCurTcb;
    pTcb->preTime = (T_TIME)OS_TIME_GET();
    pTcb->waitTime = (T_TIME)timeOut;
    pTcb->status   = TS_DELAY;
    OS_TASK_YIELD (pTcb);
}

void OS_TASK_INIT (OS_TCB *pTcb, void (*task)(void), const char *pTaskName, UINT32 *pStackBase, UINT32 stackSize, UINT8 priority)
{	        
    if (!pTcb)
    {
        setjmp (osSchedulerCntx);
        return;
    }
    
    pTcb->status    = TS_RUN;
    pTcb->preStatus = pTcb->status;
    pTcb->task      = task;
    pTcb->next      = 0;       

#if (FEATURE_OS_PROFILER==1)
    pTcb->pTaskName = pTaskName;
#else
	pTaskName = pTaskName;
#endif

#if (FEATURE_OS_ENA_PRIORITY==1)    
    pTcb->priority  = priority;
#else
	priority = priority;
#endif
    
    if (!pOsTcbListHead)
    {
        pOsTcbListHead = pTcb;
        pOsTcbListTail = pOsTcbListHead;
    }
    else
    {
#if (FEATURE_OS_ENA_PRIORITY==1)
        OS_TCB *pCurTcb = pOsTcbListHead, *pPreTcb = 0;
        while (1)
        {
            if (pCurTcb == 0)
            {
                pPreTcb->next = pTcb;
                break;
            }
            if (pCurTcb->priority > priority)
            {
                if (pPreTcb)
                {
                    pTcb->next = pCurTcb;
                    pPreTcb->next = pTcb;
                }
                else
                {
                    pTcb->next = pCurTcb;
                    pOsTcbListHead = pTcb;
                }
                break;
            }
            pPreTcb = pCurTcb;
            pCurTcb = pCurTcb->next;
        }
#else
        pOsTcbListTail->next = pTcb;
        pOsTcbListTail = pTcb;
#endif        
    }
            
    ___pCurTcb = pTcb;    

#if (FEATURE_OS_PROFILER==1)
    if (pStackBase && stackSize)
    {
        UINT32 i;

        for (i = 0; i < stackSize/4; i++)
        {
            pStackBase[i] = STACK_INIT_PATTERN;
        }
    }
#endif

    pTcb->stackSize = stackSize;    
    pTcb->pStackBase= pStackBase;

    if (pTcb->pStackBase)
    {
        setjmp (pTcb->cntx);
        DASSERT (stackSize, stackSize);
        OS_SET_SP (pTcb->cntx, pStackBase, stackSize);
    }
    else
    {
        memcpy (pTcb->cntx, osSchedulerCntx, sizeof (jmp_buf));
    }
    
    OS_SET_PC (pTcb->cntx, task);
}

/*-----------------------------------------------------------------------------
    void OS_TASK_SUSPEND (OS_TCB *tcb)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
void OS_TASK_SUSPEND (OS_TCB *tcb)
{
    if (tcb->status != TS_SUSPEND)
    {
        tcb->preStatus = tcb->status;
        tcb->status = TS_SUSPEND;
    }
}

/*-----------------------------------------------------------------------------
    void OS_TASK_RESUME (OS_TCB *tcb)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
void OS_TASK_RESUME (OS_TCB *tcb)
{
    if (tcb->status == TS_SUSPEND)
    {
        tcb->status = tcb->preStatus;
    }
}

void OS_TASK_SCHEDULE (void)
{
    OS_TCB *pTcb = pOsTcbListHead;

    osSchedulerRun = 1;

#if (FEATURE_OS_PROFILER==1) && (FEATURE_OS_PROF_SCHD_TIME==1)
    while (pTcb)
    {
        pTcb->runDeltaMin = 0xFFFFFFFF;
        pTcb->runDeltaMax = 0;
        pTcb->runDeltaAvg = 0;
        pTcb->runCntxSWCnt = 0;
        pTcb->bRunFirst = 1;
        pTcb = pTcb->next;
    }
    pTcb = pOsTcbListHead;
#endif
            
    while (1)
    {
        ___pCurTcb = pTcb;
        
        /* use switch for speed (jump table) */
        switch (pTcb->status)
        {
            case TS_RUN: goto run;
                
            case TS_DELAY:
            {
                if (OS_TIME_GET() - pTcb->preTime >= pTcb->waitTime)
                {
                    pTcb->status = TS_RUN;
                    goto run;
                }
                break;
            }
            
#if (FEATURE_OS_EVENT==1)            
            case TS_EVENT:
            {
                OS_EVT *pEvt = (OS_EVT*)pTcb->waitObj;
                OS_CS_ENTER();
                pEvt->outMask = pEvt->flag & pEvt->mask;
                pEvt->flag = 0;
                OS_CS_EXIT();
                if (pEvt->outMask)
                {
                    pTcb->status = TS_RUN;
                    goto run;
                }
                break;
            }
            case TS_EVENT_DELAY:
            {
                OS_EVT *pEvt = (OS_EVT*)pTcb->waitObj; 
                OS_CS_ENTER();
                pEvt->outMask = pEvt->flag & pEvt->mask;
                pEvt->flag = 0;
                OS_CS_EXIT();
                if (pEvt->outMask)
                {     
                    pTcb->status = TS_RUN;
                    goto run;
                }
                if (OS_TIME_GET() - pTcb->preTime >= pTcb->waitTime)
                {
                    pTcb->status = TS_RUN;
                    goto run;
                }
                break;
            }
#endif

#if (FEATURE_OS_SEMAPHORE==1)
            case TS_SEMA:
            {
                OS_SEM *pSem = (OS_SEM*)pTcb->waitObj; 
                OS_CS_ENTER();
                if (pSem->count)
                {
                    pSem->count--;
                    OS_CS_EXIT();
                    pTcb->status = TS_RUN;
                    goto run;
                }
                OS_CS_EXIT();
                break;
            }
            case TS_SEMA_DELAY:
            {
                OS_SEM *pSem = (OS_SEM*)pTcb->waitObj; 
                OS_CS_ENTER();
                if (pSem->count)
                {
                    pSem->count--;
                    OS_CS_EXIT();
                    pTcb->status = TS_RUN;
                    pTcb->waitTime = 1;
                    goto run;
                }
                OS_CS_EXIT();
                if (OS_TIME_GET() - pTcb->preTime >= pTcb->waitTime)
                {
                    pTcb->waitTime = 0;
                    pTcb->status = TS_RUN;
                    goto run;
                }
                break;
            }   
#endif

#if (FEATURE_OS_MUTEX==1)
            case TS_MUTX:
            {
                OS_MUT *pMut = (OS_MUT*)pTcb->waitObj;
                if (pMut->pOwner == pTcb || !pMut->flag)
                {
                    pMut->pOwner = pTcb;
                    pMut->flag++;
                    pTcb->status = TS_RUN;
                    goto run;
                }
                break;
            }
            case TS_MUTX_DELAY:
            {
                OS_MUT *pMut = (OS_MUT*)pTcb->waitObj;
                if (pMut->pOwner == pTcb || !pMut->flag)
                {
                    pMut->pOwner = pTcb;
                    pMut->flag++;
                    pTcb->waitTime = 1;
                    pTcb->status = TS_RUN;
                    goto run;
                }
                if (OS_TIME_GET() - pTcb->preTime >= pTcb->waitTime)
                {
                    pTcb->waitTime = 0;
                    pTcb->status = TS_RUN;
                    goto run;
                }
                break;
            }     
#endif

#if (FEATURE_OS_MSGQ==1)
            case TS_MSG_WAIT_NOEMP:
            {
                OS_MSG_Q *pOsMsgQ = (OS_MSG_Q*)pTcb->waitObj;
                OS_CS_ENTER ();
                if (!OS_MSG_EMPTY (pOsMsgQ))
                {
                    OS_CS_EXIT ();                    
                    pTcb->status = TS_RUN;
                    goto run;
                }            
                OS_CS_EXIT ();
                break;
            }
            case TS_MSG_WAIT_NOEMP_DELAY:
            {
                OS_MSG_Q *pOsMsgQ = (OS_MSG_Q*)pTcb->waitObj;
                OS_CS_ENTER ();
                if (!OS_MSG_EMPTY (pOsMsgQ))
                {
                    OS_CS_EXIT ();                    
                    pTcb->waitTime = 1;
                    pTcb->status = TS_RUN;
                    goto run;
                }
                OS_CS_EXIT ();                
                
                if (OS_TIME_GET() - pTcb->preTime >= pTcb->waitTime)
                {
                    pTcb->waitTime = 0;
                    pTcb->status = TS_RUN;
                    goto run;
                }
                break;
            }
            case TS_MSG_WAIT_NOFUL:
            {
                OS_MSG_Q *pOsMsgQ = (OS_MSG_Q*)pTcb->waitObj;
                OS_CS_ENTER ();
                if (!OS_MSG_FULL (pOsMsgQ))
                {
                    OS_CS_EXIT ();
                    pTcb->status = TS_RUN;                    
                    goto run;
                }       
                OS_CS_EXIT ();
                break;
            }
            case TS_MSG_WAIT_NOFUL_DELAY:
            {
                OS_MSG_Q *pOsMsgQ = (OS_MSG_Q*)pTcb->waitObj;
                OS_CS_ENTER ();
                if (!OS_MSG_FULL (pOsMsgQ))
                {
                    OS_CS_EXIT ();                    
                    pTcb->waitTime = 1;
                    pTcb->status = TS_RUN;
                    goto run;
                }
                OS_CS_EXIT ();                
                
                if (OS_TIME_GET() - pTcb->preTime >= pTcb->waitTime)
                {
                    pTcb->waitTime = 0;
                    pTcb->status = TS_RUN;
                    goto run;
                }
                break;
            }
#endif            
            
            default: break;
        }

        pTcb = pTcb->next;
        
        if (!pTcb)
        {
            pTcb = pOsTcbListHead;
        } 
        continue;
        
run:      
        do
        {
#if (FEATURE_OS_PROFILER==1)
            UINT32 preTime;
            preTime = OS_TIME_GET ();            
#if (FEATURE_OS_PROF_SCHD_TIME==1)                        
            if (pTcb->bRunFirst)
            {
                pTcb->bRunFirst = 0;
                pTcb->runPreTime = preTime;
            }
            else
            {
                UINT32 delta;
                delta = preTime - pTcb->runPreTime;
                pTcb->runPreTime = preTime;
                pTcb->runDeltaAvg += delta;
                pTcb->runCntxSWCnt++;
                if (pTcb->runDeltaMin > delta) pTcb->runDeltaMin = delta;
                else if (pTcb->runDeltaMax < delta) pTcb->runDeltaMax = delta;
            }
#endif            
#endif      
            if (!setjmp (osSchedulerCntx))
            {
                longjmp (pTcb->cntx, 1);
            }
            
#if (FEATURE_OS_PROFILER==1)
            pTcb->runTime += (UINT32)(OS_TIME_GET() - preTime);
#endif
        }
        while (0);
        
#if (FEATURE_OS_ENA_PRIORITY==1)
        pTcb = pOsTcbListHead;
        continue;
#else   
        pTcb = pTcb->next;
        if (!pTcb)
        {
            pTcb = pOsTcbListHead;
        }        
#endif        
    }
}

void OS_INIT (void)
{
    OS_TASK_INIT (0,0,0,0,0,0);
    
    pOsTcbListHead = 0;
    pOsTcbListTail = 0;
    osSchedulerRun = 0;

#if (FEATURE_OS_ENA_HW_INTERRUPT==1)
    ___cs_count = 0;
    ___cs_mask = 0;
#endif
    ___pCurTcb = 0;

#if (FEATURE_OS_PROFILER==1) 
    OS_SS_TASK_INIT (&osProfileTcb, OS_SS_PROFILE_TASK, "profile", 128);
#endif

#if (FEATURE_OS_TIMER==1)
    pOsTmrListHead = 0;
    osTmrActive = 0;
    OS_SS_TASK_INIT (&osTmrTcb, OS_SS_TMR_TASK, "timer", 0);
#endif
}

#if (FEATURE_OS_MSGQ==1)
void OS_MSG_INIT (OS_MSG_Q *pOsMsgQ, OS_MSG *pOsMsgBase, UINT8 osMsgQSize)
{
    pOsMsgQ->pBaseMsg = pOsMsgBase;
    pOsMsgQ->msgUsedSize = 0;
    pOsMsgQ->msgTotalSize = osMsgQSize;
    pOsMsgQ->msgPtrWr = pOsMsgQ->msgPtrRd = 0;
}

BOOL __OS_MSG_SEND (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg)
{
    OS_CS_ENTER ();
    
    if (OS_MSG_FULL (pOsMsgQ))
    {
        OS_CS_EXIT ();
        return 1;
    }

    pOsMsgQ->pBaseMsg[pOsMsgQ->msgPtrWr] = *pMsg;
    pOsMsgQ->msgPtrWr++;
    if (pOsMsgQ->msgPtrWr == pOsMsgQ->msgTotalSize)
    {
        pOsMsgQ->msgPtrWr = 0;
    }
    pOsMsgQ->msgUsedSize++;
    OS_CS_EXIT ();
    
    return 0;
}

BOOL __OS_MSG_RCV (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg)
{
    OS_CS_ENTER ();
    
    if (OS_MSG_EMPTY (pOsMsgQ))
    {
        OS_CS_EXIT ();
        return 1;
    }
    *pMsg = pOsMsgQ->pBaseMsg[pOsMsgQ->msgPtrRd];
    pOsMsgQ->msgPtrRd++;
    if (pOsMsgQ->msgPtrRd == pOsMsgQ->msgTotalSize)
    {
        pOsMsgQ->msgPtrRd = 0;
    }
    pOsMsgQ->msgUsedSize--; 
    OS_CS_EXIT ();
    return 0;
}

/*-----------------------------------------------------------------------------
    void OS_MSG_SEND (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg)
        can be used with full/empty check function
-----------------------------------------------------------------------------*/
void OS_MSG_SEND (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg)
{
    OS_TCB *pTcb = ___pCurTcb;
    while (__OS_MSG_SEND (pOsMsgQ, pMsg))
    {
        pTcb->status = TS_MSG_WAIT_NOFUL;
        pTcb->waitObj = (void*)(pOsMsgQ);
        OS_TASK_YIELD (pTcb);
    }
}

/*-----------------------------------------------------------------------------
    void OS_MSG_RCV (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
void OS_MSG_RCV (OS_MSG_Q *pOsMsgQ, OS_MSG *pMsg)
{
    OS_TCB *pTcb = ___pCurTcb;
    while (__OS_MSG_RCV (pOsMsgQ, pMsg))
    {
        pTcb->status = TS_MSG_WAIT_NOEMP;
        pTcb->waitObj = (void*)(pOsMsgQ);
        OS_TASK_YIELD (pTcb);
    }
}

int OS_MSG_SEND_WAIT (OS_MSG_Q *pOsMsgQ, OS_MSG *msg, T_TIME timeOut)
{
    OS_TCB *pTcb = ___pCurTcb;
    while (__OS_MSG_SEND (pOsMsgQ, msg))
    {
        pTcb->preTime = OS_TIME_GET();
        pTcb->status = TS_MSG_WAIT_NOFUL_DELAY;
        pTcb->waitObj = (void*)(pOsMsgQ);
        pTcb->waitTime = timeOut;
        OS_TASK_YIELD (pTcb);
        if (!pTcb->waitTime) return ERR_TIMEOUT;
    }
    return ERR_OK;
}

int OS_MSG_RCV_WAIT (OS_MSG_Q *pOsMsgQ, OS_MSG *msg, T_TIME timeOut)
{
    OS_TCB *pTcb = ___pCurTcb;
    while (__OS_MSG_RCV (pOsMsgQ, msg))
    {
        pTcb->preTime = OS_TIME_GET();
        pTcb->status = TS_MSG_WAIT_NOEMP_DELAY;
        pTcb->waitObj = (void*)(pOsMsgQ);
        pTcb->waitTime = timeOut;
        OS_TASK_YIELD (pTcb);
        if (!pTcb->waitTime) return ERR_TIMEOUT;
    }
    return ERR_OK;
}
#endif /* #if (FEATURE_OS_MSGQ==1) */

#if (FEATURE_OS_EVENT==1)
/*-----------------------------------------------------------------------------
    void OS_EVT_SET(OS_EVT *evt, T_EVENT eventBit)
-----------------------------------------------------------------------------*/
void OS_EVT_SET(OS_EVT *evt, T_EVENT eventBit)
{
    OS_TCB *pTcb = ___pCurTcb;
    
    OS_CS_ENTER();
    evt->flag |= eventBit;
    OS_CS_EXIT();

#if (FEATURE_OS_ENA_PRIORITY==1)
    /* do not context switching for single stack task */
    if (evt->mask && pTcb->stackSize)
    {
        /* find waiting high priority task */
        OS_TCB *pTcbHdr = pOsTcbListHead;
        while (pTcbHdr != pTcb)
        {
            if (pTcbHdr->waitObj == evt)
            {
                OS_TASK_YIELD (pTcb);
                return;
            }
            pTcbHdr = pTcbHdr->next;
        }
    }
#endif    
}

/*-----------------------------------------------------------------------------
    void OS_EVT_CLR(OS_EVT *evt, T_EVENT eventBit)
-----------------------------------------------------------------------------*/
void OS_EVT_CLR(OS_EVT *evt, T_EVENT eventBit)
{
    OS_TCB *pTcb = ___pCurTcb;   
    
    OS_CS_ENTER();
    evt->flag &= ~eventBit;
    OS_CS_EXIT();

#if (FEATURE_OS_ENA_PRIORITY==1)
    /* do not context switching for single stack task */
    if (evt->mask && evt->flag && pTcb->stackSize)
    {
        /* find waiting high priority task */
        OS_TCB *pTcbHdr = pOsTcbListHead;
        while (pTcbHdr != pTcb)
        {
            if (pTcbHdr->waitObj == evt)
            {
                OS_TASK_YIELD (pTcb);
                return;
            }
            pTcbHdr = pTcbHdr->next;
        }        
    }    
#endif    
}
 
/*-----------------------------------------------------------------------------
    T_EVENT OS_EVT_WAIT(OS_EVT *evt, T_EVENT compareMask)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
T_EVENT OS_EVT_WAIT (OS_EVT *evt, T_EVENT compareMask)
{
    OS_TCB *pTcb = ___pCurTcb;
    evt->mask = compareMask;
    pTcb->status = TS_EVENT;
    pTcb->waitObj = (void*)evt;
    OS_TASK_YIELD (pTcb);
    evt->mask = 0;    
    return evt->outMask;
}

/*-----------------------------------------------------------------------------
    T_EVENT OS_EVT_WAIT_TIME(OS_EVT *evt, T_EVENT cmpMask, T_TIME timeout, T_EVENT outMask)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
T_EVENT OS_EVT_WAIT_TIME (OS_EVT *evt, T_EVENT cmpMask, T_TIME timeout)
{
    OS_TCB *pTcb = ___pCurTcb;
    pTcb->preTime = (T_TIME)OS_TIME_GET();
    evt->mask = cmpMask;
    pTcb->status = TS_EVENT_DELAY;
    pTcb->waitObj = (void*)evt;
    pTcb->waitTime = (T_TIME)timeout;
    OS_TASK_YIELD (pTcb);
    evt->mask = 0;    
    return evt->outMask;
}
#endif /* #if (FEATURE_OS_EVENT==1) */

#if (FEATURE_OS_SEMAPHORE==1)
/*-----------------------------------------------------------------------------
    void OS_SEM_INIT(OS_SEM *sema, UINT32 maxCount, UINT8 initCount)
-----------------------------------------------------------------------------*/
void OS_SEM_INIT (OS_SEM *sema, UINT32 maxCount, UINT8 initCount)
{
    OS_CS_ENTER ();
    sema->maxCount = (maxCount);
    sema->count = (initCount);
    OS_CS_EXIT ();
}

/*-----------------------------------------------------------------------------
    void OS_SEM_GET(OS_SEM *sema)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
void OS_SEM_GET (OS_SEM *sema)
{
    OS_CS_ENTER ();
    if (sema->count)
    {
        sema->count--;
        OS_CS_EXIT();
    }
    else
    {
        OS_TCB *pTcb = ___pCurTcb;
        OS_CS_EXIT();
        pTcb->status = TS_SEMA;
        pTcb->waitObj = (void*)sema;
        OS_TASK_YIELD (pTcb);
    }
}

/*-----------------------------------------------------------------------------
    void OS_SEM_REL_IN_ISR(OS_SEM *sema)
-----------------------------------------------------------------------------*/
void OS_SEM_REL_IN_ISR(OS_SEM *sema)
{
    DASSERT (sema->count, sema->count < sema->maxCount);
    sema->count++;
}

/*-----------------------------------------------------------------------------
    void OS_SEM_REL(OS_SEM *sema)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
void OS_SEM_REL(OS_SEM *sema)
{
    OS_CS_ENTER ();
    DASSERT (sema->count, sema->count < sema->maxCount);
    sema->count++;
    OS_CS_EXIT ();
    OS_TASK_YIELD (___pCurTcb);
}

int OS_SEM_GET_WAIT (OS_SEM *sem, T_TIME timeOut)
{
    OS_TCB *pTcb = ___pCurTcb;
    OS_CS_ENTER ();
    if (sem->count)
    {
        sem->count--;
        OS_CS_EXIT();
        return ERR_OK;
    }
    else
    {
        OS_CS_EXIT();
        pTcb->preTime = OS_TIME_GET();
        pTcb->status = TS_SEMA_DELAY;
        pTcb->waitObj = (void*)sem;
        pTcb->waitTime = timeOut;
        OS_TASK_YIELD (pTcb);
        return (pTcb->waitTime) ? ERR_OK : ERR_TIMEOUT;
    }
}
#endif /* #if (FEATURE_OS_SEMAPHORE==1) */

#if (FEATURE_OS_MUTEX==1)
/*-----------------------------------------------------------------------------
    void OS_MUT_INIT(OS_MUT *mut)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
void OS_MUT_INIT(OS_MUT *mut)
{
    mut->pOwner = 0;
    mut->flag = 0;
}

/*-----------------------------------------------------------------------------
    void OS_MUT_GET (OS_MUT *mut)
        Must not be called in ISR
-----------------------------------------------------------------------------*/
void OS_MUT_GET (OS_MUT *mut)
{
    OS_TCB *pTcb = ___pCurTcb;
    if ((mut->pOwner == pTcb) || !mut->flag)
    {
        mut->pOwner = pTcb;
        mut->flag++;
    }
    else
    {
        pTcb->status = TS_MUTX;
        pTcb->waitObj = (void*)mut;
        OS_TASK_YIELD (pTcb);
    }
}

/*-----------------------------------------------------------------------------
    void OS_MUT_REL (OS_MUT *mut)
        Must not be called in ISR
-----------------------------------------------------------------------------*/        
void OS_MUT_REL (OS_MUT *mut)
{
    OS_TCB *pTcb = ___pCurTcb;
    DASSERT (mut->pOwner, mut->pOwner == pTcb);
    DASSERT (mut->flag, mut->flag);
    mut->flag--;
    if (mut->flag == 0) mut->pOwner = 0;
    OS_TASK_YIELD (pTcb);
}

int OS_MUT_GET_WAIT (OS_MUT *mut, T_TIME timeOut)
{
    OS_TCB *pTcb = ___pCurTcb;
    if ((mut->pOwner == pTcb) || !mut->flag)
    {
        mut->pOwner = pTcb;
        mut->flag++;
		return ERR_OK;
    }
    else
    {
        pTcb->preTime = OS_TIME_GET();
        pTcb->status = TS_MUTX_DELAY;
        pTcb->waitObj = (void*)mut;
        pTcb->waitTime = timeOut;
        OS_TASK_YIELD (pTcb);
        return (pTcb->waitTime) ? ERR_OK : ERR_TIMEOUT;
    }
}
#endif /* #if (FEATURE_OS_MUTEX==1) */
