/*
 * task.c
 *
 *  Cele 6 taskuri ale sistemului radar de parcare pe MSP-EXP430FR6989,
 *  scrise exact pe modelul state machine din laborator (Cod_Lab_2026):
 *   - task1_sensor  (T=1s, D=0): HC-SR04 + mediana + temperatura interna (3 stadii)
 *   - task2_input   (T=1s, D=0): joystick HW-504 (VRx, VRy, SW) + S1/S2  (1 stadiu)
 *   - task3_process (T=1s, D=1): filtrare temp, praguri distanta, LED-uri (1 stadiu)
 *   - task4_lcd     (T=1s, D=1): afisare LCD FH-1138P + bargraph + simboluri
 *   - task5_report  (T=2s, D=2): raport CSV complet pe UART (115200 baud)
 *   - task6_diag    (T=5s, D=5): diagnostic WCET/cicluri/overrun din masurare[]
 */

#include <stdint.h>
#include "task.h"
#include "gpio.h"
#include "adc.h"
#include "hcsr04.h"
#include "joystick.h"
#include "lcd.h"
#include "uart.h"

/* Moduri de afisare pe LCD (comutate cu VRy sus/jos sau butonul S1) */
typedef enum {
    MOD_DIST = 0,   /* Distanta curenta in cm + directie joystick, ex: " 42 CM" / "R 42CM" */
    MOD_PRAG = 1,   /* Pragul de alarma in cm, ex: "P 30CM" */
    MOD_TEMP = 2,   /* Temperatura interna FR6989, ex: "  24.5°C" */
    MOD_COUNT = 3
} modAfisare_t;

#define PRAG_DEFAULT_CM   30u
#define PRAG_MIN_CM       10u
#define PRAG_MAX_CM       150u
#define PRAG_PAS_CM       5u

/* Date partajate intre taskuri */
static uint16_t  distRawCm = HCSR04_FARA_ECOU;
static uint16_t  distantaCm = HCSR04_FARA_ECOU;
static int16_t   temperaturaX10 = 250;
static int16_t   tempMedieX10 = 250;

static tJoystick joy = {2048u, 2048u, 0u, 'C'};
static uint16_t  pragCm = PRAG_DEFAULT_CM;
static uint8_t   nivelProx = 0u;
static uint8_t   alarmaActiva = 0u;
static uint8_t   modAfisare = (uint8_t)MOD_DIST;
static uint8_t   txIndicator = 0u;

/* Helper: mediana din N <= 5 esantioane (elimina varfurile false ale HC-SR04) */
static uint16_t medianaUint16(const uint16_t *buf, uint8_t n)
{
    uint16_t tmp[5];
    uint8_t i, j;
    uint16_t key;

    for (i = 0u; i < n; ++i)
    {
        tmp[i] = buf[i];
    }

    for (i = 1u; i < n; ++i)
    {
        key = tmp[i];
        j = i;
        while (j > 0u && tmp[j - 1u] > key)
        {
            tmp[j] = tmp[j - 1u];
            --j;
        }
        tmp[j] = key;
    }

    return tmp[n / 2u];
}

/* Helper: scrie un numar 0..999 aliniat la dreapta in 3 caractere */
static void format3Cifre(char *dst, uint16_t val)
{
    if (val > 999u)
    {
        val = 999u;
    }
    dst[0] = (val >= 100u) ? (char)('0' + (val / 100u) % 10u) : ' ';
    dst[1] = (val >= 10u)  ? (char)('0' + (val / 10u) % 10u)  : ' ';
    dst[2] = (char)('0' + (val % 10u));
}

/* ============================================================================
 * T1 (Period=1s, Delay=0): Achizitie HC-SR04 + mediana + temperatura interna
 * State machine cu 3 stadii (InitialStage -> Stage1 -> FinalStage -> StageEnded)
 * ============================================================================ */
void task1_sensor(uint8_t taskIndex)
{
    static uint16_t distBuf[5];
    static uint8_t  distIdx = 0u;
    static uint8_t  distUmplut = 0u;
    static uint8_t  timeoutConsec = 0u;

    switch (taskList[taskIndex].stage)
    {
    case InitialStage:
        /* Trigger + citire ECHO fara intrerupere intre ele (evita pierderea frontului
           de ~450 us daca ruleaza alt task intre TRIG si ECHO) */
        distRawCm = hcsr04MasoaraCm();
        taskList[taskIndex].stage = Stage1;
        break;

    case Stage1:
        /* Filtrare mediana pe 5 esantioane pentru distanta HC-SR04 */
        if (distRawCm != HCSR04_FARA_ECOU)
        {
            timeoutConsec = 0u;
            distBuf[distIdx] = distRawCm;
            distIdx = (uint8_t)((distIdx + 1u) % 5u);
            if (distUmplut < 5u)
            {
                ++distUmplut;
            }
            distantaCm = medianaUint16(distBuf, distUmplut);
        }
        else
        {
            if (timeoutConsec < 3u)
            {
                ++timeoutConsec;
            }
            if (timeoutConsec >= 3u)
            {
                distantaCm = HCSR04_FARA_ECOU;
            }
        }
        taskList[taskIndex].stage = FinalStage;
        break;

    case FinalStage:
        /* Citire senzor intern de temperatura (ADC12 A30, Vref 2.5 V, TLV) */
        temperaturaX10 = citireTemperaturaX10();
        taskList[taskIndex].stage = StageEnded;
        break;

    default:
        taskList[taskIndex].stage = StageEnded;
        break;
    }
}

/* ============================================================================
 * T2 (Period=1s, Delay=0): Citire joystick HW-504 (VRx, VRy, SW) + S1/S2
 * Un singur stadiu (ca task2 din laborator)
 * ============================================================================ */
void task2_input(uint8_t taskIndex)
{
    static uint8_t prevS1 = 0u;
    static uint8_t prevS2 = 0u;
    static uint8_t prevSw = 0u;
    static uint8_t joyYBlocat = 0u;
    uint8_t curS1, curS2;

    switch (taskList[taskIndex].stage)
    {
    case InitialStage:
        joystickCiteste(&joy);

        /* Axa X (stanga/dreapta): ajusteaza pragul de alarma (10..150 cm, pas 5 cm) */
        if (joy.vrx < JOY_LOW_TH)
        {
            if (pragCm >= (uint16_t)(PRAG_MIN_CM + PRAG_PAS_CM))
            {
                pragCm = (uint16_t)(pragCm - PRAG_PAS_CM);
            }
            else
            {
                pragCm = PRAG_MIN_CM;
            }
        }
        else if (joy.vrx > JOY_HIGH_TH)
        {
            if (pragCm <= (uint16_t)(PRAG_MAX_CM - PRAG_PAS_CM))
            {
                pragCm = (uint16_t)(pragCm + PRAG_PAS_CM);
            }
            else
            {
                pragCm = PRAG_MAX_CM;
            }
        }

        /* Axa Y (sus/jos): schimba modul de afisare pe LCD (cu revenire la centru) */
        if (joy.vry > JOY_HIGH_TH)
        {
            if (!joyYBlocat)
            {
                modAfisare = (uint8_t)((modAfisare + 1u) % (uint8_t)MOD_COUNT);
                joyYBlocat = 1u;
            }
        }
        else if (joy.vry < JOY_LOW_TH)
        {
            if (!joyYBlocat)
            {
                modAfisare = (uint8_t)((modAfisare + (uint8_t)MOD_COUNT - 1u) % (uint8_t)MOD_COUNT);
                joyYBlocat = 1u;
            }
        }
        else
        {
            joyYBlocat = 0u;
        }

        /* Buton SW joystick (P3.0): reset prag la 30 cm si revenire la DIST */
        if (joy.sw && !prevSw)
        {
            pragCm = PRAG_DEFAULT_CM;
            modAfisare = (uint8_t)MOD_DIST;
        }
        prevSw = joy.sw;

        /* Buton onboard S1 (P1.4): backup schimbare ecran LCD */
        curS1 = (uint8_t)butonS1Apasat();
        if (curS1 && !prevS1)
        {
            modAfisare = (uint8_t)((modAfisare + 1u) % (uint8_t)MOD_COUNT);
        }
        prevS1 = curS1;

        /* Buton onboard S2 (P4.1): backup ciclare prag (20 / 30 / 50 / 80 cm) */
        curS2 = (uint8_t)butonS2Apasat();
        if (curS2 && !prevS2)
        {
            if (pragCm < 30u)      pragCm = 30u;
            else if (pragCm < 50u) pragCm = 50u;
            else if (pragCm < 80u) pragCm = 80u;
            else                   pragCm = 20u;
        }
        prevS2 = curS2;

        taskList[taskIndex].stage = StageEnded;
        break;

    default:
        taskList[taskIndex].stage = StageEnded;
        break;
    }
}

/* ============================================================================
 * T3 (Period=1s, Delay=1): Medie mobila temperatura + decizie praguri + LED-uri
 * Un singur stadiu (ca task3 din laborator)
 * ============================================================================ */
void task3_process(uint8_t taskIndex)
{
    static int16_t tempBuf[4];
    static uint8_t tempIdx = 0u;
    static uint8_t tempUmplut = 0u;
    static int32_t sumaTemp = 0;

    switch (taskList[taskIndex].stage)
    {
    case InitialStage:
        /* Medie mobila pe 4 esantioane pentru temperatura */
        sumaTemp -= tempBuf[tempIdx];
        tempBuf[tempIdx] = temperaturaX10;
        sumaTemp += temperaturaX10;
        tempIdx = (uint8_t)((tempIdx + 1u) % 4u);
        if (tempUmplut < 4u)
        {
            ++tempUmplut;
        }
        tempMedieX10 = (int16_t)(sumaTemp / (int32_t)tempUmplut);

        /* Decizie prag distanta -> comanda LED-uri + nivel bargraph (0..6 bare) */
        if (distantaCm == HCSR04_FARA_ECOU)
        {
            alarmaActiva = 0u;
            nivelProx = 0u;
            gpioReset_LedRed();
            gpioReset_LedGreen();
        }
        else if (distantaCm <= pragCm)
        {
            alarmaActiva = 1u;
            nivelProx = 6u;
            gpioSet_LedRed();       /* PERICOL: obstacol sub prag */
            gpioReset_LedGreen();
        }
        else
        {
            uint16_t peste = (uint16_t)(distantaCm - pragCm);
            alarmaActiva = 0u;
            gpioReset_LedRed();
            gpioSet_LedGreen();     /* Zona sigura */

            if (peste <= 15u)       nivelProx = 5u;
            else if (peste <= 35u)  nivelProx = 4u;
            else if (peste <= 60u)  nivelProx = 3u;
            else if (peste <= 90u)  nivelProx = 2u;
            else if (peste <= 130u) nivelProx = 1u;
            else                    nivelProx = 0u;
        }

        taskList[taskIndex].stage = StageEnded;
        break;

    default:
        taskList[taskIndex].stage = StageEnded;
        break;
    }
}

/* ============================================================================
 * T4 (Period=1s, Delay=1): Formatare si afisare pe LCD FH-1138P
 * ============================================================================ */
void task4_lcd(uint8_t taskIndex)
{
    char txt[7];
    uint16_t absT;

    switch (taskList[taskIndex].stage)
    {
    case InitialStage:
        lcdSetPunctZecimal(3u, 0u);
        lcdSetGrad(0u);

        if (modAfisare == (uint8_t)MOD_DIST)
        {
            /* Daca joystick-ul este inclinat, aratam directia (L/R/U/D) pe prima pozitie */
            if (distantaCm == HCSR04_FARA_ECOU)
            {
                txt[0] = (joy.directie != 'C') ? joy.directie : '-';
                txt[1] = '-';
                txt[2] = '-';
                txt[3] = '-';
            }
            else if (joy.directie != 'C')
            {
                txt[0] = joy.directie;
                format3Cifre(&txt[1], distantaCm);
            }
            else
            {
                txt[0] = ' ';
                format3Cifre(&txt[1], distantaCm);
            }
            txt[4] = 'C';
            txt[5] = 'M';
            txt[6] = '\0';
            lcdAfiseazaSir(txt);
        }
        else if (modAfisare == (uint8_t)MOD_PRAG)
        {
            txt[0] = 'P';
            format3Cifre(&txt[1], pragCm);
            txt[4] = 'C';
            txt[5] = 'M';
            txt[6] = '\0';
            lcdAfiseazaSir(txt);
        }
        else /* MOD_TEMP: temperatura interna FR6989 */
        {
            /* Format: "  24.5°C" -> A4DP dupa cifra unitatilor, DEG dupa zecimi */
            txt[0] = ' ';
            if (tempMedieX10 < 0)
            {
                txt[1] = '-';
                absT = (uint16_t)(-tempMedieX10);
            }
            else
            {
                txt[1] = ' ';
                absT = (uint16_t)tempMedieX10;
            }
            if (absT > 999u) absT = 999u;
            txt[2] = (absT >= 100u) ? (char)('0' + (absT / 100u) % 10u) : ' ';
            txt[3] = (char)('0' + (absT / 10u) % 10u);
            txt[4] = (char)('0' + (absT % 10u));
            txt[5] = 'C';
            txt[6] = '\0';
            lcdAfiseazaSir(txt);
            lcdSetPunctZecimal(3u, 1u);
            lcdSetGrad(1u);
        }

        taskList[taskIndex].stage = FinalStage;
        break;

    case FinalStage:
        lcdSetBargraph(nivelProx);
        lcdSetAlerta(alarmaActiva);
        lcdSetTx(txIndicator);
        txIndicator = 0u;
        taskList[taskIndex].stage = StageEnded;
        break;

    default:
        taskList[taskIndex].stage = StageEnded;
        break;
    }
}

/* ============================================================================
 * T5 (Period=2s, Delay=2): Raport CSV pe UART la fiecare 2 s (atomic intr-o
 * singura linie, ca sa nu se intercaleze cu T6 pe tick-urile comune 10, 20, ...)
 * Format: TICK,DIST,PRAG,TEMP_X10,VRX,VRY,SW,L1,W1,...,L6,W6,OVR_TOT
 * ============================================================================ */
void task5_report(uint8_t taskIndex)
{
    uint8_t i;
    uint16_t ovrTotal;

    switch (taskList[taskIndex].stage)
    {
    case InitialStage:
        txIndicator = 1u;
        trimiteU32(systemTick);
        trimiteSir(",");
        if (distantaCm == HCSR04_FARA_ECOU)
        {
            trimiteSir("-1");
        }
        else
        {
            trimiteU16(distantaCm);
        }
        trimiteSir(",");
        trimiteU16(pragCm);
        trimiteSir(",");
        trimiteNumar(tempMedieX10);
        trimiteSir(",");
        trimiteU16(joy.vrx);
        trimiteSir(",");
        trimiteU16(joy.vry);
        trimiteSir(",");
        trimiteU16(joy.sw);

        ovrTotal = 0u;
        for (i = 0u; i < TASK_COUNT; ++i)
        {
            trimiteSir(",");
            trimiteU16(masurare[i].lastExecUs);
            trimiteSir(",");
            trimiteU16(masurare[i].wcetUs);
            ovrTotal = (uint16_t)(ovrTotal + masurare[i].overRunCount);
        }
        trimiteSir(",");
        trimiteU16(ovrTotal);
        trimiteSir("\r\n");
        taskList[taskIndex].stage = StageEnded;
        break;

    default:
        taskList[taskIndex].stage = StageEnded;
        break;
    }
}

/* ============================================================================
 * T6 (Period=5s, Delay=5): Diagnostic WCET/overrun (din masurare[], nu TCB)
 * ============================================================================ */
void task6_diag(uint8_t taskIndex)
{
    static const char nume[TASK_COUNT][4] = {"T1 ", "T2 ", "T3 ", "T4 ", "T5 ", "T6 "};
    uint8_t i;

    switch (taskList[taskIndex].stage)
    {
    case InitialStage:
        i = (uint8_t)(masurare[taskIndex].runCount % TASK_COUNT);
        trimiteSir("DIAG:");
        trimiteSir(nume[i]);
        trimiteSir("runs=");
        trimiteU32(masurare[i].runCount);
        trimiteSir(" last=");
        trimiteU16(masurare[i].lastExecUs);
        trimiteSir("us wcet=");
        trimiteU16(masurare[i].wcetUs);
        trimiteSir("us cyc=");
        trimiteU32((uint32_t)masurare[i].wcetUs * 8u);   /* MCLK = 8 MHz -> 8 cicluri/us */
        trimiteSir(" overrun=");
        trimiteU16(masurare[i].overRunCount);
        trimiteSir("\r\n");
        taskList[taskIndex].stage = StageEnded;
        break;

    default:
        taskList[taskIndex].stage = StageEnded;
        break;
    }
}
