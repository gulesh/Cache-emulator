#include <stdint.h>

#ifndef _ADDRESS_H
#define _ADDRESS_H

typedef struct {
    uint32_t address;
    uint32_t tag;
    uint32_t index;
    uint32_t offset;
} Address;

Address create_address(uint32_t addr, int offset_bits, int index_bits);

#endif