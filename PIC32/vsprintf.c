#include <stdarg.h>
#include "vsprintf.h"
#include "dnkos.h"

#define TASK_MASK       0xFFFF
#define BUFF_SIZE       128
#define SER_BUFF_SIZE   8192

char   printfBuff[BUFF_SIZE];
char   serBuff[SER_BUFF_SIZE];
UINT16 serWr = 0, serRd = 0;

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

void serOutPoll (char *buff, int size)
{
    while (size--)
    {             
        while (BusyUART1 ());
        putcUART1 (*buff++);
    }
}

void taskSer (void)
{
    while (1)
    {
        while (serRd != serWr && !BusyUART1 ())
        {
            putcUART1 (serBuff[serRd]);
            serRd = (serRd + 1) & (SER_BUFF_SIZE-1);
        }
        OS_SS_DELAY (US2TIMER(1000000UL/46080UL));
    }
}

void DPRINT (const char *format, ...)
{
    va_list     vArgs;    
    int         sz;

    va_start (vArgs, format);
    sz = vsprintf (printfBuff, format, vArgs); 
    va_end (vArgs);

    serOutPoll (printfBuff, sz); 
}

void DPRINTX(int task, int x, int y, const char *format, ...)
{    
    va_list     vArgs;
    int         sz;

    if (!(TASK_MASK & task)) return;

    sz = sprintf (printfBuff, "\x1B[%d;%dH", y, x);
    va_start (vArgs, format);
    sz += vsprintf (&printfBuff[sz], format, vArgs); 
    va_end (vArgs);
    
    serOutPoll (printfBuff, sz);
}


