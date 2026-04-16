
#ifndef __VS_PRINTF_H__
#define __VS_PRINTF_H__

#ifdef __cplusplus       
extern "C"  {
#endif

int _vsprintf(char *buf, const char* fmt, va_list args);
int _sprintf(char *buf, const char* fmt, ...);
void taskSer (void);

#ifdef __cplusplus       
}
#endif

#endif /* __VS_PRINTF_H__ */

