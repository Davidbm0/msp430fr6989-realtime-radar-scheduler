/*
 * scheduler.c
 *
 *  Port fidel al scheduler.c din laborator (Cod_Lab_2026 - Mihai Daraban)
 *  pe MSP430FR6989:
 *   - initTask, scheduler, actualizare_timp, TA0_0_IRQHandler
 *   - TCB-ul ramane identic cu laboratorul; masuratorile WCET sunt salvate
 *     in masurare[indexTask] folosind start_time / stop_time din timerCount() (TA1R).
 */

#include "scheduler.h"

/* Acumulator intern pentru taskurile multi-stadiu (in afara TCB) */
static uint16_t stageAccumUs[TASK_COUNT];

tCB initTask(void (*funct)(uint8_t), uint8_t taskPeriod, uint8_t taskDelay,
             bool periodicTask)
{
    tCB task;

    task.funct = funct;
    task.taskPeriod = taskPeriod;
    task.taskDelay = taskDelay;
    task.elapsedTime = 0; /* initializare timp scurs de la ultima rulare */
    task.periodicTask = periodicTask;
    task.isOverRun = false;
    task.overRunTime = 0;
    task.stage = StageEnded;

    task.state = Waiting;

    if (taskDelay == 0)
    {
        task.state = Ready;
    }

    return (task);
} /* initTask() */

void scheduler(void)
{
    uint8_t indexTask;
    uint16_t start_time;
    uint16_t stop_time;
    volatile uint16_t elapsed_time;

    for (indexTask = 0; indexTask < TASK_COUNT; ++indexTask)
    {
        if ((taskList[indexTask].state == Ready)
                && (taskList[indexTask].elapsedTime
                        >= taskList[indexTask].taskPeriod))
        {
            taskList[indexTask].elapsedTime = 0;
            taskList[indexTask].state = Running;
            taskList[indexTask].stage = InitialStage;
            stageAccumUs[indexTask] = 0u;

            start_time = timerCount();

            /* lansare task */
            taskList[indexTask].funct(indexTask);

            stop_time = timerCount();

            elapsed_time = (uint16_t)(stop_time - start_time);
            stageAccumUs[indexTask] = (uint16_t)(stageAccumUs[indexTask] + elapsed_time);

            if (taskList[indexTask].stage == StageEnded)
            {
                masurare[indexTask].lastExecUs = stageAccumUs[indexTask];
                if (stageAccumUs[indexTask] > masurare[indexTask].wcetUs)
                {
                    masurare[indexTask].wcetUs = stageAccumUs[indexTask];
                }
                ++masurare[indexTask].runCount;

                if (taskList[indexTask].periodicTask == false)
                {
                    taskList[indexTask].state = Stop;
                    /* Stergem task-ul */
                }
                else
                {
                    taskList[indexTask].state = Ready;
                }
            }
        }
        else if (taskList[indexTask].state == Running)
        {
            start_time = timerCount();

            /* lansare task (continua de la stage-ul curent) */
            taskList[indexTask].funct(indexTask);

            stop_time = timerCount();

            elapsed_time = (uint16_t)(stop_time - start_time);
            stageAccumUs[indexTask] = (uint16_t)(stageAccumUs[indexTask] + elapsed_time);

            if (taskList[indexTask].stage == StageEnded)
            {
                masurare[indexTask].lastExecUs = stageAccumUs[indexTask];
                if (stageAccumUs[indexTask] > masurare[indexTask].wcetUs)
                {
                    masurare[indexTask].wcetUs = stageAccumUs[indexTask];
                }
                ++masurare[indexTask].runCount;

                if (taskList[indexTask].periodicTask == false)
                {
                    taskList[indexTask].state = Stop;
                    /* Stergem task-ul */
                }
                else
                {
                    taskList[indexTask].state = Ready;
                }
            }
        }
    }
} /* scheduler() */

void actualizare_timp(void)
{
    uint8_t indexTask;

    ++systemTick;

    for (indexTask = 0; indexTask < TASK_COUNT; ++indexTask)
    {
        ++taskList[indexTask].elapsedTime; /* incrementam cu un MinorCycle (1 s) */

        if ((taskList[indexTask].state == Ready)
                && (taskList[indexTask].elapsedTime
                        == taskList[indexTask].taskPeriod))
        {
            runScheduler = true;
        }
        else if (((taskList[indexTask].state == Ready)
                || (taskList[indexTask].state == Running))
                && (taskList[indexTask].elapsedTime
                        > taskList[indexTask].taskPeriod))
        {
            /* Overrun - Task-ul nu s-a executat la timp */
            taskList[indexTask].isOverRun = true;
            taskList[indexTask].overRunTime = (uint16_t)(taskList[indexTask].elapsedTime
                    - taskList[indexTask].taskPeriod);
            ++masurare[indexTask].overRunCount;
            runScheduler = true;
        }
        else /* Implementare delay Task */
        {
            if ((taskList[indexTask].state == Waiting)
                    && (taskList[indexTask].elapsedTime
                            >= taskList[indexTask].taskDelay))
            {
                taskList[indexTask].state = Ready;
                taskList[indexTask].taskDelay = 0;
                taskList[indexTask].elapsedTime = 0;
            }
        }
    }
} /* actualizare_timp() */

#ifndef PC_SIM_HOST
/* Timer A0 CCR0 ISR - tick-ul schedulerului (minor cycle = 1 s) */
#pragma vector = TIMER0_A0_VECTOR
__interrupt void TA0_0_IRQHandler(void)
{
    TA0CCTL0 &= ~CCIFG;
    actualizare_timp();
}
#endif
