/*
 * uart.c
 *
 *  Backchannel UART eUSCI_A1 pe P3.4 (TX) si P3.5 (RX).
 *  SMCLK = 4 MHz, 115200 baud (exact parametrii din doc/MSP430_FR6989/Uart/uartInterface.c).
 */

#include "uart.h"

void initUartPorts(void)
{
    P3SEL1 &= ~(BIT4 | BIT5);
    P3SEL0 |= (BIT4 | BIT5);
}

void initUartInterface(void)
{
    UCA1CTLW0 |= UCSWRST;               /* UART in stare de RESET */
    UCA1CTLW0 |= UCSSEL__SMCLK;         /* BRCLK <- SMCLK (4 MHz) */

    /* SMCLK = 4 000 000 Hz, Baud = 115200:
     * N = 4000000 / 115200 = 34.7222
     * OS16 = 1, UCBRx = 2, UCBRFx = 2, UCBRSx = 0xBB
     */
    UCA1BR0 = 0x02;
    UCA1BR1 = 0x00;
    UCA1MCTLW = 0xBB00 | UCOS16 | UCBRF_2;
    UCA1IFG &= ~UCRXIFG;

    UCA1CTLW0 &= ~UCSWRST;              /* Activare UART */
}

void initUart(void)
{
    initUartPorts();
    initUartInterface();
}

void trimiteSir(const char *s)
{
    while (*s)
    {
        while ((UCA1IFG & UCTXIFG) == 0u)
        {
            /* asteapta buffer TX liber */
        }
        UCA1TXBUF = (uint8_t)(*s++);
    }
}

void trimiteU32(uint32_t valoare)
{
    char buf[11];
    uint8_t i = 0u;

    do
    {
        buf[i++] = (char)('0' + (valoare % 10u));
        valoare /= 10u;
    } while (valoare != 0u);

    while (i > 0u)
    {
        while ((UCA1IFG & UCTXIFG) == 0u)
        {
        }
        UCA1TXBUF = (uint8_t)buf[--i];
    }
}

void trimiteU16(uint16_t valoare)
{
    trimiteU32((uint32_t)valoare);
}

void trimiteNumar(int16_t valoare)
{
    uint32_t u;

    if (valoare < 0)
    {
        while ((UCA1IFG & UCTXIFG) == 0u)
        {
        }
        UCA1TXBUF = '-';
        u = (uint32_t)(-(int32_t)valoare);
    }
    else
    {
        u = (uint32_t)valoare;
    }

    trimiteU32(u);
}
