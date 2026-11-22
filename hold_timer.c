#include "hold_timer.h"

void hold_timer_reset(HoldTimer *timer)
{
    if (!timer) return;
    timer->status = HOLD_IDLE;
    timer->start_ms = 0UL;
    timer->last_sample_ms = 0UL;
    timer->target_tenths_n = 0U;
}

void hold_timer_init(HoldTimer *timer)
{
    hold_timer_reset(timer);
}

void hold_timer_update(HoldTimer *timer, uint32_t now_ms,
                       uint8_t force_valid, float force_n,
                       uint16_t target_tenths_n)
{
    float target_n;
    uint32_t gap;

    if (!timer) return;

    if (!force_valid || target_tenths_n == 0U) {
        hold_timer_reset(timer);
        return;
    }

    /* A target change invalidates all previous hold progress. */
    if (timer->status != HOLD_IDLE &&
        timer->target_tenths_n != target_tenths_n) {
        hold_timer_reset(timer);
    }

    target_n = (float)target_tenths_n / 10.0f;
    /* Inclusive band; NaN also fails this test. */
    if (!(force_n >= target_n - HOLD_TOLERANCE_N &&
          force_n <= target_n + HOLD_TOLERANCE_N)) {
        hold_timer_reset(timer);
        return;
    }

    if (timer->status == HOLD_IDLE) {
        timer->status = HOLD_ACTIVE;
        timer->start_ms = now_ms;
        timer->last_sample_ms = now_ms;
        timer->target_tenths_n = target_tenths_n;
        return;
    }

    gap = (uint32_t)(now_ms - timer->last_sample_ms);
    if (gap > HOLD_MAX_SAMPLE_GAP_MS) {
        /* Do not treat stale force samples as uninterrupted grip. */
        hold_timer_reset(timer);
        timer->status = HOLD_ACTIVE;
        timer->start_ms = now_ms;
        timer->last_sample_ms = now_ms;
        timer->target_tenths_n = target_tenths_n;
        return;
    }

    timer->last_sample_ms = now_ms;
    if ((uint32_t)(now_ms - timer->start_ms) >= HOLD_DURATION_MS) {
        timer->status = HOLD_COMPLETE;
    }
}

uint16_t hold_timer_elapsed_ms(const HoldTimer *timer, uint32_t now_ms)
{
    uint32_t elapsed;
    if (!timer || timer->status == HOLD_IDLE) return 0U;
    if (timer->status == HOLD_COMPLETE) return (uint16_t)HOLD_DURATION_MS;

    elapsed = (uint32_t)(now_ms - timer->start_ms);
    if (elapsed > HOLD_DURATION_MS) elapsed = HOLD_DURATION_MS;
    return (uint16_t)elapsed;
}
