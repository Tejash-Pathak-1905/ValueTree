// Higher score wins. Equal scores are ordered by the smaller record ID.
typedef struct { int id, score; } Candidate;
static Candidate heap[1024];
static int size;

static int higher(Candidate a, Candidate b)
{
    return a.score > b.score || (a.score == b.score && a.id < b.id);
}

void clear_queue(void) { size = 0; }
int queued_id(int index) { return heap[index].id; }

void enqueue(int id, int score)
{
    Candidate item = {id, score};
    int pos = size++;
    while (pos > 0) {
        int parent = (pos - 1) / 2;
        if (!higher(item, heap[parent])) break;
        heap[pos] = heap[parent];
        pos = parent;
    }
    heap[pos] = item;
}

int dequeue(void)
{
    if (size == 0) return -1;
    int id = heap[0].id;
    Candidate last = heap[--size];
    int pos = 0;
    while (2 * pos + 1 < size) {
        int child = 2 * pos + 1;
        if (child + 1 < size && higher(heap[child+1], heap[child])) child++;
        if (!higher(heap[child], last)) break;
        heap[pos] = heap[child];
        pos = child;
    }
    heap[pos] = last;
    return id;
}
