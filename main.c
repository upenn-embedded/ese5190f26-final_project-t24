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

#include "lib/ST7735.h"
#include "lib/LCD_GFX.h"
#include "feedback.h"
#include "emg.h"
#include "force_sensor.h"

#define SCREEN_W 159U
#define SCREEN_H 127U
#define MAX_FORCE 1000U                 /* 100.0 N, in 0.1 N units */
#define FORCE_RATE 100U                 /* 10.0 N per press */
#define EMG_LCD_REFRESH_REPORTS 4U      /* ~200 ms, avoid heavy LCD redraw */
#define FORCE_READ_EVERY_REPORTS 2U     /* ~100 ms, nominal 10 Hz */
#define RUN_FEEDBACK_SELF_TEST 0U       /* 1: synthetic 4s LED/buzzer test */

uint16_t colorFG = BLACK;
uint16_t colorBG = CYAN;
volatile uint8_t UpFlag = 0U;
volatile uint8_t DownFlag = 0U;
uint16_t set_force = 0U;

/* ---------------- BUTTONS ---------------- */
void buttons_init(void)
{
    /* Active-low input with internal pull-up. */
    DDRB &= (uint8_t)~(1U << DDB4);
    PORTB |= (1U << PORTB4);
    DDRD &= (uint8_t)~(1U << DDD7);
    PORTD |= (1U << PORTD7);

    /* Enable PB4 / PCINT4, PD7 / PCINT23 only. Leave PC5 for SCL. */
    PCMSK0 |= (1U << PCINT4);
    PCMSK2 |= (1U << PCINT23);
    PCICR |= (1U << PCIE0) | (1U << PCIE2);
}

/* ---------------- UART0 ---------------- */
void UART_init(void)
{
    /* 16 MHz / (16 * (103 + 1)) = 9615 baud, ~0.16% high. */
    UBRR0H = 0U;
    UBRR0L = 103U;
    UCSR0A = 0U;
    UCSR0B = (1U << TXEN0);
    UCSR0C = (1U << UCSZ01) | (1U << UCSZ00); /* 8N1 */
}

void UART_send(char c)
{
    while (!(UCSR0A & (1U << UDRE0))) { }
    UDR0 = (uint8_t)c;
}

void UART_print(const char *str)
{
    while (*str != '\0') UART_send(*str++);
}

void EMG_send(uint16_t value)
{
    char buf[10];
    snprintf(buf, sizeof(buf), "%u\r\n", (unsigned)value);
    UART_print(buf);
}

/* ---------------- LCD ---------------- */
void screen_init(void)
{
    LCD_setScreen(colorBG);
    LCD_drawString(2, 12, "GripGuru", colorFG, colorBG);
    LCD_drawString(2, 32, "Set your target", colorFG, colorBG);
    LCD_drawString(2, SCREEN_H - 10, "- Force", colorFG, colorBG);
    LCD_drawString(SCREEN_W - 72, SCREEN_H - 10,
                   "+ Force", colorFG, colorBG);
}

void display_force(void)
{
    static uint16_t previous_force = 0xFFFFU;
    char buf[22];
    if (set_force == previous_force) return;
    previous_force = set_force;

    /* 'Target' is the button-selected desired force, NOT sensor data. */
    snprintf(buf, sizeof(buf), "Target:%3u N    ",
             (unsigned)(set_force / 10U));
    LCD_drawString(2, 76, buf, colorFG, colorBG);
}

static void display_measured_force(uint8_t valid, float force_N)
{
    static uint8_t previous_valid = 2U;
    static uint16_t previous_rounded = 0xFFFFU;
    char buf[22];
    uint16_t rounded;

    if (!valid) {
        if (previous_valid == 0U) return;
        LCD_drawString(2, 60, "Force: ERR       ", colorFG, colorBG);
        previous_valid = 0U;
        return;
    }

    /* Round N to nearest whole newton for the LCD. */
    rounded = (uint16_t)(force_N + 0.5f);
    if (previous_valid == 1U && previous_rounded == rounded) return;
    previous_valid = 1U;
    previous_rounded = rounded;
    snprintf(buf, sizeof(buf), "Force:%3u N      ", (unsigned)rounded);
    LCD_drawString(2, 60, buf, colorFG, colorBG);
}

void force_set(void)
{
    if (UpFlag) {
        _delay_ms(30);   /* Debounce */
        UpFlag = 0U;
        if (!(PINB & (1U << PINB4))) {
            if (set_force < MAX_FORCE) set_force += FORCE_RATE;
            display_force();
        }
    } else if (DownFlag) {
        _delay_ms(30);
        DownFlag = 0U;
        if (!(PIND & (1U << PIND7))) {
            if (set_force > 0U) set_force -= FORCE_RATE;
            display_force();
            if (set_force == 0U) feedback_clear();
        }
    }
}

ISR(PCINT0_vect)
{
    if (!(PINB & (1U << PINB4))) UpFlag = 1U;
}

ISR(PCINT2_vect)
{
    if (!(PIND & (1U << PIND7))) DownFlag = 1U;
}

/* ---------------- OPTIONAL FEEDBACK HARDWARE TEST ---------------- */
#if RUN_FEEDBACK_SELF_TEST
static void feedback_self_test(void)
{
    feedback_update(0.0f, 50.0f);  _delay_ms(1000); /* PD2 */
    feedback_update(50.0f, 50.0f); _delay_ms(1000); /* PD3 + beep */
    feedback_update(75.0f, 50.0f); _delay_ms(1000); /* PD4 */
    feedback_update(50.0f, 50.0f); _delay_ms(1000); /* PD3 + beep */
    feedback_clear();
}
#endif

/* ---------------- SYSTEM INITIALIZATION ---------------- */
void Initialize(void)
{
    cli();
    lcd_init();             /* SPI + Timer0 LCD backlight */
    emg_init();             /* ADC0 + Timer1: 1 kHz */
    feedback_init();        /* PD2..PD5 + Timer2 */
    buttons_init();         /* PB4 & PD7, no PC5 button */
    force_sensor_init();    /* PC4 SDA / PC5 SCL, 100 kHz */
    UART_init();            /* USART0, 9600 8N1 */
    sei();

    screen_init();
    display_force();
    display_measured_force(0U, 0.0f);
    LCD_drawString(2, 94, "EMG avg: ----   ", colorFG, colorBG);
}

int main(void)
{
    uint16_t emg_raw = 0U;
    uint16_t emg_avg = 0U;
    uint16_t force_counts = 0U;
    uint8_t emg_refresh_count = 0U;
    uint8_t force_report_count = 0U;
    float measured_force_N = 0.0f;
    char emg_text[22];

    Initialize();

#if RUN_FEEDBACK_SELF_TEST
    feedback_self_test();
#endif

    while (1) {
        force_set();

        /* emg.c samples PC0 every 1ms and publishes 50-sample averages. */
        if (emg_take_report(&emg_raw, &emg_avg)) {
            /* Preserve your original UART EMG output; one integer per line. */
            EMG_send(emg_avg);

            /* Try a fresh FX29 reading about every 100ms. */
            if (++force_report_count >= FORCE_READ_EVERY_REPORTS) {
                force_report_count = 0U;

                if (force_sensor_read_newtons(&measured_force_N,
                                              &force_counts)) {
                    display_measured_force(1U, measured_force_N);
                    if (set_force > 0U) {
                        feedback_update(measured_force_N,
                                        (float)set_force / 10.0f);
                    } else {
                        feedback_clear();
                    }
                } else {
                    /* Never use stale force data for user feedback. */
                    display_measured_force(0U, 0.0f);
                    feedback_clear();
                }
            }

            /* Do NOT clear a large rectangle for every EMG report. */
            if (++emg_refresh_count >= EMG_LCD_REFRESH_REPORTS) {
                emg_refresh_count = 0U;
                snprintf(emg_text, sizeof(emg_text),
                         "EMG avg:%4u   ", (unsigned)emg_avg);
                LCD_drawString(2, 94, emg_text, colorFG, colorBG);
            }
        }
    }
}
