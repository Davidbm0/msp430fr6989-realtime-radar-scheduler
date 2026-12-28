/*
 * timer.c
 *
 *  Port al timer_msp432.c din laborator pe MSP430FR6989:
 *   - TA0: ACLK (32768 Hz) / 8 = 4096 Hz; CCR0 = 819 -> minor cycle = 200 ms (5 Hz)
 *   - TA1: SMCLK (4 MHz) / 4 = 1 MHz -> 1 tick = 1 us, rulare libera (0..0xFFFF)
 */

#include "timer.h"

void initTimer(void)
{
    /* TA0: tick scheduler (minor cycle = 200 ms) */
    TA0CTL = TASSEL__ACLK | ID__8 | MC__STOP | TACLR;   /* ACLK / 8 = 4096 Hz */
    TA0CCTL0 = CCIE;                                     /* Activare intrerupere CCR0 */

    /* TA1: cronometru liber 1 us/tick pentru timerCount() si HC-SR04
       (ID__4 = impartire la 4 -> 4 MHz / 4 = 1 MHz; CCR0 = 0xFFFF obligatoriu in MC__UP) */
    TA1CTL = MC__STOP | TACLR;
    TA1CCR0 = 0xFFFFu;
    TA1CTL = TASSEL__SMCLK | ID__4 | MC__UP;
}

void startTimer(void)
{
    TA0CCR0 = 819u;         /* minor cycle = 200 ms (819 / 4096 Hz ~= 0.2 s) */
    TA0CTL |= MC__UP;       /* Up mode: numara 0..TA0CCR0 */
}
