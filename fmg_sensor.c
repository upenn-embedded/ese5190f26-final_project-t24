#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#include "../lib/twi0.h"
#include "../lib/uart.h"
uint8_t slave_address = 0x28;

double getForce(uint8_t i2c_slave_addr);

int main(void) {
    TWI0_Init(); 
    uart_init();
    while (1) {
        double force = getForce(slave_address);
        // process the force data accordingly
        printf("Force: %.1f lbf, %.1f N\n",force, 4.48 * force);
        _delay_ms(100);
    }
}

double getForce(uint8_t i2c_slave_addr) {
	const double slope = 0.00714285;
	const double intercept = -7.14285;
	uint8_t byteArr[4] = {0};
	uint16_t adcValue = 0;
	double force = 0.0;
	
	uint8_t status = TWI0_Read_Bytes(i2c_slave_addr, byteArr, 4);
	if (status != 0) {
		return 0.0;
	}
	
	adcValue = ((uint16_t)(byteArr[0] & 0x3F) << 8) | (byteArr[1] & 0xFF);
	force = (double)adcValue * slope + intercept;
	
	return force;
}
