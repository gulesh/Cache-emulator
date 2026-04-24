#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include "arguments.h"
#include<string.h>
#include "cpu.h"

#define DOUBLE_SIZE 8
//global variables
CPU* cpu;

Replacement_Policy string_to_rp(char *val){
    if (strcasecmp(val, "random") == 0){
        return RANDOM;
    } else if(strcasecmp(val, "FIFO") == 0){
        return FIFO;
    } else {
        return LRU;
    }
}

Algorithm string_to_algo(char *val){
    if (strcmp(val, "daxpy") == 0){
        return daxpy;
    } else if(strcmp(val, "mxm") == 0){
        return mxm;
    } else {
        return mxm_block;
    }
}

int parseOptions(int argc, char **argv, char *optstring, Arguments *args)
{
    int c;
    extern char *optarg;
    extern int optind, optopt;
    int errflg = 0; 
    while((c = getopt(argc, argv, optstring)) != -1)
    {   
        switch(c){
            case 'd':
                args->dim = atoi(optarg);
                break;
            case 'c':
                args->cache_size = atoi(optarg);
                break;
            case 'b':
                args->block_size = atoi(optarg);
                break;
            case 'n':
                args->associativity = atoi(optarg);
                break;
            case 'r':
                args->rp = string_to_rp(optarg);
                break;
            case 'a':
                args->alg = string_to_algo(optarg);
                break;
            case 'p':
                args->print_solution = 1;
                break;
            case 'm':
                args->is_multilevel = TRUE;
                break;
            case 'f':
                args->blocking_factor = atoi(optarg);
                break;
            case ':':
                fprintf(stderr, "Options -%c requires an argument\n", optopt); 
                break;
            case '?':
                fprintf(stderr, "Unrecognized option: %c\n", optopt);
                break;
            default:
                errflg++;
        }
   }
    return errflg;
}

const char *rp_to_string(Replacement_Policy rp) {
    switch (rp) {
    case LRU:    return "LRU";
    case FIFO:   return "FIFO";
    case RANDOM: return "RANDOM";
    default:     return "UNKNOWN_RP";
    }
}

const char *alg_to_string(Algorithm alg) {
    switch (alg) {
    case daxpy:     return "daxpy";
    case mxm:       return "mxm";
    case mxm_block: return "blocked mxm";
    default:        return "UNKNOWN_ALG";
    }
}

void print_emulator_info(Arguments *args){
    printf("INPUTS====================================\n");
    printf("Ram Size                   =    %zu bytes\n", args->ram_size);
    printf("Cache Size(L1)             =    %zu bytes\n", args->cache_size);
    if(args->is_multilevel){
        int l2_blocks = L2_CACHE_SIZE / MULTILEVEL_BLOCK_SIZE;
        int l2_sets   = l2_blocks / MULTILEVEL_ASSOCIATIVITY;
        printf("Cache Size(L2)             =    %d bytes\n", L2_CACHE_SIZE);
        printf("L2 Block Size              =    %d bytes\n", MULTILEVEL_BLOCK_SIZE);
        printf("L2 Total Blocks            =    %d\n", l2_blocks);
        printf("L2 Associativity           =    %d\n", MULTILEVEL_ASSOCIATIVITY);
        printf("L2 Number of Sets          =    %d\n", l2_sets);
        printf("L2 Replacement Policy      =    %s\n", rp_to_string(MULTILEVEL_REPLACEMENT_POLICY));
    }
    printf("Block Size                 =    %zu bytes\n", args->block_size);
    printf("Total Blocks in Cache      =    %d\n", args->total_blocks);
    printf("Associativity              =    %d\n", args->associativity);
    printf("Number of Sets             =    %d\n", args->num_sets);
    printf("Replacement Policy         =    %s\n", rp_to_string(args->rp));
    printf("Algorithm                  =    %s\n", alg_to_string(args->alg));
    printf("MXM Blocking Factor        =    %d\n", args->blocking_factor);
    printf("Matrix or Vector dimension =    %d\n", args->dim);
    printf("Multilevel cache:          =    %s\n", args->is_multilevel ? "True" : "False");
    
}

Arguments * set_defalt_args(){
    Arguments *args = (Arguments *) malloc(sizeof(Arguments)); 

    if(args == NULL)
    {
        printf("malloc error for Aguments struct \n");
        return NULL;
    }
    args->cache_size = 65536;
    args->block_size = 64;
    args->associativity = 2;
    args->rp = LRU;
    args->alg = mxm_block;
    args->dim = 480;
    args->blocking_factor = 32;
    args->total_blocks = args->cache_size / args->block_size;
    args->num_sets = args->cache_size / args->block_size / args->associativity;
    args->print_solution = 0;
    args->is_multilevel = FALSE;

    return args;
}

void init_cpu(CPU *cpu, Arguments *args){

    cpu->is_multilevel = args->is_multilevel; //set the flag
    if (args->is_multilevel)
    {
        args->cache_size = L1_MULTILEVEL_SIZE;
        args->associativity = MULTILEVEL_ASSOCIATIVITY;
        args->rp = MULTILEVEL_REPLACEMENT_POLICY;
        args->block_size    = MULTILEVEL_BLOCK_SIZE;
    }

    // recompute derived fields in case CLI overrode defaults
    args->total_blocks = args->cache_size / args->block_size;
    args->num_sets = args->cache_size / args->block_size / args->associativity;

    //create level one cache
    cpu->ram = create_ram(args->ram_size, args->block_size);
    cpu->cache = create_cache(args);
    if(cpu->is_multilevel)
    {
        cpu->l2_cache = create_l2_cache();
        //l2 stats
        cpu->l2_read_hits = 0;
        cpu->l2_read_misses = 0;
        cpu->l2_write_hits = 0;
        cpu->l2_write_misses = 0;
    }
    //instructions counters
    cpu->num_loads = 0;
    cpu->num_stores = 0;
    cpu->num_adds = 0;
    cpu->num_mults = 0;
    //l1 stats
    cpu->read_hits = 0;
    cpu->read_misses = 0;
    cpu->write_hits = 0;
    cpu->write_misses = 0;
    //others
    cpu->tick = 0;
    cpu->dram_accesses = 0;

}

int init(Arguments* args){

    cpu = (CPU *) malloc(sizeof(CPU));
    if( cpu == NULL){
        fprintf(stderr, "malloc error for cpu\n");
        return 1;
    }

    // RAM must hold all data structures for the chosen algorithm
    size_t n = args->dim;
    size_t ram_size;
    if(args->alg == daxpy)
        ram_size = 3 * n * DOUBLE_SIZE;
    else
        ram_size = 3 * n * n * DOUBLE_SIZE;
    
    args->ram_size = ram_size;
    //initialize cpu
    init_cpu(cpu, args); 
    if (cpu->cache == NULL || (cpu->l2_cache == NULL && cpu->is_multilevel) || cpu->ram == NULL){
        return 1;
    }
    return 0;
}

void print_stats(CPU *c){
    uint64_t total_reads  = c->read_hits  + c->read_misses;
    uint64_t total_writes = c->write_hits + c->write_misses;
    uint64_t total_instr  = c->num_loads + c->num_stores + c->num_adds + c->num_mults;

    printf("RESULTS===================================\n");
    printf("Instruction count:             %lu\n", total_instr);
    printf("  Loads                      = %lu\n", c->num_loads);
    printf("  Stores                     = %lu\n", c->num_stores);
    printf("  Adds                       = %lu\n", c->num_adds);
    printf("  Mults                      = %lu\n", c->num_mults);

    printf("L1 Read hits:                  %lu\n", c->read_hits);
    printf("L1 Read misses:                %lu\n", c->read_misses);
    printf("L1 Read miss rate:             %.2f%%\n",
        total_reads  > 0 ? (double)c->read_misses  / total_reads  * 100.0 : 0.0);
    printf("L1 Write hits:                 %lu\n", c->write_hits);
    printf("L1 Write misses:               %lu\n", c->write_misses);
    printf("L1 Write miss rate:            %.2f%%\n",
        total_writes > 0 ? (double)c->write_misses / total_writes * 100.0 : 0.0);

    if (c->is_multilevel) {
        uint64_t l2_total_reads  = c->l2_read_hits  + c->l2_read_misses;
        uint64_t l2_total_writes = c->l2_write_hits + c->l2_write_misses;

        printf("L2 Read hits:                  %lu\n", c->l2_read_hits);
        printf("L2 Read misses:                %lu\n", c->l2_read_misses);
        printf("L2 Read miss rate:             %.2f%%\n",
            l2_total_reads  > 0 ? (double)c->l2_read_misses  / l2_total_reads  * 100.0 : 0.0);
        printf("L2 Write hits:                 %lu\n", c->l2_write_hits);
        printf("L2 Write misses:               %lu\n", c->l2_write_misses);
        printf("L2 Write miss rate:            %.2f%%\n",
            l2_total_writes > 0 ? (double)c->l2_write_misses / l2_total_writes * 100.0 : 0.0);
    }

    printf("DRAM accesses:                 %lu\n", c->dram_accesses);
}

void run_daxpy(Arguments *args);
void run_mxm(Arguments *args);
void run_mxm_block(Arguments *args);

void cache_emulator(Arguments* args){
    if(init(args)){
        fprintf(stderr, "error with init\n");
        exit(1);
    }

    print_emulator_info(args);

    switch(args->alg){
        case daxpy:     run_daxpy(args);      break;
        case mxm:       run_mxm(args);        break;
        case mxm_block: run_mxm_block(args);  break;
    }

    if (args->print_solution)
        print_solution(cpu, args);

    print_stats(cpu);
}

int main(int argc, char **argv){
    Arguments *args = set_defalt_args();

    char *optstring = ":c:b:n:r:a:d:pmf:";
    if(parseOptions(argc, argv, optstring, args)){
        return 1;
    }

    cache_emulator(args);
    free_cache(cpu->cache);
    if(cpu->is_multilevel) free_cache(cpu->l2_cache);
    free_ram(cpu->ram);
    free(cpu);
    free(args);
    return 0;
}