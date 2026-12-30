#ifndef DUPLICATE_DETECTOR_H
#define DUPLICATE_DETECTOR_H
#include "file_metadata.h"


struct identity
{
    dev_t drive;
    ino_t ino_no;
};
typedef struct identity identity;

struct duplicate_grp
{
    size_t* fm_index;
    size_t ingrp_capacity;
    size_t common_size;
    size_t no_pres;


};
typedef struct duplicate_grp d_g;

typedef struct {
    d_g *groups;
    size_t no_grps;
    size_t grp_capacity;
} duplicate_collection_t;

void detect_duplicates(fc_t* collection);
void group(fc_t *collection);
void hash_verify(fc_t* collection);

#endif