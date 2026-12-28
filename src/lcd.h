/*
 * lcd.h
 *
 *  Driver pentru LCD-ul integrat FH-1138P de pe MSP-EXP430FR6989 (LCD_C, 4-mux).
 *  6 caractere alfanumerice + bargraph 6 nivele (baterie) + simboluri !, DEG, TX.
 *
 *  Masti exacte LCDCPCTL0..2 din SLAU627A Table 4, ca sa NU blocheze:
 *  - butoanele S1 (P1.4/S1) si S2 (P4.1/S2)
 *  - UART backchannel (P3.4/S25, P3.5/S24)
 *  - joystick SW (P3.0/S34)
 *  - HC-SR04 (P2.6/S41, P2.7/S40)
 */

#ifndef LCD_H_
#define LCD_H_

#include <stdint.h>

void initLcd(void);
void lcdClear(void);

/* Afiseaza un sir de pana la 6 caractere (pozitiile 0..5, stanga -> dreapta) */
void lcdAfiseazaSir(const char *sir);

/* Simboluri speciale */
void lcdSetPunctZecimal(uint8_t pozitie, uint8_t activ); /* pozitie 0..4 */
void lcdSetGrad(uint8_t activ);                          /* simbolul ° (DEG) */
void lcdSetAlerta(uint8_t activ);                        /* simbolul ! */
void lcdSetTx(uint8_t activ);                            /* simbolul TX */
void lcdSetBargraph(uint8_t nivel);                      /* 0..6 bare (B1..B6) */

#endif /* LCD_H_ */
