/* 
 * File:   feedbackSandbox.c
 * Author: kelul
 *
 * Created on November 13, 2026, 12:32 PM
 */

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>
#include <stdint.h>

#define LED_LOW       PD2
#define LED_TARGET    PD3
#define LED_HIGH      PD4
#define BUZZER_PIN    PD5

#define LED_MASK ((1 << LED_LOW) | \
                  (1 << LED_TARGET) | \
                  (1 << LED_HIGH))

#define FORCE_TOLERANCE_N 5.0f
#define PASSIVE_BUZZER 1
#define BUZZER_BEEP_TICKS 200

/* Timer2: 16 MHz / 64 / (124 + 1) = 2,000 interrupts/s.
 * The passive buzzer pin is toggled every interrupt -> 1 kHz tone.
 * 200 interrupts gives one 100 ms beep.
 */
#define BUZZER_BEEP_TICKS 200

static volatile uint8_t buzzer_ticks_remaining = 0;

typedef enum {
    FORCE_BELOW,
    FORCE_ON_TARGET,
    FORCE_ABOVE
} FeedbackState;

static FeedbackState previous_state = FORCE_BELOW;

void feedback_init(void)
{
    /* Configure LED outputs and buzzer's MOSFET gate as outputs. */
    DDRD |= LED_MASK | (1 << BUZZER_PIN);
    PORTD &= ~(LED_MASK | (1 << BUZZER_PIN));

    /* Timer2 in CTC mode, prescaler = 64, compare match at 124. */
    TCCR2A = (1 << WGM21);
    TCCR2B = (1 << CS22);
    OCR2A = 124;
    TIMSK2 &= ~(1 << OCIE2A); /* Enable only during a beep. */
}

static void buzzer_beep(void)
{
    /* The counter is 8-bit, so this assignment is atomic on the AVR. */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        PORTD &= ~(1 << BUZZER_PIN);
        buzzer_ticks_remaining = BUZZER_BEEP_TICKS;
        TCNT2 = 0;
        TIFR2 = (1 << OCF2A); /* Clear any pending Timer2 compare flag. */
        TIMSK2 |= (1 << OCIE2A);
    }
}

ISR(TIMER2_COMPA_vect)
{
    if (buzzer_ticks_remaining > 0) {
#if PASSIVE_BUZZER
        /* Writing 1 to PIND5 toggles PORTD5 on this AVR. */
        PIND = (1 << BUZZER_PIN);
#else
        PORTD |= (1 << BUZZER_PIN);
#endif
        buzzer_ticks_remaining--;
    }

    if (buzzer_ticks_remaining == 0) {
        TIMSK2 &= ~(1 << OCIE2A);
        PORTD &= ~(1 << BUZZER_PIN);
    }
}

void feedback_update(float measured_force_N, float target_force_N)
{
    FeedbackState current_state;
    uint8_t selected_led;

    if (measured_force_N < target_force_N - FORCE_TOLERANCE_N) {
        current_state = FORCE_BELOW;
        selected_led = (1 << LED_LOW);
    }
    else if (measured_force_N > target_force_N + FORCE_TOLERANCE_N) {
        current_state = FORCE_ABOVE;
        selected_led = (1 << LED_HIGH);
    }
    else {
        current_state = FORCE_ON_TARGET;
        selected_led = (1 << LED_TARGET);
    }

    /* Keep all non-LED PORTD bits, especially the buzzer PD5, unchanged. */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        PORTD = (PORTD & ~LED_MASK) | selected_led;
    }

    /* Beep once on ENTERING the target band, not on every update. */
    if (current_state == FORCE_ON_TARGET && previous_state != FORCE_ON_TARGET) {
        buzzer_beep();
    }
    previous_state = current_state;
}

/* Standalone demo; replace this synthetic data with the force sensor later. */
int main(void)
{
    static const float example_forces_N[] = {
        0.0f, 25.0f, 44.0f, 48.0f, 50.0f, 58.0f, 75.0f, 51.0f, 0.0f
    };
    const float target_force_N = 50.0f;
    const uint8_t sample_count = sizeof(example_forces_N) / sizeof(example_forces_N[0]);

    feedback_init();
    sei(); /* Allow Timer2 to drive the buzzer tone. */

    while (1) {
        for (uint8_t i = 0; i < sample_count; i++) {
            feedback_update(example_forces_N[i], target_force_N);

            /* 600 ms per sample, while the buzzer runs via interrupts. */
            for (uint8_t j = 0; j < 60; j++) {
                _delay_ms(10);
            }
        }
    }
}
