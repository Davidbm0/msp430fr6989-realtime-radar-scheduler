/*
 * adc.h
 *
 *  ADC12_B pe MSP430FR6989:
 *   - HW-504 VRx pe P8.4 (canal A7, referinta AVCC = 3.3 V)
 *   - HW-504 VRy pe P8.5 (canal A6, referinta AVCC = 3.3 V)
 *   - Senzor intern de temperatura (canal A30 + ADC12TCMAP, Vref intern 2.5 V,
 *     calibrare din TLV @ 0x1A22 / 0x1A24).
 */

#ifndef ADC_H_
#define ADC_H_

#include <stdint.h>

void initAdc(void);

uint16_t citireJoyX(void);            /* 0..4095 (centru ~2048) */
uint16_t citireJoyY(void);            /* 0..4095 (centru ~2048) */
int16_t  citireTemperaturaX10(void);  /* temperatura x 10 [0.1 degC], ex. 245 = 24.5 C */

#endif /* ADC_H_ */
