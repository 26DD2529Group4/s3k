#include "s3k.h"

#include <stdio.h>

#include "../bitflip_memory.h"
#include "trap_handler.h"

volatile unsigned char *const shared = (volatile unsigned char *)BITFLIP_MEMORY_BASE;

void init_shared_message(void)
{
	volatile unsigned char *shared = (volatile unsigned char *)BITFLIP_MEMORY_BASE;
	const char message[] = BITFLIP_MESSAGE;

	for (size_t i = 0; i < BITFLIP_MEMORY_SIZE; ++i) {
		shared[i] = i < sizeof(message) ? (unsigned char)message[i] : '\0';
	}
	
	// __asm__ volatile("fence rw, rw" ::: "memory");
}

int main(void)
{
	init_shared_message();
	puts("App2> shared message set");

	for (int i = 0; i < 100; i++) {
		char snapshot[BITFLIP_MESSAGE_LENGTH + 1u];
		for (size_t i = 0; i < BITFLIP_MESSAGE_LENGTH; ++i) {
			snapshot[i] = (char)shared[i];
		}
		snapshot[BITFLIP_MESSAGE_LENGTH] = '\0';
		printf("App2> %s\n", snapshot);
		s3k_sleep_until(0);
	}
}
