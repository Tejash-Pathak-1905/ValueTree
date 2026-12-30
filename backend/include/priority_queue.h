#ifndef VT_PRIORITY_QUEUE_H
#define VT_PRIORITY_QUEUE_H

#include "dataset.h"

typedef struct {
    unsigned id;
    int score;
} Candidate;

typedef struct {
    Candidate items[VT_MAX_ID];
    size_t size;
} PriorityQueue;

bool priority_push(PriorityQueue *queue, Candidate candidate);
bool priority_pop(PriorityQueue *queue, Candidate *candidate);

#endif
