#include "s3k.h"

#include <stdio.h>

#include "../bitflip_memory.h"

volatile unsigned char *const shared = (volatile unsigned char *)BITFLIP_MEMORY_BASE;

unsigned int next_random(unsigned int *state)
{
	unsigned int value = *state;
	value ^= value << 13;
	value ^= value >> 17;
	value ^= value << 5;
	*state = value;
	return value;
}

int main(void)
{
	unsigned int state = 67u;
	puts("App3> Flipping bits in APP2 message");
	while (true) {
		unsigned int random = next_random(&state);
		size_t byte = random % BITFLIP_MESSAGE_LENGTH;
		unsigned int bit = (random >> 8) & 7u; // we use the 3 least significant bits to select a bit position (0-7)
		shared[byte] ^= (unsigned char)(1u << bit);
		s3k_sleep_until(0); // Synchronize to the next time slot
	}
}
