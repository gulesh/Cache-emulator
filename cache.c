#include <stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include "arguments.h"
#include<string.h>
#include "cpu.h"
#include <math.h>
#include "data-block.h"

Cache* create_cache(Arguments *args){
    Cache *cache = (Cache *) malloc(sizeof(Cache));
    if(cache == NULL){
        fprintf(stderr, "malloc error for cache\n");
        return NULL;
    }
    //set properties of the cache
    cache->associativity = args->associativity;
    cache->block_size = args->block_size;
    cache->num_blocks = args->cache_size / args->block_size;
    cache->offset_bits = (int) log2((double) cache->block_size );
    cache->num_sets = cache->num_blocks / cache->associativity; 
    cache->index_bits = (int) log2((double) cache->num_sets );
    cache->tag_bits = ADDRESS_BITS - cache->index_bits - cache->offset_bits;
    cache->rp = args->rp;
    
    cache->sets = (CacheLine **) malloc(sizeof(CacheLine *) * cache->num_sets);
    if(cache->sets == NULL){
        fprintf(stderr, "malloc error for CacheLine\n");
        cache->num_sets = 0; //reset the set count for the cache before freeing 
        free_cache(cache);
        return NULL;
    }
    
    //create cache lines
    for(int i = 0; i < cache->num_sets; i++){
        cache->sets[i] = (CacheLine *) calloc(cache->associativity, sizeof(CacheLine));
        if (cache->sets[i] == NULL) {
            fprintf(stderr, "malloc error for set %d\n", i);
            cache->num_sets = i; //set the num to how many were created to mark for free
            free_cache(cache);
            return NULL;
        }
        for (int j = 0; j < cache->associativity; j++) {
            cache->sets[i][j].data_block = create_datablock(cache->block_size);
            if (cache->sets[i][j].data_block == NULL) {
                fprintf(stderr, "malloc error for datablock at set %d line %d\n", i, j);
                cache->num_sets = i + 1;
                free_cache(cache);
                return NULL;
            }
        }
    }
    return cache;
}

Cache* create_l2_cache(){
    Cache *cache = (Cache *) malloc(sizeof(Cache));
    if (cache == NULL) {
        fprintf(stderr, "malloc error for level 2 cache\n");
        return NULL;
    }
    //set default properties of cache
    cache->block_size = MULTILEVEL_BLOCK_SIZE; 
    cache->associativity = MULTILEVEL_ASSOCIATIVITY; //same as l1
    cache->num_blocks = L2_CACHE_SIZE / cache->block_size;
    cache->offset_bits = (int) log2((double) cache->block_size);
    cache->num_sets = cache->num_blocks / cache->associativity;
    cache->index_bits = (int) log2((double) cache->num_sets);
    cache->tag_bits = ADDRESS_BITS - cache->index_bits - cache->offset_bits;
    cache->rp = MULTILEVEL_REPLACEMENT_POLICY;

    cache->sets = (CacheLine **) malloc(sizeof(CacheLine *) * cache->num_sets);
    if(cache->sets == NULL){
        fprintf(stderr, "malloc error for CacheLine L2 cache\n");
        cache->num_sets = 0; //reset the set count for the cache before freeing 
        free_cache(cache);
        return NULL;
    }
    
    //create cache lines
    for(int i = 0; i < cache->num_sets; i++){
        cache->sets[i] = (CacheLine *) calloc(cache->associativity, sizeof(CacheLine));
        if (cache->sets[i] == NULL) {
            fprintf(stderr, "L2: malloc error for set %d\n", i);
            cache->num_sets = i; //set the num to how many were created to mark for free
            free_cache(cache);
            return NULL;
        }
        for (int j = 0; j < cache->associativity; j++) {
            cache->sets[i][j].data_block = create_datablock(cache->block_size);
            if (cache->sets[i][j].data_block == NULL) {
                fprintf(stderr, "L2: malloc error for datablock at set %d line %d\n", i, j);
                cache->num_sets = i + 1;
                free_cache(cache);
                return NULL;
            }
        }
    }
    return cache;
}

void free_cache(Cache *cache){

    if (cache == NULL) return;

    int n_sets = cache->num_sets;
    int associativity = cache->associativity;

    //iterate sets
    for(int i = 0; i < n_sets; i++){
        //free each cache line
        for(int j = 0; j < associativity; j++)
        {
            //free each data block
            if(cache->sets[i][j].data_block != NULL)
            {
                free_datablock(cache->sets[i][j].data_block);
            }
        }
        //free the set
        if(cache->sets[i] != NULL)
        {
            free(cache->sets[i]);
        }
    }
    //free the sets in the cache
    if(cache->sets != NULL)
    {
        free(cache->sets);
    }
    free(cache);
}

CacheLine* get_block_cache(Cache *cache, Address addr){
    CacheLine *set = cache->sets[addr.index];
    for(int i = 0; i < cache->associativity; i++){
        if(set[i].valid && set[i].tag == addr.tag)
            return &set[i];
    }
    return NULL;
}

double* get_double_cache(Cache *cache, Address addr){
    CacheLine *line = get_block_cache(cache, addr);
    if (line == NULL) return NULL;
    return &line->data_block->data[addr.offset / DOUBLE_SIZE];
}

