#ifndef GRIPGURU_TELEMETRY_H_
#define GRIPGURU_TELEMETRY_H_
#include <stdint.h>

/* USART0 TX (PD1) at 57600 baud, 8 data bits, no parity, 1 stop bit.
 * ESP32's existing RX GPIO38 connects through a 5V->3.3V level shifter.
 */
void telemetry_init(void);

/* Send ONE complete force+EMG snapshot per fresh force reading.
 * Units: t_ms milliseconds, emg_adc 0..1023, force_n Newtons,
 * target_tenths_n 0.1 N units. Invalid force encoded as -1.
 * Format: GG,seq,t_ms,emg_adc,force_dN,target_dN,valid,on_target,hold_done
 */
void telemetry_send(uint32_t t_ms, uint16_t emg_adc,
                    float force_n, uint16_t target_tenths_n,
                    uint8_t valid, uint8_t on_target,
                    uint8_t hold_done);
#endif
