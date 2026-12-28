/*
 * gpio.h
 *
 *  Port al gpio.h din laborator (Cod_Lab_2026) pe MSP-EXP430FR6989:
 *   - LED1 rosu  = P1.0
 *   - LED2 verde = P9.7
 *   - Butoane onboard (pull-up intern, activ pe 0): S1 = P1.4, S2 = P4.1
 */

#ifndef GPIO_H_
#define GPIO_H_

#include <msp430.h>

void gpioInit(void);

void gpioSet_LedRed(void);
void gpioSet_LedGreen(void);

void gpioReset_LedRed(void);
void gpioReset_LedGreen(void);

int butonS1Apasat(void);    /* 1 daca S1 (P1.4) e apasat */
int butonS2Apasat(void);    /* 1 daca S2 (P4.1) e apasat */

#endif /* GPIO_H_ */
