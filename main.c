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
#include <util/atomic.h>
#include <util/delay.h>
#include <sdtint.h>
#include <stdio.h>
#include <string.h>

#include "lib/ST7735.h"
#include "lib/LCD_GFX.h"
#include "/lib/twi0.h"
#include "/lib/uart.h"

/*values for LCD Screen driver*/
#define SCREEN_W 159
#define SCREEN_H 127

#define MAX_FORCE 1000
#define FORCE_RATE 100

uint16_t colorFG = BLACK;
uint16_t colorBG = CYAN;

volatile uint8_t UpFlag = 0;
volatile uint8_t DownFlag = 0;

uint16_t set_force = 0;

/*Values for Force Feedback control*/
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

uint8_t slave_address = 0x28;

void ADC_init(void) {
    // Setup for ADC (10bit = 0-1023)
    // Clear power reduction bit for ADC
    PRR0 &= ~(1 << PRADC);

    // Select Vref = AVcc
    ADMUX |= (1 << REFS0);
    ADMUX &= ~(1 << REFS1);

    // Set the ADC clock div by 128
    // 16M/128=125kHz
    ADCSRA |= (1 << ADPS0);
    ADCSRA |= (1 << ADPS1);
    ADCSRA |= (1 << ADPS2);

    // Select Channel ADC0 (pin C0)
    ADMUX &= ~(1 << MUX0);
    ADMUX &= ~(1 << MUX1);
    ADMUX &= ~(1 << MUX2);
    ADMUX &= ~(1 << MUX3);

    ADCSRA |= (1 << ADATE); // Autotriggering of ADC

    // Free running mode ADTS[2:0] = 000
    ADCSRB &= ~(1 << ADTS0);
    ADCSRB &= ~(1 << ADTS1);
    ADCSRB &= ~(1 << ADTS2);

    // Disable digital input buffer on ADC pin
    DIDR0 |= (1 << ADC0D);
    DIDR0 |= (1 << ADC1D);

    // Enable ADC
    ADCSRA |= (1 << ADEN);

    // Start conversion
    ADCSRA |= (1 << ADSC);
}

void buttons_init(void)
{
    DDRC &= ~(1 << DDC5);	 // Set PC5 as input (Active LOW switch)
    PORTC |= (1 << PORTC5); 
    
    DDRB &= ~(1 << DDB4);	 // Set PB4 as input (Active LOW switch)
    PORTB |= (1 << PORTB4);    

    DDRD  &= ~(1 << DDD7);   // Set PD7 as input (Active LOW switch)
    PORTD |=  (1 << PORTD7);  
    
    PCICR |= (1 << PCIE0);	 // Enable Pin Change Interrupt for PCINT0-7
    PCMSK0 |= (1 << PCINT4); // Enable Pin Change Interrupt for PB4
    
    PCICR |= (1 << PCIE1);	 // Enable Pin Change Interrupt for PCINT8-14
    PCMSK1 |= (1 << PCINT13); // Enable Pin Change Interrupt for PC5

    PCICR |= (1 << PCIE2);	 // Enable Pin Change Interrupt for PCINT15-21
    PCMSK2 |= (1 << PCINT18); // Enable Pin Change Interrupt for PC5

    PCICR  |= (1 << PCIE2);      // enable pin change group 2 (PCINT16-23, Port D)
    PCMSK2 |= (1 << PCINT23);    // unmask PD7

    sei();
}

void screen_init(void)
{
    LCD_setScreen(colorBG);
    LCD_drawString(2, SCREEN_H - 10, "- Force", colorFG, colorBG);
    LCD_drawString(SCREEN_W - 72, SCREEN_H - 10, "+ Force", colorFG, colorBG);
    LCD_drawString(2, (SCREEN_H + 1) / 2, "Welcome to GripGuru", colorFG, colorBG);
    _delay_ms(2000);
    LCD_drawString(2, (SCREEN_H + 1) / 2, "Welcome to GripGuru", colorBG, colorBG);
    LCD_drawString(2, (SCREEN_H + 1) / 2, "Squeeze until the", colorFG, colorBG);
    LCD_drawString(2, ((SCREEN_H + 1) / 2) + 8, "light turns green", colorFG, colorBG);
    _delay_ms(2000);
    LCD_drawString(2, (SCREEN_H + 1) / 2, "Squeeze until the light is green", colorBG, colorBG);
    LCD_drawString(2, ((SCREEN_H + 1) / 2) + 8, "light turns green", colorBG, colorBG);
    
}

void display_force(void)
{
    char buf[20];

    sprintf(buf, "Squeeze Force: %d", set_force);
    LCD_drawString(2, SCREEN_H - 50, buf, colorFG, colorBG);
}

void clear_force(void)
{
    char buf[20];

    sprintf(buf, "Squeeze Force: %d", set_force);
    LCD_drawString(2, SCREEN_H - 50, buf, colorBG, colorBG);
}


void force_set(void)
{
    display_force();
    if (UpFlag == 1){
        _delay_ms(30);
        UpFlag = 0;
        if (!(PINB & (1 << PINB4))) {
            clear_force();
            if (set_force < MAX_FORCE)  set_force += FORCE_RATE;
            display_force();
        }
    }
    else if (DownFlag){
        _delay_ms(30);
        DownFlag = 0;
        if (!(PINC & (1 << PINC5))) {
            clear_force();
            if (set_force > 0) set_force -= FORCE_RATE;
            display_force();
        }
    }

}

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

float getForce(uint8_t i2c_slave_addr) {
	const float slope = 0.00714285;
	const float intercept = -7.14285;
	uint8_t byteArr[4] = {0};
	uint16_t adcValue = 0;
	float force = 0.0;
	
	uint8_t status = TWI0_Read_Bytes(i2c_slave_addr, byteArr, 4);
	if (status != 0) {
		return 0.0;
	}
	
	adcValue = ((uint16_t)(byteArr[0] & 0x3F) << 8) | (byteArr[1] & 0xFF);
	force = (float)adcValue * slope + intercept;
	
	float force;
}

void EMG_send(int EMG_value)
{
    char buf[8];

    sprintf(buf, "%d", EMG_value);
    UART_send(buf);
}

ISR(PCINT0_vect){
    if (!(PINB & (1 << PINB4))) {       // PB4 pressed (pin is LOW)
        UpFlag = 1;
    }
}

ISR(PCINT1_vect){
    if (!(PINC & (1 << PINC5))) {       // PC5 pressed
        DownFlag = 1;
    }
}

ISR(PCINT2_vect){
    if (!(PIND & (1 << PIND7))) {   // PD7 pressed
        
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



void Initialize()
{
	lcd_init();
    ADC_init();
    buttons_init();
    screen_init();
    feedback_init();
    TWI0_Init(); 
    uart_init();

}

int main(void)
{
	Initialize();

    while (1)
    {
        force_set();
        float force = getForce(slave_address);
        feedback_update(force, (float)set_force);
        if (FORCE_ON_TARGET){
            EMG_send(ADC);
            _delay_ms(50);
        }
    }
}