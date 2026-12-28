/*
 * harness.c - simuleaza pe PC (gcc) portarea exacta a schedulerului de laborator
 * cu cele 6 taskuri (minor cycle = 1 s, T1..T6, LCD_C real + joystick real).
 */
#include <stdio.h>
#include <stdint.h>
#include "msp430.h"

/* Definirea registrelor mock */
volatile uint16_t P1DIR, P1OUT, P1IN = 0xFFFF, P1REN, P1SEL0, P1SEL1;
volatile uint16_t P2DIR, P2OUT, P2IN, P2REN, P2SEL0, P2SEL1;
volatile uint16_t P3DIR, P3OUT, P3IN = 0xFFFF, P3REN, P3SEL0, P3SEL1;
volatile uint16_t P4DIR, P4OUT, P4IN = 0xFFFF, P4REN, P4SEL0, P4SEL1;
volatile uint16_t P8SEL0, P8SEL1;
volatile uint16_t P9DIR, P9OUT, P9SEL0, P9SEL1;
volatile uint16_t PJSEL0, PJSEL1;
volatile uint16_t PM5CTL0;
volatile uint16_t WDTCTL, TA0CTL, TA0CCTL0, TA0CCR0, TA1CTL, TA1CCR0, TA1R;
volatile uint16_t CSCTL0, CSCTL1, CSCTL2, CSCTL3, CSCTL4, CSCTL5, SFRIFG1;
volatile uint8_t  CSCTL0_H;
volatile uint16_t REFCTL0;
volatile uint16_t ADC12CTL0, ADC12CTL1, ADC12CTL2, ADC12CTL3, ADC12MCTL0, ADC12MEM0, ADC12IFGR0;
volatile uint16_t UCA1CTLW0, UCA1BR0, UCA1BR1, UCA1MCTLW, UCA1IFG, UCA1TXBUF;
volatile uint16_t LCDCCTL0, LCDCPCTL0, LCDCPCTL1, LCDCPCTL2, LCDCVCTL, LCDCCPCTL, LCDCMEMCTL;
volatile uint8_t  LCDMEM[22];

#include "scheduler.h"
#include "gpio.h"
#include "joystick.h"
#include "lcd.h"
#include "uart.h"
#include "task.h"

tCB taskList[TASK_COUNT];
tMasurare masurare[TASK_COUNT];
volatile bool runScheduler = false;
volatile uint32_t systemTick = 0u;

/* Mock timer + UART */
void initTimer(void) { TA1R = 0u; }
void startTimer(void) {}
uint16_t timerCount(void)
{
    TA1R = (uint16_t)(TA1R + 5u);
    return TA1R;
}

void initUartPorts(void) {}
void initUartInterface(void) {}
void initUart(void) {}
void trimiteSir(const char *s)
{
    while (*s)
    {
        putchar(*s++);
        TA1R = (uint16_t)(TA1R + 87u);  /* ~87 us / caracter la 115200 baud */
    }
}
void trimiteU32(uint32_t v)
{
    char buf[12];
    snprintf(buf, sizeof(buf), "%lu", (unsigned long)v);
    trimiteSir(buf);
}
void trimiteU16(uint16_t v)
{
    trimiteU32((uint32_t)v);
}
void trimiteNumar(int16_t v)
{
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", (int)v);
    trimiteSir(buf);
}

int main(void)
{
    int t;
    uint8_t i;

    gpioInit();
    initJoystick();
    initLcd();

    printf("TICK,DIST_CM,PRAG_CM,TEMP_X10,VRX,VRY,SW,L1,W1,L2,W2,L3,W3,L4,W4,L5,W5,L6,W6,OVR_TOT\n");

    taskList[0] = initTask(task1_sensor,  1, 0, true);
    taskList[1] = initTask(task2_input,   1, 0, true);
    taskList[2] = initTask(task3_process, 1, 1, true);
    taskList[3] = initTask(task4_lcd,     1, 1, true);
    taskList[4] = initTask(task5_report,  2, 2, true);
    taskList[5] = initTask(task6_diag,    5, 5, true);

    /* Simulam 35 minor cycles (= 35 s reale -> 6 cicluri DIAG, toate T1..T6) */
    for (t = 1; t <= 35; ++t)
    {
        actualizare_timp();

        while (runScheduler == true)
        {
            scheduler();
            runScheduler = false;

            for (i = 0u; i < TASK_COUNT; ++i)
            {
                if (taskList[i].state == Running)
                {
                    runScheduler = true;
                    break;
                }
            }
        }
    }

    printf("\n=== SUMAR SIMULARE (35 tick-uri = 35 s) ===\n");
    for (i = 0u; i < TASK_COUNT; ++i)
    {
        printf("T%u: runs=%lu  last=%u us  wcet=%u us  cyc=%lu  overruns=%u\n",
               (unsigned)(i + 1u),
               (unsigned long)masurare[i].runCount,
               (unsigned)masurare[i].lastExecUs,
               (unsigned)masurare[i].wcetUs,
               (unsigned long)masurare[i].wcetUs * 8ul,
               (unsigned)masurare[i].overRunCount);
    }
    printf("LED Red (P1.0)=%u  LED Green (P9.7)=%u  LCD Alert (!)=%u\n",
           (unsigned)((P1OUT & BIT0) != 0u),
           (unsigned)((P9OUT & BIT7) != 0u),
           (unsigned)((LCDMEM[2] & 0x01u) != 0u));

    return 0;
}
