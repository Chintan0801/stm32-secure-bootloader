#pragma once

void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);
int  uart_getc_nonblocking(void);   /* returns a byte, or -1 if none waiting */
void uart_flush(void);              /* wait until every byte has been sent */