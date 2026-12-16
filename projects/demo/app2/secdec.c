#include "secdec.h"

bool secdec_parity_map_get(const secdec_parity_map_t *map, s3k_word_t word_address, secdec_parity_t *parity)
{
    if (map == NULL || parity == NULL) {
        return false;
    }

    for (size_t i = 0; i < map->count; ++i) {
        if (map->entries[i].word_address == word_address) {
            *parity = map->entries[i].parity;
            return true;
        }
    }
    return false;
}

bool secdec_parity_map_set(secdec_parity_map_t *map, s3k_word_t word_address, secdec_parity_t parity)
{
    if (map == NULL || map->entries == NULL) {
        return false;
    }

    // Check if the entry already exists and update it
    for (size_t i = 0; i < map->count; ++i) {
        if (map->entries[i].word_address == word_address) {
            map->entries[i].parity = parity;
            return true;
        }
    }

    // Add a new entry
    if (map->count >= map->capacity) {
        return false; // Map is full
    }
    
    map->entries[map->count].word_address = word_address;
    map->entries[map->count].parity = parity;
    map->count++;
    return true;
}

secdec_parity_t secdec_encode(secdec_word_t word)
{
    // #include <stdio.h>
    size_t r = SECDEC_PARITY_BITS;
    size_t n = SECDEC_WORD_BITS;
    
    secdec_parity_t parity_bits = 0;
    uint8_t global_parity = 0;
    size_t data_index = 0;

    for (size_t pos = 1; pos < n + r; ++pos) {
        //skip parity bit positions (powers of 2)
        if ((pos & (pos - 1)) == 0) {
            continue;
        }
        
        uint8_t bit = (word>>data_index) & 1UL;
        // printf("---\nBit at position %zu: %u\n", pos, bit);
        data_index++;

        // update the global parity bit
        global_parity ^= bit;
        // printf("Global parity: %u\n", global_parity);

        // update the parity bits based on the position of the data bit
        for (size_t p_index = 0; p_index < r; p_index++)
        {
            if (pos & (1UL << p_index)) {
                parity_bits ^= (bit << p_index);
            }
        }
        // printf("Parity bits: 0b%04b\n", parity_bits);
    }
    // calculate final global parity bit and add in front of the parity bits
    for (size_t p_index = 0; p_index < r; p_index++)
    {
        global_parity ^= (parity_bits >> p_index) & 1;
    }
    return parity_bits |= (global_parity << (r - 1));
}

secdec_status_t secdec_check_and_correct(secdec_word_t *word, secdec_parity_t *stored_parity)
{
    if (word == NULL || stored_parity == NULL) {
        return SECDEC_INVALID_ARGUMENT;
    }

    // syndrome calculation
    // global parity bit is treated separately, so we mask it out
    const secdec_parity_t data_parity_mask = (1U << (SECDEC_PARITY_BITS - 1)) - 1U;
    secdec_parity_t stored_data_parity_bits = *stored_parity & data_parity_mask;
    secdec_parity_t calculated_data_parity_bits = secdec_encode(*word) & data_parity_mask;
    secdec_parity_t syndrome = calculated_data_parity_bits ^ stored_data_parity_bits;

    // general parity calculation
    secdec_parity_t stored_global_parity_bit = *stored_parity >> (SECDEC_PARITY_BITS - 1);
    secdec_parity_t calculated_global_parity_bit = 0;
    for (size_t i = 0; i < SECDEC_PARITY_BITS-1; ++i) {
        calculated_global_parity_bit ^= ((*stored_parity) >> i) & 1;
    }
    for (size_t i = 0; i < SECDEC_WORD_BITS; ++i) {
        calculated_global_parity_bit ^= (*word >> i) & 1;
    }
    secdec_parity_t global = calculated_global_parity_bit ^ stored_global_parity_bit;

    // correction
    if (syndrome == 0 && global == 0) {
        return SECDEC_CLEAN; // no bitflip was detected
    }

    if (syndrome == 0 && global != 0) {
        *stored_parity ^= (1U << (SECDEC_PARITY_BITS - 1));
        return SECDEC_PARITY_CORRECTED; // bitflip on global parity bit corrected
    }

    if (syndrome != 0 && global == 0) {
        return SECDEC_DOUBLE_ERROR; // more than one bitflip was detected
    }

    const secdec_parity_t max_hamming_position =
        SECDEC_WORD_BITS + SECDEC_PARITY_BITS - 1U;

    // uneven syndrome: bitflip on data bits
    if (syndrome > 0 && syndrome <= max_hamming_position &&
        (syndrome & (syndrome - 1)) != 0) {
        // the bitflip index is equal to syndrome - number of significative bits - 1
        uint8_t bits_count = 0;
        while (syndrome >> bits_count) {
            bits_count++;
        }
        uint8_t bitflip_index = syndrome - bits_count - 1;
        *word ^= (1UL << (bitflip_index));
        return SECDEC_DATA_CORRECTED; // bitflip on data bit corrected
    }

    // even syndrome: bitflip on parity bits
    if (syndrome > 0 && syndrome <= max_hamming_position &&
        (syndrome & (syndrome - 1)) == 0) {
        uint8_t bitflip_index = 0; // equals to the number of zeros before the 1 in syndrome 
        while (!((syndrome >> bitflip_index) & 1)) {
            bitflip_index++;
        }
        *stored_parity ^= (1U << (bitflip_index));
        return SECDEC_PARITY_CORRECTED; // bitflip on parity bit corrected
    }

    return SECDEC_FAILED; // Unexpected error
}