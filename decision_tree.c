/* ValueTree lab. A depth-two classifier trained on integer study minutes.
   A split is accepted only when it reduces training mistakes. */
#define CAPACITY 1024
typedef struct { int minutes, passed; } Example;
static Example examples[CAPACITY];
static int size;
static int nodes[8];

void reset_examples(void) { size = 0; }

void add_example(int minutes, int passed)
{
    if (size < CAPACITY) examples[size++] = (Example){minutes, passed};
}

static int mistakes(int pass, int fail)
{
    return pass < fail ? pass : fail;
}

/* Node numbers follow the usual binary heap layout. A negative value
   represents a leaf (-1 for fail, -2 for pass). */
static void grow(int node, int low, int high)
{
    int pass = 0, fail = 0;
    for (int i = 0; i < size; i++) {
        Example e = examples[i];
        if (e.minutes >= low && e.minutes < high) {
            if (e.passed) pass++;
            else fail++;
        }
    }
    nodes[node] = pass > fail ? -2 : -1;
    if (node >= 4 || !pass || !fail) return;

    int best = mistakes(pass, fail), split = 0;
    for (int t = low + 1; t < high; t++) {
        int left_pass = 0, left_fail = 0;
        for (int i = 0; i < size; i++) {
            Example e = examples[i];
            if (e.minutes >= low && e.minutes < t) {
                if (e.passed) left_pass++;
                else left_fail++;
            }
        }
        int error = mistakes(left_pass, left_fail)
                  + mistakes(pass - left_pass, fail - left_fail);
        if (error < best) {
            best = error;
            split = t;
        }
    }
    if (split) {
        nodes[node] = split;
        grow(2 * node, low, split);
        grow(2 * node + 1, split, high);
    }
}

void train(void)
{
    for (int i = 1; i < 8; i++) nodes[i] = 0;
    grow(1, 0, 1441);
}

int decision(int node) { return nodes[node]; }

