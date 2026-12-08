#include "../../secdec.h"
#include <stdio.h>

int main() {
    secdec_word_t word = 0b1011; // Example word, should return 0001
    secdec_parity_t parity = secdec_encode(word);
    printf("Word: 0b%04lb, Parity: 0b%04b\n", word, parity);
    return 0;
}