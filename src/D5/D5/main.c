// D5

#include <avr/io.h>
#include <avr/interrupt.h>

volatile uint16_t overflow_count = 0;
ISR(TIMER0_OVF_vect) { overflow_count++; }
int main(void)
{
	TCCR0A = 0; TCCR0B = 0; TCNT0 = 0;
	TIFR0 = (1u << TOV0); // clear flag (W1C)
	TIMSK0 |= (1u << TOIE0); // enable overflow interrupt
	TCCR0B |= (1u << CS01) | (1u << CS00); // prescaler 64: 1.024 ms
	sei();
	while (1) { }
}
