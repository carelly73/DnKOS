#include <stdio.h>
#include <stdlib.h>
#include "..\dnkos\DnKOS.h"
#include "vsprintf.h"

_FOSCSEL(FNOSC_PRIPLL & IESO_ON);  
_FOSC(FCKSM_CSECME & IOL1WAY_OFF & OSCIOFNC_OFF  & POSCMD_HS);
_FWDT(FWDTEN_OFF); 
_FICD(ICS_PGD3 & JTAGEN_ON);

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
#define DEFAULT_STK_SZ  (256)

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

void hwTimer1Init ( void )
{
    T3CONbits.TON = 0;      /* Stop any 16-bit Timer3 operation */
    T2CONbits.TON = 0;      /* Stop any 16/32-bit Timer3 operation */
    T2CONbits.T32 = 1;      /* Enable 32-bit Timer mode */
    T2CONbits.TCS = 0;      /* Select internal instruction cycle clock  */
    T2CONbits.TGATE = 0;    /* Disable Gated Timer mode */
    T2CONbits.TCKPS = 3;    /* Select 1:256 Prescaler */
    TMR3 = 0x00;            /* Clear 32-bit Timer (msw) */
    TMR2 = 0x00;            /* Clear 32-bit Timer (lsw) */
    IPC2bits.T3IP = 0x01;   /* Set Timer3 Interrupt Priority Level */
    IFS2bits.IC3IF = 0;     /* Clear Timer3 Interrupt Flag */
    IEC0bits.T3IE = 0;      /* Enable Timer3 interrupt */
    T2CONbits.TON = 1;      /* Start 32-bit Time */
}

void hwOscInit (void)
{
	/*
	    if 70MIPS ->140MHz, M = 70
	    if 60MIPS ->120MHz, M = 60
	*/
	
	PLLFBD=62;              /* M=40@80Mhz , M=60@120Mhz , M=70@140Mhz,  64@128MHz */
    
	CLKDIVbits.PLLPOST=0;   /* N1=2 */
	CLKDIVbits.PLLPRE=0;    /* N2=2 */
	OSCTUN=0;               /* Tune FRC oscillator, if FRC is used */

	/* Disable Watch Dog Timer */
	RCONbits.SWDTEN=0;

	/* Clock Switch to incorporate PLL */
	__builtin_write_OSCCONH(0x03);      /* Initiate Clock Switch to FRC with PLL (NOSC=0b001) */
	__builtin_write_OSCCONL(0x01);      /* Start clock switching */
	while (OSCCONbits.COSC != 0b011);   /* Wait for Clock switch to occur */

	/* Wait for PLL to lock */
	while(OSCCONbits.LOCK!=1);
}

void hwPeripheralInit (void)
{
	/* Serial1 Configuration */
	TRISFbits.TRISF3    = 0;	    /* RF3 output - U1TX pin */
	TRISFbits.TRISF2    = 1;	    /* RF2 input - U1RX pin */
	RPINR18bits.U1RXR   = 98;       /* RF2 pin - RP98 assigned to U1RX function */
	RPOR8bits.RP99R     = 1;        /* RP99 -> U1TX */
	U1MODEbits.STSEL    = 0; 
	U1MODEbits.PDSEL    = 0; 
	U1MODEbits.ABAUD    = 0; 
	U1MODEbits.BRGH     = 1; 
	U1BRG = ((SYSTEM_CLOCK/460800UL)/4UL)-1UL;
	U1STAbits.UTXISEL0  = 0; 
	U1STAbits.UTXISEL1  = 0;
	IFS0bits.U1TXIF     = 0;
	IEC0bits.U1TXIE     = 0;
	IFS0bits.U1RXIF     = 0;
	IEC0bits.U1RXIE     = 1;
	U1MODEbits.UARTEN   = 1; 	
	U1STAbits.UTXEN     = 1; 	
    
	/* I/O Mapping */
	ANSELE 				= 0;	    /* set digital mode */
	TRISE				= 0;	    /* Set output mode */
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
    OS_MSG  msg;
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

        x = (UINT32)rand ()*20UL/32768UL+59UL;
        y = (UINT32)rand ()*15UL/32768UL+10UL;
        c = (char)((UINT32)rand ()*(UINT32)('z'-' ')/32768UL) + ' ';
        DPRINTX (_CT_, x, y, "%c", c);
        
        OS_DELAY (US2TIMER(300));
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
    hwOscInit ();
    hwTimer1Init ();    
    hwPeripheralInit ();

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
    
    DPRINTX (TASK_ALL, 50, 2, "-------------------");
    DPRINTX (TASK_ALL, 50, 3, "   [ D n K O S ]");
    DPRINTX (TASK_ALL, 50, 4, "-------------------");
    DPRINTX (TASK_ALL, 50, 5, "http://blog.naver.com/ascbbs");

    OS_TASK_SCHEDULE ();
    
    return 0;
}
