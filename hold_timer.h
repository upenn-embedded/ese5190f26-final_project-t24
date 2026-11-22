#ifndef GRIPGURU_HOLD_TIMER_H_
#define GRIPGURU_HOLD_TIMER_H_

#include <stdint.h>

#define HOLD_DURATION_MS 5000UL
/* Reset when measurements are separated by more than 500 ms.
 * Expected force read cadence is ~100 ms (10 Hz).
 */
#define HOLD_MAX_SAMPLE_GAP_MS 500UL
#define HOLD_TOLERANCE_N 5.0f

typedef enum {
    HOLD_IDLE = 0,      /* Outside band, no target, or invalid sensor reading */
    HOLD_ACTIVE = 1,    /* Consecutive good readings inside target band */
    HOLD_COMPLETE = 2   /* At least 5000 ms in band */
} HoldStatus;

typedef struct {
    HoldStatus status;
    uint32_t start_ms;
    uint32_t last_sample_ms;
    uint16_t target_tenths_n;
} HoldTimer;

void hold_timer_init(HoldTimer *timer);
void hold_timer_reset(HoldTimer *timer);

/* Call ONLY after each fresh force sensor poll, including poll failures.
 * now_ms = emg_millis(); force_valid must be 0 for sensor errors.
 * target_tenths_n = 0..1000, corresponding to 0..100 N.
 */
void hold_timer_update(HoldTimer *timer, uint32_t now_ms,
                       uint8_t force_valid, float force_n,
                       uint16_t target_tenths_n);

/* Elapsed time in a current valid hold; capped at 5000 ms. */
uint16_t hold_timer_elapsed_ms(const HoldTimer *timer, uint32_t now_ms);

#endif /* GRIPGURU_HOLD_TIMER_H_ */
