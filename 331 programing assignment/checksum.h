#ifndef CHECKSUM_H
#define CHECKSUM_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

/* ─────────────────────────────────────────────
   FCS / Checksum Functions
   (Provided by course assignment — do not modify)
───────────────────────────────────────────── */

/*
 * Internal helper: generates a 32-bit checksum from a binary string.
 * Not to be called directly by the developer.
 */
static uint32_t generate32bitChecksum(const char* valueToConvert) {
    uint32_t checksum = 0;
    while (*valueToConvert) {
        checksum += *valueToConvert++;
        checksum += (checksum << 10);
        checksum ^= (checksum >> 6);
    }
    checksum += (checksum << 3);
    checksum ^= (checksum >> 11);
    checksum += (checksum << 15);
    return checksum;
}

/*
 * Main checksum function to be called by the developer.
 *
 * Parameters:
 *   ptr                - Pointer to the frame structure
 *   size               - sizeof(frame structure)
 *   bytesToSkipFromStart - bytes to skip from the beginning (usually 0)
 *   bytesToSkipFromEnd   - bytes to skip from the end (use 4 to skip FCS field)
 *
 * Example usage:
 *   frame.fcs = getCheckSumValue(&frame, sizeof(frame), 0, 4);
 *
 * IMPORTANT: Your frame struct MUST use __attribute__((packed))
 */
static uint32_t getCheckSumValue(const void *ptr, size_t size,
                                  ssize_t bytesToSkipFromStart,
                                  size_t  bytesToSkipFromEnd) {
    const unsigned char *byte = (const unsigned char *)ptr;

    char binaryString[9];
    binaryString[8] = '\0';

    char *buffer = malloc(1);
    buffer[0] = '\0';

    for (size_t i = 1; i <= size; i++) {
        for (int j = 7; j >= 0; j--) {
            int bit = (byte[i - 1] >> j) & 1;
            binaryString[7 - j] = bit + '0';
        }
        buffer = realloc(buffer, strlen(buffer) + strlen(binaryString) + 1);
        strcat(buffer, binaryString);
    }

    buffer[strlen(buffer) - (bytesToSkipFromEnd * 8)] = '\0';
    memmove(buffer, buffer + (bytesToSkipFromStart * 8),
            strlen(buffer) - (bytesToSkipFromStart * 8) + 1);

    uint32_t checkSumValue = generate32bitChecksum(buffer);
    free(buffer);
    return checkSumValue;
}

#endif /* CHECKSUM_H */
