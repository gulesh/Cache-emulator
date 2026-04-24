#include <stdio.h>
#include <stdint.h>
#include "address.h"

Address create_address(uint32_t addr, int offset_bits, int index_bits)
{
    Address a;
    a.address = addr;

    uint32_t offset_mask = (1 << offset_bits) - 1;
    a.offset = addr & offset_mask;

    uint32_t index_mask = (1 << index_bits) - 1;
    a.index = (addr >> offset_bits) & index_mask;

    a.tag = addr >> (offset_bits + index_bits);

    return a;
}
