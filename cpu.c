#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cpu.h"
#include "cache.h"
#include "ram.h"
#include "address.h"

#define DOUBLE_SIZE 8

// Inclusive policy: when an L2 line is about to be evicted, invalidate its
// copy in L1 if one exists (back-invalidation).
static void l1_back_invalidate(Cache *l1, Cache *l2, CacheLine *l2_victim, uint32_t l2_set_idx) {
    if (!l2_victim->valid) return;

    // reconstruct the block-aligned address stored in the L2 victim
    uint32_t full_addr = (l2_victim->tag << (l2->index_bits + l2->offset_bits))
                       | (l2_set_idx    <<  l2->offset_bits);

    Address l1_addr = create_address(full_addr, l1->offset_bits, l1->index_bits);
    CacheLine *set  = l1->sets[l1_addr.index];
    for (int i = 0; i < l1->associativity; i++) {
        if (set[i].valid && set[i].tag == l1_addr.tag) {
            set[i].valid = 0;
            break;
        }
    }
}

// Returns a pointer to the cache line to evict in the set at set_idx.
// Prefers invalid (empty) lines; falls back to the cache's replacement policy.
static CacheLine *find_victim(Cache *cache, uint32_t set_idx) {
    CacheLine *set = cache->sets[set_idx];

    //grab any invalid line first
    for (int i = 0; i < cache->associativity; i++) {
        if (!set[i].valid)
            return &set[i];
    }

    // All lines valid — apply replacement policy
    CacheLine *victim = &set[0];

    if (cache->rp == RANDOM) {
        victim = &set[rand() % cache->associativity];
    } else if (cache->rp == LRU) {
        // Evict the line that was least recently used (lowest lru_counter)
        for (int i = 1; i < cache->associativity; i++) {
            if (set[i].lru_counter < victim->lru_counter)
                victim = &set[i];
        }
    } else { // FIFO
        // Evict the line that was inserted earliest (lowest fifo_counter)
        for (int i = 1; i < cache->associativity; i++) {
            if (set[i].fifo_counter < victim->fifo_counter)
                victim = &set[i];
        }
    }

    return victim;
}

double load_double(CPU *cpu, uint32_t address) {
    cpu->num_loads++;
    cpu->tick++;

    Cache *cache = cpu->cache;
    Address addr = create_address(address, cache->offset_bits, cache->index_bits);

    CacheLine *line = get_block_cache(cache, addr);
    if (line != NULL) {
        // HIT L1: line already found — update lru directly
        cpu->read_hits++;
        line->lru_counter = cpu->tick;
        return line->data_block->data[addr.offset / DOUBLE_SIZE];
    }

    // L1 MISS: find victim 
    cpu->read_misses++; //note the L1 miss 
    CacheLine *victim = find_victim(cache, addr.index);

    if(cpu->is_multilevel){
         //L1 miss Look into L2 next
        Cache *cache_l2 = cpu->l2_cache;
        Address addr_l2 = create_address(address, cache_l2->offset_bits, cache_l2->index_bits);
        CacheLine *line_l2 = get_block_cache(cache_l2, addr_l2);
        if (line_l2 != NULL) {
            // HIT L2: populate L1 victim fully then return
            cpu->l2_read_hits++;
            line_l2->lru_counter = cpu->tick;
            memcpy(victim->data_block->data, line_l2->data_block->data, cache->block_size);
            victim->tag          = addr.tag;
            victim->valid        = 1;
            victim->lru_counter  = cpu->tick;
            victim->fifo_counter = cpu->tick;
            return victim->data_block->data[addr.offset / DOUBLE_SIZE];
        }
        //L2 Miss
        cpu->l2_read_misses++;
        CacheLine *victim_l2 = find_victim(cache_l2, addr_l2.index); //L2 victim
        l1_back_invalidate(cache, cache_l2, victim_l2, addr_l2.index); // inclusive: evict from L1 too
        cpu->dram_accesses++; //request need to be fulfilled by DRAM

        Datablock *blk = get_block_ram(cpu->ram, addr_l2);
        memcpy(victim->data_block->data, blk->data, cache->block_size);
        victim->tag          = addr.tag;
        victim->valid        = 1;
        victim->lru_counter  = cpu->tick;
        victim->fifo_counter = cpu->tick;

        //copy the data into L2 as well
        memcpy(victim_l2->data_block->data, blk->data, cache_l2->block_size);
        victim_l2->tag          = addr_l2.tag;
        victim_l2->valid        = 1;
        victim_l2->lru_counter  = cpu->tick;
        victim_l2->fifo_counter = cpu->tick;

        int dbl_idx = addr.offset / DOUBLE_SIZE;
        return victim->data_block->data[dbl_idx];
    } 
    //only single cache
    cpu->dram_accesses++; //request need to be fulfilled by DRAM
    Datablock *blk = get_block_ram(cpu->ram, addr);
    memcpy(victim->data_block->data, blk->data, cache->block_size);
    victim->tag          = addr.tag;
    victim->valid        = 1;
    victim->lru_counter  = cpu->tick;
    victim->fifo_counter = cpu->tick;

    int dbl_idx = addr.offset / DOUBLE_SIZE;
    return victim->data_block->data[dbl_idx];
}

void store_double(CPU *cpu, uint32_t address, double value) {
    cpu->num_stores++;
    cpu->tick++;

    Cache *cache = cpu->cache;
    Address addr = create_address(address, cache->offset_bits, cache->index_bits);
    int dbl_idx = addr.offset / DOUBLE_SIZE;

    // Write-through: fetch RAM block once — reused for write-allocate on miss
    Datablock *ram_blk = get_block_ram(cpu->ram, addr);
    ram_blk->data[dbl_idx] = value;

    CacheLine *line = get_block_cache(cache, addr);
    if (line != NULL) {
        // L1 HIT: update L1 directly
        cpu->write_hits++;
        line->data_block->data[dbl_idx] = value;
        line->lru_counter = cpu->tick;

        if (cpu->is_multilevel) {
            // write-through to L2 if block is present there too
            Cache *cache_l2 = cpu->l2_cache;
            Address addr_l2 = create_address(address, cache_l2->offset_bits, cache_l2->index_bits);
            CacheLine *line_l2 = get_block_cache(cache_l2, addr_l2);
            if (line_l2 != NULL) {
                cpu->l2_write_hits++;
                line_l2->data_block->data[addr_l2.offset / DOUBLE_SIZE] = value;
                line_l2->lru_counter = cpu->tick;
            }
        }
    } else {
        // L1 MISS
        cpu->write_misses++;
        CacheLine *victim = find_victim(cache, addr.index);

        if (cpu->is_multilevel) {
            Cache *cache_l2 = cpu->l2_cache;
            Address addr_l2 = create_address(address, cache_l2->offset_bits, cache_l2->index_bits);
            CacheLine *line_l2 = get_block_cache(cache_l2, addr_l2);

            if (line_l2 != NULL) {
                // L2 HIT: write-allocate L1 from L2, write value into both
                cpu->l2_write_hits++;
                line_l2->data_block->data[addr_l2.offset / DOUBLE_SIZE] = value;
                line_l2->lru_counter = cpu->tick;
                memcpy(victim->data_block->data, line_l2->data_block->data, cache->block_size);
                victim->data_block->data[dbl_idx] = value;
                victim->tag          = addr.tag;
                victim->valid        = 1;
                victim->lru_counter  = cpu->tick;
                victim->fifo_counter = cpu->tick;
            } else {
                // L2 MISS: write-allocate both L1 and L2 from ram_blk
                cpu->l2_write_misses++;
                cpu->dram_accesses++;
                CacheLine *victim_l2 = find_victim(cache_l2, addr_l2.index);
                l1_back_invalidate(cache, cache_l2, victim_l2, addr_l2.index); // inclusive: evict from L1 too
                memcpy(victim->data_block->data, ram_blk->data, cache->block_size);
                victim->data_block->data[dbl_idx] = value;
                victim->tag          = addr.tag;
                victim->valid        = 1;
                victim->lru_counter  = cpu->tick;
                victim->fifo_counter = cpu->tick;
                memcpy(victim_l2->data_block->data, ram_blk->data, cache_l2->block_size);
                victim_l2->data_block->data[addr_l2.offset / DOUBLE_SIZE] = value;
                victim_l2->tag          = addr_l2.tag;
                victim_l2->valid        = 1;
                victim_l2->lru_counter  = cpu->tick;
                victim_l2->fifo_counter = cpu->tick;
            }
        } else {
            // single cache: reuse ram_blk already fetched above
            cpu->dram_accesses++;
            memcpy(victim->data_block->data, ram_blk->data, cache->block_size);
            victim->data_block->data[dbl_idx] = value;
            victim->tag          = addr.tag;
            victim->valid        = 1;
            victim->lru_counter  = cpu->tick;
            victim->fifo_counter = cpu->tick;
        }
    }
}

void print_solution(CPU *cpu, Arguments *args) {
    int n = args->dim;

    if (args->alg == daxpy) {
        printf("DAXPY result vector c (length %d):\n", n);
        for (int i = 0; i < n; i++) {
            uint32_t addr = (uint32_t)((2*n + i) * DOUBLE_SIZE);
            printf("  c[%d] = %.6f\n", i, load_double(cpu, addr));
        }
    } else {
        printf("MXM result matrix C (%d x %d):\n", n, n);
        for (int i = 0; i < n; i++) {
            printf("  ");
            for (int j = 0; j < n; j++) {
                uint32_t addr = (uint32_t)((2*n*n + i*n + j) * DOUBLE_SIZE);
                printf("%12.2f", load_double(cpu, addr));
            }
            printf("\n");
        }
    }
}

double add_double(CPU *cpu, double a, double b) {
    cpu->num_adds++;
    return a + b;
}

double mult_double(CPU *cpu, double a, double b) {
    cpu->num_mults++;
    return a * b;
}
