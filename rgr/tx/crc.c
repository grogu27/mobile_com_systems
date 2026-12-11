#include "crc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define POLY 0xCE   // 11001110

void calculate_crc(const uint8_t *data, size_t len, char *crc_out) {
    uint8_t crc = 0;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            if (crc & 0x80) crc = (uint8_t)((crc << 1) ^ POLY);
            else            crc = (uint8_t)(crc << 1);
        }
    }
    for (int b = 6; b >= 0; b--)
        crc_out[6 - b] = ((crc >> b) & 1) ? '1' : '0';
    crc_out[7] = '\0';
}

int check_crc(const uint8_t *packet, size_t len) {
    if (len < CRC_LEN) return 1;
    // Восстанавливаем "data + crc" как битовую строку и делим
    size_t data_len = len - CRC_LEN;
    // ... либо проще: пересчитать CRC от data и сравнить
    char expected[CRC_LEN + 1];
    calculate_crc(packet, data_len, expected);
    return memcmp(expected, packet + data_len, CRC_LEN) != 0;
}

void print_bits(const char *str) {
    for (size_t i = 0; str[i]; i++) {
        putchar(str[i]);
        if ((i + 1) % 8 == 0) putchar(' ');
    }
    putchar('\n');
}