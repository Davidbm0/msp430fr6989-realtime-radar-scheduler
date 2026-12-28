/*
 * uart.h
 *
 *  Backchannel UART pe MSP-EXP430FR6989: eUSCI_A1 (P3.4 = TX, P3.5 = RX)
 *  115200 baud @ SMCLK = 4 MHz (BR=2, UCBRF_2, UCBRSx=0xBB, OS16).
 */

#ifndef UART_H_
#define UART_H_

#include <msp430.h>
#include <stdint.h>

void initUartPorts(void);
void initUartInterface(void);
void initUart(void);

void trimiteSir(const char *s);
void trimiteNumar(int16_t valoare);
void trimiteU16(uint16_t valoare);
void trimiteU32(uint32_t valoare);

#endif /* UART_H_ */
