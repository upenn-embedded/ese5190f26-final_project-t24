/* GripGuru feedback hardware: PD2/PD3/PD4 LEDs, PD5 passive buzzer MOSFET.
 * ATmega328PB 16 MHz, Timer2 interrupt when entering +/-5 N target band.
 */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdint.h>
#include "feedback.h"

#define LED_LOW       PD2
#define LED_TARGET    PD3
#define LED_HIGH      PD4
#define BUZZER_PIN    PD5
#define LED_MASK ((1U << LED_LOW) | (1U << LED_TARGET) | (1U << LED_HIGH))
#define FORCE_TOLERANCE_N 5.0f
#define BUZZER_BEEP_TICKS 200U

static volatile uint8_t buzzer_ticks_remaining = 0;
typedef enum { FORCE_BELOW, FORCE_ON_TARGET, FORCE_ABOVE } FeedbackState;
static FeedbackState previous_state = FORCE_BELOW;

void feedback_init(void)
{
    DDRD |= (uint8_t)(LED_MASK | (1U << BUZZER_PIN));
    PORTD &= (uint8_t)~(LED_MASK | (1U << BUZZER_PIN));
    TCCR2A = (1U << WGM21);
    TCCR2B = (1U << CS22); /* 16MHz/64/(124+1) = 2000 Hz */
    OCR2A = 124U;
    TIMSK2 &= (uint8_t)~(1U << OCIE2A);
    buzzer_ticks_remaining = 0U;
    previous_state = FORCE_BELOW;
}

void feedback_clear(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        TIMSK2 &= (uint8_t)~(1U << OCIE2A);
        buzzer_ticks_remaining = 0U;
        PORTD &= (uint8_t)~(LED_MASK | (1U << BUZZER_PIN));
    }
    previous_state = FORCE_BELOW;
}

static void buzzer_beep(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        PORTD &= (uint8_t)~(1U << BUZZER_PIN);
        buzzer_ticks_remaining = BUZZER_BEEP_TICKS;
        TCNT2 = 0U;
        TIFR2 = (1U << OCF2A);
        TIMSK2 |= (1U << OCIE2A);
    }
}

ISR(TIMER2_COMPA_vect)
{
    if (buzzer_ticks_remaining != 0U) {
        PIND = (1U << BUZZER_PIN); /* AVR write-one-to-toggle */
        buzzer_ticks_remaining--;
    }
    if (buzzer_ticks_remaining == 0U) {
        TIMSK2 &= (uint8_t)~(1U << OCIE2A);
        PORTD &= (uint8_t)~(1U << BUZZER_PIN);
    }
}

void feedback_update(float measured_force_N, float target_force_N)
{
    FeedbackState state;
    uint8_t led;
    if (measured_force_N < (target_force_N - FORCE_TOLERANCE_N)) {
        state = FORCE_BELOW;
        led = (1U << LED_LOW);
    } else if (measured_force_N > (target_force_N + FORCE_TOLERANCE_N)) {
        state = FORCE_ABOVE;
        led = (1U << LED_HIGH);
    } else {
        state = FORCE_ON_TARGET;
        led = (1U << LED_TARGET);
    }
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        PORTD = (uint8_t)((PORTD & (uint8_t)~LED_MASK) | led);
    }
    if (state == FORCE_ON_TARGET && previous_state != FORCE_ON_TARGET)
        buzzer_beep();
    previous_state = state;
}

/* Beep a second time once the user has held target for the full 5 seconds.
 * Same 100 ms beep hardware as the on-target entry cue.
 */
void feedback_hold_complete(void)
{
    buzzer_beep();
}
