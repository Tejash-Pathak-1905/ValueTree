#include "merkle.h"

#define FNV_OFFSET UINT64_C(14695981039346656037)
#define FNV_PRIME UINT64_C(1099511628211)

_Static_assert(VT_MAX_ID > 0 && (VT_MAX_ID & (VT_MAX_ID - 1)) == 0,
               "The Merkle leaf count must be a power of two");

static uint64_t hash_byte(uint64_t hash, unsigned byte)
{
    return (hash ^ (byte & 255u)) * FNV_PRIME;
}

static uint64_t hash_word(uint64_t hash, uint64_t word)
{
    /* Fixed byte order gives the same roots across machines. */
    for (unsigned i = 0; i < 8; ++i) {
        hash = hash_byte(hash, (unsigned)(word & UINT64_C(255)));
        word >>= 8;
    }
    return hash;
}

static uint64_t hash_row(const Row *row)
{
    if (!row->present) {
        return hash_byte(FNV_OFFSET, 0);
    }
    uint64_t hash = hash_byte(FNV_OFFSET, 1);
    hash = hash_word(hash, (uint64_t)row->minutes);
    hash = hash_byte(hash, (unsigned)row->passed);
    for (const char *letter = row->cluster; *letter != '\0'; ++letter) {
        hash = hash_byte(hash, (unsigned char)*letter);
    }
    return hash;
}

void merkle_build(const Dataset *dataset, MerkleTree *tree)
{
    tree->nodes[0] = 0;
    for (unsigned id = 1; id <= VT_MAX_ID; ++id) {
        tree->nodes[VT_MAX_ID + id - 1] = hash_row(&dataset->rows[id]);
    }
    for (unsigned node = VT_MAX_ID - 1; node > 0; --node) {
        uint64_t hash = hash_byte(FNV_OFFSET, 2);
        hash = hash_word(hash, tree->nodes[2 * node]);
        tree->nodes[node] = hash_word(hash, tree->nodes[2 * node + 1]);
    }
}

static void compare_node(unsigned node, const MerkleTree *before,
                         const MerkleTree *after, const Dataset *updated,
                         Change *changes, DiffStats *stats)
{
    ++stats->nodes_visited;
    if (before->nodes[node] == after->nodes[node]) {
        return;
    }
    if (node < VT_MAX_ID) {
        compare_node(2 * node, before, after, updated, changes, stats);
        compare_node(2 * node + 1, before, after, updated, changes, stats);
        return;
    }

    unsigned id = node - VT_MAX_ID + 1;
    ChangeKind kind = MODIFIED;
    if (!updated->rows[id].present) {
        kind = REMOVED;
    } else if (before->nodes[node] == hash_byte(FNV_OFFSET, 0)) {
        kind = ADDED;
    }
    changes[stats->count++] = (Change){id, kind};
}

DiffStats merkle_diff(const MerkleTree *before, const MerkleTree *after,
                      const Dataset *updated, Change changes[VT_MAX_ID])
{
    DiffStats stats = {0};
    compare_node(1, before, after, updated, changes, &stats);
    return stats;
}
