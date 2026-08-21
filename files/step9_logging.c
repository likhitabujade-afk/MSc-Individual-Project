/*
 * STEP 9 - LOGGING
 * Proves: you can capture the dataset. Streams CSV over the backchannel UART.
 * Success: a serial capture saved to a file has columns adcA,adcB,dacA,dacB and,
 *          after count->volt conversion, feeds load_real_event() in the Python
 *          pipeline unchanged.
 *
 * This is a pure data-acquisition build: ADC (step 3) + UART (step 2), no control.
 * Useful as your FIRST bench capture and as the logging half of the final firmware.
 *
 * To turn counts into the V_norm columns the pipeline expects:
 *     V = count * 3.3 / 4095
 * Header printed once; then one CSV row per loop at ~1 kHz.
 */
#include <msp430.h>
#include <stdint.h>

static void clockInit(void){ FRCTL0=FRCTLPW|NWAITS_0; CSCTL0_H=CSKEY_H; CSCTL1=DCOFSEL_3|DCORSEL; CSCTL2=SELA__VLOCLK|SELS__DCOCLK|SELM__DCOCLK; CSCTL3=DIVA__1|DIVS__1|DIVM__1; CSCTL0_H=0; }
static void uartInit(void){ P2SEL0&=~(BIT5|BIT6); P2SEL1|=(BIT5|BIT6); UCA1CTLW0=UCSWRST; UCA1CTLW0|=UCSSEL__SMCLK; UCA1BRW=4; UCA1MCTLW=0x5551; UCA1CTLW0&=~UCSWRST; }
static void uartPutc(char c){ while(!(UCA1IFG&UCTXIFG)); UCA1TXBUF=c; }
static void uartPuts(const char*s){ while(*s) uartPutc(*s++); }
static void uartPutU16(uint16_t v){ char b[6]; int8_t i=0; if(!v){uartPutc('0');return;} while(v){b[i++]='0'+(v%10); v/=10;} while(i--) uartPutc(b[i]); }
static void adcInit(void){ P1SEL0|=(BIT0|BIT1); P1SEL1|=(BIT0|BIT1); ADC12CTL0=ADC12SHT0_2|ADC12ON; ADC12CTL1=ADC12SHP; ADC12CTL2=ADC12RES_2; ADC12CTL3=0; }
static uint16_t adcRead(uint16_t inch){ ADC12CTL0&=~ADC12ENC; ADC12MCTL0=inch; ADC12CTL0|=ADC12ENC|ADC12SC; while(ADC12CTL1&ADC12BUSY); return ADC12MEM0; }

int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;
    clockInit();
    PM5CTL0 &= ~LOCKLPM5;
    uartInit();
    adcInit();

    uartPuts("adcA,adcB\r\n");        /* header the capture script expects */

    volatile unsigned long d;
    while (1) {
        uartPutU16(adcRead(ADC12INCH_0)); uartPutc(',');
        uartPutU16(adcRead(ADC12INCH_1)); uartPuts("\r\n");
        for (d = 0; d < 6000; d++) ;   /* ~1 kHz depending on clock/overhead */
    }
}
