/*
 * File:   main.c
 * Author: jbusc
 *
 * Created on November 13, 2026, 11:00 AM
 */

#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdio.h>

#include "lib/ST7735.h"
#include "lib/LCD_GFX.h"
#include "feedback.h"
#include "emg.h"

#define SCREEN_W     159U  /* largest x coordinate */
#define SCREEN_H     127U  /* largest y coordinate */
#define MAX_FORCE    1000U
#define FORCE_RATE   100U
#define EMG_LCD_REFRESH_REPORTS  4U  /* 4 x 50 ms = about 200 ms */

uint16_t colorFG = BLACK;
uint16_t colorBG = CYAN;

volatile uint8_t UpFlag = 0;
volatile uint8_t DownFlag = 0;
uint16_t set_force = 0;

/* Active-low buttons: PB4 increases, PC5 decreases the target. */
void buttons_init(void)
{
    DDRB &= (uint8_t)~(1U << DDB4);
    PORTB |= (1U << PORTB4);

    DDRC &= (uint8_t)~(1U << DDC5);
    PORTC |= (1U << PORTC5);

    PCICR |= (1U << PCIE0) | (1U << PCIE1);
    PCMSK0 |= (1U << PCINT4);
    PCMSK1 |= (1U << PCINT13);

    sei();  /* Enable Timer1/ADC and button interrupts. */
}

void screen_init(void)
{
    /* Explicitly clear the full screen to avoid old-message artifacts. */
    LCD_setScreen(colorBG);
    LCD_drawString(2, 12, "GripGuru", colorFG, colorBG);
    LCD_drawString(2, 32, "Set your target", colorFG, colorBG);
    LCD_drawString(2, SCREEN_H - 10, "- Force", colorFG, colorBG);
    LCD_drawString(SCREEN_W - 72, SCREEN_H - 10,
                   "+ Force", colorFG, colorBG);
}

void display_force(void)
{
    static uint16_t previous_force = 0xFFFFU; /* Force first draw. */
    char buf[24];

    if (set_force == previous_force) {
        return;
    }
    previous_force = set_force;

    /* Fixed-width numeric text erases the previous value. Fits 160px LCD. */
    snprintf(buf, sizeof(buf), "Squeeze Force:%4u", (unsigned)set_force);
    LCD_drawString(2, SCREEN_H - 50, buf, colorFG, colorBG);
}

void force_set(void)
{
    /* Do not redraw the same string on every iteration. */
    if (UpFlag) {
        _delay_ms(30);
        UpFlag = 0;

        if (!(PINB & (1U << PINB4))) {
            if (set_force < MAX_FORCE) {
                set_force += FORCE_RATE;
            }
            display_force();
        }
    }
    else if (DownFlag) {
        _delay_ms(30);
        DownFlag = 0;

        if (!(PINC & (1U << PINC5))) {
            if (set_force > 0U) {
                set_force -= FORCE_RATE;
            }
            display_force();
        }
    }
}

ISR(PCINT0_vect)
{
    if (!(PINB & (1U << PINB4))) {
        UpFlag = 1;
    }
}

ISR(PCINT1_vect)
{
    if (!(PINC & (1U << PINC5))) {
        DownFlag = 1;
    }
}

void Initialize(void)
{
    lcd_init();        /* SPI + Timer0 LCD backlight. */
    emg_init();        /* ADC0 + Timer1, replaces Joey's old ADC_init(). */
    feedback_init();   /* Set up LEDs and buzzer on Timer2. */
    buttons_init();    /* Enables global interrupts. */
    screen_init();
    display_force();   /* Display target once at startup. */
}

int main(void)
{
    uint16_t emg_raw = 0;
    uint16_t emg_avg = 0;
    uint8_t refresh_count = 0;
    char emg_text[22];

    Initialize();

    // TEST 1: Force below target -> LED1
    feedback_update(0.0f, 50.0f);
    _delay_ms(1000);

    // TEST 2: Force within target -> LED2 + buzzer
    feedback_update(50.0f, 50.0f);
    _delay_ms(1000);

    // TEST 3: Force above target -> LED3
    feedback_update(75.0f, 50.0f);
    _delay_ms(1000);

    // TEST 4: Return to target -> LED2 + buzzer
    feedback_update(50.0f, 50.0f);
    _delay_ms(1000);
    
    /* This version intentionally does NOT call feedback_update():
       no measured force is available until Jeshnu's I2C sensor works.
       Do not use EMG as a substitute for measured grip force. */
    LCD_drawString(2, SCREEN_H - 34, "EMG avg: ----", colorFG, colorBG);

    while (1) {
        force_set();

        /* emg.c supplies one 50-sample report about every 50 ms. */
        if (emg_take_report(&emg_raw, &emg_avg)) {
            refresh_count++;

            if (refresh_count >= EMG_LCD_REFRESH_REPORTS) {
                refresh_count = 0;
                snprintf(emg_text, sizeof(emg_text),
                         "EMG avg: %4u  ", (unsigned)emg_avg);
                LCD_drawString(2, SCREEN_H - 34,
                               emg_text, colorFG, colorBG);
            }
        }
    }
}
