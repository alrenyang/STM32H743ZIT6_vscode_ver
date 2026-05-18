/*
 * ax_uart1.h
 *
 *  Created on: Sep 26, 2025
 *      Author: alex
 */

#ifndef INC_AX_UART1_H_
#define INC_AX_UART1_H_

#include "main.h"


void uart1_putc(char ch);
void uart1_puts(char *str);
char uart1_i2h(uint8_t dat8);
char uart1_i2d(uint8_t dat8);
void uart1_puts_8h(char *str, uint8_t dat8);
void uart1_puts_16h(char *str, uint16_t dat16);
void uart1_puts_8d(char *str, uint8_t dat8);
void uart1_puts_16d(char *str, uint16_t dat16);
void uart1_putsn(char *str);
void uart1_puts_8hn(char *str, uint8_t dat8);
void uart1_puts_8dn(char *str, uint8_t dat8);
void uart1_puts_16hn(char *str, uint16_t dat16);
void uart1_puts_16dn(char *str, uint16_t dat16);



#endif /* INC_AX_UART2_H_ */
