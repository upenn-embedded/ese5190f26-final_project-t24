#ifndef FEEDBACK_H_
#define FEEDBACK_H_

/* Inputs are in newtons (N), not raw ADC or I2C counts. */
void feedback_init(void);
void feedback_update(float measured_force_N, float target_force_N);

#endif /* FEEDBACK_H_ */
