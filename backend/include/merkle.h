#ifndef VT_MERKLE_H
#define VT_MERKLE_H

#include "dataset.h"
#include <stdint.h>

typedef enum { ADDED, REMOVED, MODIFIED } ChangeKind;

typedef struct {
    unsigned id;
    ChangeKind kind;
} Change;

typedef struct {
    uint64_t nodes[2 * VT_MAX_ID];
} MerkleTree;

typedef struct {
    size_t count;
    size_t nodes_visited;
} DiffStats;

void merkle_build(const Dataset *dataset, MerkleTree *tree);
/* changes must have room for VT_MAX_ID entries. */
DiffStats merkle_diff(const MerkleTree *before, const MerkleTree *after,
                      const Dataset *updated, Change changes[VT_MAX_ID]);

#endif
