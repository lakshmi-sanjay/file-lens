#ifndef FILE_METADATA_H
#define FILE_METADATA_H
#include <sys/types.h>
#include <time.h>

struct file_metadata
{
    off_t size;
    char *path;
    mode_t mode;
    dev_t dev;
    ino_t ino;
    time_t modified;
};
#endif