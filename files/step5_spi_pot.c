/*
 * STEP 5 - SPI -> MCP41010 (gain pot)
 * Proves: the SPI write reaches the pot and moves its wiper.
 * Success: on a scope/DMM, the normalisation-stage gain (or the pot wiper
 *          resistance) steps as the code ramps 0 -> 255 -> 0.
 *
 * eUSCI_B1 SPI: P5.0=SIMO, P5.2=CLK. CS_A=P5.3, CS_B=P8.0.
 * MCP41010 write: byte 0x11 (write data, pot 0) then the tap value 0..255.
 * SPI mode 0 (UCCKPH set, UCCKPL clear).
 *
 * Test method without the analog stage: measure resistance wiper->PB0 with a
 * DMM as the code steps - it should sweep 0..10k. Or watch V_norm on a scope.
 */
#include <msp430.h>
#include <stdint.h>

static void clockInit(void){ FRCTL0=FRCTLPW|NWAITS_0; CSCTL0_H=CSKEY_H; CSCTL1=DCOFSEL_3|DCORSEL; CSCTL2=SELA__VLOCLK|SELS__DCOCLK|SELM__DCOCLK; CSCTL3=DIVA__1|DIVS__1|DIVM__1; CSCTL0_H=0; }

static void spiInit(void)
{
    /* P5.0 (SIMO), P5.2 (CLK) -> eUSCI_B1. Verify SEL mapping in datasheet. */
    P5SEL0 |=  (BIT0 | BIT2);
    P5SEL1 &= ~(BIT0 | BIT2);

    /* chip selects */
    P5DIR |= BIT3; P5OUT |= BIT3;      /* CS_A high (idle) */
    P8DIR |= BIT0; P8OUT |= BIT0;      /* CS_B high (idle) */

    UCB1CTLW0  = UCSWRST;
    UCB1CTLW0 |= UCMST | UCSYNC | UCMSB | UCCKPH | UCSSEL__SMCLK;  /* mode 0, master */
    UCB1BRW    = 8;                    /* 8 MHz / 8 = 1 MHz */
    UCB1CTLW0 &= ~UCSWRST;
}

static void spiByte(uint8_t b)
{
    while (!(UCB1IFG & UCTXIFG)) ;
    UCB1TXBUF = b;
    while (UCB1STATW & UCBUSY) ;
}

static void potWrite(uint8_t which, uint8_t tap)   /* which: 0=CS_A(P5.3) 1=CS_B(P8.0) */
{
    if (which == 0) P5OUT &= ~BIT3; else P8OUT &= ~BIT0;
    spiByte(0x11);
    spiByte(tap);
    if (which == 0) P5OUT |= BIT3;  else P8OUT |= BIT0;
}

int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;
    clockInit();
    PM5CTL0 &= ~LOCKLPM5;
    spiInit();

    uint8_t tap = 0;
    int8_t dir = 1;
    volatile unsigned long d;

    while (1) {
        potWrite(0, tap);              /* ramp pot A */
        potWrite(1, tap);              /* ramp pot B */
        tap += dir;
        if (tap == 255 || tap == 0) dir = -dir;
        for (d = 0; d < 50000; d++) ;  /* slow enough to watch on a DMM */
    }
}
