/* GripGuru Sprint 2: MyoWare 2.0 EMG envelope acquisition.
 * VIN -> regulated 5 V; GND -> GND; ENV -> PC0/ADC0.
 *
 * Safety: Never connect skin electrodes while connected to an ordinary
 * non-isolated USB computer/programmer. Verify appropriate isolation
 * with the teaching team before any human-contact test.
 */

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include "emg.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>

#define EMG_REPORT_SAMPLES 50U

static volatile uint32_t sample_sum = 0;
static volatile uint8_t sample_count = 0;
static volatile uint16_t report_raw = 0;
static volatile uint16_t report_avg = 0;
static volatile uint8_t report_ready = 0;
/* Monotonic milliseconds from the same Timer1 tick that initiates EMG ADC. */
static volatile uint32_t emg_uptime_ms = 0;

void emg_init(void)
{
    /* PC0 is an analog input. No internal pull-up. */
    DDRC &= (uint8_t)~(1U << DDC0);
    PORTC &= (uint8_t)~(1U << PORTC0);

    /* Enable ADC, AVCC reference, ADC0 channel, no auto trigger. */
    PRR0 &= (uint8_t)~(1U << PRADC);
    ADCSRA = 0; /* IMPORTANT: clear previous ADC free-running setup. */
    ADMUX = (1U << REFS0); /* AVCC, right-adjusted result, ADC0. */
    ADCSRB = 0;
    DIDR0 |= (1U << ADC0D);
    ADCSRA = (1U << ADEN) | (1U << ADIE) |
             (1U << ADPS2) | (1U << ADPS1) | (1U << ADPS0);

    sample_sum = 0;
    sample_count = 0;
    report_raw = 0;
    report_avg = 0;
    report_ready = 0;
    emg_uptime_ms = 0;

    /* Timer1: 16 MHz / 64 / (249+1) = 1 kHz. */
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;
    OCR1A = 249;
    TIFR1 = (1U << OCF1A); /* Clear pending compare flag. */
    TIMSK1 |= (1U << OCIE1A);
    TCCR1B = (1U << WGM12) | (1U << CS11) | (1U << CS10);

    /* Caller must enable global interrupts via sei() once initialized. */
}

ISR(TIMER1_COMPA_vect)
{
    /* ADC clock = 125 kHz; conversion completes in approximately 104 us. */
    emg_uptime_ms++;
    ADCSRA |= (1U << ADSC);
}

ISR(ADC_vect)
{
    uint16_t current = ADC;
    sample_sum += current;
    sample_count++;

    if (sample_count >= EMG_REPORT_SAMPLES) {
        report_raw = current;
        report_avg = (uint16_t)(sample_sum / EMG_REPORT_SAMPLES);
        sample_sum = 0;
        sample_count = 0;
        report_ready = 1;
    }
}

uint8_t emg_take_report(uint16_t *raw_adc, uint16_t *avg50_adc)
{
    uint8_t have_report = 0;
    if (!raw_adc || !avg50_adc) {
        return 0;
    }

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        if (report_ready) {
            *raw_adc = report_raw;
            *avg50_adc = report_avg;
            report_ready = 0;
            have_report = 1;
        }
    }
    return have_report;
}

/* Atomic read: 32-bit access is not inherently atomic on 8-bit AVR. */
uint32_t emg_millis(void)
{
    uint32_t value;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        value = emg_uptime_ms;
    }
    return value;
}
