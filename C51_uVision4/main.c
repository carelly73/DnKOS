#include "dnkos.h"

xdata OS_TCB tcb1, tcb2, tcb3;
xdata UINT32 sysTimer = 0;

void timer0_isr(void) interrupt 1
{
	sysTimer++;	
}

void task1 (void)
{	
	VAR int i = 0;

    OS_TASK_BEGIN ();

 	while (1)
	{
		i++;
	 	OS_DELAY(10);
	}

    OS_TASK_END ();
}
void task2 (void)
{	
 	VAR int i = 0;

    OS_TASK_BEGIN ();

 	while (1)
	{
		i++;
	 	OS_DELAY(10);
	}

    OS_TASK_END ();

}
void task3 (void)
{	
 	VAR int i = 0;

    OS_TASK_BEGIN ();

 	while (1)
	{
		i++;
	 	OS_DELAY(10);
	}

    OS_TASK_END ();
}

void main( void )
{	             
    /* TODO: init timer interrupt */
    /* TODO: interrupt enable */
    OS_INIT ();
	OS_TASK_INIT (&tcb1, task1, "task1", 1);
	OS_TASK_INIT (&tcb2, task2, "task2", 2);
	OS_TASK_INIT (&tcb3, task3, "task3", 3);
	OS_TASK_SCHEDULE();	
}

