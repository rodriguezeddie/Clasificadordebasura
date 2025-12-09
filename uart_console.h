#ifndef UART_CONSOLE_H
#define UART_CONSOLE_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include "fsl_lpuart.h"
#include "fsl_clock.h"

#ifndef UART_CONSOLE_BASE
#define UART_CONSOLE_BASE        LPUART0
#endif

#ifndef UART_CONSOLE_BAUD
#define UART_CONSOLE_BAUD        (115200u)
#endif

#ifndef UART_CONSOLE_SRC_CLK_HZ
#define UART_CONSOLE_SRC_CLK_HZ  CLOCK_GetLPFlexCommClkFreq(0u)
#endif

#ifndef UART_CONSOLE_IRQn
#define UART_CONSOLE_IRQn        LP_FLEXCOMM0_IRQn
#endif

#ifdef __cplusplus
extern "C" {
#endif

void uart_console_init(void);
int  uart_console_getchar(void);     // bloqueante
void uart_console_putchar(char c);   // bloqueante
int  uart_console_printf(const char *fmt, ...);

#ifdef __cplusplus
}
#endif
#endif /* UART_CONSOLE_H */
