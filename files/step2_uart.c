/*
 * STEP 2 - UART
 * Proves: your debug window works. Everything after this is debugged through it.
 * Success: a serial terminal at 115200 8N1 shows "MSP430 UART ok" then a counter.
 *
 * Uses eUSCI_A1 -> the LaunchPad backchannel UART (appears as a COM port over
 * the same USB cable). On the FR5994 LaunchPad that is P2.5 (TXD) / P2.6 (RXD).
 * If nothing appears, try eUSCI_A0 (P2.0/P2.1) - the backchannel assignment
 * varies; check your LaunchPad user guide.
 *
 * Clock: 8 MHz DCO, SMCLK = 8 MHz. Baud constants are for 8 MHz -> 115200.
 */
#include <msp430.h>
#include <stdint.h>

static void clockInit(void)
{
    FRCTL0 = FRCTLPW | NWAITS_0;
    CSCTL0_H = CSKEY_H;
    CSCTL1 = DCOFSEL_3 | DCORSEL;                 /* 8 MHz */
    CSCTL2 = SELA__VLOCLK | SELS__DCOCLK | SELM__DCOCLK;
    CSCTL3 = DIVA__1 | DIVS__1 | DIVM__1;
    CSCTL0_H = 0;
}

static void uartInit(void)
{
    /* P2.5=TXD, P2.6=RXD : eUSCI_A1 module function.
       Verify SEL mapping for your device in the datasheet pin table. */
    P2SEL0 &= ~(BIT5 | BIT6);
    P2SEL1 |=  (BIT5 | BIT6);

    UCA1CTLW0  = UCSWRST;
    UCA1CTLW0 |= UCSSEL__SMCLK;
    UCA1BRW    = 4;                                /* 8 MHz -> 115200 */
    UCA1MCTLW  = 0x5551;                           /* UCOS16=1, BRF=5, BRS=0x55 */
    UCA1CTLW0 &= ~UCSWRST;
}

static void uartPutc(char c)
{
    while (!(UCA1IFG & UCTXIFG)) ;
    UCA1TXBUF = c;
}
static void uartPuts(const char *s) { while (*s) uartPutc(*s++); }
static void uartPutU16(uint16_t v)
{
    char b[6]; int8_t i = 0;
    if (!v) { uartPutc('0'); return; }
    while (v) { b[i++] = '0' + (v % 10); v /= 10; }
    while (i--) uartPutc(b[i]);
}

int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;
    clockInit();
    PM5CTL0 &= ~LOCKLPM5;
    uartInit();

    uartPuts("MSP430 UART ok\r\n");

    uint16_t n = 0;
    volatile unsigned long d;
    while (1) {
        uartPuts("count="); uartPutU16(n++); uartPuts("\r\n");
        for (d = 0; d < 400000; d++) ;
    }
}
