/*
 * joystick.c
 *
 *  Driver pentru joystick-ul HW-504 (VRx=P8.4/A7, VRy=P8.5/A6, SW=P3.0).
 */

#include <msp430.h>
#include "joystick.h"
#include "adc.h"

void initJoystick(void)
{
    /* Butonul SW pe P3.0 (S34, liber fata de LCD): intrare cu pull-up intern */
    P3SEL0 &= ~BIT0;
    P3SEL1 &= ~BIT0;
    P3DIR  &= ~BIT0;
    P3REN  |= BIT0;
    P3OUT  |= BIT0;
}

uint8_t joystickButonApasat(void)
{
    return (P3IN & BIT0) ? 0u : 1u;
}

void joystickCiteste(tJoystick *stare)
{
    stare->vrx = citireJoyX();
    stare->vry = citireJoyY();
    stare->sw  = joystickButonApasat();

    if (stare->vrx < JOY_LOW_TH)
    {
        stare->directie = 'L';
    }
    else if (stare->vrx > JOY_HIGH_TH)
    {
        stare->directie = 'R';
    }
    else if (stare->vry > JOY_HIGH_TH)
    {
        stare->directie = 'U';
    }
    else if (stare->vry < JOY_LOW_TH)
    {
        stare->directie = 'D';
    }
    else
    {
        stare->directie = 'C';
    }
}
