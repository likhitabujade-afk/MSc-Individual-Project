/*
 * STEP 4 - PID STANDALONE  (the "PID first" your supervisor asked for)
 * Proves: the control MATHS is correct, with no ADC/DAC/SPI/I2C involved.
 * Success: the printed DAC code walks toward the value that makes the modelled
 *          baseline equal VTARGET, then stops. Baseline error -> ~0.
 *
 * How it works: instead of reading a real ADC, we MODEL the normalisation stage
 * in software (the same equation the hardware implements) and feed the modelled
 * baseline back into the PID. If the loop converges here, the algorithm is sound
 * and any later failure is in the peripherals, not the maths.
 *
 *   V_norm = V_dac*(1 + G) - V_diff*G ,   G = R_FB / R_IN
 *
 * Run it, watch the UART: err should shrink to ~0 within a few iterations.
 */
#include <msp430.h>
#include <stdint.h>

/* ---- clock + UART (debug channel) ---- */
static void clockInit(void){ FRCTL0=FRCTLPW|NWAITS_0; CSCTL0_H=CSKEY_H; CSCTL1=DCOFSEL_3|DCORSEL; CSCTL2=SELA__VLOCLK|SELS__DCOCLK|SELM__DCOCLK; CSCTL3=DIVA__1|DIVS__1|DIVM__1; CSCTL0_H=0; }
static void uartInit(void){ P2SEL0&=~(BIT5|BIT6); P2SEL1|=(BIT5|BIT6); UCA1CTLW0=UCSWRST; UCA1CTLW0|=UCSSEL__SMCLK; UCA1BRW=4; UCA1MCTLW=0x5551; UCA1CTLW0&=~UCSWRST; }
static void uartPutc(char c){ while(!(UCA1IFG&UCTXIFG)); UCA1TXBUF=c; }
static void uartPuts(const char*s){ while(*s) uartPutc(*s++); }
static void uartPutU16(uint16_t v){ char b[6]; int8_t i=0; if(!v){uartPutc('0');return;} while(v){b[i++]='0'+(v%10); v/=10;} while(i--) uartPutc(b[i]); }
/* print a signed millivolt value */
static void uartPutmV(float v){ if(v<0){uartPutc('-'); v=-v;} uartPutU16((uint16_t)(v*1000.0f+0.5f)); }

/* ---- constants ---- */
#define VDD      3.3f
#define R_IN     4700.0f
#define VTARGET  1.65f
#define KI       0.30f
#define KP       0.00f

/* ---- software model of the analog stage ---- */
static float modelBaseline(float Vdac, float Rfb, float Vdiff_base)
{
    float G = Rfb / R_IN;
    return Vdac*(1.0f + G) - Vdiff_base*G;
}

int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;
    clockInit();
    PM5CTL0 &= ~LOCKLPM5;
    uartInit();

    uartPuts("PID standalone (no hardware)\r\n");
    uartPuts("iter,dacCode,baseline_mV,err_mV\r\n");

    /* fixed test conditions */
    const float Rfb = 4700.0f;         /* gain ~1 */
    const float Vdiff_base = 1.40f;    /* pretend Ch.A diff-amp baseline */

    float integ = VDD * 0.5f;          /* integrator carries V_dac, start mid-scale */
    uint8_t iter;
    volatile unsigned long d;

    for (iter = 0; iter < 25; iter++) {
        float Vdac = integ;
        uint16_t dacCode = (uint16_t)(Vdac / VDD * 4095.0f + 0.5f);   /* quantise 12-bit */
        Vdac = (float)dacCode / 4095.0f * VDD;                        /* readback */

        float baseline = modelBaseline(Vdac, Rfb, Vdiff_base);
        float err = VTARGET - baseline;

        uartPutU16(iter); uartPutc(',');
        uartPutU16(dacCode); uartPutc(',');
        uartPutmV(baseline); uartPutc(',');
        uartPutmV(err); uartPuts("\r\n");

        integ += KI * err + KP * err;               /* PI update on V_dac */
        if (integ > VDD) integ = VDD;
        if (integ < 0)   integ = 0;

        for (d = 0; d < 300000; d++) ;
    }

    uartPuts("done - err should be ~0\r\n");
    while (1) ;
}
