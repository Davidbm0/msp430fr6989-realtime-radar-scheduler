/*
 * scheduler.h
 *
 *  Port fidel al scheduler.h din laborator (Cod_Lab_2026) pe MSP430FR6989.
 */

#ifndef SCHEDULER_H_
#define SCHEDULER_H_

#include <stdbool.h>
#include <stdint.h>
#include "timer.h"
#include "task.h"

extern volatile bool runScheduler;

void scheduler(void);           /* Planificator sistem de operare */
void actualizare_timp(void);    /* Actualizare timpi la fiecare minor cycle (1 s) */

tCB initTask(void (*funct)(uint8_t), uint8_t taskPeriod, uint8_t taskDelay, bool periodicTask);

#endif /* SCHEDULER_H_ */
