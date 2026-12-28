/*
 * main.c
 *
 *  Proiect radar parcare pe MSP-EXP430FR6989, portat fidel pe structura
 *  de laborator (Cod_Lab_2026 - Mihai Daraban):
 *   - Minor cycle = 200 ms (TA0 pe ACLK/8, CCR0 = 819 -> 5 Hz)
 *   - Cronometru WCET: TA1 pe SMCLK/4 = 1 MHz (1 us/tick) via timerCount()
 *   - Ceas: MCLK = 8 MHz, SMCLK = 4 MHz, ACLK = XT1 = 32768 Hz
 *   - Bucla while(1) identica cu laboratorul (fara LPM).
 */

#include <msp430.h>
#include "scheduler.h"
#include "timer.h"
#include "gpio.h"
#include "hcsr04.h"
#include "joystick.h"
#include "adc.h"
#include "lcd.h"
#include "uart.h"
#include "task.h"

tCB taskList[TASK_COUNT];
tMasurare masurare[TASK_COUNT];
volatile bool runScheduler = false;
volatile uint32_t systemTick = 0u;

static void initClock(void)
{
    /* Pinii cristalului XT1 de 32768 Hz: PJ.4 (LFXIN), PJ.5 (LFXOUT) */
    PJSEL1 &= ~(BIT4 | BIT5);
    PJSEL0 |= (BIT4 | BIT5);

    CSCTL0_H = CSKEY >> 8;                                      /* Deblocare registre CS */
    CSCTL1 = DCORSEL | DCOFSEL_3;                               /* DCO = 8 MHz */
    CSCTL2 = SELA__LFXTCLK | SELS__DCOCLK | SELM__DCOCLK;       /* ACLK=XT1, SMCLK/MCLK=DCO */
    CSCTL3 = DIVA__1 | DIVS__2 | DIVM__1;                       /* ACLK=32768 Hz, SMCLK=4 MHz, MCLK=8 MHz */
    CSCTL4 |= LFXTDRIVE_3;
    CSCTL4 &= ~LFXTOFF;

    do
    {
        CSCTL5 &= ~LFXTOFFG;
        SFRIFG1 &= ~OFIFG;
    } while (SFRIFG1 & OFIFG);                                  /* Asteapta stabilizarea XT1 */

    CSCTL0_H = 0;                                               /* Blocare registre CS */
}

int main(void)
{
    uint8_t indexTask = 0u;

    WDTCTL = WDTPW | WDTHOLD;           /* opreste Watchdog Timer */

    gpioInit();
    initHcsr04();
    initJoystick();
    initUartPorts();

    /* OBLIGATORIU pe MSP430FR6989: elibereaza pinii din modul high-Z */
    PM5CTL0 &= ~LOCKLPM5;

    initClock();                        /* MCLK = 8 MHz, SMCLK = 4 MHz, ACLK = 32768 Hz */
    initAdc();
    initLcd();
    initUart();
    initTimer();

    lcdAfiseazaSir("RADAR ");
    trimiteSir("TICK,DIST_CM,PRAG_CM,TEMP_X10,VRX,VRY,SW,L1,W1,L2,W2,L3,W3,L4,W4,L5,W5,L6,W6,OVR_TOT\r\n");

    /* nume task, perioada [ticks x 200ms], delay [ticks x 200ms], periodic? */
    taskList[0] = initTask(task1_sensor,   2,  0, true);  /* 400 ms */
    taskList[1] = initTask(task2_input,    1,  0, true);  /* 200 ms */
    taskList[2] = initTask(task3_process,  1,  1, true);  /* 200 ms */
    taskList[3] = initTask(task4_lcd,      1,  1, true);  /* 200 ms */
    taskList[4] = initTask(task5_report,  10, 10, true);  /* 2.0 s  */
    taskList[5] = initTask(task6_diag,    25, 25, true);  /* 5.0 s  */

    startTimer();

    /* Activare intreruperi globale (TA0 CCR0 are CCIE setat in initTimer) */
    __enable_interrupt();

    while (1)
    {
        if (runScheduler == true)
        {
            scheduler();

            runScheduler = false;

            for (indexTask = 0u; indexTask < TASK_COUNT; ++indexTask)
            {
                if (taskList[indexTask].state == Running)
                {
                    runScheduler = true;
                    break;
                }
            }
        }
    }
}
