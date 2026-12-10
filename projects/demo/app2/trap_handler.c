#include <stdio.h>


#include "trap_handler.h"
#include "../bitflip_memory.h"

static s3k_index_t g_monitor_idx; 
static s3k_index_t g_derived_idx; 

static s3k_word_t shared_base = BITFLIP_MEMORY_BASE;
static s3k_word_t shared_size = BITFLIP_MEMORY_SIZE;
static s3k_word_t shared_perm = S3K_MEM_PERM_RW;
static s3k_word_t shared_slot = 3;




void app2_trap_handler(void) {
	s3k_word_t epc = s3k_vreg_get(S3K_VREG_EPC);
	s3k_word_t esp = s3k_vreg_get(S3K_VREG_ESP);
	s3k_word_t ecause = s3k_vreg_get(S3K_VREG_ECAUSE);
	s3k_word_t eval = s3k_vreg_get(S3K_VREG_EVAL);

	uint16_t first_half = *(const volatile uint16_t *)epc;
	unsigned length = (first_half & 0x3u) == 0x3u ? 4u : 2u;


	uint32_t instruction = first_half;
	if (length == 4u) {
		instruction |=
			(uint32_t)*(const volatile uint16_t *)(epc + 2u) << 16;
	}

	uint32_t opcode = instruction & 0x7Fu;

	if (opcode == 0x03u) {
		// C'est un READ (Load : LB, LH, LW, LD, etc.)
		printf("RD\n");
		app2_grant_memory_access();
	} else if (opcode == 0x23u) {
		// C'est un WRITE (Store : SB, SH, SW, SD)
		printf("WR\n");
		app2_grant_memory_access();
	} else {
		// Autre instruction (calcul, branchement, etc.)
		printf("Unknown\n");
	}

	printf("instruction=0x%08x, length=%u\n", instruction, length);


	printf("error info:\n- epc: 0x%lx\n- esp: 0x%lx\n- ecause: 0x%lx\n- eval: 0x%lx\n",
			   epc, esp, ecause, eval);
	printf("restoring pc and sp\n\n");
}



void app2_trap_handler_setup(s3k_index_t monitor_idx, s3k_index_t derived_idx, void *stack_base, size_t stack_size) {
	// Get the cap idx 
	g_monitor_idx = monitor_idx;
	g_derived_idx = derived_idx;
	// Sets the trap handler
	s3k_vreg_set(S3K_VREG_TPC, (uint64_t)app2_trap_handler);
	// Set the trap stack
	s3k_vreg_set(S3K_VREG_TSP, ((uint64_t)stack_base) + stack_size);
}


bool app2_is_memory_access_fault(s3k_word_t exception_cause) {
	return true;
}

bool app2_disassemble_memory_instruction(s3k_word_t pc, app2_memory_instruction_t *instruction) {
	return true;
}

s3k_err_t app2_grant_memory_access() 
{
	s3k_word_t addr = s3k_pmp_napot_encode(shared_base, shared_size);
	int err = s3k_mon_mem_pmp_set(g_monitor_idx, (s3k_index_t)g_derived_idx, shared_slot, shared_perm, addr);
	if (err != 0) {
		printf("App1> Failed to set PMP for derived memory %lx, err=%d\n", shared_base, err);
		return S3K_ERR_INVDRV;
	}
}


s3k_err_t app2_revoke_memory_access() 
{
	int err = s3k_mon_mem_pmp_clear(g_monitor_idx, (s3k_index_t)g_derived_idx);
	if (err != 0) {
		printf("App1> Failed to clear PMP for derived memory %lx, err=%d\n", err);
		return S3K_ERR_SLOTUSE;
	}
}