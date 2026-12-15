#include <stdio.h>
#include "trap_handler.h"
#include "../bitflip_memory.h"

#define WORD_BYTES sizeof(secdec_word_t)
#define WORD_COUNT (BITFLIP_MEMORY_SIZE / WORD_BYTES)

static s3k_index_t g_monitor_idx, g_derived_idx;
static secdec_parity_entry_t parity_entries[WORD_COUNT];
static secdec_parity_map_t parity_map = {parity_entries, 0, WORD_COUNT};

_Static_assert(BITFLIP_MEMORY_SIZE % sizeof(secdec_word_t) == 0, "protected area must contain whole words");

_Noreturn void app2_fail_stop(void)
{
	puts("TRAP> unrecoverable protected memory fault");
	for (;;) __asm__ volatile("nop");
}

void app2_trap_handler(void)
{
	if (!app2_is_memory_access_fault(s3k_vreg_get(S3K_VREG_ECAUSE))) app2_fail_stop();

	app2_handle_memory_access_fault();
}

void app2_trap_handler_setup(s3k_index_t monitor_idx, s3k_index_t derived_idx,
			     void *stack_base, size_t stack_size)
{
	g_monitor_idx = monitor_idx;
	g_derived_idx = derived_idx;
	s3k_vreg_set(S3K_VREG_TPC, (s3k_word_t)app2_trap_handler);
	s3k_vreg_set(S3K_VREG_TSP, (s3k_word_t)stack_base + stack_size);
}

void app2_parity_init(void)
{
	parity_map.count = 0;
	for (size_t i = 0; i < WORD_COUNT; ++i) {
		s3k_word_t address = BITFLIP_MEMORY_BASE + i * WORD_BYTES;
		secdec_word_t word = *(const volatile secdec_word_t *)address;
		parity_entries[i] = (secdec_parity_entry_t){address, word, secdec_encode(word)};
		++parity_map.count;
	}
	// for (size_t i = 0; i < parity_map.count; ++i) {
	// 	printf("SECDEC> parity entry %zu: address=0x%lx, value=0x%lx, parity=0x%x\n",
	// 	       i, parity_entries[i].word_address, parity_entries[i].word_value, parity_entries[i].parity);
	// }
}

bool app2_is_memory_access_fault(s3k_word_t cause)
{
	return cause == 5 || cause == 7; //LD or WR
}

bool app2_disassemble_memory_instruction(s3k_word_t pc, app2_memory_instruction_t *instruction)
{
	if (!instruction) return false;

	/* The first two bits distinguish a 32-bit instruction from a compressed one. */
	uint16_t low = *(const volatile uint16_t *)pc;
	if ((low & 3u) != 3u) return false; /* shortcut: 32-bit loads/stores only; 16bits compressed decoding isnt done here. */

	uint32_t encoded = low | ((uint32_t)*(const volatile uint16_t *)(pc + 2) << 16);
	uint8_t opcode = encoded & 0x7f;
	uint8_t funct3 = (encoded >> 12) & 7;
	/* Accept ordinary loads and stores with a supported access width. */
	if (opcode != 0x03 && opcode != 0x23) return false;
	if (funct3 > 3 && (opcode != 0x03 || funct3 > 6)) return false;

	instruction->operation = opcode == 0x03 ? APP2_MEMORY_READ : APP2_MEMORY_WRITE;
	/* EVAL is the address that caused the access fault. */
	instruction->address = s3k_vreg_get(S3K_VREG_EVAL);
	/* Loads write rd (bits 11:7); stores read rs2 (bits 24:20). */
	instruction->register_index = (encoded >> (opcode == 0x03 ? 7 : 20)) & 31;
	instruction->access_width = 1u << (funct3 & 3);
	instruction->instruction_length = 4;
	instruction->load_unsigned = funct3 >= 4;
	instruction->value = 0;
	instruction->value_available = false;
	if (instruction->operation == APP2_MEMORY_WRITE) {
		/* Fetch rs2 from the register snapshot taken at the fault, not the live handler. */
		if (s3k_trap_reg_get(instruction->register_index, &instruction->value) != S3K_SUCCESS) return false;
		instruction->value_available = true;
	}
	return true;
}

s3k_err_t app2_grant_memory_access(const app2_memory_instruction_t *instruction)
{
	/* A read may need write access to repair a corrupted data bit. */
	(void)instruction;
	return s3k_mon_mem_pmp_set(g_monitor_idx, g_derived_idx, 3, S3K_MEM_PERM_RW,
				   s3k_pmp_napot_encode(BITFLIP_MEMORY_BASE, BITFLIP_MEMORY_SIZE));
}

s3k_err_t app2_revoke_memory_access(void)
{
	return s3k_mon_mem_pmp_clear(g_monitor_idx, g_derived_idx);
}

secdec_status_t app2_verify_read_word(secdec_word_t address, secdec_parity_map_t *map)
{
	secdec_parity_t parity;
	if (!secdec_parity_map_get(map, address, &parity)) return SECDEC_FAILED;
	secdec_word_t word = *(const volatile secdec_word_t *)address;
	secdec_status_t status = secdec_check_and_correct(&word, &parity);
	if (status == SECDEC_DATA_CORRECTED) *(volatile secdec_word_t *)address = word;
	if (status == SECDEC_DATA_CORRECTED || status == SECDEC_PARITY_CORRECTED) {
		if (!secdec_parity_map_set(map, address, parity)) return SECDEC_FAILED;
		for (size_t i = 0; i < map->count; ++i)
			if (map->entries[i].word_address == address) map->entries[i].word_value = word;
	}
	return status;
}

bool app2_record_write_parity(s3k_word_t address, s3k_word_t word, secdec_parity_map_t *map)
{
	if (!secdec_parity_map_set(map, address, secdec_encode(word))) return false;

	for (size_t i = 0; i < map->count; ++i)
		if (map->entries[i].word_address == address) map->entries[i].word_value = word;
	return true;
}

s3k_err_t app2_execute_memory_instruction(const app2_memory_instruction_t *instruction)
{
	s3k_word_t address = instruction->address;
	s3k_word_t value = instruction->value;
	if (instruction->operation == APP2_MEMORY_WRITE) {
		if (!instruction->value_available) return S3K_ERR_INVARG;

		switch (instruction->access_width) {
			case 1: *(volatile uint8_t *)address = value; break;
			case 2: *(volatile uint16_t *)address = value; break;
			case 4: *(volatile uint32_t *)address = value; break;
			case 8: *(volatile uint64_t *)address = value; break;
			default: return S3K_ERR_INVARG;
		}
		return S3K_SUCCESS;
	}
	switch (instruction->access_width) {
		case 1: value = instruction->load_unsigned ? *(volatile uint8_t *)address :
				(s3k_word_t)(int8_t)*(volatile uint8_t *)address; break;
		case 2: value = instruction->load_unsigned ? *(volatile uint16_t *)address :
				(s3k_word_t)(int16_t)*(volatile uint16_t *)address; break;
		case 4: value = instruction->load_unsigned ? *(volatile uint32_t *)address :
				(s3k_word_t)(int32_t)*(volatile uint32_t *)address; break;
		case 8: value = *(volatile uint64_t *)address; break;
		default: return S3K_ERR_INVARG;
	}
	return s3k_trap_reg_set(instruction->register_index, value);
}

void app2_advance_exception_pc(uint8_t length)
{
	s3k_vreg_set(S3K_VREG_EPC, s3k_vreg_get(S3K_VREG_EPC) + length);
}

void app2_handle_memory_access_fault(void)
{
	app2_memory_instruction_t instruction;
	/* Decode the faulting instruction before granting access to protected memory. */
	if (!app2_disassemble_memory_instruction(s3k_vreg_get(S3K_VREG_EPC), &instruction))
	{
		printf("TRAP> Failed to disassemble instruction at 0x%lx\n", s3k_vreg_get(S3K_VREG_EPC));
		app2_fail_stop();
	}

	/* Reject accesses outside the protected region or with invalid alignment. */
	if (instruction.address < BITFLIP_MEMORY_BASE ||
	    instruction.access_width > BITFLIP_MEMORY_SIZE ||
	    instruction.address > BITFLIP_MEMORY_BASE + BITFLIP_MEMORY_SIZE - instruction.access_width ||
	    instruction.address % instruction.access_width != 0)
	{
		printf("TRAP> Invalid memory access at 0x%lx (width %u)\n", instruction.address, instruction.access_width);
		app2_fail_stop();
	}

	s3k_word_t word_address = instruction.address & ~(s3k_word_t)(WORD_BYTES - 1);

	/* SECDED tracks whole words, so one instruction must not span two words. */
	if (instruction.address + instruction.access_width > word_address + WORD_BYTES) {
		printf("TRAP> Instruction spans multiple words at 0x%lx\n", instruction.address);
		app2_fail_stop();
	}

	if (app2_grant_memory_access(&instruction) != S3K_SUCCESS) {
		printf("TRAP> Failed to grant memory access at 0x%lx\n", instruction.address);
		app2_fail_stop();
	}

	/* Check and repair the old word before reading or modifying it. */
	secdec_status_t status = app2_verify_read_word(word_address, &parity_map);
	if (status != SECDEC_CLEAN && status != SECDEC_DATA_CORRECTED &&
	    status != SECDEC_PARITY_CORRECTED) {
		printf("TRAP> Failed to verify/read word at 0x%lx with status %d\n", word_address, status);
		app2_fail_stop();
	}

	if (app2_execute_memory_instruction(&instruction) != S3K_SUCCESS) {
		printf("TRAP> Failed to execute memory instruction at 0x%lx\n", instruction.address);
		app2_fail_stop();
	}

	/* Save parity for the complete word after a store. */
	if (instruction.operation == APP2_MEMORY_WRITE &&
	    !app2_record_write_parity(word_address,
		*(const volatile secdec_word_t *)word_address, &parity_map)) {
		printf("TRAP> Failed to record write parity at 0x%lx\n", word_address);
		app2_fail_stop();
	}

	if (app2_revoke_memory_access() != S3K_SUCCESS) {
		printf("TRAP> Failed to revoke memory access\n");
		app2_fail_stop();
	}

	/* The instruction was emulated once, so resume at the following instruction. */
	app2_advance_exception_pc(instruction.instruction_length);
}
