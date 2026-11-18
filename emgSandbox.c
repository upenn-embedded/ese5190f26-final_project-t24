/*
 * File: emgSandbox.c
 * Project: GripGuru - ESE 5190 Sprint 2
 * Purpose: Standalone MyoWare 2.0 ENV -> ATmega328PB ADC0 test.
 *
 * Hardware:
 *   MyoWare VIN -> regulated +5V (for a 5V-powered ATmega board)
 *   MyoWare GND -> board GND
 *   MyoWare ENV -> PC0 / ADC0
 *   USART0 TX (PD1) -> Xplained Mini mEDBG virtual COM port
 *
 * Safety: DO NOT connect electrodes to a person while the circuit is
 * connected to a mains-powered PC or a non-isolated USB/programmer.
 * Start with a potentiometer or resistor-divider ADC test (no skin contact).
 * Any later skin-contact experiment requires a verified safe isolation setup.
 */

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdint.h>

#define UART_UBRR_9600 103U
#define SAMPLES_PER_REPORT 50U

static volatile uint16_t latest_raw_adc = 0;
static volatile uint16_t latest_average_adc = 0;
static volatile uint32_t sample_sum = 0;
static volatile uint8_t sample_count = 0;
static volatile uint8_t report_ready = 0;

static void uart0_init(void)
{
    UCSR0A = 0;  /* Normal asynchronous USART, no double-speed. */
    UBRR0H = (uint8_t)(UART_UBRR_9600 >> 8);
    UBRR0L = (uint8_t)(UART_UBRR_9600 & 0xFF);
    UCSR0B = (1 << TXEN0); /* Enable transmit only. */
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); /* 8 data, no parity, 1 stop. */
}

static void uart0_write_char(char c)
{
    while (!(UCSR0A & (1 << UDRE0))) {
        /* Wait until transmit data register is empty. */
    }
    UDR0 = (uint8_t)c;
}

static void uart0_write_text(const char *text)
{
    while (*text) {
        uart0_write_char(*text++);
    }
}

static void uart0_write_uint16(uint16_t value)
{
    char reversed[5]; /* uint16_t is at most 65535 (5 digits). */
    uint8_t length = 0;

    do {
        reversed[length++] = (char)('0' + (value % 10U));
        value /= 10U;
    } while (value > 0U);

    while (length > 0U) {
        uart0_write_char(reversed[--length]);
    }
}

static void adc0_init(void)
{
    PRR0 &= ~(1 << PRADC); /* Power the ADC peripheral. */
    ADMUX = (1 << REFS0);  /* AVCC as reference, channel ADC0 (PC0). */
    ADCSRB = 0;           /* No auto-trigger; Timer1 starts each sample. */
    DIDR0 |= (1 << ADC0D); /* Disable digital input on PC0. */

    /* Enable ADC, ADC complete interrupt, prescaler /128 = 125 kHz. */
    ADCSRA = (1 << ADEN) | (1 << ADIE) |
             (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

static void timer1_init(void)
{
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;

    /* CTC: 16 MHz / 64 / (249+1) = 1000 Hz = 1 sample/ms. */
    OCR1A = 249;
    TIFR1 = (1 << OCF1A); /* Clear any pending compare flag. */
    TIMSK1 |= (1 << OCIE1A);
    TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10);
}

ISR(TIMER1_COMPA_vect)
{
    /* Conversion completes in ~104 us at 125 kHz ADC clock. */
    ADCSRA |= (1 << ADSC);
}

ISR(ADC_vect)
{
    uint16_t current = ADC; /* ADC low/high read handled by avr/io.h. */
    sample_sum += current;
    sample_count++;

    if (sample_count >= SAMPLES_PER_REPORT) {
        latest_raw_adc = current;
        latest_average_adc = (uint16_t)(sample_sum / SAMPLES_PER_REPORT);
        sample_sum = 0;
        sample_count = 0;
        report_ready = 1;
    }
}

int main(void)
{
    uart0_init();
    adc0_init();
    timer1_init();
    sei();

    uart0_write_text("raw_adc,avg50_adc\r\n");

    while (1) {
        uint8_t have_report = 0;
        uint16_t raw = 0;
        uint16_t average = 0;

        ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
            if (report_ready) {
                raw = latest_raw_adc;
                average = latest_average_adc;
                report_ready = 0;
                have_report = 1;
            }
        }

        if (have_report) {
            uart0_write_uint16(raw);
            uart0_write_char(',');
            uart0_write_uint16(average);
            uart0_write_text("\r\n");
        }
    }
}
