/*
 * STEP 3 - ADC
 * Proves: ADC12_B reads your two normalised-output pins.
 * Success: printed counts track a voltage you apply (0 V -> ~0, 3.3 V -> ~4095),
 *          and follow a scope/pot you sweep on A0/A1.
 *
 * A0 = P1.0, A1 = P1.1, reference = AVCC (3.3 V).
 * counts -> volts:  V = counts * 3.3 / 4095
 *
 * (Reuses the UART from step 2 as the debug channel.)
 */
#include <msp430.h>
#include <stdint.h>

static void clockInit(void)
{
    FRCTL0 = FRCTLPW | NWAITS_0;
    CSCTL0_H = CSKEY_H;
    CSCTL1 = DCOFSEL_3 | DCORSEL;
    CSCTL2 = SELA__VLOCLK | SELS__DCOCLK | SELM__DCOCLK;
    CSCTL3 = DIVA__1 | DIVS__1 | DIVM__1;
    CSCTL0_H = 0;
}
static void uartInit(void)
{
    P2SEL0 &= ~(BIT5 | BIT6);
    P2SEL1 |=  (BIT5 | BIT6);
    UCA1CTLW0  = UCSWRST;
    UCA1CTLW0 |= UCSSEL__SMCLK;
    UCA1BRW    = 4;
    UCA1MCTLW  = 0x5551;
    UCA1CTLW0 &= ~UCSWRST;
}
static void uartPutc(char c){ while(!(UCA1IFG&UCTXIFG)); UCA1TXBUF=c; }
static void uartPuts(const char*s){ while(*s) uartPutc(*s++); }
static void uartPutU16(uint16_t v){ char b[6]; int8_t i=0; if(!v){uartPutc('0');return;} while(v){b[i++]='0'+(v%10); v/=10;} while(i--) uartPutc(b[i]); }

static void adcInit(void)
{
    /* P1.0 / P1.1 -> analog: both SEL bits set (this is universal) */
    P1SEL0 |= (BIT0 | BIT1);
    P1SEL1 |= (BIT0 | BIT1);

    ADC12CTL0 = ADC12SHT0_2 | ADC12ON;
    ADC12CTL1 = ADC12SHP;                          /* sampling timer */
    ADC12CTL2 = ADC12RES_2;                        /* 12-bit */
    ADC12CTL3 = 0;
}

static uint16_t adcRead(uint16_t inch)
{
    ADC12CTL0 &= ~ADC12ENC;
    ADC12MCTL0 = inch;                             /* AVCC ref (VRSEL=0) */
    ADC12CTL0 |= ADC12ENC | ADC12SC;
    while (ADC12CTL1 & ADC12BUSY) ;
    return ADC12MEM0;
}

int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;
    clockInit();
    PM5CTL0 &= ~LOCKLPM5;
    uartInit();
    adcInit();

    uartPuts("ADC test: A0,A1 counts\r\n");

    volatile unsigned long d;
    while (1) {
        uartPutU16(adcRead(ADC12INCH_0)); uartPutc(',');
        uartPutU16(adcRead(ADC12INCH_1)); uartPuts("\r\n");
        for (d = 0; d < 400000; d++) ;
    }
}
