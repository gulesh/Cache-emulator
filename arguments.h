#ifndef _ARGUMENTS_H
#define _ARGUMENTS_H

#define TRUE 1
#define FALSE 0

typedef enum { LRU, FIFO, RANDOM } Replacement_Policy;
typedef enum {daxpy, mxm, mxm_block } Algorithm;
//all arguments are set to default 
typedef struct {
    size_t cache_size; 
    size_t block_size;
    size_t ram_size;
    int total_blocks;
    int num_sets;
    int associativity; 
    Replacement_Policy rp; 
    Algorithm alg; 
    int dim;
    int print_solution; 
    int blocking_factor;
    int is_multilevel;

} Arguments;

Arguments * set_defalt_args(void);
#endif