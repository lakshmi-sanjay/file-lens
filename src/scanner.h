#ifndef SCANNER_H
#define SCANNER_H

#include "file_metadata.h"

int scan_directory(const char* dir_path,fc_t *ptr_fc);
void init_file_collection(fc_t *collection);
void free_file_collection(fc_t *collection);

#endif