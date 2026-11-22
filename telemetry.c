#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#include <avr/io.h>
#include <stdint.h>
#include <stdio.h>
#include "telemetry.h"

/* 16 MHz; U2X0=1; UBRR0=34 -> 57143 baud (-0.79%). */
#define GG_UART_UBRR 34U

void telemetry_init(void)
{
    UCSR0A = (1U << U2X0);
    UBRR0H = 0U;
    UBRR0L = GG_UART_UBRR;
    UCSR0B = (1U << TXEN0);
    UCSR0C = (1U << UCSZ01) | (1U << UCSZ00); /* 8N1 */
}

void telemetry_send(uint32_t t_ms, uint16_t emg_adc,
                    float force_n, uint16_t target_tenths_n,
                    uint8_t valid, uint8_t on_target,
                    uint8_t hold_done)
{
    static uint32_t seq = 0UL;
    char line[76];
    long force_dN = -1L; /* -1 sentinel if I2C read failed */
    int count;
    int i;

    if (valid) {
        force_dN = (long)(force_n * 10.0f +
                          (force_n >= 0.0f ? 0.5f : -0.5f));
    }

    count = snprintf(line, sizeof(line),
                     "GG,%lu,%lu,%u,%ld,%u,%u,%u,%u\n",
                     (unsigned long)seq,
                     (unsigned long)t_ms,
                     (unsigned)emg_adc,
                     force_dN,
                     (unsigned)target_tenths_n,
                     (unsigned)(valid ? 1U : 0U),
                     (unsigned)(on_target ? 1U : 0U),
                     (unsigned)(hold_done ? 1U : 0U));

    if (count > 0 && count < (int)sizeof(line)) {
        for (i = 0; i < count; i++) {
            while (!(UCSR0A & (1U << UDRE0))) { }
            UDR0 = (uint8_t)line[i];
        }
        seq++;
    }
}
