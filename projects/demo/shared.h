#pragma once // prevent multiple inclusion

#define BITFLIP_SHARED_BASE (APP1_RAM_ORIGIN + APP1_RAM_LENGTH)
#define BITFLIP_SHARED_SIZE 32u
#define BITFLIP_MESSAGE "BITFLIP-DEMO"
#define BITFLIP_MESSAGE_LENGTH (sizeof(BITFLIP_MESSAGE) - 1u) // Exclude \0 since we want app3 to flip bits in the message

_Static_assert(BITFLIP_MESSAGE_LENGTH < BITFLIP_SHARED_SIZE, "message must fit in shared memory");
