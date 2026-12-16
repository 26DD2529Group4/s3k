#include "s3k.h"

#include <stdio.h>

#include "../bitflip_memory.h"
#include "trap_handler.h"

volatile unsigned char *const shared = (volatile unsigned char *)BITFLIP_MEMORY_BASE;
static s3k_word_t trap_stack[1024] __attribute__((aligned(16)));


void init_shared_message(void)
{
	volatile unsigned char *shared = (volatile unsigned char *)BITFLIP_MEMORY_BASE;
	const char message[] = BITFLIP_MESSAGE;

	for (size_t i = 0; i < BITFLIP_MEMORY_SIZE; ++i) {
		shared[i] = i < sizeof(message) ? (unsigned char)message[i] : '\0';
	}
	
	// __asm__ volatile("fence rw, rw" ::: "memory");
}

void mem_pmp_init(s3k_index_t monitor_idx, s3k_index_t mem_cap_idx, s3k_pmp_slot_t slot,
		    s3k_mem_perm_t perm, s3k_word_t base, s3k_word_t size)
{
	s3k_word_t addr = s3k_pmp_napot_encode(base, size);
	int err = s3k_mon_mem_pmp_set(monitor_idx, (s3k_index_t)mem_cap_idx, slot, perm, addr);
	if (err != 0) {
		printf("App1> Failed to set PMP for derived memory %lx, err=%d\n", base, err);
		return;
	}
}

void mem_pmp_clear(s3k_index_t monitor_idx, s3k_index_t mem_cap_idx)
{
	int err = s3k_mon_mem_pmp_clear(monitor_idx, (s3k_index_t)mem_cap_idx);
	if (err != 0) {
		printf("App1> Failed to clear PMP for derived memory, err=%d\n", err);
		return;
	}
}


int main(s3k_index_t monitor_idx, s3k_index_t mem_cap_idx)
{
	app2_trap_handler_setup(monitor_idx, mem_cap_idx, trap_stack, 1024);
	puts("App2> trap handler set up");


	s3k_word_t shared_base = BITFLIP_MEMORY_BASE;
	s3k_word_t shared_size = BITFLIP_MEMORY_SIZE;
	s3k_word_t shared_perm = S3K_MEM_PERM_RW;
	s3k_word_t shared_slot = 3;

	mem_pmp_init(monitor_idx, mem_cap_idx, shared_slot, shared_perm, shared_base, shared_size);

	// debug
	// s3k_word_t pc;
    // int err = s3k_mon_reg_get(monitor_idx, S3K_REG_PC, &pc);
    // if (err == 0) {
    //     printf("App2> monitored PC: 0x%lx\n", pc);
    // }

	init_shared_message();
	app2_parity_init();
	puts("App2> shared message set");
	
	mem_pmp_clear(monitor_idx, mem_cap_idx); // comment to disable bitflip protection
	printf("App2> Bitflip protection enabled\n");

	//printf("App2> byte 2: %c\n", shared[2]); // debug

	printf("App2> original message: ");
	for (size_t i = 0; i < BITFLIP_MEMORY_SIZE && shared[i]; ++i)
		putchar(shared[i]);
	putchar('\n');


	for (int i = 0; i < 100; i++) {
		char snapshot[BITFLIP_MESSAGE_LENGTH + 1u];
		for (size_t i = 0; i < BITFLIP_MESSAGE_LENGTH; ++i) {
			snapshot[i] = (char)shared[i];
		}
		snapshot[BITFLIP_MESSAGE_LENGTH] = '\0';
		printf("App2> msg: %s\n", snapshot);
		s3k_sleep_until(0);
	}
	// Testing a store operation
	shared[0] = 'G';
	printf("App2> WRITING TO SHARED MEMORY\n");
	printf("App2> msg: %s\n", shared);

	return 0;
}
