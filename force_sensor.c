/* GripGuru - FX29K0 I2C load cell driver (ATmega328PB, 16 MHz).
 * Follows TE FX29 datasheet: Sleep Mode Read_MR -> conversion -> Read_DF2.
 * Includes bounded polling to avoid permanent LCD/MCU freezes if bus fails.
 * Jeshnu's calibration: 1000 counts = 0 lbf, 15000 = 100 lbf (nominal).
 * Actual sensor zero/span must be checked with known loads.
 */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include "force_sensor.h"
#include <avr/io.h>
#include <util/delay.h>

#define FX29_ADDRESS  0x28U
#define TWI_TIMEOUT_SPINS 60000U

/* Polling deadline is finite, though not an exact wall-clock timeout. */
static uint8_t twi_wait_for_interrupt(void)
{
    uint16_t spins = TWI_TIMEOUT_SPINS;
    while (!(TWCR0 & (1U << TWINT))) {
        if (--spins == 0U) return 0U;
    }
    return 1U;
}

static void twi_stop(void)
{
    uint16_t spins = TWI_TIMEOUT_SPINS;
    TWCR0 = (1U << TWINT) | (1U << TWEN) | (1U << TWSTO);
    while (TWCR0 & (1U << TWSTO)) {
        if (--spins == 0U) break;
    }
}

static void twi_abort(void)
{
    twi_stop();
    /* Reset TWI hardware so a later request can attempt recovery. */
    TWCR0 = 0U;
    TWCR0 = (1U << TWEN);
}

static uint8_t twi_start_read_address(void)
{
    uint8_t state;

    TWCR0 = (1U << TWINT) | (1U << TWSTA) | (1U << TWEN);
    if (!twi_wait_for_interrupt()) return 0U;
    state = TWSR0 & 0xF8U;
    if (state != 0x08U && state != 0x10U) return 0U;

    /* In AVR TWDR0 the 7-bit address is shifted left; read bit is LSB. */
    TWDR0 = (uint8_t)((FX29_ADDRESS << 1U) | 1U);
    TWCR0 = (1U << TWINT) | (1U << TWEN);
    if (!twi_wait_for_interrupt()) return 0U;
    return (uint8_t)((TWSR0 & 0xF8U) == 0x40U); /* SLA+R ACK */
}

static uint8_t twi_read_byte(uint8_t acknowledge, uint8_t *out)
{
    uint8_t state;
    if (!out) return 0U;

    TWCR0 = (1U << TWINT) | (1U << TWEN) |
            (acknowledge ? (1U << TWEA) : 0U);
    if (!twi_wait_for_interrupt()) return 0U;

    state = (uint8_t)(TWSR0 & 0xF8U);
    if (state != (acknowledge ? 0x50U : 0x58U)) return 0U;

    *out = TWDR0;
    return 1U;
}

void force_sensor_init(void)
{
    /* I2C is reserved on PC4/PC5; do NOT connect button to PC5. */
    DDRC &= (uint8_t)~((1U << DDC4) | (1U << DDC5));
    PORTC |= (1U << PORTC4) | (1U << PORTC5);

    /* At F_CPU = 16 MHz: SCL = F_CPU / (16+2*TWBR0*prescaler)
     * TWBR0=72, prescaler=1 -> 100 kHz.
     */
    TWSR0 = 0U;
    TWBR0 = 72U;
    TWCR0 = (1U << TWEN);
}

uint8_t force_sensor_read_newtons(float *force_n, uint16_t *raw_counts)
{
    uint8_t high_byte = 0U;
    uint8_t low_byte = 0U;
    uint16_t counts;
    float force_lbf;

    if (!force_n || !raw_counts) return 0U;

    /* FX29K SLEEP MODE, stage 1: Read_MR is address+R+ACK+STOP,
     * with no payload byte. It requests a fresh measurement.
     */
    if (!twi_start_read_address()) {
        twi_abort();
        return 0U;
    }
    twi_stop();

    /* FX29 sleep-mode response specification: up to ~8.4 ms at 4 MHz.
     * 10 ms allows completion before the Data Fetch transaction.
     */
    _delay_ms(10);

    /* Stage 2: Read_DF2: address+R, high byte (ACK), low byte (NACK). */
    if (!twi_start_read_address() ||
        !twi_read_byte(1U, &high_byte) ||
        !twi_read_byte(0U, &low_byte)) {
        twi_abort();
        return 0U;
    }
    twi_stop();

    /* Top two bits are status, lower 14 bits the bridge count.
     * Nonzero status is withheld from feedback pending verification.
     */
    if ((high_byte & 0xC0U) != 0U) return 0U;

    counts = (uint16_t)(((uint16_t)(high_byte & 0x3FU) << 8U) | low_byte);

    /* Same nominal slope/intercept as Jeshnu's fmg_sensor.c:
     * lbf = counts*0.00714285 - 7.14285.
     */
    force_lbf = (((float)counts - 1000.0f) * (100.0f / 14000.0f));
    if (force_lbf < 0.0f) force_lbf = 0.0f;

    *force_n = force_lbf * 4.4482216f;
    *raw_counts = counts;
    return 1U;
}
