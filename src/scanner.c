#include "scanner.h"
#include <stdio.h>
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include "file_metadata.h"
/*dynamically allocated blocks
these should be freed properly
  ptr_dir
  fm(filemetdata array)
  inner_directory_path
  path array inside fm
  */

void init_file_collection(fc_t *collection)
{
    collection->fm=NULL;
    collection->count=0;
    collection->capacity=0;
}

void free_file_collection(fc_t *collection)
{
    if(collection->fm!=NULL)
    {
        for(size_t i=0;i<collection->count;i++)
        {
            free(collection->fm[i].path);
        }
        free(collection->fm);
    }
    collection->fm=NULL;
    collection->count=0;
    collection->capacity=0;
}

int scan_directory(const char* dir_path,fc_t *ptr_fc)
{
    DIR *ptr_dir=opendir(dir_path);

    if(ptr_dir==NULL)
    {
        perror("opening directory failed");
        return SCAN_FATAL;
    }
    struct stat metadata;
    int scan_flag=SCAN_SUCCESS;
    int no_of_char_snprintf;
    int lstat_flag=0;
    
    struct dirent *next_entry;
    while(1)
    {
        errno=0;
        next_entry=readdir(ptr_dir);
        if(next_entry==NULL)
        {
            if(errno!=0)
            {
                perror("readdir failed");
                scan_flag=SCAN_PARTIAL;     
            }
            break;
        }
        if(strcmp(next_entry->d_name,".")!=0 && strcmp(next_entry->d_name,"..")!=0)
        {
            char *name=next_entry->d_name;
            
            size_t size=strlen(dir_path)+strlen(name)+2;
            char *inner_dir_path=(char*)malloc(size*sizeof(char));
            if(inner_dir_path==NULL)
            {
                perror("memory allocation failed");
                
                closedir(ptr_dir);
                return SCAN_FATAL;
            }
            else
            {
                no_of_char_snprintf=snprintf(inner_dir_path,size, "%s/%s",dir_path,name);
            }
            //handling file_path reconstruction failure
            if (no_of_char_snprintf < 0||(size_t)no_of_char_snprintf>=size)
            {
                printf("\nfile path too long.");
                free(inner_dir_path);
                scan_flag=SCAN_PARTIAL; //this file name is too long so indicate issue but continue because next file name may be fine
            }
            else
            {
                lstat_flag=lstat(inner_dir_path,&metadata);
                if(lstat_flag==0)
                {
                    //nested directory further recursion
                    if(S_ISDIR(metadata.st_mode))
                    {
                        scan_status child_status =scan_directory(inner_dir_path, ptr_fc);

                        if (child_status == SCAN_FATAL)
                        {
                            free(inner_dir_path);
                            closedir(ptr_dir);
                            return SCAN_FATAL;
                        }

                        if (child_status == SCAN_PARTIAL)
                        {
                            scan_flag = SCAN_PARTIAL;
                        }
                        
                    }
                    //file encountered so extract its metadata
                    else if(S_ISREG(metadata.st_mode))
                    {
                        if(ptr_fc->count==ptr_fc->capacity)
                        {
                            size_t newcapacity;
                            if(ptr_fc->capacity==0)
                                newcapacity=128;
                            else
                                newcapacity=ptr_fc->capacity*2;
                            struct file_metadata* temp=(struct file_metadata*)realloc(ptr_fc->fm,newcapacity*sizeof(struct file_metadata));
                            if(temp==NULL)
                            {
                                perror("realloc failed");
                                
                                free(inner_dir_path);
                                //realloc failure indicates memory can no longer be allocated so scanning should stop
                                
                                closedir(ptr_dir);
                                return SCAN_FATAL;
                            }
                            else
                            {
                                ptr_fc->capacity=newcapacity;
                                ptr_fc->fm=temp;
                            }
                        }
                        printf("\n%s",inner_dir_path);
                        printf("\nextracting metadata");
                        ptr_fc->fm[ptr_fc->count].size=metadata.st_size;
                        ptr_fc->fm[ptr_fc->count].mode=metadata.st_mode;
                        ptr_fc->fm[ptr_fc->count].dev=metadata.st_dev;
                        ptr_fc->fm[ptr_fc->count].modified=metadata.st_mtime;
                        ptr_fc->fm[ptr_fc->count].ino=metadata.st_ino;
                        ptr_fc->fm[ptr_fc->count].no_links=metadata.st_nlink;
                        ptr_fc->fm[ptr_fc->count].path=malloc(strlen(inner_dir_path) + 1);
                        if (ptr_fc->fm[ptr_fc->count].path == NULL)
                        {
                            perror("path allocation failed");
                            free(inner_dir_path);
                            closedir(ptr_dir);
                            return SCAN_FATAL;

                            
                        }
                        else
                        {
                            strcpy(ptr_fc->fm[ptr_fc->count].path, inner_dir_path);
                            ptr_fc->count++;
                        }
                    }
                }
            
                else
                {
                    perror("lstat failed");
                    scan_flag=SCAN_PARTIAL;
                }
                free(inner_dir_path);
            }
        }
    }
    
    if (closedir(ptr_dir)==-1)
    {
        perror("closedir failed");
        if (scan_flag==SCAN_SUCCESS)
            scan_flag=SCAN_PARTIAL;
    }
    return scan_flag;
}

//------------------------------TEST------------------------------------------------------------------------------

//run large_dir_test in terminal
int main(void)
{
    fc_t file_collection;
    init_file_collection(&file_collection);
    scan_status result = scan_directory("test_data_large", &file_collection);
    printf("\nFiles collected: %zu\n", file_collection.count);
    if (result == SCAN_PARTIAL)
        printf("Scan completed with some issues.\n");
    else if (result == SCAN_SUCCESS)
        printf("Scan completed successfully.\n");
    else
        printf("Scan failed.\n");
    free_file_collection(&file_collection);
    return result == SCAN_FATAL ? EXIT_FAILURE : EXIT_SUCCESS;
}
