#include <stdio.h>
#include <stdarg.h>
#include "dnkos.h"

#define TASK_MASK   0xFFFF

OS_TCB tcb1, tcb2, tcb3;
UINT32 stk[128], stk2[128];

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
    va_list     vArgs;
    int         sz;
    char        buff[BUFF_SIZE];

    if (!(TASK_MASK & task)) return;

    sz = sprintf (buff, "\x1B[%d;%dH", y, x);
    va_start (vArgs, format);
    sz += vsprintf (&buff[sz], format, vArgs); 
    va_end (vArgs);
    
    printf (buff);
}

void task1 (void)
{
    UINT32 i = 0;
	while (1)
	{
		DPRINT ("task1=%lu %lu\n", i++, OS_TIME_GET());
		OS_DELAY(100);
	}
}

void task2 (void)
{
    UINT32 i = 0;
	while (1)
	{
		DPRINT ("task2=%lu %lu\n", i++, OS_TIME_GET());
		OS_DELAY(50);
	}
}

void task3 (void)
{
    VAR UINT32 i = 0;
    
	while (1)
	{
		DPRINT ("task3=%lu %lu\n", i++, OS_TIME_GET());
		OS_SS_DELAY (1);
	}  
}

int main (void)
{
	OS_INIT ();
	OS_TASK_INIT (&tcb1, task1, "task1", stk, sizeof(stk), 1);
	OS_TASK_INIT (&tcb2, task2, "task2", stk2, sizeof(stk2), 2);	
    OS_SS_TASK_INIT (&tcb3, task3, "task3", 3);    
	OS_TASK_SCHEDULE ();
}

