#ifndef CRC_H
#define CRC_H
#include <stdint.h>
#include <stddef.h>

#define CRC_LEN 7

void calculate_crc(const uint8_t *data, size_t len, char *crc_out);
int  check_crc(const uint8_t *packet, size_t len);
void print_bits(const char *str);

#endif