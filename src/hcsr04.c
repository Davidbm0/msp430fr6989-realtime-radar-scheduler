/*
 * hcsr04.c
 *
 *  Driver HC-SR04 (TRIG = P2.6, ECHO = P2.7 prin divizor rezistiv).
 *  Foloseste timerCount() (TA1R @ 1 MHz = 1 us/tick) fara a reseta TA1.
 */

#include <msp430.h>
#include "hcsr04.h"
#include "timer.h"

#define TRIG_BIT  BIT6   /* P2.6 */
#define ECHO_BIT  BIT7   /* P2.7 */

#define ECHO_WAIT_HIGH_TIMEOUT_US   3000u
#define ECHO_PULSE_TIMEOUT_US       18000u

void initHcsr04(void)
{
    /* P2.6 = TRIG (output, LOW) */
    P2SEL0 &= ~TRIG_BIT;
    P2SEL1 &= ~TRIG_BIT;
    P2DIR  |= TRIG_BIT;
    P2OUT  &= ~TRIG_BIT;

    /* P2.7 = ECHO (input simplu, fara pull intern pentru a nu altera divizorul extern) */
    P2SEL0 &= ~ECHO_BIT;
    P2SEL1 &= ~ECHO_BIT;
    P2DIR  &= ~ECHO_BIT;
    P2REN  &= ~ECHO_BIT;
}

void hcsr04Trigger(void)
{
    uint16_t t0;

    /* Linia TRIG in 0 pentru minim 2 us */
    P2OUT &= ~TRIG_BIT;
    t0 = timerCount();
    while ((uint16_t)(timerCount() - t0) < 3u)
    {
    }

    /* Puls TRIG de 12 us (> 10 us minim din datasheet HC-SR04) */
    P2OUT |= TRIG_BIT;
    t0 = timerCount();
    while ((uint16_t)(timerCount() - t0) < 12u)
    {
    }
    P2OUT &= ~TRIG_BIT;
}

uint16_t hcsr04CitesteECHO(void)
{
    uint16_t t0;
    uint16_t tStart;
    uint16_t durataUs;
    uint16_t distCm;

    /* 1. Asteptam frontul crescator pe ECHO (cu timeout 3 ms) */
    t0 = timerCount();
    while ((P2IN & ECHO_BIT) == 0u)
    {
        if ((uint16_t)(timerCount() - t0) >= ECHO_WAIT_HIGH_TIMEOUT_US)
        {
            return HCSR04_FARA_ECOU;
        }
    }

    /* 2. Masuram durata nivelului HIGH pe ECHO (cu timeout 18 ms ~= 310 cm) */
    tStart = timerCount();
    while ((P2IN & ECHO_BIT) != 0u)
    {
        if ((uint16_t)(timerCount() - tStart) >= ECHO_PULSE_TIMEOUT_US)
        {
            return HCSR04_FARA_ECOU;
        }
    }

    durataUs = (uint16_t)(timerCount() - tStart);

    /* Distanta [cm] = durata [us] / 58 (cu rotunjire) */
    distCm = (uint16_t)((durataUs + 29u) / 58u);

    if (distCm < HCSR04_DIST_MIN_CM || distCm > HCSR04_DIST_MAX_CM)
    {
        return HCSR04_FARA_ECOU;
    }

    return distCm;
}

uint16_t hcsr04MasoaraCm(void)
{
    hcsr04Trigger();
    return hcsr04CitesteECHO();
}
