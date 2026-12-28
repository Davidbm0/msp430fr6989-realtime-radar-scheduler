/*
 * adc.c
 *
 *  ADC12_B pe MSP430FR6989:
 *   - Joystick HW-504 alimentat la 3.3 V:
 *       VRx -> P8.4 (A7), VRy -> P8.5 (A6), referinta AVCC (ADC12VRSEL_0)
 *   - Senzor intern de temperatura:
 *       ADC12TCMAP in ADC12CTL3, canal A30 (ADC12INCH_30), referinta interna 2.5 V
 *       (ADC12VRSEL_1), puncte de calibrare TLV din datasheet MSP430FR6989
 *       (SLAS789D, Table 6-44, pag. 131):
 *         0x1A14 = tag ADC12B calibration (0x11),
 *         0x1A22 = 2.5V@30C, 0x1A24 = 2.5V@85C.
 */

#include <msp430.h>
#include "adc.h"

/* Adrese fixe TLV din datasheet MSP430FR6989 (SLAS789D, Table 6-44, pag. 131):
 *   0x1A14 = ADC12B calibration tag (valoare 0x11)
 *   0x1A22/0x1A23 = ADC 2.5-V reference, Temperature sensor 30C
 *   0x1A24/0x1A25 = ADC 2.5-V reference, Temperature sensor 85C  */
#define TLV_ADC12_TAG_ADDR   0x1A14u
#define TLV_ADC12_25T30_ADDR 0x1A22u
#define TLV_ADC12_25T85_ADDR 0x1A24u

/* Valori tipice de rezerva pt. Vref = 2.5 V (Table 5-32: 700 mV + 2.5 mV/C) */
static uint16_t tempCal30 = 1269u;
static uint16_t tempCal85 = 1495u;

static void citesteTLV_calibrare(void)
{
    uint8_t tag = *(volatile uint8_t *)TLV_ADC12_TAG_ADDR;

    if (tag == 0x11u)
    {
        uint16_t c30 = *(volatile uint16_t *)TLV_ADC12_25T30_ADDR;
        uint16_t c85 = *(volatile uint16_t *)TLV_ADC12_25T85_ADDR;

        if (c85 > c30 && c30 > 0u)
        {
            tempCal30 = c30;
            tempCal85 = c85;
        }
    }
}

static uint16_t citireAdcCanal(uint16_t mctlVal)
{
    /* Pe ADC12_B, ADC12MCTL0 poate fi modificat DOAR cand ADC12ENC == 0 */
    ADC12CTL0 &= ~ADC12ENC;
    ADC12MCTL0 = mctlVal;
    ADC12IFGR0 &= ~ADC12IFG0;

    ADC12CTL0 |= ADC12ENC | ADC12SC;
    while ((ADC12IFGR0 & ADC12IFG0) == 0u)
    {
    }

    ADC12CTL0 &= ~ADC12ENC;
    return ADC12MEM0;
}

void initAdc(void)
{
    /* P8.4 (A7 = VRx) si P8.5 (A6 = VRy) ca intrari analogice */
    P8SEL0 |= (BIT4 | BIT5);
    P8SEL1 |= (BIT4 | BIT5);

    citesteTLV_calibrare();

    /* Referinta interna shared 2.5 V pornita (REFTCOFF = 0 -> senzor temp activ) */
    while (REFCTL0 & REFGENBUSY)
    {
    }
    REFCTL0 = REFVSEL_2 | REFON;
    while ((REFCTL0 & REFGENRDY) == 0u)
    {
    }

    /* Configurare ADC12_B:
     * - ADC12SHT0_8 = 256 cicluri ADC12OSC (~5 MHz) -> ~51 us (> 30 us minim pt. temp)
     * - ADC12SHP = Pulse Sample Mode (obligatoriu ca sa foloseasca SHT0)
     * - ADC12SSEL_0 = ADC12OSC (MODOSC ~5 MHz)
     * - ADC12TCMAP in ADC12CTL3 = mapeaza senzorul intern de temp pe canalul A30
     */
    ADC12CTL0 = ADC12SHT0_8 | ADC12ON;
    ADC12CTL1 = ADC12SHP | ADC12SSEL_0 | ADC12CONSEQ_0;
    ADC12CTL2 = ADC12RES_2;
    ADC12CTL3 = ADC12TCMAP;
}

uint16_t citireJoyX(void)
{
    /* AVCC (3.3 V) ca referinta, canal A7 = P8.4 */
    return citireAdcCanal(ADC12VRSEL_0 | ADC12INCH_7);
}

uint16_t citireJoyY(void)
{
    /* AVCC (3.3 V) ca referinta, canal A6 = P8.5 */
    return citireAdcCanal(ADC12VRSEL_0 | ADC12INCH_6);
}

int16_t citireTemperaturaX10(void)
{
    uint16_t raw;
    int32_t t10;

    /* VREF 2.5 V intern, canal A30 (senzor intern mapat cu ADC12TCMAP) */
    raw = citireAdcCanal(ADC12VRSEL_1 | ADC12INCH_30);

    /* Interpolare liniara intre 30.0 C (300) si 85.0 C (850) */
    t10 = 300L + ((int32_t)raw - (int32_t)tempCal30) * 550L
               / (int32_t)(tempCal85 - tempCal30);

    return (int16_t)t10;
}
