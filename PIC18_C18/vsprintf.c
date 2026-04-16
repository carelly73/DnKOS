
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include "..\dnkos\dnkos.h"

#define TASK_MASK       0xFFFF
#define BUFF_SIZE       80
#define SER_BUFF_SIZE   512


#define ZEROPAD 1       // Pad with zero
#define SIGN 2          // Unsigned/signed long
#define PLUS 4          // Show plus
#define SPACE 8         // Space if plus
#define LEFT 16         // Left justified
#define SPECIAL 32      // 0x
#define LARGE 64        // Use 'ABCDEF' instead of 'abcdef'

#define is_digit(c) ((c) >= (char)'0' && (c) <= (char)'9')

static const char digits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
static const char upper_digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

char   printfBuff[BUFF_SIZE];
char   serBuff[SER_BUFF_SIZE];
UINT16 serWr = 0, serRd = 0;


char strnlen(const char *s, size_t count)
{
	const char *sc;

	for (sc = s; *sc != (char)'\0' && count--; ++sc) ;
	return sc - s;
}

static char skip_atoi (const char **s)
{
	char i = 0;

	while (is_digit(**s))
		i = i * 10 + *((*s)++) - '0';
	return i;
}

static char *number (char *str, long num, char base, char size, char precision, char type)
{
	char c, sign, tmp[16];
	const char* dig = digits;
	int i;

	if (type & LARGE) dig = upper_digits;
	if (type & LEFT) type &= ~ZEROPAD;
	if (base < 2U || base > 36U) return 0;

	c = (type & ZEROPAD) ? '0' : ' ';
	sign = 0;
    
	if (type & SIGN) 
    {
		if (num < 0) 
        {
			sign = '-';
			num = -num;
			size--;
		} 
        else if (type & PLUS) 
        {
			sign = '+';
			size--;
		} 
        else if (type & SPACE) 
        {
			sign = ' ';
			size--;
		}
	}

	if (type & SPECIAL) 
    {
		if (base == 16U)
			size -= 2;
		else if (base == 8U)
			size--;
	}

	i = 0;

	if (num == 0)
	{
		tmp[i++] = '0';
	}
	else
    {
		while (num != 0) 
        {
			tmp[i++] = dig[((unsigned long)num) % (unsigned)base];
			num = ((unsigned long)num) / (unsigned)base;
		}
	}

	if (i > precision) precision = i;
	size -= precision;
	if (!(type & (ZEROPAD | LEFT)))
		while (size-- > 0)
			*str++ = ' ';

	if (sign) *str++ = sign;

	if (type & SPECIAL) 
    {
		if (base == 8U)
		{
			*str++ = '0';
		}
		else if (base == 16U) 
        {
			*str++ = '0';
			*str++ = digits[33];
		}
	}

	if (!(type & LEFT))
		while (size-- > 0)
			*str++ = c;
	while (i < precision--)
		*str++ = '0';
	while (i-- > 0)
		*str++ = tmp[i];
	while (size-- > 0)
		*str++ = ' ';

	return str;
}

int _vsprintf(char *buf, const char* fmt, va_list args)
{
	unsigned long num; 
	char    len;    
    char    i;
    char    base; 
    char    *str, *s;
	char    flags; 
	char    field_width; 
	char    precision, qualifier;

	for (str = buf; *fmt; fmt++) 
    {
		if (*fmt != (char)'%') 
        {
			*str++ = *fmt;
			continue;
		}

		flags = 0;
 repeat:
		fmt++; 
        
		switch (*fmt) 
        {
		case '-': flags |= LEFT; goto repeat;
		case '+': flags |= PLUS; goto repeat;
		case ' ': flags |= SPACE; goto repeat;
		case '#': flags |= SPECIAL; goto repeat; 
        case '0': flags |= ZEROPAD; goto repeat;
		}

		field_width = -1;
        
		if (is_digit(*fmt))
		{
			field_width = skip_atoi (&fmt);
		}
		else if (*fmt == (char)'*') 
        {
			fmt++;
			field_width = va_arg (args, int);
            
			if (field_width < 0) 
            {
				field_width = -field_width;
				flags |= LEFT;
			}
		}

		precision = -1;
        
		if (*fmt == (char)'.') 
        {
			++fmt;
			if (is_digit(*fmt))
			{
				precision = skip_atoi(&fmt);
			}
			else if (*fmt == (char)'*') 
            {
				++fmt;
				precision = va_arg(args, int);
			}
			if (precision < 0) precision = 0;
		}

		qualifier = -1;
        
		if (*fmt == (char)'h' || *fmt == (char)'l' || *fmt == (char)'L') 
        {
			qualifier = *fmt;
			fmt++;
		}

		base = 10;

		switch (*fmt) 
        {
		case 'c':
			if (!(flags & LEFT)) while (--field_width > 0) *str++ = ' '; *str++ = (unsigned char)va_arg(args, int); while (--field_width > 0) *str++ = ' '; continue;

		case 's':
			s = va_arg(args, char *);
			if (!s) s = (char*)"<NULL>";
			len = strnlen(s, precision);
			if (!(flags & LEFT)) while (len < field_width--) *str++ = ' '; for (i = 0; i < len; ++i) *str++ = *s++; while (len < field_width--) *str++ = ' '; continue;

		case 'X':
			flags |= LARGE;

		case 'x':
			base = 16;
			break;

		case 'd':
			flags |= SIGN;

		case 'u':
			break;

		default:
			if (*fmt != (char)'%') *str++ = '%';
			if (*fmt)
				*str++ = *fmt;
			else
				--fmt;
			continue;
		}

		if (qualifier == (char)'l')
		{
			num = va_arg(args, unsigned long);
		}
		else if (qualifier == (char)'h') 
        {
			if (flags & SIGN)
			{
				num = va_arg (args, short); 
			}
			else
			{
				num = va_arg (args, unsigned short); 
			}
		}
        else if (flags & SIGN)
        {
			num = va_arg (args, char);
        }
		else
		{
			num = va_arg (args, unsigned char);
		}

		str = number (str, num, base, field_width, precision, flags);
	}

	*str = '\0';
	return str - buf;
}

int _sprintf(char *buf, const char* fmt, ...)
{
	va_list args; int n;

	va_start(args, fmt);
	n = _vsprintf(buf, fmt, args);
	va_end(args);

	return n;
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
        while (serRd != serWr && TXSTA1bits.TRMT)
        {
		    TXREG = serBuff[serRd];		    
            serRd = (serRd + 1) & (SER_BUFF_SIZE-1);
        }
        OS_SS_DELAY (US2TIMER(100));
    }
}

void DPRINT (const char* format, ...)
{
    va_list     vArgs;    
    int         sz;

    va_start (vArgs, format);
    sz = _vsprintf (printfBuff, format, vArgs); 
    va_end (vArgs);

    serOut (printfBuff, sz); 
}

void DPRINTX(int task, int x, int y, const char* format, ...)
{    
    va_list     vArgs;
    int         sz;

    if (!(TASK_MASK & task)) return;

    sz = _sprintf (printfBuff, "\x1B[%d;%dH", y, x);
    va_start (vArgs, format);
    sz += _vsprintf (&printfBuff[sz], format, vArgs); 
    va_end (vArgs);
    
    serOut (printfBuff, sz);
}


