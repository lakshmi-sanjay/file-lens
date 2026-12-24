#include <stdio.h>
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

int scan_directory(const char* dir_path)
{
    struct stat metadata;
    int scan_flag=0;
    int no_of_char_snprintf;
    int lstat_flag=0;
    DIR *ptr_dir=opendir(dir_path);
    if(ptr_dir==NULL)
    {
        perror("opening directory failed");
        return -1;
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
                scan_flag=-1;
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
                return -1;
            }
            no_of_char_snprintf=snprintf(inner_dir_path,size, "%s/%s",dir_path,name);

            //handling file_path reconstruction failure
            if (no_of_char_snprintf < 0||(size_t)no_of_char_snprintf>=size)
            {
                printf("\nfile path too long.");
                free(inner_dir_path);
                scan_flag=-1;
            }
            else
            {
                lstat_flag=lstat(inner_dir_path,&metadata);
                if(lstat_flag==0)
                {
                    if(S_ISDIR(metadata.st_mode))
                    {
                        if(scan_directory(inner_dir_path)==-1)
                            scan_flag=-1;

                    }
                    else if(S_ISREG(metadata.st_mode))
                    {
                        printf("\n%s",inner_dir_path);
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