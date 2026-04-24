#include <stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include "arguments.h"
#include<string.h>
#include "cpu.h"
#include <math.h>
#include "data-block.h"

RAM* create_ram(int ram_size, int block_size)
{
    RAM *ram = (RAM *) malloc(sizeof(RAM));
    if(ram == NULL){
        fprintf(stderr, "malloc error for ram\n");
        return NULL;
    }
    ram->block_size = block_size;
    int rounded = ((ram_size + block_size - 1) / block_size) * block_size;
    ram->num_blocks = rounded / block_size;
    ram->data_blocks = (Datablock **) calloc(ram->num_blocks, sizeof(Datablock *));
    if(ram->data_blocks == NULL){
        fprintf(stderr, "calloc error for ram data_blocks\n");
        free(ram);
        return NULL;
    }

    //initialize all the datablock and create memory
    for(int i = 0; i < ram->num_blocks; i++){
        ram->data_blocks[i] = create_datablock(block_size);
        if(ram->data_blocks[i] == NULL){
            fprintf(stderr, "malloc error for ram block %d\n", i);
            ram->num_blocks = i;
            free_ram(ram);
            return NULL;
        }
    }
    return ram;
}

void free_ram(RAM* ram){
    if(ram == NULL) return;
    for(int i = 0; i < ram->num_blocks; i++)
        free_datablock(ram->data_blocks[i]);
    free(ram->data_blocks);
    free(ram);
}

Datablock* get_block_ram(RAM* ram, Address addr){
    uint32_t block_index = addr.address / ram->block_size;
    return ram->data_blocks[block_index];
}

void set_block_ram(RAM* ram, Address addr, Datablock *block){
    uint32_t block_index = addr.address / ram->block_size;
    memcpy(ram->data_blocks[block_index]->data, block->data, ram->block_size);
}


