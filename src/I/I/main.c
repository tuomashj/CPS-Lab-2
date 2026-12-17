#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdint.h>

#define IDLE 0u
#define WAIT_DELAY 1u
#define MEASURE 2u
#define RESULT 3u
#define ABORTED 4u

volatile uint32_t system_ms = 0, reaction_start_ms = 0, reaction_result_ms = 0, int0_event_ms = 0;
volatile uint16_t delay_remaining_ms = 0;
volatile uint8_t game_state = IDLE, start_event = 0, abort_event = 0;
static uint32_t int0_last_ms = 0, int1_last_ms = 0;
static uint8_t int0_seen = 0, int1_seen = 0;
static uint16_t prng_state = 0xACE1u;

#define arrSize 5
static int arr[arrSize];
static int first = 0;

ISR(TIMER1_COMPA_vect)
{
	system_ms++;
	if (game_state == WAIT_DELAY) {
		if (delay_remaining_ms > 0u) delay_remaining_ms--;
		if (delay_remaining_ms == 0u) {
			game_state = MEASURE;
			reaction_start_ms = system_ms;
			PORTB |= (1u << PB5); // cue LED on
		}
	}
}
ISR(INT0_vect)
{
	uint32_t now = system_ms;
	if (!int0_seen || (uint32_t)(now - int0_last_ms) >= 30u) { // 30 ms lockout
		int0_seen = 1; int0_last_ms = now; int0_event_ms = now; start_event = 1;
	}
}
ISR(INT1_vect)
{
	uint32_t now = system_ms;
	if (!int1_seen || (uint32_t)(now - int1_last_ms) >= 30u) {
		int1_seen = 1; int1_last_ms = now; abort_event = 1;
	}
}
static uint16_t next_delay_ms(void)
{
	uint16_t lsb = prng_state & 1u; // 16-bit Galois LFSR
	prng_state >>= 1;
	if (lsb) prng_state ^= 0xB400u;
	return (uint16_t)(2000u + (prng_state % 3001u)); // 2000..5000 ms
}
static void timer1_init_1ms(void)
{
	TCCR1A = 0; TCCR1B = 0; TCNT1 = 0;
	OCR1A = 249; // 1 ms at 16 MHz / 64
	TCCR1B |= (1u << WGM12);
	TIFR1 = (1u << OCF1A);
	TIMSK1 |= (1u << OCIE1A);
	TCCR1B |= (1u << CS11) | (1u << CS10);
}
static void io_init(void)
{
	DDRB |= (1u << DDB5); PORTB &= (uint8_t)~(1u << PB5); // LED off
	DDRD &= (uint8_t)~((1u << DDD2) | (1u << DDD3));
	PORTD |= (1u << PORTD2) | (1u << PORTD3); // pull-ups
	EICRA &= (uint8_t)~((1u << ISC01) | (1u << ISC00) | (1u << ISC11) | (1u << ISC10));
	EICRA |= (1u << ISC01) | (1u << ISC11); // falling edges
	EIFR = (1u << INTF0) | (1u << INTF1);
	EIMSK |= (1u << INT0) | (1u << INT1);
}

int addToArray(int value) {
	for (int i = 0; i < arr.length - 1; i++) {
		arr[i] = arr[i + 1];
	}
	arr[arr.length - 1] = value;
}

int main(void)
{
	io_init(); timer1_init_1ms(); sei();
	while (1) {
		uint8_t start, abort_req; uint32_t event_time;
		ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { // snapshot and clear event flags
			start = start_event; abort_req = abort_event; event_time = int0_event_ms;
			start_event = 0; abort_event = 0;
		}
		if (abort_req) { // abort has priority
			ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
				if (game_state == WAIT_DELAY || game_state == MEASURE) {
					game_state = ABORTED; delay_remaining_ms = 0;
					PORTB &= (uint8_t)~(1u << PB5);
				}
			}
			} else if (start) {
			uint8_t s;
			ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { s = game_state; }
			if (s == IDLE) {
				uint16_t d = next_delay_ms();
				ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
					delay_remaining_ms = d; game_state = WAIT_DELAY;
					PORTB &= (uint8_t)~(1u << PB5);
				}
				} else if (s == MEASURE) {
				ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
					int32_t dt = (int32_t)(event_time - reaction_start_ms); // FIX: signed
					PORTB &= (uint8_t)~(1u << PB5);
					if (dt < 0) { // FIX: press preceded the cue: false start
						game_state = ABORTED;
						} else {
						reaction_result_ms = (uint32_t)dt;
						addToArray(reaction_result_ms);
						game_state = RESULT;
					}
				}
				} else if (s == RESULT) {
				ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { game_state = IDLE; }
			}
			// INT0 during WAIT_DELAY is intentionally ignored.
		}
		if (game_state == ABORTED) {
			ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { game_state = IDLE; }
		}
	}
}