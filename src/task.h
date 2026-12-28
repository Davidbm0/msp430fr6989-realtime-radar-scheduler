/*
 * task.h
 *
 *  Structura TCB identica cu laboratorul (Cod_Lab_2026 - Mihai Daraban),
 *  adaptata pe MSP430FR6989 cu TASK_COUNT = 6 (task1_sensor .. task6_diag).
 *  Datele de masurare WCET sunt stocate separat in masurare[], ca TCB-ul
 *  sa ramana identic cu cel din laborator.
 */

#ifndef TASK_H_
#define TASK_H_

#include <stdbool.h>
#include <stdint.h>
#include "gpio.h"

#define TASK_COUNT 6 /* Numarul de task-uri din sistem */

typedef enum {InitialStage, Stage1, Stage2, Stage3, FinalStage, StageEnded} taskStage;

typedef enum {Ready, Running, Waiting, Stop} taskState;

typedef struct taskControlBlock {
    void (*funct)(uint8_t); /* pointer la task */
    uint8_t taskPeriod;     /* perioada de executie a unui Task (in minor cycles = s) */
    uint8_t taskDelay;      /* delay de executie a unui task (in minor cycles = s) */
    bool periodicTask;      /* false - one time run, true - periodic Task */
    uint16_t elapsedTime;   /* timpul scurs de la ultima rulare a Task-ului */
    taskState state;        /* starea curenta a Task-ului */

    bool isOverRun;         /* true - am depasit timpul la care task-ul trebuia rulat
                               false - nu am detectat overrun */
    uint16_t overRunTime;   /* timpul cu cat am depasit momentul de executie */
    taskStage stage;        /* stage curent */
} tCB;

/* Masuratori externe TCB-ului pentru Excel / raport UART */
typedef struct {
    uint16_t lastExecUs;    /* stop_time - start_time din timerCount() (TA1R, 1 us) */
    uint16_t wcetUs;        /* maximul timpului de executie masurat [us] */
    uint32_t runCount;      /* numar de rulari complete */
    uint16_t overRunCount;  /* incrementat in actualizare_timp() la overrun */
} tMasurare;

/* Lista de task-uri si tabloul de masuratori */
extern tCB taskList[TASK_COUNT];
extern tMasurare masurare[TASK_COUNT];
extern volatile uint32_t systemTick;

void task1_sensor(uint8_t taskIndex);
void task2_input(uint8_t taskIndex);
void task3_process(uint8_t taskIndex);
void task4_lcd(uint8_t taskIndex);
void task5_report(uint8_t taskIndex);
void task6_diag(uint8_t taskIndex);

#endif /* TASK_H_ */
