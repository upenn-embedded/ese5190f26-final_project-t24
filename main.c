/*
 * File:   main.c
 * Author: jbusc
 *
 * Created on November 13, 2026, 11:00 AM
 */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "lib/ST7735.h"
#include "lib/LCD_GFX.h"
#include "emg.h"
#include "feedback.h"
#include "force_sensor.h"
#include "hold_timer.h"
#include "telemetry.h"

#define SCREEN_W 159U
#define SCREEN_H 127U
#define MAX_FORCE_TENTHS_N 1000U
#define FORCE_STEP_TENTHS_N 100U
#define FORCE_PERIOD_MS 100UL
#define EMG_LCD_REFRESH_REPORTS 4U
#define RUN_FEEDBACK_SELF_TEST 0U

static uint16_t colorFG = BLACK;
static uint16_t colorBG = CYAN;

volatile uint8_t UpFlag = 0U;
volatile uint8_t DownFlag = 0U;
static uint16_t set_force = 0U;  /* 0..1000 = 0..100 N */

void buttons_init(void)
{
    DDRB &= (uint8_t)~(1U << DDB4);  /* PB4 UP */
    PORTB |= (1U << PORTB4);
    DDRD &= (uint8_t)~(1U << DDD7);  /* PD7 DOWN */
    PORTD |= (1U << PORTD7);
    PCMSK0 |= (1U << PCINT4);
    PCMSK2 |= (1U << PCINT23);
    PCICR |= (1U << PCIE0) | (1U << PCIE2);
}

void screen_init(void)
{
    LCD_setScreen(colorBG);
    LCD_drawString(2, 12, "GripGuru", colorFG, colorBG);
    LCD_drawString(2, 32, "Set your target", colorFG, colorBG);
    LCD_drawString(2, SCREEN_H - 10, "- Force", colorFG, colorBG);
    LCD_drawString(SCREEN_W - 72, SCREEN_H - 10, "+ Force", colorFG, colorBG);
}

static void display_target(void)
{
    static uint16_t last_displayed = 0xFFFFU;
    char text[20];
    if (last_displayed == set_force) return;
    last_displayed = set_force;
    snprintf(text, sizeof(text), "Target:%3u N    ",
             (unsigned)(set_force / 10U));
    LCD_drawString(2, 76, text, colorFG, colorBG);
}

static void display_actual(uint8_t valid, float force_n)
{
    static uint16_t last_value = 0xFFFFU;
    static uint8_t last_valid = 2U;
    uint16_t rounded;
    char text[20];

    if (!valid) {
        if (last_valid == 0U) return;
        LCD_drawString(2, 60, "Force: ERR       ", colorFG, colorBG);
        last_valid = 0U;
        return;
    }
    rounded = (uint16_t)(force_n + 0.5f);
    if (last_valid == 1U && last_value == rounded) return;
    last_value = rounded;
    last_valid = 1U;
    snprintf(text, sizeof(text), "Force:%3u N      ", (unsigned)rounded);
    LCD_drawString(2, 60, text, colorFG, colorBG);
}

/* Only draw when text changes to avoid SPI overload / LCD freezes. */
static void display_hold(const HoldTimer *hold, uint32_t now_ms,
                         uint8_t sensor_valid)
{
    static char last_text[20] = "";
    char text[20];
    uint16_t half_seconds;

    if (set_force == 0U) {
        snprintf(text, sizeof(text), "Hold: set target  ");
    } else if (!sensor_valid) {
        snprintf(text, sizeof(text), "Hold: sensor ERR  ");
    } else if (hold->status == HOLD_COMPLETE) {
        snprintf(text, sizeof(text), "Target achieved!  ");
    } else if (hold->status == HOLD_ACTIVE) {
        half_seconds = (uint16_t)(hold_timer_elapsed_ms(hold, now_ms) / 500U);
        snprintf(text, sizeof(text), "Hold:%u.%u / 5.0s   ",
                 (unsigned)(half_seconds / 2U),
                 (unsigned)((half_seconds % 2U) * 5U));
    } else {
        snprintf(text, sizeof(text), "Hold: 0.0 / 5.0s  ");
    }

    if (strcmp(last_text, text) == 0) return;
    LCD_drawString(2, 44, text, colorFG, colorBG);
    strcpy(last_text, text); /* Both are bounded arrays of 20 chars. */
}

/* Returns 1 if the user changed the target. */
static uint8_t handle_force_buttons(void)
{
    uint16_t before = set_force;
    if (UpFlag) {
        _delay_ms(30);
        UpFlag = 0U;
        if (!(PINB & (1U << PINB4)) && set_force < MAX_FORCE_TENTHS_N)
            set_force += FORCE_STEP_TENTHS_N;
    } else if (DownFlag) {
        _delay_ms(30);
        DownFlag = 0U;
        if (!(PIND & (1U << PIND7)) && set_force > 0U)
            set_force -= FORCE_STEP_TENTHS_N;
    }
    if (before != set_force) {
        display_target();
        return 1U;
    }
    return 0U;
}

ISR(PCINT0_vect)
{
    if (!(PINB & (1U << PINB4))) UpFlag = 1U;
}

ISR(PCINT2_vect)
{
    if (!(PIND & (1U << PIND7))) DownFlag = 1U;
}

#if RUN_FEEDBACK_SELF_TEST
static void feedback_self_test(void)
{
    feedback_update(0.0f, 50.0f);
    _delay_ms(1000);
    feedback_update(50.0f, 50.0f);
    _delay_ms(1000);
    feedback_update(75.0f, 50.0f);
    _delay_ms(1000);
    feedback_update(50.0f, 50.0f);
    _delay_ms(1000);
    feedback_clear();
}
#endif

static void Initialize(void)
{
    cli();
    lcd_init();
    emg_init();      /* ADC0 + Timer1: unchanged 1 kHz EMG sampler */
    feedback_init(); /* Timer2 */
    buttons_init();  /* PB4/PD7; PC5 reserved for I2C SCL */
    force_sensor_init();
    telemetry_init();      /* PD1 USART0 TX; 57600 baud, 8N1 */
    sei();
    screen_init();
    display_target();
    display_actual(0U, 0.0f);
}

int main(void)
{
    HoldTimer hold;
    uint16_t emg_raw = 0U;
    uint16_t emg_avg = 0U;
    uint16_t force_counts = 0U;
    uint8_t emg_refresh_count = 0U;
    uint8_t force_valid = 0U;
    uint8_t emg_seen = 0U;
    uint8_t on_target = 0U;
    float force_n = 0.0f;
    uint32_t last_force_ms;
    uint32_t now_ms;
    HoldStatus previous_status;
    char emg_text[20];

    hold_timer_init(&hold);
    Initialize();
#if RUN_FEEDBACK_SELF_TEST
    feedback_self_test();
#endif
    LCD_drawString(2, 94, "EMG avg: ----   ", colorFG, colorBG);
    display_hold(&hold, emg_millis(), 0U);
    last_force_ms = emg_millis();

    while (1) {
        if (handle_force_buttons()) {
        hold_timer_reset(&hold);
        feedback_clear();
        display_hold(&hold, emg_millis(), force_valid);
    }

        now_ms = emg_millis();
        if ((uint32_t)(now_ms - last_force_ms) >= FORCE_PERIOD_MS) {
            /* Request fresh force ~every 100 ms, independent of LCD refresh. */
            last_force_ms = now_ms;
            force_valid = force_sensor_read_newtons(&force_n, &force_counts);
            now_ms = emg_millis(); /* Timestamp after fresh measurement completes. */

            previous_status = hold.status;
            hold_timer_update(&hold, now_ms, force_valid, force_n, set_force);

            on_target = (uint8_t)(force_valid && set_force > 0U &&
                force_n >= (float)set_force / 10.0f - HOLD_TOLERANCE_N &&
                force_n <= (float)set_force / 10.0f + HOLD_TOLERANCE_N);

            /* One synchronized snapshot per fresh force reading.
             * Send BEFORE slow LCD writes. EMG is the most recent
             * 50-sample average, not a raw 1 kHz stream.
             */
            if (emg_seen) {
                telemetry_send(now_ms, emg_avg, force_n, set_force,
                               force_valid, on_target,
                               (uint8_t)(hold.status == HOLD_COMPLETE));
            }

            if (force_valid) {
                display_actual(1U, force_n);
                if (set_force > 0U)
                    feedback_update(force_n, (float)set_force / 10.0f);
                else
                    feedback_clear();
            } else {
                display_actual(0U, 0.0f);
                feedback_clear();
            }

            if (previous_status != HOLD_COMPLETE &&
                hold.status == HOLD_COMPLETE) {
                feedback_hold_complete(); /* Second beep after full 5-second hold. */
            }
            display_hold(&hold, now_ms, force_valid);
        }

        /* EMG stays live at 1kHz; LCD shows its 50-sample average. */
        if (emg_take_report(&emg_raw, &emg_avg)) {
            emg_seen = 1U;
            if (++emg_refresh_count >= EMG_LCD_REFRESH_REPORTS) {
                emg_refresh_count = 0U;
                snprintf(emg_text, sizeof(emg_text),
                         "EMG avg:%4u   ", (unsigned)emg_avg);
                LCD_drawString(2, 94, emg_text, colorFG, colorBG);
            }
        }
    }
}
