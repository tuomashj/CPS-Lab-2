// D1

#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
ISR(INT0_vect) { PORTB ^= (1u << PB5); } // short: toggle LED only
int main(void)
{
	DDRB |= (1u << DDB5); // PB5 output
	DDRD &= (uint8_t)~(1u << DDD2); // PD2 input
	PORTD |= (1u << PORTD2); // pull-up
	EICRA &= (uint8_t)~((1u << ISC01) | (1u << ISC00));
	EICRA |= (1u << ISC01); // falling edge
	EIFR = (1u << INTF0); // clear stale flag (W1C)
	EIMSK |= (1u << INT0); // local enable
	sei(); // global enable
	while (1) { }
}