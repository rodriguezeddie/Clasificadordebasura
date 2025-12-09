#include "uart_console.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "fsl_lpuart.h"

void uart_console_init(void)
{
    lpuart_config_t cfg;
    LPUART_GetDefaultConfig(&cfg);
    cfg.baudRate_Bps = UART_CONSOLE_BAUD;
    cfg.enableTx     = true;
    cfg.enableRx     = true;

    (void)LPUART_Init(UART_CONSOLE_BASE, &cfg, UART_CONSOLE_SRC_CLK_HZ);
    /* Modo bloqueante: sin IRQ */
}

int uart_console_getchar(void)
{
    uint8_t c;
    LPUART_ReadBlocking(UART_CONSOLE_BASE, &c, 1u);
    return (int)c;
}

void uart_console_putchar(char c)
{
    LPUART_WriteBlocking(UART_CONSOLE_BASE, (const uint8_t *)&c, 1u);
}

int uart_console_printf(const char *fmt, ...)
{
    char buf[256];
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (n < 0) return n;
    size_t len = (size_t)n;
    if (len > sizeof(buf)) len = sizeof(buf);
    LPUART_WriteBlocking(UART_CONSOLE_BASE, (const uint8_t *)buf, len);
    return (int)len;
}
