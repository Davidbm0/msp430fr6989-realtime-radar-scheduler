/*
 * timer.h
 *
 *  Port al timer_msp432.h din laborator pe MSP430FR6989:
 *   - TA0: minor cycle = 1 s fix (ACLK 32768 Hz / 8 = 4096 Hz, CCR0 = 4096)
 *   - TA1: cronometru liber 1 us/tick (SMCLK 4 MHz / 4 = 1 MHz, CCR0 = 0xFFFF)
 *          citit prin timerCount() pentru masurarea timpilor de executie.
 */

#ifndef TIMER_H_
#define TIMER_H_

#include <msp430.h>
#include <stdint.h>

void initTimer(void);
void startTimer(void);

#ifdef PC_SIM_HOST
uint16_t timerCount(void);
#else
static inline uint16_t timerCount(void)
{
    return TA1R;    /* 1 tick = 1 us (SMCLK 4 MHz / 4 = 1 MHz); cicluri MCLK = us * 8 */
}
#endif

#endif /* TIMER_H_ */
