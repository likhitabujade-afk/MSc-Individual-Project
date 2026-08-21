/*
 * STEP 8 - GAIN CALIBRATION
 * Proves: the pot loop can match the two channels' droplet AMPLITUDES.
 * Success: after running with a repeating reference stimulus, amp_A ~ amp_B
 *          within 5%, and the pot taps stop changing.
 *
 * Amplitude needs a KNOWN stimulus to measure against. On the bench, drop a
 * calibration bead repeatedly (or inject a test pulse). Here we measure peak
 * amplitude over a window and nudge the pot toward AMP_TARGET.
 *
 * Combines ADC (step 3) + SPI pot (step 5). Baseline (step 7) is assumed set.
 */
#include <msp430.h>
#include <stdint.h>

#define VDD        3.3f
#define ADCMAX     4095.0f
#define AMP_TARGET 1.00f          /* target V_norm droplet amplitude (V) */
#define WIN        3000           /* samples per amplitude measurement */

static void clockInit(void){ FRCTL0=FRCTLPW|NWAITS_0; CSCTL0_H=CSKEY_H; CSCTL1=DCOFSEL_3|DCORSEL; CSCTL2=SELA__VLOCLK|SELS__DCOCLK|SELM__DCOCLK; CSCTL3=DIVA__1|DIVS__1|DIVM__1; CSCTL0_H=0; }
static void adcInit(void){ P1SEL0|=(BIT0|BIT1); P1SEL1|=(BIT0|BIT1); ADC12CTL0=ADC12SHT0_2|ADC12ON; ADC12CTL1=ADC12SHP; ADC12CTL2=ADC12RES_2; ADC12CTL3=0; }
static uint16_t adcRead(uint16_t inch){ ADC12CTL0&=~ADC12ENC; ADC12MCTL0=inch; ADC12CTL0|=ADC12ENC|ADC12SC; while(ADC12CTL1&ADC12BUSY); return ADC12MEM0; }
static float readV(uint16_t inch){ return (float)adcRead(inch)*VDD/ADCMAX; }

static void spiInit(void){ P5SEL0|=(BIT0|BIT2); P5SEL1&=~(BIT0|BIT2); P5DIR|=BIT3; P5OUT|=BIT3; P8DIR|=BIT0; P8OUT|=BIT0; UCB1CTLW0=UCSWRST; UCB1CTLW0|=UCMST|UCSYNC|UCMSB|UCCKPH|UCSSEL__SMCLK; UCB1BRW=8; UCB1CTLW0&=~UCSWRST; }
static void spiByte(uint8_t b){ while(!(UCB1IFG&UCTXIFG)); UCB1TXBUF=b; while(UCB1STATW&UCBUSY); }
static void potWrite(uint8_t which,uint8_t tap){ if(which==0)P5OUT&=~BIT3; else P8OUT&=~BIT0; spiByte(0x11); spiByte(tap); if(which==0)P5OUT|=BIT3; else P8OUT|=BIT0; }

typedef struct { uint8_t cs; uint16_t inch; uint8_t tap; } Chan;
static Chan A = { 0, ADC12INCH_0, 117 };
static Chan B = { 1, ADC12INCH_1, 130 };

static float measureAmp(Chan *c)
{
    float vmin = 9, vmax = -9; uint16_t i;
    for (i = 0; i < WIN; i++) {
        float v = readV(c->inch);
        if (v < vmin) vmin = v;
        if (v > vmax) vmax = v;
    }
    return vmax - vmin;
}

static void gainStep(Chan *c)          /* one integral nudge on the pot */
{
    float amp = measureAmp(c);
    float err = AMP_TARGET - amp;
    if (err >  0.02f && c->tap < 255) c->tap++;
    if (err < -0.02f && c->tap > 0)   c->tap--;
    potWrite(c->cs, c->tap);
}

int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;
    clockInit();
    PM5CTL0 &= ~LOCKLPM5;
    adcInit();
    spiInit();

    potWrite(A.cs, A.tap);
    potWrite(B.cs, B.tap);

    while (1) {                        /* run with the reference stimulus active */
        gainStep(&A);
        gainStep(&B);
    }
}
