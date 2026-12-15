#include "s3k.h"

#include <stdio.h>

#include "../bitflip_memory.h"

extern char __uart_base[];

static void setup_uart(int idx)
{
	s3k_word_t base = (s3k_word_t)__uart_base;
	s3k_word_t size = 0x20;
	s3k_word_t slot = 2;
	s3k_word_t perm = S3K_MEM_PERM_RW;
	s3k_word_t addr = s3k_pmp_napot_encode(base, size);

	s3k_mem_pmp_set(idx, slot, perm, addr);
	s3k_sync();
	puts("App1> uart set up!");
}

int mem_cap_init(s3k_index_t mon_idx, s3k_index_t idx, s3k_fuel_t cfree,
		    s3k_mem_perm_t perm, s3k_word_t base, s3k_word_t size)
{
	int derived_idx = s3k_mon_mem_derive(mon_idx, idx, cfree, perm, base, size);
	if (derived_idx < 0) {
		printf("App1> Failed to derive memory capability %lx, err=%d\n", base, derived_idx);
		return -1;
	}
	return derived_idx;
	
}

void mem_init(s3k_index_t mon_idx, s3k_index_t idx, s3k_pmp_slot_t slot, s3k_fuel_t cfree,
		    s3k_mem_perm_t perm, s3k_word_t base, s3k_word_t size)
{
	int derived_idx = s3k_mon_mem_derive(mon_idx, idx, cfree, perm, base, size);
	if (derived_idx < 0) {
		printf("App1> Failed to derive memory capability %lx, err=%d\n", base, derived_idx);
		return;
	}

	s3k_word_t addr = s3k_pmp_napot_encode(base, size);
	int err = s3k_mon_mem_pmp_set(mon_idx, (s3k_index_t)derived_idx, slot, perm, addr);
	if (err != 0) {
		printf("App1> Failed to set PMP for derived memory %lx, err=%d\n", base, err);
		return;
	}
}

void app2_init(void)
{
	s3k_index_t mon_idx = S3K_BOOT_MON_P2_IDX;
	
	s3k_word_t ram_base = APP2_RAM_ORIGIN;
	s3k_word_t ram_size = APP2_RAM_LENGTH;
	s3k_word_t ram_perm = S3K_MEM_PERM_RWX;
	s3k_word_t ram_fuel = 1;
	s3k_word_t ram_slot = 1;
	mem_init(mon_idx, S3K_BOOT_MEM_RAM_IDX, ram_slot, ram_fuel, ram_perm, ram_base, ram_size);

	s3k_word_t uart_base = (s3k_word_t)__uart_base;
	s3k_word_t uart_size = 0x20;
	s3k_word_t uart_perm = S3K_MEM_PERM_RW;
	s3k_word_t uart_slot = 2;
	s3k_word_t uart_fuel = 1;
	mem_init(mon_idx, S3K_BOOT_MEM_UART_IDX, uart_slot, uart_fuel, uart_perm, uart_base, uart_size);

	s3k_word_t shared_base = BITFLIP_MEMORY_BASE;
	s3k_word_t shared_size = BITFLIP_MEMORY_SIZE;
	s3k_word_t shared_perm = S3K_MEM_PERM_RW;
	// s3k_word_t shared_slot = 3;
	s3k_word_t shared_fuel = 1;

	int derived_idx = mem_cap_init(mon_idx, S3K_BOOT_MEM_RAM_IDX, shared_fuel, shared_perm, shared_base, shared_size);
	if (derived_idx < 0) {
		printf("App1> Failed to derive monitor capability, err=%d\n", derived_idx);
		return;
	}

	// mem_pmp_init()


	// mem_init(mon_idx, S3K_BOOT_MEM_RAM_IDX, shared_slot, shared_fuel, shared_perm, shared_base, shared_size);

	int child_idx = s3k_mon_derive(S3K_BOOT_MON_P2_IDX, 1);
	if (child_idx < 0) {
		printf("App1> Failed to derive monitor capability, err=%d\n", child_idx);
		return;
	}

	int err = s3k_mon_mon_grant(S3K_BOOT_MON_P2_IDX,
								(s3k_index_t)child_idx);
	if (err != 0) {
		printf("App1> Failed to grant monitor capability, err=%d\n", err);
		return;
	}

	if (s3k_mon_reg_set(S3K_BOOT_MON_P2_IDX, S3K_REG_A0,
						(s3k_word_t)child_idx) != 0) {
		printf("App1> Failed to pass monitor index to App2\n");
		return;
	}
	if (s3k_mon_reg_set(S3K_BOOT_MON_P2_IDX, S3K_REG_A1,
						(s3k_word_t)derived_idx) != 0) {
		printf("App1> Failed to pass monitor index to App2\n");
		return;
	}

	if (s3k_mon_reg_set(mon_idx, S3K_REG_PC, APP2_RAM_ORIGIN) != 0) {
		printf("App1> Failed to set App2 program counter\n");
		return;
	}

	if (s3k_mon_resume(mon_idx) != 0) {
		printf("App1> Failed to resume App2\n");
		return;
	}
}

void app3_init(void)
{
	s3k_index_t mon_idx = S3K_BOOT_MON_P3_IDX;

	s3k_word_t ram_base = APP3_RAM_ORIGIN;
	s3k_word_t ram_size = APP3_RAM_LENGTH;
	s3k_word_t ram_perm = S3K_MEM_PERM_RWX;
	s3k_word_t ram_fuel = 1;
	s3k_word_t ram_slot = 1;
	mem_init(mon_idx, S3K_BOOT_MEM_RAM_IDX, ram_slot, ram_fuel, ram_perm, ram_base, ram_size);

	s3k_word_t uart_base = (s3k_word_t)__uart_base;
	s3k_word_t uart_size = 0x20;
	s3k_word_t uart_perm = S3K_MEM_PERM_RW;
	s3k_word_t uart_slot = 2;
	s3k_word_t uart_fuel = 1;
	mem_init(mon_idx, S3K_BOOT_MEM_UART_IDX, uart_slot, uart_fuel, uart_perm, uart_base, uart_size);

	s3k_word_t shared_base = BITFLIP_MEMORY_BASE;
	s3k_word_t shared_size = BITFLIP_MEMORY_SIZE;
	s3k_word_t shared_perm = S3K_MEM_PERM_RW;
	s3k_word_t shared_fuel = 1; 
	s3k_word_t shared_slot = 3;
	mem_init(mon_idx, S3K_BOOT_MEM_RAM_IDX, shared_slot, shared_fuel, shared_perm, shared_base, shared_size);

	if (s3k_mon_reg_set(mon_idx, S3K_REG_PC, APP3_RAM_ORIGIN) != 0) {
		printf("App1> Failed to set App3 program counter\n");
		return;
	}
	
	if (s3k_mon_resume(mon_idx) != 0) {
		printf("App1> Failed to resume App3\n");
		return;
	}

	int err = s3k_mon_tsl_derive(mon_idx, 0, 1, true, 16);
	if (err < 0) {
		printf("App1> Failed to derive time slice for App3, err=%d\n", err);
		return;
	}
}

int main(void)
{
	setup_uart(S3K_BOOT_MEM_UART_IDX);

	puts("App1> Bitflip demo");

	app2_init();
	puts("App1> App2 ready");
	
	app3_init();
	puts("App1> App3 ready");

	s3k_sync();

	while (true) {
		// puts("App1> Yield to App2");
		int err = s3k_mon_yield(S3K_BOOT_MON_P2_IDX);
		if (err < 0) {
			printf("App1> Failed to yield, err=%d\n", err);
			return 1;
		}
	}
}
