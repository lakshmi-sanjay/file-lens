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
struct file_metadata_collection
{
    struct file_metadata *fm;
    size_t count;
    size_t capacity;
};
typedef struct file_metadata_collection fc_t;
typedef enum
{
    SCAN_SUCCESS = 0,
    SCAN_PARTIAL = 1,
    SCAN_FATAL = -1
} scan_status;
#endif