#include <stdio.h>
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include "file_metadata.h"
/*dynamically allocated blocks
  ptr_dir
  fm filemetdata array
  inner_directory_path
  path array inside fm
  */




int scan_directory(const char* dir_path)
{
    DIR *ptr_dir=opendir(dir_path);

    if(ptr_dir==NULL)
    {
        perror("opening directory failed");
        return -1;
    }
    struct stat metadata;
    int scan_flag=0;
    int no_of_char_snprintf;
    int lstat_flag=0;
    
    //array of file metadatas
    size_t capacity=128;
    size_t count=0;
    struct file_metadata* fm=(struct file_metadata*)malloc(capacity*sizeof(struct file_metadata));
    if (fm == NULL)
    {
        perror("malloc failed");
        closedir(ptr_dir);
        return -1;    //no metadata stored so scanner completely fails
    }
    
   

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
                scan_flag=-1;     //next read entry may succeed so continue but indicate that there was an issue in scanning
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
                for(int i=0;i<count;i++)
                {
                    free(fm[i].path);
                }
                free(fm);
                closedir(ptr_dir);
                return -1;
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
                scan_flag=-1; //this file name is too long so indicate issue but continue because next file name may be fine
            }
            else
            {
                lstat_flag=lstat(inner_dir_path,&metadata);
                if(lstat_flag==0)
                {
                    //nested directory further recursion
                    if(S_ISDIR(metadata.st_mode))
                    {
                        if(scan_directory(inner_dir_path)==-1)
                            scan_flag=-1;


                    }

                    //file encountered so extract its metadata
                    else if(S_ISREG(metadata.st_mode))
                    {
                        if(count==capacity)
                        {
                            size_t newcapacity=capacity*2;
                            struct file_metadata* temp=(struct file_metadata*)realloc(fm,newcapacity*sizeof(struct file_metadata));
                            if(temp==NULL)
                            {
                                perror("realloc failed");
                                
                                free(inner_dir_path);
                                //realloc failure indicates memory can no longer be allocated so scanning should stop
                                for(int i=0;i<count;i++)
                                {
                                    free(fm[i].path);
                                }
                                free(fm);
                                closedir(ptr_dir);
                                return -1;
                            }
                            else
                            {
                                capacity=newcapacity;
                                fm=temp;
                            }
                        }
                        printf("\n%s",inner_dir_path);
                        printf("\nextracting metadata");
                        fm[count].size=metadata.st_size;
                        fm[count].mode=metadata.st_mode;
                        fm[count].dev=metadata.st_dev;
                        fm[count].modified=metadata.st_mtime;
                        fm[count].ino=metadata.st_ino;
                        fm[count].path=malloc(strlen(inner_dir_path) + 1);
                        if (fm[count].path == NULL)
                        {
                            perror("path allocation failed");
                            scan_flag=-1;   //indicate issue and continue
                            
                        }
                        else
                        {
                            strcpy(fm[count].path, inner_dir_path);
                            count++;
                        }
                        
                        

                    }
                }
            
                else
                {
                    perror("lstat failed");
                    scan_flag=-1;
                }
                free(inner_dir_path);
            }



        }
    }
    for(int i=0;i<count;i++)
    {
        free(fm[i].path);
    }
    free(fm);

    closedir(ptr_dir);
    return scan_flag;
}

//------------------------------TEST------------------------------------------------------------------------------
int main(void)
{
    
    int f=scan_directory("test_data");
    if (f == -1)
    printf("\nScanning encountered errors.\n");
    else
    printf("\nScanning completed successfully.\n");
    
}