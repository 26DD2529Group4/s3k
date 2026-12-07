#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "s3k.h"

/**
 * @brief Result of checking a word with SECDED.
 */
typedef enum {
	SECDEC_CLEAN,             ///< No bitflip was detected.
	SECDEC_CORRECTED,         ///< A single-bit error was corrected.
	SECDEC_UNCORRECTABLE,     ///< More than one bitflip was detected.
	SECDEC_MISSING_PARITY,    ///< No parity entry exists for the protected word.
	SECDEC_INVALID_ARGUMENT,  ///< An argument was invalid.
} secdec_status_t;

typedef s3k_word_t secdec_word_t; ///< Size of a protected machine word. We can use shorter words to reduce the risk of having more than one bitflip.
typedef uint8_t secdec_parity_t; ///< Number of SECDED parity bits for a protected machine word.

/**
 * @brief One parity entry, keyed by the address of an aligned machine word.
 */
typedef struct {
	s3k_word_t word_address; ///< Aligned address of the protected word.
	secdec_word_t word_value;  ///< Value of the protected word.
	secdec_parity_t parity;          ///< SECDED parity bits for the protected word.
} secdec_parity_entry_t;

/**
 * @brief Caller-owned mapping of protected word addresses to SECDED parity.
 *
 * The backing entries must reside outside the protected memory section.
 */
typedef struct {
	secdec_parity_entry_t *entries; ///< Storage for parity entries.
	size_t count;                    ///< Number of entries currently stored.
	size_t capacity;                 ///< Maximum number of entries.
} secdec_parity_map_t;

/**
 * @brief Look up the stored parity for an aligned machine-word address.
 *
 * @param map Mapping to query.
 * @param word_address Aligned address of the protected word.
 * @param parity Receives the stored SECDED parity bits on success.
 * @return true if an entry exists and was returned; false otherwise.
 */
bool secdec_parity_map_get(const secdec_parity_map_t *map, s3k_word_t word_address, secdec_parity_t *parity);

/**
 * @brief Store or replace the parity associated with an aligned word address.
 *
 * @param map Mapping to update.
 * @param word_address Aligned address of the protected word.
 * @param parity SECDED parity bits to store.
 * @return true if the entry was stored; false if the arguments are invalid or the map is full.
 */
bool secdec_parity_map_set(secdec_parity_map_t *map, s3k_word_t word_address, secdec_parity_t parity);

/**
 * @brief Calculate SECDED parity bits for one machine word.
 *
 * @param word Data word to encode.
 * @return Compact SECDED parity code for @p word.
 */
uint8_t secdec_encode(secdec_word_t word);

/**
 * @brief Check a machine word against its stored SECDED parity and correct a single-bit error.
 *
 * @param word Data word to check; corrected in place when one data bit is in error.
 * @param stored_parity SECDED parity code previously stored for the word.
 * @return SECDEC_CLEAN, SECDEC_CORRECTED, SECDEC_UNCORRECTABLE, or
 *         SECDEC_INVALID_ARGUMENT.
 */
secdec_status_t secdec_check_and_correct(secdec_word_t *word, secdec_parity_t stored_parity);
