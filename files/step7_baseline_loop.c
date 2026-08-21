/*
 * STEP 7 - BASELINE LOOP (closed)
 * Proves: ADC + PID + DAC working together - the real closed loop for offset.
 * Success: with the analog stage connected, V_norm settles at 1.65 V and holds
 *          there; blocking/unblocking the beam (a droplet) does NOT drag it,
 *          because the update is gated.
 *
 * This is steps 3 + 4 + 6 combined. If it fails but 3/4/6 passed individually,
 * the fault is in the interaction (signs, gating), not the peripherals.
 *
 * Works per channel; here it services both A and B.
 */
#include <msp430.h>
#include <stdint.h>

#define VDD       3.3f
#define ADCMAX    4095.0f
#define VTARGET   1.65f
#define DROP_TH   0.15f
#define BL_ALPHA  0.02f
#define KI        0.20f
#define KP        0.00f
#define DAC_A     0x60
#define DAC_B     0x61

static void clockInit(void){ FRCTL0=FRCTLPW|NWAITS_0; CSCTL0_H=CSKEY_H; CSCTL1=DCOFSEL_3|DCORSEL; CSCTL2=SELA__VLOCLK|SELS__DCOCLK|SELM__DCOCLK; CSCTL3=DIVA__1|DIVS__1|DIVM__1; CSCTL0_H=0; }
static void adcInit(void){ P1SEL0|=(BIT0|BIT1); P1SEL1|=(BIT0|BIT1); ADC12CTL0=ADC12SHT0_2|ADC12ON; ADC12CTL1=ADC12SHP; ADC12CTL2=ADC12RES_2; ADC12CTL3=0; }
static uint16_t adcRead(uint16_t inch){ ADC12CTL0&=~ADC12ENC; ADC12MCTL0=inch; ADC12CTL0|=ADC12ENC|ADC12SC; while(ADC12CTL1&ADC12BUSY); return ADC12MEM0; }
static float readV(uint16_t inch){ return (float)adcRead(inch)*VDD/ADCMAX; }
static void i2cInit(void){ P1SEL0|=(BIT6|BIT7); P1SEL1&=~(BIT6|BIT7); UCB0CTLW0=UCSWRST; UCB0CTLW0|=UCMODE_3|UCMST|UCSYNC|UCSSEL__SMCLK; UCB0BRW=20; UCB0CTLW1=0; UCB0CTLW0&=~UCSWRST; }
static void dacWrite(uint8_t a,uint16_t v){ v&=0x0FFF; UCB0I2CSA=a; UCB0CTLW0|=UCTR|UCTXSTT; while(!(UCB0IFG&UCTXIFG0)); UCB0TXBUF=(uint8_t)(v>>8); while(!(UCB0IFG&UCTXIFG0)); UCB0TXBUF=(uint8_t)(v&0xFF); while(!(UCB0IFG&UCTXIFG0)); UCB0CTLW0|=UCTXSTP; while(UCB0CTLW0&UCTXSTP); UCB0IFG&=~UCTXIFG0; }

static float clampf(float x,float lo,float hi){ return x<lo?lo:(x>hi?hi:x); }
static float fabsf_(float x){ return x<0?-x:x; }

typedef struct { uint8_t dacAddr; uint16_t inch; float baseline; float integ; uint16_t dacCode; } Chan;
static Chan A = { DAC_A, ADC12INCH_0, VTARGET, 1846.0f, 1846 };
static Chan B = { DAC_B, ADC12INCH_1, VTARGET, 1771.0f, 1771 };

static void baselineUpdate(Chan *c)
{
    float v = readV(c->inch);
    if (fabsf_(v - c->baseline) < DROP_TH) {         /* gate: ignore droplets */
        c->baseline += BL_ALPHA * (v - c->baseline);
        float err  = VTARGET - c->baseline;
        c->integ   = clampf(c->integ + KI*err, 0.0f, ADCMAX);
        float code = clampf(KP*err + c->integ, 0.0f, ADCMAX);
        c->dacCode = (uint16_t)(code + 0.5f);
        dacWrite(c->dacAddr, c->dacCode);
    }
}

int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;
    clockInit();
    PM5CTL0 &= ~LOCKLPM5;
    adcInit();
    i2cInit();

    dacWrite(A.dacAddr, A.dacCode);
    dacWrite(B.dacAddr, B.dacCode);

    volatile unsigned long d;
    while (1) {
        baselineUpdate(&A);
        baselineUpdate(&B);
        for (d = 0; d < 160000; d++) ;               /* ~50 Hz */
    }
}
