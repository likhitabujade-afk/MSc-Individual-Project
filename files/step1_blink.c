/*
 * STEP 1 - BLINK
 * Proves: toolchain builds+flashes, clock runs, the LOCKLPM5 unlock works.
 * Success: LED1 (P1.0) blinks ~2 Hz.
 *
 * The two silent killers on FRAM MSP430s are (a) forgetting to stop the
 * watchdog and (b) forgetting PM5CTL0 &= ~LOCKLPM5.  If the LED blinks,
 * both are handled and your project settings are correct.
 *
 * NOTE: the FR5994 LaunchPad LED1 is on P1.0. If you later use P1.0 for an
 * ADC input, move the LED to LED2 (P1.1) for this test.
 */
#include <msp430.h>

int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;          /* stop watchdog */

    P1DIR |= BIT0;                     /* P1.0 = output (LED1) */
    P1OUT &= ~BIT0;                    /* start off */

    PM5CTL0 &= ~LOCKLPM5;              /* unlock GPIO from high-Z default */

    volatile unsigned long i;
    while (1) {
        P1OUT ^= BIT0;                 /* toggle LED */
        for (i = 0; i < 100000; i++) ; /* crude delay */
    }
}
