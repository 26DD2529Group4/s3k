#include <stdio.h>
#include "../../secdec.h"

const char* status_to_string(secdec_status_t status) {
    switch (status) {
        case SECDEC_CLEAN:
            return "CLEAN";
        case SECDEC_DATA_CORRECTED:
            return "DATA_CORRECTED";
        case SECDEC_PARITY_CORRECTED:
            return "PARITY_CORRECTED";
        case SECDEC_DOUBLE_ERROR:
            return "DOUBLE_ERROR";
        case SECDEC_INVALID_ARGUMENT:
            return "INVALID_ARGUMENT";
        case SECDEC_FAILED:
            return "FAILED";
        default:
            return "UNKNOWN";
    }
}

int main() {
    bool tests_to_run[] = {true, true, true, true, true};

    secdec_word_t original_word = 0b1011;
    secdec_parity_t original_parity = 0b0001;

    secdec_word_t word;
    secdec_parity_t parity;
    secdec_status_t status;

    // #################################
    // #### single bitflip in data #####
    // #################################
    if (tests_to_run[0])
    {
        word = 0b0011; // bitflip in position 7 (data index 3)
        parity = original_parity;

        printf("--- Single bitflip in data ---\n");
        printf("Original word:          0b%04lb\n", original_word);
        printf("Original parity:        0b%04b\n", original_parity);
        printf("Word with bitflip:      0b%04lb\n", word);
        printf("Parity with bitflip:    0b%04b\n", parity);

        secdec_status_t status = secdec_check_and_correct(&word, &parity);
        printf("Status: %s\n", status_to_string(status));
        printf("Corrected word:         0b%04lb\n", word);
        printf("Corrected parity:       0b%04b\n", parity);
    }

    // ################################################
    // #### single bitflip in syndrome parity bit #####
    // ################################################
    if (tests_to_run[1])
    {
        word = original_word;
        parity = original_parity ^ (1U << 1); // bitflip in position 2

        printf("--- Single bitflip in syndrome parity bit ---\n");
        printf("Original word:          0b%04lb\n", original_word);
        printf("Original parity:        0b%04b\n", original_parity);
        printf("Word:                   0b%04lb\n", word);
        printf("Parity:                 0b%04b\n", parity);

        status = secdec_check_and_correct(&word, &parity);
        printf("Status: %s\n", status_to_string(status));
        printf("Corrected word:         0b%04lb\n", word);
        printf("Corrected parity:       0b%04b\n", parity);
    }
        
    // ##############################################
    // #### single bitflip in global parity bit #####
    // ##############################################
    if (tests_to_run[2])
    {
        word = original_word;
        parity = original_parity ^ (1U << (SECDEC_PARITY_BITS - 1)); // bitflip in global parity bit

        printf("--- Single bitflip in global parity bit ---\n");
        printf("Original word:          0b%04lb\n", original_word);
        printf("Original parity:        0b%04b\n", original_parity);
        printf("Word:                   0b%04lb\n", word);
        printf("Parity:                 0b%04b\n", parity);

        status = secdec_check_and_correct(&word, &parity);
        printf("Status: %s\n", status_to_string(status));
        printf("Corrected word:         0b%04lb\n", word);
        printf("Corrected parity:       0b%04b\n", parity);
    }

    // #########################
    // #### double bitflip #####
    // #########################
    if (tests_to_run[3])
    {
        word = original_word ^ (1U << 1) ^ (1U << 2); // bitflips in positions 3 and 5
            parity = original_parity;

        printf("--- Double bitflip ---\n");
        printf("Original word:          0b%04lb\n", original_word);
        printf("Original parity:        0b%04b\n", original_parity);
        printf("Word:                   0b%04lb\n", word);
        printf("Parity:                 0b%04b\n", parity);

        status = secdec_check_and_correct(&word, &parity);
        printf("Status: %s\n", status_to_string(status));
        printf("Corrected word:         0b%04lb\n", word);
        printf("Corrected parity:       0b%04b\n", parity);
    }

    // ####################
    // #### no bitflip ####
    // ####################
    if (tests_to_run[4])
    {
        word = original_word;
        parity = original_parity;

        printf("--- No bitflip ---\n");
        printf("Original word:          0b%04lb\n", original_word);
        printf("Original parity:        0b%04b\n", original_parity);
        printf("Word:                   0b%04lb\n", word);
        printf("Parity:                 0b%04b\n", parity);

        status = secdec_check_and_correct(&word, &parity);
        printf("Status: %s\n", status_to_string(status));
        printf("Corrected word:         0b%04lb\n", word);
        printf("Corrected parity:       0b%04b\n", parity);
    }
    return 0;
}