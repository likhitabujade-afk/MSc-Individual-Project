#include "board.h"
#include "clock.h"
#include "gpio.h"
#include "uart.h"
#include "adc.h"
#include "pot.h"
#include "dac.h"
#include "control.h"
#include <msp430.h>

static Chan A = { DAC_ADDR_A, 0, ADC12INCH_0, VTARGET, 1846.0f, 1846, 117 };
static Chan B = { DAC_ADDR_B, 1, ADC12INCH_1, VTARGET, 1771.0f, 1771, 130 };

int main(void){
    WDTCTL = WDTPW | WDTHOLD;
    clockInit();

    uartInit();      /* pin selects first ... */
    adcInit();
    spiInit();
    i2cInit();
    gpioInit();      /* ... then unlock LPM5 */

    potWrite(A.potCs, A.potTap);  potWrite(B.potCs, B.potTap);
    dacWrite(A.dacAddr, A.dacCode); dacWrite(B.dacAddr, B.dacCode);

    uartPuts("adcA,adcB,dacA,dacB\r\n");

    volatile unsigned long d;
    while (1){
        baselineUpdate(&A);
        baselineUpdate(&B);
        uartPutU16(adcRead(A.inch)); uartPutc(',');
        uartPutU16(adcRead(B.inch)); uartPutc(',');
        uartPutU16(A.dacCode);       uartPutc(',');
        uartPutU16(B.dacCode);       uartPuts("\r\n");
        for (d=0; d<160000; d++) ;   /* ~50 Hz */
    }
}
