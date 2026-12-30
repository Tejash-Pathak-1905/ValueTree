#ifndef VT_DATASET_H
#define VT_DATASET_H

#include <stdbool.h>
#include <stddef.h>

#define VT_MAX_ID 1024
#define VT_MAX_MINUTES 1440
#define VT_CLUSTER_LEN 24

typedef struct {
    bool present;
    int minutes;
    int passed;
    char cluster[VT_CLUSTER_LEN];
} Row;

typedef struct {
    /* A row's ID is its array index. Index zero is unused. */
    Row rows[VT_MAX_ID + 1];
    size_t count;
} Dataset;

bool dataset_load(const char *path, Dataset *out, char *error, size_t error_size);
void dataset_set(Dataset *dataset, unsigned id, Row row);

#endif
