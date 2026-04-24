#ifndef _DATABLOCK_H
#define _DATABLOCK_H

typedef struct {
    int size; //size in bytes
    int num_doubles; //double in the block
    double *data;
} Datablock;

Datablock* create_datablock(int block_size);

void free_datablock(Datablock *db);

#endif