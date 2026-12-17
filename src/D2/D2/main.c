// D2

#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>

volatile uint8_t event = 0;

ISR(INT0_vect) { PORTB ^= (1u << PB5); } // short: toggle LED only
ISR(INT1_vect) { event = 1; } // set flag
	
int main(void)
{
	DDRB |= (1u << DDB5); // PB5 output
	
	DDRD &= (uint8_t)~(1u << DDD2); // PD2 input
	PORTD |= (1u << PORTD2); // pull-up
	
	DDRD &= (uint8_t)~(1u << DDD3); // PD3 input,
	PORTD |= (1u << PORTD3); // pull-up
	
	EICRA &= (uint8_t)~((1u << ISC01) | (1u << ISC00));
	EICRA |= (1u << ISC01); // falling edge
	EIFR = (1u << INTF0); // clear stale flag (W1C)
	EIMSK |= (1u << INT0); // local enable
	
	EICRA &= (uint8_t)~((1u << ISC11) | (1u << ISC10)); // clear input mode bits
	EICRA = ((1u << ISC10) | (1u << ISC11)); // set input mode
	EIFR = (1u << INTF1); // clear stale flag
	EIMSK |= (1u << INT1); // local enable
	
	sei(); // global enable
	while (1) { if (event) { event = 0; PORTB ^= (1u << PB5); } }
}