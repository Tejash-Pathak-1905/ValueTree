typedef unsigned long long Hash;

#define LEAVES 1024
#define OFFSET 14695981039346656037ULL
#define PRIME 1099511628211ULL

// One tree per dataset. Index 1 is the root.
static Hash trees[2][2 * LEAVES];
static int visited[2 * LEAVES];
static int visits;

static Hash byte(Hash hash, unsigned value)
{
    return (hash ^ (value & 255)) * PRIME;
}

static Hash word(Hash hash, Hash value)
{
    for (int i = 0; i < 8; i++) {
        hash = byte(hash, value);
        value >>= 8;
    }
    return hash;
}

void clear_tree(int version)
{
    for (int node = LEAVES; node < 2 * LEAVES; node++)
        trees[version][node] = byte(OFFSET, 0);
}

void set_leaf(int version, int id, int minutes, int passed, int group)
{
    const char *names[] = {"foundation", "transition", "extended"};
    Hash hash = word(byte(OFFSET, 1), minutes);
    hash = byte(hash, passed);
    for (const char *p = names[group]; *p; p++) hash = byte(hash, *p);
    trees[version][LEAVES + id - 1] = hash;
}

void build_tree(int version)
{
    Hash *tree = trees[version];
    for (int i = LEAVES - 1; i >= 1; i--) {
        Hash hash = word(byte(OFFSET, 2), tree[2*i]);
        tree[i] = word(hash, tree[2*i + 1]);
    }
}

static void compare(int node)
{
    visited[visits++] = node;
    if (trees[0][node] == trees[1][node] || node >= LEAVES) return;
    compare(2 * node);
    compare(2 * node + 1);
}

int compare_trees(void) { visits = 0; compare(1); return visits; }
int visited_node(int index) { return visited[index]; }
Hash node_hash(int version, int node) { return trees[version][node]; }
