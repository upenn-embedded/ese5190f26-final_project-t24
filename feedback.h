#ifndef GRIPGURU_FEEDBACK_H_
#define GRIPGURU_FEEDBACK_H_

/* All forces expressed in Newtons (N). */
void feedback_init(void);
void feedback_update(float measured_force_N, float target_force_N);
/* Turn all feedback outputs OFF on missing/invalid sensor readings. */
void feedback_clear(void);

/* Beep once when the five-second hold completes. */
void feedback_hold_complete(void);

#endif
