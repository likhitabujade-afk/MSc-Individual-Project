/*
 * STEP 6 - I2C -> MCP4725 (offset DAC)
 * Proves: the I2C write reaches the DAC and moves its output.
 * Success: DMM on MCP4725 VOUT shows a voltage that ramps 0 -> 3.3 V -> 0
 *          as the code sweeps 0 -> 4095 -> 0.
 *
 * eUSCI_B0 I2C: P1.6=SDA, P1.7=SCL. Two DACs: A0=GND -> 0x60, A0=3V3 -> 0x61.
 * MCP4725 fast-mode write: 2 bytes (code>>8, code&0xFF). DAC register only -
 * never the EEPROM command in a loop.
 *
 * If VOUT never moves: check pull-ups (4.7k to 3V3 on SDA and SCL), the address
 * (scan the bus), and that VDD is 3.3 V.
 */
#include <msp430.h>
#include <stdint.h>

#define DAC_A 0x60
#define DAC_B 0x61

static void clockInit(void){ FRCTL0=FRCTLPW|NWAITS_0; CSCTL0_H=CSKEY_H; CSCTL1=DCOFSEL_3|DCORSEL; CSCTL2=SELA__VLOCLK|SELS__DCOCLK|SELM__DCOCLK; CSCTL3=DIVA__1|DIVS__1|DIVM__1; CSCTL0_H=0; }

static void i2cInit(void)
{
    /* P1.6=SDA, P1.7=SCL -> eUSCI_B0. Verify SEL mapping in datasheet. */
    P1SEL0 |=  (BIT6 | BIT7);
    P1SEL1 &= ~(BIT6 | BIT7);

    UCB0CTLW0  = UCSWRST;
    UCB0CTLW0 |= UCMODE_3 | UCMST | UCSYNC | UCSSEL__SMCLK;   /* I2C master */
    UCB0BRW    = 20;                                          /* 8 MHz/20 = 400 kHz */
    UCB0CTLW1  = 0;
    UCB0CTLW0 &= ~UCSWRST;
}

static void dacWrite(uint8_t addr, uint16_t val)
{
    val &= 0x0FFF;
    UCB0I2CSA  = addr;
    UCB0CTLW0 |= UCTR | UCTXSTT;                 /* transmit + START */
    while (!(UCB0IFG & UCTXIFG0)) ;
    UCB0TXBUF = (uint8_t)(val >> 8);
    while (!(UCB0IFG & UCTXIFG0)) ;
    UCB0TXBUF = (uint8_t)(val & 0xFF);
    while (!(UCB0IFG & UCTXIFG0)) ;
    UCB0CTLW0 |= UCTXSTP;                        /* STOP */
    while (UCB0CTLW0 & UCTXSTP) ;
    UCB0IFG &= ~UCTXIFG0;
}

int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;
    clockInit();
    PM5CTL0 &= ~LOCKLPM5;
    i2cInit();

    uint16_t code = 0;
    int16_t dir = 64;
    volatile unsigned long d;

    while (1) {
        dacWrite(DAC_A, code);
        dacWrite(DAC_B, code);
        code += dir;
        if (code >= 4095) { code = 4095; dir = -64; }
        if (code == 0 || code > 60000) { code = 0; dir = 64; }  /* wrap guard */
        for (d = 0; d < 80000; d++) ;
    }
}
