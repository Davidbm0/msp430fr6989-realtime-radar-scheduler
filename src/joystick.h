/*
 * joystick.h
 *
 *  Modul joystick analogic HW-504 alimentat la 3.3 V pe MSP-EXP430FR6989:
 *   - VRx -> P8.4 (ADC12 A7)
 *   - VRy -> P8.5 (ADC12 A6)
 *   - SW  -> P3.0 (GPIO input cu pull-up intern, activ LOW)
 */

#ifndef JOYSTICK_H_
#define JOYSTICK_H_

#include <stdint.h>

#define JOY_LOW_TH   1000u
#define JOY_HIGH_TH  3100u

typedef struct {
    uint16_t vrx;        /* 0..4095, centru ~2048 */
    uint16_t vry;        /* 0..4095, centru ~2048 */
    uint8_t  sw;         /* 1 = apasat, 0 = eliberat */
    char     directie;   /* 'C' centru, 'L' stanga, 'R' dreapta, 'U' sus, 'D' jos */
} tJoystick;

void initJoystick(void);
uint8_t joystickButonApasat(void);
void joystickCiteste(tJoystick *stare);

#endif /* JOYSTICK_H_ */
