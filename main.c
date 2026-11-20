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

#define SCREEN_W 159U
#define SCREEN_H 127U
#define MAX_FORCE 1000U
#define FORCE_RATE 100U
#define EMG_LCD_REFRESH_REPORTS 1U   /* 4 x 50 ms = approximately 200 ms */
#define RUN_FEEDBACK_SELF_TEST 1    /* Change to 0 after verifying LEDs/buzzer */

uint16_t colorFG = BLACK;
uint16_t colorBG = CYAN;

volatile uint8_t UpFlag = 0;
volatile uint8_t DownFlag = 0;
uint16_t set_force = 0;

/* UP = PB4 / PCINT4, DOWN = PD7 / PCINT23 (both active-low). */
void buttons_init(void)
{
    DDRB &= (uint8_t)~(1U << DDB4);
    PORTB |= (1U << PORTB4);

    DDRD &= (uint8_t)~(1U << DDD7);
    PORTD |= (1U << PORTD7);

    /* Enable only Port B and Port D pin-change groups. */
    PCMSK0 |= (1U << PCINT4);
    PCMSK2 |= (1U << PCINT23);
    PCICR |= (1U << PCIE0) | (1U << PCIE2);

    /* PC5 is intentionally NOT configured as a button (I2C SCL). */
    sei();
}

void UART_init(void)
{
    UBRR0H = 0;
    UBRR0L = 103;  // 9600 baud at 16 MHz

    UCSR0A = 0;
    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00) | (1 << USBS0);
}

void UART_send(char c)
{
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = c;
}

void UART_print(const char *str)
{
    while (*str)
    {
        UART_send(*str++);
    }
}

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
    char buf[24];

    if (set_force == previous_force)
        return;

    previous_force = set_force;
    snprintf(buf, sizeof(buf), "Squeeze Force:%4u", (unsigned)set_force);
    LCD_drawString(2, SCREEN_H - 50, buf, colorFG, colorBG);
}

void force_set(void)
{
    if (UpFlag) {
        _delay_ms(30);
        UpFlag = 0;

        if (!(PINB & (1U << PINB4))) {
            if (set_force < MAX_FORCE)
                set_force += FORCE_RATE;
            display_force();
        }
    }
    else if (DownFlag) {
        _delay_ms(30);
        DownFlag = 0;

        if (!(PIND & (1U << PIND7))) {
            if (set_force > 0U)
                set_force -= FORCE_RATE;
            display_force();
        }
    }
}

void EMG_send(uint16_t value)
{
    char buf[8];

    snprintf(buf, sizeof(buf), "%u\n", (unsigned)value);
    UART_print(buf);
}

ISR(PCINT0_vect)
{
    if (!(PINB & (1U << PINB4)))
        UpFlag = 1;
}

ISR(PCINT2_vect)
{
    if (!(PIND & (1U << PIND7)))
        DownFlag = 1;
}

void Initialize(void)
{
    lcd_init();       /* SPI display and Timer0 backlight */
    emg_init();       /* ADC0 and Timer1: 1 kHz sampling */
    feedback_init();  /* LEDs and buzzer Timer2 */
    buttons_init();   /* Enables global interrupts */
    screen_init();
    display_force();
    UART_init();
}

#if RUN_FEEDBACK_SELF_TEST
static void feedback_self_test(void)
{
    /* Synthetic forces: tests LEDs and buzzer, NOT a real force measurement. */
    feedback_update(0.0f, 50.0f);   /* Below target -> PD2 LED */
    _delay_ms(1000);
    feedback_update(50.0f, 50.0f);  /* At target -> PD3 LED + 100 ms beep */
    _delay_ms(1000);
    feedback_update(75.0f, 50.0f);  /* Above target -> PD4 LED */
    _delay_ms(1000);
    feedback_update(50.0f, 50.0f);  /* Return to target -> PD3 LED + beep */
    _delay_ms(1000);
}
#endif

int main(void)
{
    uint16_t emg_raw = 0;
    uint16_t emg_avg = 0;
    uint8_t refresh_count = 0;
    char emg_text[22];

    Initialize();

#if RUN_FEEDBACK_SELF_TEST
    feedback_self_test();
#endif

    LCD_drawString(2, SCREEN_H - 34,
                   "EMG avg: ----", colorFG, colorBG);

    while (1) {
        force_set();

        /* emg.c makes a new 50-sample report approximately every 50 ms. */
        if (emg_take_report(&emg_raw, &emg_avg)) {
            refresh_count++;

            if (refresh_count >= EMG_LCD_REFRESH_REPORTS) {
                refresh_count = 0;
                snprintf(emg_text, sizeof(emg_text),
                         "EMG avg: %4u  ", (unsigned)emg_avg);
                LCD_drawBlock(
                2, SCREEN_H - 34,
                SCREEN_W - 1, SCREEN_H - 27,
                colorBG
                );

                LCD_drawString(
                    2, SCREEN_H - 34,
                    emg_text,
                    colorFG, colorBG
                );

                EMG_send(emg_avg);
            }
        }
    }
}
