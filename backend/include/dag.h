#ifndef VT_DAG_H
#define VT_DAG_H

#include <stdbool.h>
#include <stddef.h>

#define DAG_CAPACITY 16

typedef struct {
    size_t count;
    const char *names[DAG_CAPACITY];
    size_t out_count[DAG_CAPACITY];
    unsigned outgoing[DAG_CAPACITY][DAG_CAPACITY];
} Dag;

int dag_add_node(Dag *dag, const char *name);
bool dag_add_edge(Dag *dag, unsigned from, unsigned to);
/* Mark affected nodes, including start. */
bool dag_reachable(const Dag *dag, unsigned start, bool marked[DAG_CAPACITY]);
/* Return false when the graph contains a cycle. */
bool dag_topological_order(const Dag *dag, unsigned order[DAG_CAPACITY]);
void dag_training_pipeline(Dag *dag);

#endif
