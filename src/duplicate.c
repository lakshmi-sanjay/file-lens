#include "duplicate.h"
#include "scanner.h"
#include <stdio.h>
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include "file_metadata.h"
#include <stdint.h>

//hash table functions
static int init_hashtable(hti_t *ptr_ht,size_t capacity)
{
    if(capacity==0)
        return -1;
    ptr_ht->arr=calloc(capacity,sizeof(list_t));
    if(ptr_ht->arr==NULL)
        return -1;
    ptr_ht->hash_cap=capacity;
    ptr_ht->hash_count=0;
    return 0;
    
}
static void free_hashtable(hti_t* ptr_ht)
{
    if(ptr_ht==NULL)
        return;
    for(size_t i=0;i<ptr_ht->hash_cap;i++)
    {
        free_list(&ptr_ht->arr[i]);
    }
    free(ptr_ht->arr);
    ptr_ht->arr=NULL;
    ptr_ht->hash_cap=0;
    ptr_ht->hash_count=0;
}
static size_t hash_identity(identity_t id,size_t capacity)
{
    size_t hash=id.device;
    hash=hash*31u+(uintmax_t)id.ino_no;
    return (size_t)hash%capacity;
}

static int ind_occupied(hti_t* ptr_ht,size_t h)
{
    if(ptr_ht->arr[h].head_t==NULL)
        return 0;
    return 1;   
}
static node_t* create_node(identity_t id,size_t no)
{
    node_t* n=malloc(sizeof(node_t));
    if(n==NULL)
        return NULL;
    n->grpno=no;
    n->key=id;
    n->next=NULL;
    return n;
}
static int insert_list(list_t* ptr_list,identity_t id,size_t no)
{
    node_t*n=create_node(id,no);
    if(n==NULL)
        return -1;
    if(ptr_list->head_t==NULL)
    {
        ptr_list->head_t=n;
    }
    else
    {
        node_t* temp=ptr_list->head_t;
        ptr_list->head_t=n;
        n->next=temp;
    }
    return 0;
}

static int insert_hash(identity_collection_t* ptr_ic,size_t fmi,identity_t id,hti_t* ptr_ht)
{
    
    size_t hash=hash_identity(id,ptr_ht->hash_cap);
    int p=ind_occupied(ptr_ht,hash);
    if(p)
    {
        node_t *temp=ptr_ht->arr[hash].head_t;
        while(temp!=NULL)
        {
            if(temp->key.device==id.device && temp->key.ino_no==id.ino_no)    //files pointing to same underlying inode(hard link)
            {

                //RESIZING IN CASE OF INSUFFICIENT SPACE IN FM INDEX ARRAY OF THE IDENTITY
                if(ptr_ic->i[temp->grpno].i_capacity==ptr_ic->i[temp->grpno].count_hl)
                {
                    size_t newcapacity=ptr_ic->i[temp->grpno].i_capacity*2;
                    size_t* t=realloc((ptr_ic->i[temp->grpno]).same_i_index,newcapacity*sizeof(size_t));
                    if(t==NULL)
                        return -1;
                    ptr_ic->i[temp->grpno].same_i_index=t;
                    ptr_ic->i[temp->grpno].i_capacity=newcapacity;
                }
                (ptr_ic->i[temp->grpno]).same_i_index[(ptr_ic->i[temp->grpno]).count_hl++]=fmi;
                return 0;
            }
            temp=temp->next;
        }
    }
    //if not found or not occupied that means new identity grp
    if(add_identitygrp(ptr_ic,id,fmi)==-1)
        return -1;
    //also new entry in hash table
    if(insert_list(&ptr_ht->arr[hash],id,ptr_ic->count_i-1)==-1)
        return -1;
    ptr_ht->hash_count++;
    return 0;

}
static void free_list(list_t* ptr_list)
{
    if(ptr_list->head_t==NULL)
        return;
    node_t* temp=ptr_list->head_t;
    while(temp!=NULL)
    {
        ptr_list->head_t=temp->next;
        free(temp);
        temp=temp->next;
    }
    ptr_list->head_t = NULL;
}

//--------------------------------------------------------------------------------------------------------------------------------------------
static int init_identity_collection(identity_collection_t* ptr_ic,size_t capacity)
{
    if(capacity==0)
        return -1;
    ptr_ic->i=calloc(capacity,sizeof(same_identity_t) );
    if(ptr_ic->i==NULL)
        return -1;
    ptr_ic->count_i=0;
    ptr_ic->capacity_i=capacity;
    return 0;
}
static identity_t* create_identity(struct file_metadata fm)
{
    identity_t* id=malloc(sizeof(identity_t));
    if(id==NULL)
        return NULL;
    id->device=fm.dev;
    id->ino_no=fm.ino;
    return id;
}
static same_identity_t* create_identity_grp(size_t fmi,identity_t id)
{
    same_identity_t* ig=malloc(sizeof(same_identity_t));
    if(ig==NULL)
        return NULL;
    ig->same_i_index=malloc(INITIAL_GROUP_CAPACITY*sizeof(size_t));
    if(ig->same_i_index==NULL)
    {
        free(ig);
        return NULL;
    }
    ig->count_hl=1;
    ig->same_i_index[0]=fmi;
    ig->i_capacity=INITIAL_GROUP_CAPACITY;
    ig->common_i=id;
    return ig;
}
static int add_identitygrp(identity_collection_t* ptr_ic,identity_t id,size_t fmi)
{
    same_identity_t *i=create_identity_grp(fmi,id);
    if(i==NULL)
        return -1;
    //RESIZING IF INSUFFICIENT SPACE
    if(ptr_ic->capacity_i==ptr_ic->count_i)
    {
        size_t newcapacity=ptr_ic->capacity_i*2;
        same_identity_t* temp=realloc(ptr_ic->i,newcapacity*sizeof(same_identity_t));
        if(temp==NULL)
        {
            free(i->same_i_index);
            free(i);
            return -1;
        }
        ptr_ic->i=temp;
        ptr_ic->capacity_i=newcapacity;
    }
    ptr_ic->i[ptr_ic->count_i++]=*i;
    free(i);
    return 0;
}
int group_by_identity(fc_t *ptr_fc,identity_collection_t* ptr_ic)
{
    if(ptr_fc==NULL || ptr_ic==NULL)
        return -1;
    hti_t ht;
    if(init_hashtable(&ht,INITIAL_HASH_CAPACITY)==-1)
    {
        return -1;
    }
    for(size_t i=0;i<ptr_fc->count;i++)
    {
        identity_t *id=create_identity(ptr_fc->fm[i]);
        if(id==NULL)
        {
            free_hashtable(&ht);
            return -1;
        }
        if(insert_hash(ptr_ic,i,*id,&ht)==-1)
        {
            free(id);
            free_hashtable(&ht);
            return -1;
        }
        free(id);
    }
    free_hashtable(&ht);
    return 0;
}

static void free_ic(identity_collection_t* ptr_ic)
{
    if(ptr_ic==NULL)
        return;
    for(int i=0;i<ptr_ic->capacity_i;i++)
    {
        if(ptr_ic->i[i].same_i_index!=NULL)
            free(ptr_ic->i[i].same_i_index);
    }
    free(ptr_ic->i);
    ptr_ic->i=NULL;
    ptr_ic->capacity_i=0;
    ptr_ic->count_i=0;
    
}