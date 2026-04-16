#include <stdio.h>
#include <stdlib.h>
#include "..\dnkos\DnKOS.h"
#include "vsprintf.h"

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
#define DEFAULT_STK_SZ  (128)

OS_TCB tcb1, tcb2, tcbSer;
UINT32 stkTask1[128];
UINT32 stkTask2[128];
UINT32 sysTimer32 = 0;

#pragma interrupt InterruptHandlerHigh
void InterruptHandlerHigh (void)
{
    if (INTCONbits.TMR0IF)
    {                         
        INTCONbits.TMR0IF = 0;
        sysTimer32++;
    }
}

#pragma code InterruptVectorHigh = 0x08
void InterruptVectorHigh (void)
{
  _asm
    goto InterruptHandlerHigh
  _endasm
}

#pragma code

void hwTimer1Init ( void )
{
    INTCON = 0x20;      /*disable global and enable TMR0 interrupt*/ 
    INTCON2 = 0x84;     /*TMR0 high priority */
    RCONbits.IPEN = 1;  /*enable priority levels */
    TMR0H = 0;          /*clear timer */
    TMR0L = 0;          /*clear timer */
    T0CON = 0x80;       /*set up timer0 - prescaler 1:256 */
}

void hwOscInit (void)
{
    /* 4x PLL Enable */
    OSCTUNEbits.PLLEN = 1U;
}

void hwUartBaud (UINT32 brate)
{
    UINT16 SPBRG_VAL;
    UINT16 val;

    /* to minimize baudrate error  */
    SPBRG_VAL = SYSTEM_CLOCK * 10UL / brate  / 4UL;
    val = SPBRG_VAL - SPBRG_VAL / 10UL * 10UL;
    SPBRG_VAL /= 10UL;
    
    if (val > 5UL)
    {
        SPBRG_VAL++;
    }
    
    SPBRG_VAL--;

    RCSTAbits.SPEN      = 0;
    TXSTAbits.BRGH      = 1;	
    TXSTAbits.SYNC      = 0;    	
    BAUDCON1bits.BRG16  = 1; 
    SPBRGH1             = (UINT8)(SPBRG_VAL >> 8);
	SPBRG               = SPBRG_VAL;
	RCSTAbits.SPEN      = 1;
}

void hwPeripheralInit (void)
{        
    /* all PORTA are digital mode */
    ADCON0bits.ADON = 0;
    
    /* all portA set to be digital mode */
    ANCON0 = 0;
    ANCON1 = 0;    
    
    /* Initialising TX/RX port pins */
	TRISCbits.TRISC6 = 0;		
	TRISCbits.TRISC7 = 1;

    /* Setting priority, high */
	IPR1bits.TXIP = 1;
	IPR1bits.RCIP = 1;

    hwUartBaud (460800UL);    

    /* Enabling Transmitter or Receiver */
	TXSTAbits.TXEN = 1;
	RCSTAbits.CREN = 1;

    /* Enable the TX and RX. Interrupt */
	PIE1bits.TXIE = 0;
	PIE1bits.RCIE = 0;    
}

void task1 (void)
{
    UINT32 time = 0;
    
    DPRINT ("task1 100ms unit count up=\n");

    while (1)
    {
        time++;
        DPRINT ("task1=%lu\n", time);
        OS_DELAY (MS2TIMER(100));
    }
}

void task2 (void)
{
    UINT32 time = 0;
    
    DPRINT ("task2 200ms unit count up=\n");

    while (1)
    {
        time++;
        DPRINT ("taks2=%lu, %lu\n", time, OS_TIME_GET());
        OS_DELAY (MS2TIMER(200));
    }
}

void main (void)
{
    OS_INT_DIS ();
    hwOscInit ();    
    hwPeripheralInit ();
    hwTimer1Init ();
    OS_INT_ENA ();

    OS_INIT ();

    OS_SS_TASK_INIT (&tcbSer, taskSer, "serial", 1);
    OS_TASK_INIT (&tcb1, task1, "task1", stkTask1, sizeof(stkTask1), 2);
    OS_TASK_INIT (&tcb2, task2, "task2", stkTask2, sizeof(stkTask2), 3);

    OS_TASK_SCHEDULE ();    
}

