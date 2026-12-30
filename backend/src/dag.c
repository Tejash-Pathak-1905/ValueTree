#include "dag.h"

int dag_add_node(Dag *dag, const char *name)
{
    if (dag->count == DAG_CAPACITY) {
        return -1;
    }
    size_t index = dag->count++;
    dag->names[index] = name;
    return (int)index;
}

bool dag_add_edge(Dag *dag, unsigned from, unsigned to)
{
    if (from >= dag->count || to >= dag->count || from == to) {
        return false;
    }
    for (size_t i = 0; i < dag->out_count[from]; ++i) {
        if (dag->outgoing[from][i] == to) {
            return false;
        }
    }
    dag->outgoing[from][dag->out_count[from]++] = to;
    return true;
}

bool dag_reachable(const Dag *dag, unsigned start, bool marked[DAG_CAPACITY])
{
    for (size_t i = 0; i < DAG_CAPACITY; ++i) {
        marked[i] = false;
    }
    if (start >= dag->count) {
        return false;
    }

    unsigned queue[DAG_CAPACITY] = {start};
    size_t tail = 1;
    marked[start] = true;
    for (size_t head = 0; head < tail; ++head) {
        unsigned node = queue[head];
        for (size_t i = 0; i < dag->out_count[node]; ++i) {
            unsigned next = dag->outgoing[node][i];
            if (!marked[next]) {
                marked[next] = true;
                queue[tail++] = next;
            }
        }
    }
    return true;
}

bool dag_topological_order(const Dag *dag, unsigned order[DAG_CAPACITY])
{
    size_t incoming[DAG_CAPACITY] = {0};
    for (size_t node = 0; node < dag->count; ++node) {
        for (size_t i = 0; i < dag->out_count[node]; ++i) {
            ++incoming[dag->outgoing[node][i]];
        }
    }

    /* The output array doubles as Kahn's FIFO queue. */
    size_t tail = 0;
    for (size_t node = 0; node < dag->count; ++node) {
        if (incoming[node] == 0) {
            order[tail++] = (unsigned)node;
        }
    }
    for (size_t head = 0; head < tail; ++head) {
        unsigned node = order[head];
        for (size_t i = 0; i < dag->out_count[node]; ++i) {
            unsigned next = dag->outgoing[node][i];
            if (--incoming[next] == 0) {
                order[tail++] = next;
            }
        }
    }
    return tail == dag->count;
}

void dag_training_pipeline(Dag *dag)
{
    enum { TRAIN_DATA, VALIDATION_DATA, PREPARE, TRAIN, EVALUATE, REPORT };
    *dag = (Dag){0};
    dag_add_node(dag, "training dataset");
    dag_add_node(dag, "validation dataset");
    dag_add_node(dag, "prepare training rows");
    dag_add_node(dag, "train model");
    dag_add_node(dag, "evaluate accuracy");
    dag_add_node(dag, "report metrics");
    dag_add_edge(dag, TRAIN_DATA, PREPARE);
    dag_add_edge(dag, PREPARE, TRAIN);
    dag_add_edge(dag, TRAIN, EVALUATE);
    dag_add_edge(dag, VALIDATION_DATA, EVALUATE);
    dag_add_edge(dag, EVALUATE, REPORT);
}
