#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "s3k.h"
#include "secdec.h"

/**
 * @brief Kind of memory operation decoded from the faulting instruction.
 */
typedef enum {
	APP2_MEMORY_READ,  ///< Load from protected memory.
	APP2_MEMORY_WRITE, ///< Store to protected memory.
} app2_memory_operation_t;

/**
 * @brief Decoded details needed to handle one faulting memory instruction.
 */
typedef struct {
	app2_memory_operation_t operation; ///< Whether the instruction reads or writes memory.
	s3k_word_t *address;                ///< Effective address accessed by the instruction.
	s3k_word_t value;                  ///< Value read from the source register for a store.
	bool value_available;               ///< Whether value contains a captured source register value.
	bool load_unsigned;                ///< Whether a narrow load is zero extended.
	uint8_t register_index;            ///< Source register for a store or destination for a load.
	uint8_t access_width;              ///< Number of bytes accessed by the instruction.
	uint8_t instruction_length;        ///< Encoded instruction length in bytes.
} app2_memory_instruction_t;

/**
 * @brief Handle a machine trap in App2.
 *
 * Check the exception cause and handle only memory read/write faults. Other
 * exceptions must not be resumed as if they were protected-memory accesses.
 */
void app2_trap_handler(void) __attribute__((interrupt("machine")));

/**
 * @brief Install the App2 trap handler and configure its stack.
 *
 * @param stack_base Base address of the caller-provided trap stack.
 * @param stack_size Size of the trap stack in bytes.
 */
void app2_trap_handler_setup(s3k_index_t monitor_idx, s3k_index_t derived_idx, void *stack_base, size_t stack_size);
void app2_parity_init(void);

/**
 * @brief Determine whether an exception cause represents a memory read or write fault.
 *
 * @param exception_cause Cause value read from the S3K exception-cause register.
 * @return true for a memory read/write fault; false for other exception causes.
 */
bool app2_is_memory_access_fault(s3k_word_t exception_cause);

/**
 * @brief Disassemble the instruction at the faulting PC and describe its memory access.
 *
 * @param pc Program counter of the faulting instruction.
 * @param instruction Receives the decoded operation, effective address, value,
 *        access width, and instruction length.
 * @return true if the instruction is a supported memory read or write; false otherwise.
 */
bool app2_disassemble_memory_instruction(s3k_word_t pc, app2_memory_instruction_t *instruction);

/**
 * @brief Handle one faulting protected-memory instruction.
 *
 * Disassemble the instruction, grant its required access, verify and correct
 * the word before a load or record the new parity before a store, execute the
 * instruction, revoke the temporary capability, and advance the saved PC.
 * An uncorrectable read or any unrecoverable handling error must fail-stop
 * instead of resuming App2.
 */
void app2_handle_memory_access_fault(void);

/**
 * @brief Grant a temporary memory capability for the decoded access.
 *
 * Grant read/write access so SECDED can repair a data bit before the operation.
 *
 * @param instruction Decoded faulting memory instruction.
 * @return S3K_SUCCESS on success, or an S3K error code.
 */
s3k_err_t app2_grant_memory_access(const app2_memory_instruction_t *instruction);

/**
 * @brief Verify and, when possible, correct one protected word before a load.
 *
 * Retrieve the word's parity from @p parity_map and use SECDED to check the
 * word at @p word_address. The caller must fail-stop on an uncorrectable error
 * or a missing parity entry; it must not resume App2 with corrupted data.
 *
 * @param word_address Aligned address of the word to verify.
 * @param parity_map Mapping containing the word's stored parity.
 * @return SECDED result for the word.
 */
secdec_status_t app2_verify_read_word(secdec_word_t *word_address, secdec_parity_map_t *parity_map);

/**
 * @brief Calculate and record SECDED parity for the word produced by a store.
 *
 * @param word_address Aligned address of the word that will be written.
 * @param resulting_word Complete machine-word value after applying the store.
 * @param parity_map Mapping in which to store the new parity.
 * @return true if the parity entry was recorded; false if the map could not be updated.
 */
bool app2_record_write_parity(s3k_word_t word_address, s3k_word_t resulting_word,
			      secdec_parity_map_t *parity_map);

/**
 * @brief Execute the decoded memory instruction while its temporary capability is active.
 *
 * Perform the decoded load or store exactly once, updating the destination
 * register for a load or protected memory for a store.
 *
 * @param instruction Decoded faulting memory instruction.
 * @return S3K_SUCCESS on success, or an S3K error code.
 */
s3k_err_t app2_execute_memory_instruction(const app2_memory_instruction_t *instruction);

/**
 * @brief Remove a temporary memory capability after instruction execution.
 *
 * @return S3K_SUCCESS on success, or an S3K error code.
 */
s3k_err_t app2_revoke_memory_access();

/**
 * @brief Advance the saved exception PC past the handled instruction.
 *
 * @param instruction_length Length in bytes of the decoded instruction.
 */
void app2_advance_exception_pc(uint8_t instruction_length);

/**
 * @brief Stop App2 without returning after an uncorrectable SECDED error.
 */
_Noreturn void app2_fail_stop(void);
