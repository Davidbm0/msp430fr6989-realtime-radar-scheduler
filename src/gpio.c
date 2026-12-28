/*
 * gpio.c
 *
 *  Port al gpio.c din laborator (Cod_Lab_2026) pe MSP-EXP430FR6989.
 *  LED1 rosu = P1.0, LED2 verde = P9.7, butoane S1 = P1.4, S2 = P4.1.
 */

#include "gpio.h"

void gpioInit(void)
{
    /* LED1 rosu = P1.0 */
    P1DIR  |= BIT0;
    P1SEL0 &= ~BIT0;
    P1SEL1 &= ~BIT0;
    P1OUT  &= ~BIT0;

    /* LED2 verde = P9.7 */
    P9DIR  |= BIT7;
    P9SEL0 &= ~BIT7;
    P9SEL1 &= ~BIT7;
    P9OUT  &= ~BIT7;

    /* Buton S1 = P1.4 (pull-up intern, activ pe 0) */
    P1DIR  &= ~BIT4;
    P1SEL0 &= ~BIT4;
    P1SEL1 &= ~BIT4;
    P1REN  |= BIT4;
    P1OUT  |= BIT4;

    /* Buton S2 = P4.1 (pull-up intern, activ pe 0) */
    P4DIR  &= ~BIT1;
    P4SEL0 &= ~BIT1;
    P4SEL1 &= ~BIT1;
    P4REN  |= BIT1;
    P4OUT  |= BIT1;
}

void gpioSet_LedRed(void)
{
    P1OUT |= BIT0;
}

void gpioSet_LedGreen(void)
{
    P9OUT |= BIT7;
}

void gpioReset_LedRed(void)
{
    P1OUT &= ~BIT0;
}

void gpioReset_LedGreen(void)
{
    P9OUT &= ~BIT7;
}

int butonS1Apasat(void)
{
    return (P1IN & BIT4) ? 0 : 1;
}

int butonS2Apasat(void)
{
    return (P4IN & BIT1) ? 0 : 1;
}
