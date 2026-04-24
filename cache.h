#ifndef _CACHE_H
#define _CACHE_H

#include "data-block.h"
#include "address.h"
#include <stdint.h>
#include "arguments.h"

#define ADDRESS_BITS 32
#define DOUBLE_SIZE 8
#define L2_CACHE_SIZE 131072  //in bytes
#define MULTILEVEL_BLOCK_SIZE 64
#define MULTILEVEL_ASSOCIATIVITY 8
#define MULTILEVEL_REPLACEMENT_POLICY LRU
#define L1_MULTILEVEL_SIZE 32768  //in bytes

typedef struct {
    Datablock *data_block;
    int valid;
    uint64_t lru_counter;
    uint64_t fifo_counter;
    uint32_t tag;
} CacheLine;

typedef struct {
    CacheLine **sets; //array of sets
    int num_sets; //number of sets
    int associativity; //lines per set
    int block_size;
    int offset_bits;
    int index_bits;
    int tag_bits;
    int num_blocks;
    Replacement_Policy rp;
} Cache;

Cache* create_cache(Arguments *args);
Cache* create_l2_cache();

double* get_double_cache(Cache* cache, Address addr);
CacheLine* get_block_cache(Cache* cache, Address addr);

void free_cache(Cache *cache);

#endif