/*
 * ESE519_Lab4_Pong_Starter.c
 *
 * Created: 9/21/2021 21:21:21 AM
 * Author : J. Ye
 */ 

#define F_CPU 16000000UL


#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <string.h>
#include "lib/ST7735.h"
#include "lib/LCD_GFX.h"

#define SCREEN_W 159
#define SCREEN_H 127

#define MAX_FORCE 1000
#define FORCE_RATE 100

uint16_t colorFG = BLACK;
uint16_t colorBG = CYAN;

volatile uint8_t UpFlag = 0;
volatile uint8_t DownFlag = 0;

uint8_t set_force = 0;


void ADC_init() {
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

void buttons_init()
{
    DDRC &= ~(1 << DDC5);	 // Set PC5 as input (Active LOW switch)
    PORTC |= (1 << PORTC5); 
    
    DDRB &= ~(1 << DDB4);	 // Set PB4 as input (Active LOW switch)
    PORTB |= (1 << PORTB4);    
    
    PCICR |= (1 << PCIE0);	 // Enable Pin Change Interrupt for PCINT0-7
    PCMSK0 |= (1 << PCINT4); // Enable Pin Change Interrupt for PB4
    
    PCICR |= (1 << PCIE1);	 // Enable Pin Change Interrupt for PCINT8-14
    PCMSK1 |= (1 << PCINT13); // Enable Pin Change Interrupt for PC5

    sei();
}

void screen_init()
{
    LCD_setScreen(colorFG);
    LCD_drawString(2, SCREEN_H - 10, "- Force", colorFG, colorBG);
    LCD_drawString(SCREEN_W - 72, SCREEN_H - 10, "+ Force", colorFG, colorBG);
    LCD_drawString(90, (SCREEN_H + 1) / 2, "Welcome to GripGuru", colorFG, colorBG);
    _delay_ms(2000);
    LCD_drawString(90, (SCREEN_H + 1) / 2, "Welcome to GripGuru", colorBG, colorBG);
    LCD_drawString(90, (SCREEN_H + 1) / 2, "Squeeze until the light is green", colorFG, colorBG);
    _delay_ms(2000);
    LCD_drawString(90, (SCREEN_H + 1) / 2, "Squeeze until the light is green", colorBG, colorBG);

}

void display_force()
{
    char buf[16];

    sprintf(buf, "Desired Squeeze Force: %d", set_force)
    LCD_drawString((SCREEN_W + 1) / 2, 10, buf, colorFG, colorBG)
}

void force_set()
{
    if (UpFlag == 1){
        _delay_ms(30);
        UpFlag = 0;
        if (!(PINB & (1 << PINB4))) {
            if (set_force < MAX_FORCE)  set_force += FORCE_RATE;
            display_force();
        }
    }
    else if (DownFlag){
        _delay_ms(30);
        DownFlag = 0;
        if (!(PINC & (1 << PINC5))) {
            if (set_force > 0) set_force -= FORCE_RATE;
            display_force();
        }
    }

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

ISR(PCINT2_vect)
{
    if (!(PIND & (1 << PIND7))) {   // PD7 pressed
        pauseFlag = 1;
    }
}

void Initialize()
{
	lcd_init();
    ADC_init();
    buttons_init();

    screen_init();
}

int main(void)
{
	Initialize();
    uint16_t EMG_input = ADC;
    uint32_t ms_counter = millis();
    while (1)
    {   
        
        EMG_input = ADC;
        //moving average or RMS or with 3 value median rejecting spikes
        // filter_data(EMG_input);

        //Updates happen every 50 ms
        if(millis()-ms_counter >= 50){ 
        display_force();
        ms_counter = millis();
        }
    }
}