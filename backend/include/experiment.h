#ifndef VT_EXPERIMENT_H
#define VT_EXPERIMENT_H

#include "merkle.h"
#include "model.h"
#include "priority_queue.h"

typedef enum { BY_ROW, BY_CLUSTER } ExperimentMode;

typedef struct {
    const Dataset *before;
    const Dataset *updated;
    const Dataset *validation;
    const Change *changes;
    size_t change_count;
    Model baseline_model;
    Model updated_model;
    Accuracy baseline_accuracy;
    Accuracy updated_accuracy;
} Experiment;

typedef struct {
    size_t reverted;
    bool trained;
    Model model;
    Accuracy accuracy;
} Trial;

bool experiment_prepare(Experiment *experiment);
bool experiment_schedule(const Experiment *experiment, ExperimentMode mode,
                         PriorityQueue *queue);
Trial experiment_run(const Experiment *experiment, ExperimentMode mode,
                     unsigned candidate_id);
const char *experiment_cluster(const Experiment *experiment, unsigned id);

#endif
