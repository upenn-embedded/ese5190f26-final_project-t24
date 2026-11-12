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


#define PADDLE_W 4
#define PADDLE_H 48
#define SCREEN_W 159
#define SCREEN_H 127
#define BALL_R 8
#define LIGHT_PIN_MUX   0x01    // ADC1 (PC1)
#define DARK_BELOW      650     // go dark when reading falls below this
#define LIGHT_ABOVE     800     // go light when reading rises above this (gap = hysteresis)

uint16_t colorFG = BLACK;
uint16_t colorBG = CYAN;
uint8_t  darkMode = 0;

int playerX = 4;
int playerY = 64;

int computerX = SCREEN_W - 4;
int computerY = 64;

int ballX = 80;
int ballY = 64;
int ballRateX = 2;
int ballRateY = 8;

uint8_t playerScore = 0;
uint8_t computerScore = 0;
uint8_t playerRound = 0;
uint8_t computerRound = 0;

volatile int UpFlag = 0;
volatile int DownFlag = 0;

volatile uint8_t pauseFlag = 0;
uint8_t paused = 0;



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



void apply_theme()
{
    if (darkMode) { colorBG = BLACK; colorFG = GREEN; }
    else          { colorBG = CYAN;  colorFG = BLACK; }

    LCD_setScreen(colorBG);
    paddle_init();                           // draws both paddles in colorFG
    LCD_drawCircle(ballX, ballY, BALL_R, colorFG);
    score_flash();                           // or whatever redraws your scoreboard
}

void update_theme(uint8_t force)
{
    uint16_t light = read_light();
    uint8_t newMode = darkMode;

    if (light < DARK_BELOW)       newMode = 1;
    else if (light > LIGHT_ABOVE) newMode = 0;

    if (force || newMode != darkMode) {
        darkMode = newMode;
        apply_theme();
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
    PORTD |= (1 << PORTD3);
    DDRD  |= (1 << DDD3);
	lcd_init();
    ADC_init();
    pins_init();
    motor_init();
    update_theme(1);

}

int main(void)
{
	Initialize();
		
    uint16_t themeTick = 0;

    while (1)
    {
        pause_check();
        if (!paused) {
            ball();
            player_Move(ADC);
            computer_Move();
            win();
            if (++themeTick >= 50) { themeTick = 0; update_theme(0); }
        }
    }
}