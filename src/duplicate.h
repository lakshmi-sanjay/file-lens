#ifndef DUPLICATE_DETECTOR_H
#define DUPLICATE_DETECTOR_H
#define INITIAL_GROUP_CAPACITY 4
#define INITIAL_HASH_CAPACITY 16
#include "file_metadata.h"

struct identity                          //identifies one underlying file
{
    dev_t device;
    ino_t ino_no;
};
typedef struct identity identity_t;

struct same_identity                     //files refering to same underlying file(hard links)
{
    size_t* same_i_index;
    size_t i_capacity;
    size_t count_hl;
    struct identity common_i;
};
typedef struct same_identity same_identity_t;    

struct identity_collection               //structure storing array of different identities
{
    same_identity_t *i;
    size_t count_i;
    size_t capacity_i;
};
typedef struct identity_collection identity_collection_t;

struct same_size                         //identity grps whose underlying file is of same size(possible duplicate-candidate for sha-256)
{
    same_identity_t* groups;
    off_t common_size;
    size_t count_i;
    size_t ingrpcapacity;
};
typedef struct same_size same_size_t;

//intermediate hash table structure(separate chaining)
struct node
{
    size_t grpno;
    identity_t key;
    struct node* next;
};
typedef struct node node_t;
struct list
{
    struct node* head_t;
};
typedef struct list list_t;
struct hash_table_identity
{
    list_t* arr;
    size_t hash_cap;
    size_t hash_count;
};
typedef struct hash_table_identity hti_t;




void detect_duplicates(fc_t* collection);
int group_by_identity(fc_t *collection,identity_collection_t* ptr_ic);
void hash_verify(fc_t* collection);

#endif