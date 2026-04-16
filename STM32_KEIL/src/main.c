#include "dnkos.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#define TASK(a)         (1<<((a)-1))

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
#define DEFAULT_STK_SZ  (512)

OS_TCB tcb1, tcb2, tcb3, tcb4, tcb5, tcb6, tcb7, tcb8, tcb9, tcb10, tcb11, tcbSer;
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
UINT32 stkTask9[DEFAULT_STK_SZ/4];
UINT32 stkTask10[DEFAULT_STK_SZ/4];
UINT32 stkTask11[DEFAULT_STK_SZ/4];

#define BUFF_SIZE       128
#define SER_BUFF_SIZE   8192

//char   printfBuff[BUFF_SIZE];
char   serBuff[SER_BUFF_SIZE];
UINT16 serWr = 0, serRd = 0;

void hwClockInit (void)
{  
	/* SYSCLK, HCLK, PCLK2 and PCLK1 configuration -----------------------------*/   
	/* RCC system reset(for debug purpose) */
	RCC_DeInit();

	/* Enable HSE */
	RCC_HSEConfig(RCC_HSE_ON);

	if (RCC_WaitForHSEStartUp() == SUCCESS)
	{
		/* Enable Prefetch Buffer */
		FLASH_PrefetchBufferCmd(FLASH_PrefetchBuffer_Enable);

		/* Flash 2 wait state */
		//FLASH_SetLatency(FLASH_Latency_2);
		FLASH_SetLatency(FLASH_Latency_1);

		/* HCLK = SYSCLK */
		RCC_HCLKConfig(RCC_SYSCLK_Div1); 

		/* PCLK2 = HCLK */
		RCC_PCLK2Config(RCC_HCLK_Div1); 

		/* PCLK1 = HCLK/2 */
		RCC_PCLK1Config(RCC_HCLK_Div2);

		/* PLLCLK = 8MHz * 9 = 72 MHz */
		RCC_PLLConfig(RCC_PLLSource_HSE_Div1, RCC_PLLMul_9);

		/* Enable PLL */ 
		RCC_PLLCmd(ENABLE);

		/* Wait till PLL is ready */
		while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);

		/* Select PLL as system clock source */
		RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);

		/* Wait till PLL is used as system clock source */
		while(RCC_GetSYSCLKSource() != 0x08);
		
	}
    else
	{ 
        /* If HSE fails to start-up, the application will have wrong clock configuration.
		   User can add here some code to deal with this error */    

		/* Go to infinite loop */
		while (1);
	}
  
	/* enable the PWR clock */
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);

	/* Enable GPIOA, GPIOB, GPIOC, GPIOD, GPIOE and AFIO clocks */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB |RCC_APB2Periph_GPIOC | RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE | RCC_APB2Periph_AFIO, ENABLE);

	/* USART1 Periph clock enable */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);

	/* TIM1 Periph clock enable */
	// RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);

	/* TIM2 clock enable */
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);	
}

void hwInterruptInit (void)
{
	/* Set the Vector Table base location at 0x20000000 */ 
	//NVIC_SetVectorTable(NVIC_VectTab_RAM, 0x0); 
    /* VECT_TAB_FLASH  */
	/* Set the Vector Table base location at 0x08000000 */ 
	NVIC_SetVectorTable(NVIC_VectTab_FLASH, 0x0);   

	/* 2 bit for pre-emption priority, 2 bits for subpriority */
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
}

void hwUartInit (void)
{
	GPIO_InitTypeDef    GPIO_InitStructure;
	USART_InitTypeDef   USART_InitStructure;

	/* Configure the GPIO ports( USART1 Transmit and Receive Lines) */
	/* Configure the USART1_Tx as Alternate function Push-Pull */
	GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_Init (GPIOA, &GPIO_InitStructure);
	  
	/* Configure the USART1_Rx as input floating */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;   
	GPIO_Init (GPIOA, &GPIO_InitStructure);

	/* Configure the USART1 */
	USART_InitStructure.USART_BaudRate = 460800;//115200;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init (USART1, &USART_InitStructure);

	//USART_ITConfig (USART1, USART_IT_RXNE, ENABLE);

	/* Enable the USART1 */
	USART_Cmd (USART1, ENABLE);	
}

void hwTimerInit (void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;

    RCC_APB1PeriphClockCmd (RCC_APB1Periph_TIM2, ENABLE);

    TIM_TimeBaseStructure.TIM_Prescaler = 7199;       /* 100us resolution @ 72MHz */
    TIM_TimeBaseStructure.TIM_Period = 0xFFFF;  
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit (TIM2, &TIM_TimeBaseStructure);
    TIM_ClearFlag (TIM2, TIM_FLAG_Update);    
    TIM_Cmd (TIM2, ENABLE);
}

void hwSysTickInit (void)
{
	RCC_ClocksTypeDef  RCC_Clocks;  

	/* Configure HCLK clock as SysTick clock source */
	SysTick_CLKSourceConfig (SysTick_CLKSource_HCLK_Div8);

	RCC_GetClocksFreq (&RCC_Clocks);

	SysTick->CTRL  |= SysTick_CTRL_ENABLE_Msk;
    SysTick->LOAD = 0xFFFFFF; 
}

void uartPuts (char *str)
{
    while (*str)
    {
        while (USART_GetFlagStatus (USART1, USART_FLAG_TC) == RESET);
    	USART_SendData (USART1, *str++);
    }
}

void serOut (char *buff, int size)
{
    UINT16 next;
    do
    {
        next = (serWr + 1) & (SER_BUFF_SIZE-1);
        if (next == serRd)
        {
            break;
        }
        serBuff[serWr] = *buff++;
        serWr = next;
    }
    while (--size);
}

void taskSer (void)
{
    while (1)
    {
        while (serRd != serWr && USART_GetFlagStatus (USART1, USART_FLAG_TC) == SET)
        {
		    USART_SendData (USART1, serBuff[serRd]);
            serRd = (serRd + 1) & (SER_BUFF_SIZE-1);
        }
        OS_SS_DELAY (US2TIMER((1000000UL/46080UL)/2));
    }
}


void DPRINT (const char *format, ...)
{
    va_list     vArgs;    
    int         sz;
    char        printfBuff[128];

    va_start (vArgs, format);
    sz = vsprintf (printfBuff, format, vArgs); 
    va_end (vArgs);

    serOut (printfBuff, sz); 
}

void DPRINTX(int task, int x, int y, const char *format, ...)
{    
    va_list     vArgs;
    int         sz;
    char        printfBuff[128];
    
    sz = sprintf (printfBuff, "\x1B[%d;%dH", y, x);
    va_start (vArgs, format);
    sz += vsprintf (&printfBuff[sz], format, vArgs); 
    va_end (vArgs);
    
    serOut (printfBuff, sz);
}

void timer1Cb (void)
{
    static UINT32 count = 0;
    DPRINTX (TASK_ALL, 0,10, "timer1 expired %lu", count++);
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
        
        OS_EVT_WAIT_TIME (&evt1, WAIT_EVT_MASK, MS2TIMER(1000));
        outMask = evt1.outMask;
        
        if (outMask == ERR_TIMEOUT)
        {
            DPRINTX (_CT_, 0, 0, "task1, timeout  ");
            continue;
        }
        if (outMask & EVENT_MASK_TMR1)
        {
            DPRINTX (_CT_, 0, 0, "task1, timer 1  ");
            DPRINTX (_CT_, 20, 0, "send msg = %lu  ", msg._code++);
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
            DPRINTX (_CT_, 0, 12+i++, "task3, rcved msg %lu   ", msg._code);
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
        UINT32 x, y;
        char c;

        x = (UINT32)(rand ()&0x7FFF)*20UL/32768UL+59UL;
        y = (UINT32)(rand ()&0x7FFF)*15UL/32768UL+10UL;
        c = (char)((UINT32)(rand ()&0x7FFF)*(UINT32)('z'-' ')/32768UL) + ' ';
        DPRINTX (_CT_, x, y, "%c", c);
        
        OS_DELAY (US2TIMER(500));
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
    UINT32 time = 0;
    
    DPRINTX (_CT_, 0, 9, "task11 10ms unit count up=");

    while (1)
    {
        time++;
        DPRINTX (_CT_, 27, 9, "%lu", time);
        OS_DELAY (MS2TIMER(10));
    }
}

int main (void)
{
	hwClockInit ();
    hwInterruptInit ();
    hwUartInit ();
    hwTimerInit ();
    hwSysTickInit ();

    OS_INIT ();
    
    OS_SEM_INIT (&sema, 1, 1);
    OS_MUT_INIT (&mut);
    OS_MSG_INIT (&msgQ1, msg1, MSG1_Q_SIZE);
    OS_TMR_INIT (&tmr1, 0, timer1Cb);
    OS_TMR_START (&tmr1, 10, NULL);
    
    OS_TASK_INIT (&tcb1, task1, "task1", stkTask1, sizeof(stkTask1), 2);
    OS_TASK_INIT (&tcb2, task2, "task2", stkTask2, sizeof(stkTask2), 3);
    OS_TASK_INIT (&tcb3, task3, "task3", stkTask3, sizeof(stkTask3), 4);
    OS_TASK_INIT (&tcb4, task4, "task4", stkTask4, sizeof(stkTask4), 5);
    OS_TASK_INIT (&tcb5, task5, "task5", stkTask5, sizeof(stkTask5), 6);
    OS_TASK_INIT (&tcb6, task6, "task6", stkTask6, sizeof(stkTask6), 7);
    OS_TASK_INIT (&tcb7, task7, "task7", stkTask7, sizeof(stkTask7), 8);
    OS_TASK_INIT (&tcb8, task8, "task8", stkTask8, sizeof(stkTask8), 9);
    OS_TASK_INIT (&tcb9, task9, "task9", stkTask9, sizeof(stkTask9), 10);  
    OS_TASK_INIT (&tcb10, task10, "task10", stkTask10, sizeof(stkTask10), 11);
    OS_TASK_INIT (&tcb11, task11, "task11", stkTask11, sizeof(stkTask11), 12);

    OS_SS_TASK_INIT (&tcbSer, taskSer, "serial", 13);

    DPRINTX (TASK_ALL, 50, 2, "--------------------------");
    DPRINTX (TASK_ALL, 50, 3, "   [ D n K O S for STM32 %d ]");
    DPRINTX (TASK_ALL, 50, 4, "--------------------------");
    DPRINTX (TASK_ALL, 50, 5, "http://blog.naver.com/ascbbs");

    OS_TASK_SCHEDULE ();
    
    return 0;
}



