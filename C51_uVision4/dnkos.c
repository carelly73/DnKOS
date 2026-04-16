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

#include "dnkos.h"

#if (FEATURE_OS_ENA_HW_INTERRUPT==1) 
#if (CS_METHOD==2)
idata UINT8 ___cs_count;
#endif
#endif

xdata OS_TCB   osTmrTcb;
xdata OS_TCB   *pOsTcbListHead = 0;
xdata OS_TCB   *pOsTcbListTail = 0;
xdata OS_TMR   *pOsTmrListHead = 0;
xdata UINT8    osTmrActive = 0;
xdata OS_TCB   *___pCurTcb = 0;

#if (FEATURE_OS_PROFILER==1) 
xdata OS_TCB   osProfileTcb;

void OS_PROFILE_TASK (void)
{
    VAR OS_TCB  *pTcb;
    VAR T_TIME  total, per;
	VAR T_TIME  pretime, curtime, diff;

    OS_TASK_BEGIN ();
                    
    while (1)
    {        
		pretime = OS_TIME_GET();
		OS_DELAY (MS2TIMER(1000));
		curtime = OS_TIME_GET();
		diff = curtime - pretime;        
		pretime = curtime;

        pTcb = pOsTcbListHead;
        total = 0;
        
        while (pTcb)
        {                
            per = pTcb->runTime*100UL/diff;
            // printf ("%-11s %4lu\n",  pTcb->pTaskName, per);
            total += pTcb->runTime;
            pTcb->runTime = 0;
            pTcb = pTcb->next;
        }
        per = (diff-total)*100UL/diff;
        //printf ("%-11s %4lu\n", "OS/IDLE", per);
    }
    
    OS_TASK_END();
}
#endif

#if (FEATURE_OS_TIMER==1)
void OS_TMR_TASK (void)
{
     OS_TASK_BEGIN ();
     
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
     
        OS_DELAY (FEATURE_TIMER_UNIT_MS);        
    }    
    
    OS_TASK_END ();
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
        ASSERT (0);
        return;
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
    ASSERT (pTmr);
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

void OS_TASK_INIT (OS_TCB *pTcb, void (*task)(void), const char *pTaskName, UINT8 priority)
{	 
    ASSERT (pTcb);
    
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
}

void OS_TASK_SCHEDULE (void)
{
    OS_TCB *pTcb = pOsTcbListHead;
    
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
                pEvt->flag = 0 ;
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
#endif /* (FEATURE_OS_EVENT==1) */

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
#endif /* (FEATURE_OS_SEMAPHORE==1) */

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
#endif /* (FEATURE_OS_MUTEX==1)  */             

#if (FEATURE_OS_MSGQ==1)
            case TS_MSG_WAIT_NOEMP:
            {
                OS_MSG_Q *pOsMsgQ = (OS_MSG_Q*)pTcb->waitObj;
                if (!OS_MSG_EMPTY (pOsMsgQ))
                {
                    pTcb->status = TS_RUN;
                    goto run;
                }            
                break;
            }            
            case TS_MSG_WAIT_NOFUL:
            {
                OS_MSG_Q *pOsMsgQ = (OS_MSG_Q*)pTcb->waitObj;
                if (!OS_MSG_FULL (pOsMsgQ))
                {
                    pTcb->status = TS_RUN;
                    goto run;
                }            
                break;
            }
#endif /* (FEATURE_OS_MSGQ==1) */
            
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
            VAR T_TIME preTime;
            preTime = OS_TIME_GET ();
#endif      
            pTcb->task ();
            
#if (FEATURE_OS_PROFILER==1)
            pTcb->runTime += OS_TIME_GET() - preTime;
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
#if (FEATURE_OS_PROFILER==1) 
    OS_TASK_INIT (&osProfileTcb, OS_PROFILE_TASK, "profile", TASK_PRIO_PROFILER);
#endif

#if (FEATURE_OS_TIMER==1)
    OS_TASK_INIT (&osTmrTcb, OS_TMR_TASK, "timer", TASK_PRIO_TIMER);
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

#endif /* #if (FEATURE_OS_MSGQ==1) */
