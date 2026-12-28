/*
 * msp430.h (MOCK) - doar pentru compilare si simulare pe PC (gcc).
 * NU se copie in CCS; CCS foloseste propriul <msp430.h>.
 */
#ifndef MSP430_MOCK_H
#define MSP430_MOCK_H

#include <stdint.h>

/* Registre mock */
extern volatile uint16_t P1DIR, P1OUT, P1IN, P1REN, P1SEL0, P1SEL1;
extern volatile uint16_t P2DIR, P2OUT, P2IN, P2REN, P2SEL0, P2SEL1;
extern volatile uint16_t P3DIR, P3OUT, P3IN, P3REN, P3SEL0, P3SEL1;
extern volatile uint16_t P4DIR, P4OUT, P4IN, P4REN, P4SEL0, P4SEL1;
extern volatile uint16_t P8SEL0, P8SEL1;
extern volatile uint16_t P9DIR, P9OUT, P9SEL0, P9SEL1;
extern volatile uint16_t PJSEL0, PJSEL1;
extern volatile uint16_t PM5CTL0;
extern volatile uint16_t WDTCTL, TA0CTL, TA0CCTL0, TA0CCR0, TA1CTL, TA1CCR0, TA1R;
extern volatile uint16_t CSCTL0, CSCTL1, CSCTL2, CSCTL3, CSCTL4, CSCTL5, SFRIFG1;
extern volatile uint8_t  CSCTL0_H;
extern volatile uint16_t REFCTL0;
extern volatile uint16_t ADC12CTL0, ADC12CTL1, ADC12CTL2, ADC12CTL3, ADC12MCTL0, ADC12MEM0, ADC12IFGR0;
extern volatile uint16_t UCA1CTLW0, UCA1BR0, UCA1BR1, UCA1MCTLW, UCA1IFG, UCA1TXBUF;
extern volatile uint16_t LCDCCTL0, LCDCPCTL0, LCDCPCTL1, LCDCPCTL2, LCDCVCTL, LCDCCPCTL, LCDCMEMCTL;
extern volatile uint8_t  LCDMEM[22];

#define BIT0 0x0001u
#define BIT1 0x0002u
#define BIT2 0x0004u
#define BIT3 0x0008u
#define BIT4 0x0010u
#define BIT5 0x0020u
#define BIT6 0x0040u
#define BIT7 0x0080u

/* PMM */
#define LOCKLPM5        0x0001u

/* Timer_A */
#define TACLR           0x0004u
#define MC__STOP        0x0000u
#define MC__UP          0x0010u
#define MC__CONTINUOUS  0x0020u
#define ID__4           0x0080u
#define ID__8           0x00C0u
#define TASSEL__ACLK    0x0100u
#define TASSEL__SMCLK   0x0200u
#define CCIE            0x0010u
#define CCIFG           0x0001u

/* Clock System */
#define CSKEY           0xA500u
#define DCORSEL         0x0040u
#define DCOFSEL_3       0x0006u
#define SELA__LFXTCLK   0x0000u
#define SELS__DCOCLK    0x0030u
#define SELM__DCOCLK    0x0003u
#define DIVA__1         0x0000u
#define DIVS__2         0x0010u
#define DIVM__1         0x0000u
#define LFXTDRIVE_3     0x00C0u
#define LFXTOFF         0x0001u
#define LFXTOFFG        0x0001u
#define OFIFG           0x0002u

/* REF / ADC12_B */
#define REFON           0x0001u
#define REFVSEL_2       0x0020u
#define REFGENBUSY      0x0400u
#define REFGENRDY       0x1000u
#define ADC12ON         0x0010u
#define ADC12SC         0x0001u
#define ADC12ENC        0x0002u
#define ADC12SHT0_8     0x0800u
#define ADC12SHP        0x0200u
#define ADC12SSEL_0     0x0000u
#define ADC12CONSEQ_0   0x0000u
#define ADC12RES_2      0x0020u
#define ADC12TCMAP      0x0080u
#define ADC12VRSEL_0    0x0000u
#define ADC12VRSEL_1    0x0100u
#define ADC12INCH_6     0x0006u
#define ADC12INCH_7     0x0007u
#define ADC12INCH_30    0x001Eu
#define ADC12IFG0       0x0001u

/* eUSCI_A */
#define UCSWRST         0x0001u
#define UCSSEL__SMCLK   0x0080u
#define UCOS16          0x0001u
#define UCBRF_2         0x0020u
#define UCTXIFG         0x0002u
#define UCRXIFG         0x0001u

/* LCD_C */
#define LCDON           0x0001u
#define LCDLP           0x0008u
#define LCD4MUX         0x0018u
#define LCDPRE__16      0x0200u
#define LCDDIV__1       0x0000u
#define LCDCPEN         0x0008u
#define VLCDREF_0       0x0000u
#define VLCD_6          0x0C00u
#define LCDCPCLKSYNC    0x0001u
#define LCDCLRM         0x0002u

/* LPM / WDT / Intreruperi - no-op pe PC */
#define LPM0_bits       0x0010u
#define GIE             0x0008u
#define WDTPW           0x5A00u
#define WDTHOLD         0x0080u
#define TIMER0_A0_VECTOR 0

#define __no_operation()              ((void)0)
#define __bis_SR_register(x)          ((void)(x))
#define __bic_SR_register_on_exit(x)  ((void)(x))
#define __enable_interrupt()          ((void)0)
#define __disable_interrupt()         ((void)0)
#define __interrupt

#endif
