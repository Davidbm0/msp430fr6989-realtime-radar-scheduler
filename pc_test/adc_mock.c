/*
 * adc_mock.c - mock pentru ADC (HW-504 + temp interna) si HC-SR04 in simularea PC.
 */
#include <msp430.h>
#include <stdint.h>
#include "adc.h"
#include "hcsr04.h"

static uint16_t stepSensor = 0u;
static uint16_t stepJoy = 0u;

/* Scenariu de distanta: se apropie un obstacol (80 -> 15 cm), apoi se indeparteaza */
static const uint16_t distScenariu[] = {
    85, 82, 70, 68, 55, 42, 35, 28, 22, 18, 15, 16, 25, 38, 60, 95, 140, 180
};

void initAdc(void) {}
void initHcsr04(void) {}

uint16_t hcsr04MasoaraCm(void)
{
    uint16_t d = distScenariu[stepSensor % (sizeof(distScenariu) / sizeof(distScenariu[0]))];
    ++stepSensor;
    /* Simuleaza durata reala a pulsului ECHO: ~58 us/cm + 500 us overhead */
    TA1R = (uint16_t)(TA1R + 500u + d * 58u);
    return d;
}

int16_t citireTemperaturaX10(void)
{
    TA1R = (uint16_t)(TA1R + 65u);   /* ~65 us conversie ADC12_B cu SHT0_8 */
    return (int16_t)(240 + (int16_t)(stepSensor % 5u) * 3);   /* 24.0 .. 25.2 C */
}

uint16_t citireJoyX(void)
{
    ++stepJoy;
    TA1R = (uint16_t)(TA1R + 60u);
    /* La pasul 10 simulam impingere dreapta (+5 cm la prag) */
    if (stepJoy == 10u) return 3800u;
    return 2048u;
}

uint16_t citireJoyY(void)
{
    TA1R = (uint16_t)(TA1R + 60u);
    /* La pasii 15, 25, 35 simulam impingere sus pentru a testa toate modurile LCD */
    if (stepJoy == 15u || stepJoy == 25u || stepJoy == 35u) return 3800u;
    return 2048u;
}
