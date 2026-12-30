#include "priority_queue.h"

static bool outranks(Candidate first, Candidate second)
{
    return first.score > second.score ||
           (first.score == second.score && first.id < second.id);
}

bool priority_push(PriorityQueue *queue, Candidate candidate)
{
    if (queue->size == VT_MAX_ID) {
        return false;
    }
    size_t position = queue->size++;
    while (position > 0) {
        size_t parent = (position - 1) / 2;
        if (!outranks(candidate, queue->items[parent])) {
            break;
        }
        queue->items[position] = queue->items[parent];
        position = parent;
    }
    queue->items[position] = candidate;
    return true;
}

bool priority_pop(PriorityQueue *queue, Candidate *candidate)
{
    if (queue->size == 0) {
        return false;
    }
    *candidate = queue->items[0];
    Candidate last = queue->items[--queue->size];
    if (queue->size == 0) {
        return true;
    }

    size_t position = 0;
    while (2 * position + 1 < queue->size) {
        size_t child = 2 * position + 1;
        size_t right = child + 1;
        if (right < queue->size && outranks(queue->items[right], queue->items[child])) {
            child = right;
        }
        if (!outranks(queue->items[child], last)) {
            break;
        }
        queue->items[position] = queue->items[child];
        position = child;
    }
    queue->items[position] = last;
    return true;
}
