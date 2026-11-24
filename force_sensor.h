#ifndef GRIPGURU_FORCE_SENSOR_H_
#define GRIPGURU_FORCE_SENSOR_H_

#include <stdint.h>

/* TE Connectivity FX29K0-040B-0100-L, 100 lbf, I2C sleep mode.
 * ATmega328PB: PC4=SDA, PC5=SCL, 7-bit address 0x28.
 * Do not compile the standalone fmg_sensor.c (it defines another main()).
 */
void force_sensor_init(void);

/* Requests a NEW measurement (Read_MR), waits 10 ms, then fetches 2 bytes.
 * Returns 1 only if a complete, fresh, status-OK reading was received.
 * On success, outputs force in NEWTONS and raw 14-bit counts.
 * On failure, outputs are NOT updated; caller must not use stale values.
 */
uint8_t force_sensor_read_newtons(float *force_n, uint16_t *raw_counts);

#endif
