#ifndef GRIPGURU_EMG_H
#define GRIPGURU_EMG_H

#include <stdint.h>

/*
 * MyoWare 2.0 ENV -> ATmega328PB PC0/ADC0.
 * Samples at 1,000 Hz with Timer1 CTC; produces a 50-sample average
 * and latest raw sample approximately every 50 ms.
 *
 * Resource ownership: ADC0, ADC_vect, Timer1 compare A ISR.
 * Does not initialize UART or drive LEDs/LCD.
 */
void emg_init(void);

/*
 * Non-blocking: returns 1 once per available 50 ms report; otherwise 0.
 * Both output pointers must be non-NULL. Values are 0..1023 ADC counts.
 * Reports are overwritten if the caller does not consume them in time.
 */
uint8_t emg_take_report(uint16_t *raw_adc, uint16_t *avg50_adc);

/* Read the free-running 1 ms timebase used for EMG sampling. */
uint32_t emg_millis(void);

#endif /* GRIPGURU_EMG_H */
