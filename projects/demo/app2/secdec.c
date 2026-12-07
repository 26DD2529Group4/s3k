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
    #include <stdio.h>
    size_t r = SECDEC_PARITY_BITS;
    
    secdec_parity_t parity_bits = 0;
    uint8_t global_parity = 0;

    for (size_t pos = 0; pos < sizeof(secdec_word_t) * 8; ++pos) {
        uint8_t bit = (word>>pos) & 1;
        printf("Bit at position %zu: %u\n", pos, bit);
        
        // update the global parity bit
        global_parity ^= bit;
        printf("Global parity after position %zu: %u\n", pos, global_parity);

        // update the parity bits based on the position of the data bit
        for (size_t p_index = 0; p_index < r; p_index++)
        {
            if ((pos+1) & (1UL << p_index)) {
                parity_bits ^= (bit << p_index);
            }
        }
        printf("Parity bits after position %zu: 0b%04b\n", pos, parity_bits);
    }
    
    // add the global parity bit to the parity bits
    return parity_bits |= (global_parity << (r - 1));
}