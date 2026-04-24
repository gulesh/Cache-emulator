#include <stdio.h>
#include <stdlib.h>
#include "data-block.h"

#define DOUBLE_SIZE 8

Datablock* create_datablock(int block_size)
{
    Datablock* db = (Datablock *) malloc(sizeof(Datablock));
    if( db == NULL){
        fprintf(stderr, "malloc error for data block\n");
        return NULL;
    }
    
    db->size = block_size; //size in bytes
    db->num_doubles = block_size / DOUBLE_SIZE;

    db->data = (double *) malloc(sizeof(double) * db->num_doubles);

    if( db->data == NULL)
    {
        fprintf(stderr, "malloc failed for block data field\n");
        free(db);
        return NULL;
    }

    return db;
}

void free_datablock(Datablock *db){
    if(db == NULL) return;
    if(db->data != NULL) free(db->data);
    free(db);
}

