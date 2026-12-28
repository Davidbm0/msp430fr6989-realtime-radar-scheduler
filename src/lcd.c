/*
 * lcd.c
 *
 *  Driver LCD_C pentru MSP-EXP430FR6989 (FH-1138P, 4-mux).
 *  Maparea segmentelor si a registrelor LCDM este verificata din
 *  doc/MSP430_FR6989/MSP430_FR6989/lp.txt (SLAU627A, Table 4).
 */

#include <msp430.h>
#include "lcd.h"

/* Indicii in LCDMEM (0-based, unde LCDMEM[0] = LCDM1) pentru cele 6 caractere */
static const uint8_t posMap[6] = {
    9,   /* A1: LCDM10, LCDM11 */
    5,   /* A2: LCDM6,  LCDM7  */
    3,   /* A3: LCDM4,  LCDM5  */
    18,  /* A4: LCDM19, LCDM20 */
    14,  /* A5: LCDM15, LCDM16 */
    7    /* A6: LCDM8,  LCDM9  */
};

/* Font 14-segmente pentru cifre '0'..'9': {byte0 (ABCDEFGM), byte1 (HJKPQ0N0)} */
static const uint8_t digitFont[10][2] = {
    {0xFC, 0x28},  /* 0 */
    {0x60, 0x20},  /* 1 */
    {0xDB, 0x00},  /* 2 */
    {0xF3, 0x00},  /* 3 */
    {0x67, 0x00},  /* 4 */
    {0xB7, 0x00},  /* 5 */
    {0xBF, 0x00},  /* 6 */
    {0xE0, 0x00},  /* 7 */
    {0xFF, 0x00},  /* 8 */
    {0xF7, 0x00}   /* 9 */
};

/* Font 14-segmente pentru litere mari 'A'..'Z' (model TI hal_LCD.c) */
static const uint8_t alphaFont[26][2] = {
    {0xEF, 0x00},  /* A */
    {0xF1, 0x50},  /* B */
    {0x9C, 0x00},  /* C */
    {0xF0, 0x50},  /* D */
    {0x9F, 0x00},  /* E */
    {0x8F, 0x00},  /* F */
    {0xBD, 0x00},  /* G */
    {0x6F, 0x00},  /* H */
    {0x90, 0x50},  /* I */
    {0x78, 0x00},  /* J */
    {0x0E, 0x22},  /* K */
    {0x1C, 0x00},  /* L */
    {0x6C, 0xA0},  /* M */
    {0x6C, 0x82},  /* N */
    {0xFC, 0x00},  /* O */
    {0xCF, 0x00},  /* P */
    {0xFC, 0x02},  /* Q */
    {0xCF, 0x02},  /* R */
    {0xB7, 0x00},  /* S */
    {0x80, 0x50},  /* T */
    {0x7C, 0x00},  /* U */
    {0x0C, 0x28},  /* V */
    {0x6C, 0x0A},  /* W */
    {0x00, 0xAA},  /* X */
    {0x00, 0xB0},  /* Y */
    {0x90, 0x28}   /* Z */
};

static void lcdScrieCaracter(char c, uint8_t poz)
{
    uint8_t b0 = 0x00;
    uint8_t b1 = 0x00;
    uint8_t idx;

    if (poz >= 6u)
    {
        return;
    }

    if (c >= '0' && c <= '9')
    {
        b0 = digitFont[c - '0'][0];
        b1 = digitFont[c - '0'][1];
    }
    else if (c >= 'A' && c <= 'Z')
    {
        b0 = alphaFont[c - 'A'][0];
        b1 = alphaFont[c - 'A'][1];
    }
    else if (c >= 'a' && c <= 'z')
    {
        b0 = alphaFont[c - 'a'][0];
        b1 = alphaFont[c - 'a'][1];
    }
    else if (c == '-')
    {
        b0 = 0x03;  /* segmentele G + M */
        b1 = 0x00;
    }

    idx = posMap[poz];
    LCDMEM[idx] = b0;
    /* Pastram bitii de simboluri (bit 0 = DP/RX, bit 2 = NEG/COL/ANT/DEG/TX) */
    LCDMEM[idx + 1u] = (uint8_t)((LCDMEM[idx + 1u] & 0x05u) | (b1 & 0xFAu));
}

void initLcd(void)
{
    LCDCCTL0 &= ~LCDON;

    /* Activam DOAR segmentele legate fizic la LCD (SLAU627A Table 4):
     * S4 (P10.0), S6..S21, S27..S31, S35..S39.
     * Lasam liberi S1 (S1 btn), S2 (S2 btn), S24/S25 (UART), S34 (SW), S40/S41 (HC-SR04).
     */
    LCDCPCTL0 = 0xFFD0;
    LCDCPCTL1 = 0xF83F;
    LCDCPCTL2 = 0x00F8;

    /* ACLK (32768 Hz), 4-mux, prescaler /16, low-power waveform */
    LCDCCTL0 = LCDDIV__1 | LCDPRE__16 | LCD4MUX | LCDLP;

    /* Pompa de sarcina interna la ~2.90 V pentru contrast clar */
    LCDCVCTL = VLCD_6 | VLCDREF_0 | LCDCPEN;
    LCDCCPCTL = LCDCPCLKSYNC;

    LCDCMEMCTL = LCDCLRM;
    LCDCCTL0 |= LCDON;
}

void lcdClear(void)
{
    LCDCMEMCTL = LCDCLRM;
}

void lcdAfiseazaSir(const char *sir)
{
    uint8_t i;

    for (i = 0; i < 6u; ++i)
    {
        if (*sir != '\0')
        {
            lcdScrieCaracter(*sir++, i);
        }
        else
        {
            lcdScrieCaracter(' ', i);
        }
    }
}

void lcdSetPunctZecimal(uint8_t pozitie, uint8_t activ)
{
    uint8_t idx;

    if (pozitie >= 5u)   /* A1..A5 au DP pe bit 0 al celui de-al doilea byte */
    {
        return;
    }

    idx = posMap[pozitie] + 1u;
    if (activ)
    {
        LCDMEM[idx] |= 0x01u;
    }
    else
    {
        LCDMEM[idx] &= (uint8_t)(~0x01u);
    }
}

void lcdSetGrad(uint8_t activ)
{
    /* DEG este bit 2 din LCDM16 (LCDMEM[15], al doilea byte al A5) */
    if (activ)
    {
        LCDMEM[15] |= 0x04u;
    }
    else
    {
        LCDMEM[15] &= (uint8_t)(~0x04u);
    }
}

void lcdSetAlerta(uint8_t activ)
{
    /* Simbolul '!' este bit 0 din LCDM3 (LCDMEM[2], S4 COM0) */
    if (activ)
    {
        LCDMEM[2] |= 0x01u;
    }
    else
    {
        LCDMEM[2] &= (uint8_t)(~0x01u);
    }
}

void lcdSetTx(uint8_t activ)
{
    /* Simbolul 'TX' este bit 2 din LCDM9 (LCDMEM[8], al doilea byte al A6) */
    if (activ)
    {
        LCDMEM[8] |= 0x04u;
    }
    else
    {
        LCDMEM[8] &= (uint8_t)(~0x04u);
    }
}

void lcdSetBargraph(uint8_t nivel)
{
    /* Conturul bateriei:
     * LCDM14 (LCDMEM[13], S27): 0x10=BATT, 0x20=B2, 0x40=B4, 0x80=B6
     * LCDM18 (LCDMEM[17], S35): 0x10=[],   0x20=B1, 0x40=B3, 0x80=B5
     */
    uint8_t m14 = 0x10u;   /* BATT mereu aprins */
    uint8_t m18 = 0x10u;   /* []   mereu aprins */

    if (nivel >= 1u) m18 |= 0x20u;  /* B1 */
    if (nivel >= 2u) m14 |= 0x20u;  /* B2 */
    if (nivel >= 3u) m18 |= 0x40u;  /* B3 */
    if (nivel >= 4u) m14 |= 0x40u;  /* B4 */
    if (nivel >= 5u) m18 |= 0x80u;  /* B5 */
    if (nivel >= 6u) m14 |= 0x80u;  /* B6 */

    LCDMEM[13] = (uint8_t)((LCDMEM[13] & 0x0Fu) | m14);
    LCDMEM[17] = (uint8_t)((LCDMEM[17] & 0x0Fu) | m18);
}
