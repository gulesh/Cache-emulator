#ifndef _CPU_H
#define _CPU_H

#include "cache.h"
#include "ram.h"
#include <stdint.h>

typedef struct {
    Cache *cache;
    Cache *l2_cache;
    RAM *ram;

    // instruction counts
    uint64_t num_loads;
    uint64_t num_stores;
    uint64_t num_adds;
    uint64_t num_mults;

    // cache events
    uint64_t read_hits;
    uint64_t read_misses;
    uint64_t write_hits;
    uint64_t write_misses;

    //l2 stats
    uint64_t l2_read_hits;
    uint64_t l2_read_misses;
    uint64_t l2_write_hits;
    uint64_t l2_write_misses;

    uint64_t dram_accesses;

    //flag for cache level
    int is_multilevel; //default is False

    uint64_t tick;
} CPU;

double load_double(CPU* cpu, uint32_t address);
void store_double(CPU *cpu, uint32_t address, double value);
double add_double(CPU *cpu, double a, double b);
double mult_double(CPU *cpu, double a, double b);
void   print_solution(CPU *cpu, Arguments *args);


#endif