// Edges go from a prerequisite to its consumer.
enum Stage { TRAIN_DATA, PREPARE, TRAIN, EVALUATE, REPORT, VALIDATION, STAGES };
static const int edges[][2] = {
    {TRAIN_DATA, PREPARE}, {PREPARE, TRAIN}, {TRAIN, EVALUATE},
    {VALIDATION, EVALUATE}, {EVALUATE, REPORT}
};
static int queue[STAGES];

int trace_dependencies(int start)
{
    int seen[STAGES] = {0};
    int count = 1;
    queue[0] = start;
    seen[start] = 1;
    for (int head = 0; head < count; head++) {
        for (int edge = 0; edge < 5; edge++) {
            int next = edges[edge][1];
            if (edges[edge][0] == queue[head] && !seen[next]) {
                seen[next] = 1;
                queue[count++] = next;
            }
        }
    }
    return count;
}

int reached_stage(int index) { return queue[index]; }
int edge_stage(int edge, int endpoint) { return edges[edge][endpoint]; }
