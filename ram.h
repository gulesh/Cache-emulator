#ifndef _RAM_H
#define _RAM_H

#include "data-block.h"
#include "address.h"

typedef struct {
    int num_blocks;
    int block_size;
    Datablock **data_blocks; //array of block pointers
} RAM;

RAM* create_ram(int ram_size, int block_size);

Datablock* get_block_ram(RAM* ram, Address addr);
void set_block_ram(RAM* ram, Address addr, Datablock *block); 

void free_ram(RAM* ram); 

#endif