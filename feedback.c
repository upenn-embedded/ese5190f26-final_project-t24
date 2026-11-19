/*
 * GripGuru - User Feedback Module
 * Author: Kelu Liu
 * Target: ATmega328PB, 16 MHz
 *
 * LED_LOW = PD7 to match the working rewire from PD2.
 * Set to PD2 if your physical LED1 is wired to PD2 instead.
 * PD5 drives the gate of an NMOS, NOT the buzzer directly.
 */

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdint.h>
#include "feedback.h"

#define LED_LOW        PD2
#define LED_TARGET     PD3
#define LED_HIGH       PD4
#define BUZZER_PIN     PD5

#define LED_MASK ((1 << LED_LOW) | (1 << LED_TARGET) | (1 << LED_HIGH))
#define FORCE_TOLERANCE_N 5.0f
#define PASSIVE_BUZZER 1
#define BUZZER_BEEP_TICKS 200u

/* Timer2: 16 MHz / 64 / (124 + 1) = 2000 interrupts/s.
 * Toggling PD5 every interrupt produces a 1 kHz square wave.
 * 200 interrupts produce a 100 ms tone.
 * Timer0 remains available for the LCD backlight.
 */
static volatile uint8_t buzzer_ticks_remaining = 0;

typedef enum {
    FORCE_BELOW,
    FORCE_ON_TARGET,
    FORCE_ABOVE
} FeedbackState;

static FeedbackState previous_state = FORCE_BELOW;

void feedback_init(void)
{
    DDRD |= LED_MASK | (1 << BUZZER_PIN);
    PORTD &= (uint8_t)~(LED_MASK | (1 << BUZZER_PIN));

    TCCR2A = (1 << WGM21);  /* Timer2 CTC mode */
    TCCR2B = (1 << CS22);   /* prescaler = 64 */
    OCR2A = 124;
    TIMSK2 &= (uint8_t)~(1 << OCIE2A);
    buzzer_ticks_remaining = 0;
    previous_state = FORCE_BELOW;
}

static void buzzer_beep(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        PORTD &= (uint8_t)~(1 << BUZZER_PIN);
        buzzer_ticks_remaining = BUZZER_BEEP_TICKS;
        TCNT2 = 0;
        TIFR2 = (1 << OCF2A);
        TIMSK2 |= (1 << OCIE2A);
    }
}

ISR(TIMER2_COMPA_vect)
{
    if (buzzer_ticks_remaining > 0) {
#if PASSIVE_BUZZER
        PIND = (1 << BUZZER_PIN);   /* Write-one-to-toggle on PD5 */
#else
        PORTD |= (1 << BUZZER_PIN);
#endif
        buzzer_ticks_remaining--;
    }

    if (buzzer_ticks_remaining == 0) {
        TIMSK2 &= (uint8_t)~(1 << OCIE2A);
        PORTD &= (uint8_t)~(1 << BUZZER_PIN);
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

    /* Keep buzzer PD5 and other PORTD pins unchanged. */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        PORTD = (PORTD & (uint8_t)~LED_MASK) | selected_led;
    }

    /* Beep on entry, not continuously inside target band. */
    if (current_state == FORCE_ON_TARGET && previous_state != FORCE_ON_TARGET) {
        buzzer_beep();
    }
    previous_state = current_state;
}
