/*
 * hcsr04.h
 *
 *  Driver pentru senzorul ultrasonic HC-SR04 pe MSP-EXP430FR6989:
 *    - TRIG -> P2.6 (iesire digitala 3.3 V)
 *    - ECHO -> P2.7 (intrare digitala 3.3 V, OBLIGATORIU prin divizor rezistiv 5V->3.3V!)
 *
 *  Foloseste timerCount() (TA1R, 1 tick = 1 us) fara resetare, cu timeout-uri de siguranta.
 */

#ifndef HCSR04_H_
#define HCSR04_H_

#include <stdint.h>

#define HCSR04_DIST_MIN_CM   2u
#define HCSR04_DIST_MAX_CM   300u
#define HCSR04_FARA_ECOU     0xFFFFu

void initHcsr04(void);
void hcsr04Trigger(void);
uint16_t hcsr04CitesteECHO(void);
uint16_t hcsr04MasoaraCm(void);

#endif /* HCSR04_H_ */
