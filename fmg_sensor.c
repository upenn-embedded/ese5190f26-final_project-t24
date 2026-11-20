#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#include "lib/twi0.h"
#include "lib/uart.h"

//Count of 100 for input rate of 0.3 ms of data 
#define FORCE_TOTAL_COUNT 100
uint8_t slave_address = 0x28;
static volatile double forceval = 0;
static volatile double force_sum = 0;
static volatile double force_avg = 0;
static volatile uint8_t force_ready = 0;
static volatile uint8_t force_count = 0;

double getForce(uint8_t i2c_slave_addr);



void getForceProc(){
	forceval = getForce(slave_address);
    
	force_sum += forceval;
	force_count++;

	if (force_count >= FORCE_TOTAL_COUNT) {
		force_avg = force_sum / FORCE_TOTAL_COUNT;
		force_sum = 0;
		force_count = 0;
		force_ready = 1;
	}
	if(force_ready){
		printf("Force: %.1f lbf, %.1f N\n",force_avg, 4.48 * force_avg);
		force_ready = 0;
	}
	
	
	
}
int main(void) {
    TWI0_Init(); 
    uart_init();
    while (1) {
        getForceProc();
//        forceval = getForce(slave_address);
//        printf("Force: %.1f lbf, %.1f N\n",forceval, 4.48 * forceval);
    }
}

double getForce(uint8_t i2c_slave_addr) {
	const double slope = 0.00714285;
	const double intercept = -7.14285;
	uint8_t byteArr[4] = {0};
	uint16_t adcValue = 0;
	double force = 0.0;
	
	uint8_t status = TWI0_Read_Bytes(i2c_slave_addr, byteArr, 2);
	if (status != 0) {
		return 0.0;
	}
	
	adcValue = ((uint16_t)(byteArr[0] & 0x3F) << 8) | (byteArr[1] & 0xFF);
	force = (double)adcValue * slope + intercept;
//	force = (double) adcValue;
	return force;
}
