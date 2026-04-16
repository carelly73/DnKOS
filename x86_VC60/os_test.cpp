// os_test.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include "..\dnkos\dnkos.h"
#include "stdio.h"
#include "stdlib.h"

#define TASK(a)         (1<<((a)-1))
#define TASK_ALL        0xFFFF
//#define TASK_MASK       0
//#define TASK_MASK       (TASK(10))
//#define TASK_MASK       (TASK(1)|TASK(4))
//#define TASK_MASK       (TASK(1)|TASK(2)|TASK(3))
//#define TASK_MASK       (TASK(5)|TASK(6)|TASK(8)|TASK(7))
//#define TASK_MASK       (TASK(5)|TASK(6)|TASK(8)|TASK(7)|TASK(4))
//#define TASK_MASK       (TASK(1)|TASK(2)|TASK(3)|TASK(4)|TASK(5)|TASK(6))
#define TASK_MASK       TASK_ALL

#define EVENT_MASK_1    (1<<0)
#define EVENT_MASK_2    (1<<1)  
#define EVENT_MASK_3    (1<<2)  
#define EVENT_MASK_4    (1<<3)  
#define EVENT_MASK_5    (1<<4)  
#define EVENT_MASK_6    (1<<5)  
#define EVENT_MASK_7    (1<<6)  
#define EVENT_MASK_8    (1<<7)  
#define EVENT_MASK_TMR1 (1<<8)

#define MSG1_Q_SIZE     16
#define DEFAULT_STK_SZ  (4096)

#ifdef __cplusplus       
extern "C"  {
#endif

OS_TCB tcb1, tcb2, tcb3, tcb4, tcb5, tcb6, tcb7, tcb8, tcb9, tcb10, tcb11;
OS_EVT evt1;
OS_SEM sema;
OS_MUT mut;
OS_TMR tmr1;
OS_MSG msg1[MSG1_Q_SIZE];
OS_MSG_Q msgQ1;
UINT32 stkTask1[DEFAULT_STK_SZ/4];
UINT32 stkTask2[DEFAULT_STK_SZ/4];
UINT32 stkTask3[DEFAULT_STK_SZ/4];
UINT32 stkTask4[DEFAULT_STK_SZ/4];
UINT32 stkTask5[DEFAULT_STK_SZ/4];
UINT32 stkTask6[DEFAULT_STK_SZ/4];
UINT32 stkTask7[DEFAULT_STK_SZ/4];
UINT32 stkTask8[DEFAULT_STK_SZ/4];
UINT32 stkTask10[DEFAULT_STK_SZ/4];

UINT32 GetPrecisionTime10us(void)
{
    LARGE_INTEGER lpFrequency;
    LARGE_INTEGER lpPerformanceCount;
    QueryPerformanceFrequency(&lpFrequency);
    QueryPerformanceCounter(&lpPerformanceCount);
    return (UINT32)(lpPerformanceCount.QuadPart * 100000 / lpFrequency.QuadPart);
}


void DPRINT (const char *format, ...)
{
    #define BUFF_SIZE  256
    
    va_list     vArgs;
    char        buff[BUFF_SIZE];

    va_start (vArgs, format);
    vsprintf (buff, format, vArgs); 
    va_end (vArgs);

    printf (buff);
}

void DPRINTX(int task, int x, int y, const char *format, ...)
{
    #define BUFF_SIZE  256
    
    va_list     vArgs;
    char        buff[BUFF_SIZE];

    if (!(TASK_MASK & task)) return;
    
    va_start (vArgs, format);
    vsprintf (buff, format, vArgs); 
    va_end (vArgs);

    COORD pos = { x, y };
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos);

    printf (buff);
}

void timer1Cb (void)
{
    static int count = 0;
    DPRINTX (TASK_ALL, 0,10, "timer1 expired %d", count++);
    OS_EVT_SET (&evt1, EVENT_MASK_TMR1);
}

#undef _CT_
#define _CT_ TASK(1)

void task1 (void)
{
    OS_MSG msg;
    T_EVENT outMask;

    msg._code = 0;
    
    while (1)
    {
        #define WAIT_EVT_MASK   (EVENT_MASK_1|EVENT_MASK_2|EVENT_MASK_3|EVENT_MASK_4|EVENT_MASK_TMR1)
        
        outMask = OS_EVT_WAIT_TIME (&evt1, WAIT_EVT_MASK, MS2TIMER(1000));
        
        if (outMask == ERR_TIMEOUT)
        {
            DPRINTX (_CT_, 0, 0, "task1, timeout  ");
            continue;
        }
        if (outMask & EVENT_MASK_TMR1)
        {
            DPRINTX (_CT_, 0, 0, "task1, timer 1  ");
            DPRINTX (_CT_, 20, 0, "send msg = %d  ", msg._code++);
            OS_MSG_SEND (&msgQ1, &msg);
        }        
        if (outMask & EVENT_MASK_1)
        {   
            DPRINTX (_CT_, 0, 0, "task1, event 1  ");
            DPRINTX (_CT_, 20, 0, "sema wait    ");            
            OS_SEM_GET (&sema);
            DPRINTX (_CT_, 20, 0, "sema obtained  "); 
            OS_DELAY (MS2TIMER(100));
            DPRINTX (_CT_, 20, 0, "sema released  ");
            OS_SEM_REL (&sema);
        }
        if (outMask & EVENT_MASK_2)
        {
            DPRINTX (_CT_, 0, 0, "task1, event 2  ");
        }
        if (outMask & EVENT_MASK_3)
        {
            DPRINTX (_CT_, 0, 0, "task1, event 3  ");
        }
        if (outMask & EVENT_MASK_4)
        {
            DPRINTX (_CT_, 0, 0, "task1, event 4  ");
        }        
    }    
}

#undef _CT_
#define _CT_ TASK(2)

void task2 (void)
{
    int count = 0;
    
    while (1)
    {
        OS_DELAY (MS2TIMER(300));
        OS_EVT_SET (&evt1, (1<<count));
        count = (count + 1) % 4;
        DPRINTX (_CT_, 0, 1, "task2, event set %lu ", OS_TIME_GET ());
    }    
}

#undef _CT_
#define _CT_ TASK(3)

void task3 (void)
{
    int     i;
    OS_MSG  msg;
    
    while (1)
    {
        i = 0;

        DPRINTX (_CT_, 0, 2, "task3, wait for msg %lu ", OS_TIME_GET());
        
        do
        {
            OS_MSG_RCV (&msgQ1, &msg);
            DPRINTX (_CT_, 0, 12+i++, "task3, rcved msg %d   ", msg._code);
        }        
        while (!OS_MSG_EMPTY (&msgQ1));

        DPRINTX (_CT_, 0, 12+i,  "----------------------", msg._code);
            
        OS_DELAY (MS2TIMER(100));
    }
}

#undef _CT_
#define _CT_ TASK(4)

void task4 (void)
{
    while (1)
    {
        DPRINTX (_CT_, 0, 3, "task4, sema wait    ");
        OS_SEM_GET (&sema);
        DPRINTX (_CT_, 0, 3, "task4, sema obtained");

        OS_DELAY (MS2TIMER(300));
        
        OS_SEM_REL (&sema);     
        DPRINTX (_CT_, 0, 3, "task4, sema released ");        

        OS_DELAY (MS2TIMER(300));
    }
}

#undef _CT_
#define _CT_ TASK(5)

void task5 (void)
{
    int i;
    
    while (1)
    {
        for (i = 0; i < 5; i++)
        {
            DPRINTX (_CT_, 0, 4, "task5, mutex wait ");
            OS_MUT_GET (&mut);
            DPRINTX (_CT_, 0, 4, "task5, mutex cnt %d", i);
            DPRINTX (_CT_, i+20, 4, "%d", i);
            OS_DELAY (MS2TIMER(200));
        }
        
        OS_DELAY (MS2TIMER(500));

        for (i = 4; i >= 0; i--)
        {
            DPRINTX (_CT_, 0, 4, "task5, mutex cnt %d", i);
            DPRINTX (_CT_, i+20, 4, " ");
            OS_MUT_REL (&mut);            
            OS_DELAY (MS2TIMER(200));
        }        
    }
}

#undef _CT_
#define _CT_ TASK(6)

void task6 (void)
{
    while (1)
    {
        DPRINTX (_CT_, 0, 5, "task6, mutex wait    ");
        OS_MUT_GET (&mut);
        DPRINTX (_CT_, 0, 5, "task6, mutex obtained");


        DPRINTX (_CT_, 20, 8, "-----");
        OS_TMR_STOP (&tmr1);
        
        OS_DELAY (MS2TIMER(1000));

        DPRINTX (_CT_, 20, 8, "*****");
        OS_TMR_START (&tmr1, 10, NULL);
        
        DPRINTX (_CT_, 0, 5, "task6, mutex released");
        OS_MUT_REL (&mut);        
    }
}

#undef _CT_
#define _CT_ TASK(7)

void task7 (void)
{
    while (1)
    {        
        DPRINTX (_CT_, 0, 6, "task7,  resume task1 %lu", OS_TIME_GET());
        OS_TASK_RESUME (&tcb1);        
        OS_DELAY (MS2TIMER(200));

        OS_TASK_SUSPEND (&tcb1);
        DPRINTX (_CT_, 0, 6, "task7, suspend task1 %lu", OS_TIME_GET());
        OS_DELAY (MS2TIMER(200));        
    }
}

#undef _CT_
#define _CT_ TASK(8)

void task8 (void)
{
    int pos = 20, dir=1;

    while (1)
    {        
        DPRINTX (_CT_, 0, 7, "task8  %lu", OS_TIME_GET());
        DPRINTX (_CT_, pos, 7, "   ");
        if (dir) {pos++; if (pos == 77) dir=!dir;}
        else { pos--; if (pos == 20) dir=!dir;}
        DPRINTX (_CT_, pos, 7, "###");
        OS_DELAY (MS2TIMER(10));
    }
}

#undef _CT_
#define _CT_ TASK(9)

void task9 (void)
{           
    DPRINTX (_CT_, 59,9, "task9");

    while (1)
    {
        int x, y;
        char c;

        x = rand ()*20/32768+59;
        y = rand ()*15/32768+10;
        c = rand ()*('z'-' ')/32768+' ';        
        DPRINTX (_CT_, x, y, "%c", c);

        OS_SS_DELAY (US2TIMER(100));
    }
}

#undef _CT_
#define _CT_ TASK(10)

void task10_sub_depth_2 (void)
{
    int i;
    
    for (i = 0; i < 10; i++)
    {
        DPRINTX (_CT_, 7, 8, "sub2 %d    ", i);        
        OS_DELAY (MS2TIMER(300));    
    }
}

void task10_sub_depth_1 (void)
{
    DPRINTX (_CT_, 7, 8, "sub1 begin");    
    OS_DELAY (MS2TIMER(500));
    task10_sub_depth_2 ();
    DPRINTX (_CT_, 7, 8, "sub1 end  ");
    OS_DELAY (MS2TIMER(500));
}

void task10 (void)
{       
    DPRINTX (_CT_, 0, 8, "task10");

    while (1)
    {
        DPRINTX (_CT_, 7, 8, "sub call ");        
        OS_DELAY (MS2TIMER(500));
        task10_sub_depth_1 ();
        DPRINTX (_CT_, 7, 8, "sub exit ");
        OS_DELAY (MS2TIMER(500));
    }
}

#undef _CT_
#define _CT_ TASK(11)

void task11 (void)
{
    VAR UINT32 time = 0;
    
    DPRINTX (_CT_, 0, 9, "task11 10us unit count up=");

    while (1)
    {
        time++;
        DPRINTX (_CT_, 26, 9, "%d", time);
        OS_SS_DELAY (US2TIMER(10));
    }
}

int main(int argc, char* argv[])
{   
    OS_INIT ();
    
    OS_SEM_INIT (&sema, 1, 1);
    OS_MUT_INIT (&mut);
    OS_MSG_INIT (&msgQ1, msg1, MSG1_Q_SIZE);
    OS_TMR_INIT (&tmr1, 0, timer1Cb);
    OS_TMR_START (&tmr1, 10, NULL);

    OS_TASK_INIT (&tcb1, task1, "task1", stkTask1, sizeof(stkTask1), 1);
    OS_TASK_INIT (&tcb2, task2, "task2", stkTask2, sizeof(stkTask2), 2);
    OS_TASK_INIT (&tcb3, task3, "task3", stkTask3, sizeof(stkTask3), 3);
    OS_TASK_INIT (&tcb4, task4, "task4", stkTask4, sizeof(stkTask4), 4);
    OS_TASK_INIT (&tcb5, task5, "task5", stkTask5, sizeof(stkTask5), 5);
    OS_TASK_INIT (&tcb6, task6, "task6", stkTask6, sizeof(stkTask6), 6);
    OS_TASK_INIT (&tcb7, task7, "task7", stkTask7, sizeof(stkTask7), 7);
    OS_TASK_INIT (&tcb8, task8, "task8", stkTask8, sizeof(stkTask8), 8);    
    OS_TASK_INIT (&tcb10, task10, "task10", stkTask10, sizeof(stkTask10), 9);    
    
    OS_SS_TASK_INIT (&tcb9,  task9, "task9",   129);        
    OS_SS_TASK_INIT (&tcb11, task11, "task11", 130);

    DPRINTX (TASK_ALL, 50, 2, "---------------------------");
    DPRINTX (TASK_ALL, 50, 3, "   [ D n K O S for x86 ]  ");
    DPRINTX (TASK_ALL, 50, 4, "---------------------------");
    DPRINTX (TASK_ALL, 50, 5, "http://blog.naver.com/ascbbs");

    OS_TASK_SCHEDULE ();

    return 0;
}

#ifdef __cplusplus       
}
#endif
