#include "experiment.h"

#include <stdlib.h>
#include <string.h>

/* A removal uses the old group. A move belongs to its new group. */
static const Row *candidate_row(const Experiment *experiment, unsigned id)
{
    if (experiment->updated->rows[id].present) {
        return &experiment->updated->rows[id];
    }
    return &experiment->before->rows[id];
}

const char *experiment_cluster(const Experiment *experiment, unsigned id)
{
    return candidate_row(experiment, id)->cluster;
}

bool experiment_prepare(Experiment *experiment)
{
    if (experiment->validation->count == 0 ||
        !model_train(experiment->before, &experiment->baseline_model) ||
        !model_train(experiment->updated, &experiment->updated_model)) {
        return false;
    }

    experiment->baseline_accuracy = model_evaluate(experiment->baseline_model,
                                                    experiment->validation, NULL);
    experiment->updated_accuracy = model_evaluate(experiment->updated_model,
                                                   experiment->validation, NULL);
    return true;
}

static int change_score(const Experiment *experiment, Change change, int relevance)
{
    const Row *old_row = &experiment->before->rows[change.id];
    const Row *new_row = &experiment->updated->rows[change.id];
    const Row *row = candidate_row(experiment, change.id);

    int magnitude = 100;
    if (change.kind == MODIFIED && old_row->passed == new_row->passed) {
        int delta = abs(new_row->minutes - old_row->minutes);
        magnitude = delta >= 100 ? 100 : delta;
        if (magnitude < 25 && strcmp(old_row->cluster, new_row->cluster) != 0) {
            magnitude = 25;
        }
    }

    int loss = model_predict(experiment->baseline_model, row->minutes) != row->passed
                   ? 100 : 0;

    /* One point represents one hundredth of the displayed score. */
    return 30 * magnitude + 50 * loss + 20 * relevance;
}

bool experiment_schedule(const Experiment *experiment, ExperimentMode mode,
                         PriorityQueue *queue)
{
    unsigned representatives[VT_MAX_ID];
    int scores[VT_MAX_ID];
    int relevance[VT_MAX_ID];
    size_t group_count = 0;
    queue->size = 0;

    for (size_t i = 0; i < experiment->change_count; ++i) {
        Change change = experiment->changes[i];
        const char *cluster = experiment_cluster(experiment, change.id);
        size_t group = 0;
        while (group < group_count &&
               strcmp(cluster, experiment_cluster(experiment, representatives[group])) != 0) {
            ++group;
        }
        if (group == group_count) {
            Accuracy result = model_evaluate(experiment->updated_model,
                                             experiment->validation, cluster);
            relevance[group] = 0;
            if (result.total != 0) {
                relevance[group] = (int)(100 * (result.total - result.correct) / result.total);
            }
            representatives[group] = change.id;
            scores[group] = 0;
            ++group_count;
        }

        int score = change_score(experiment, change, relevance[group]);
        if (mode == BY_ROW) {
            if (!priority_push(queue, (Candidate){change.id, score})) {
                return false;
            }
        } else {
            if (score > scores[group]) {
                scores[group] = score;
            }
            if (change.id < representatives[group]) {
                representatives[group] = change.id;
            }
        }
    }

    if (mode == BY_CLUSTER) {
        for (size_t group = 0; group < group_count; ++group) {
            if (!priority_push(queue, (Candidate){representatives[group], scores[group]})) {
                return false;
            }
        }
    }
    return true;
}

Trial experiment_run(const Experiment *experiment, ExperimentMode mode,
                     unsigned candidate_id)
{
    Dataset training = *experiment->updated;
    Trial trial = {0};

    for (size_t i = 0; i < experiment->change_count; ++i) {
        unsigned id = experiment->changes[i].id;
        bool selected = id == candidate_id;
        if (mode == BY_CLUSTER) {
            selected = strcmp(experiment_cluster(experiment, candidate_id),
                              experiment_cluster(experiment, id)) == 0;
        }
        if (selected) {
            dataset_set(&training, id, experiment->before->rows[id]);
            ++trial.reverted;
        }
    }

    if (trial.reverted > 0 && model_train(&training, &trial.model)) {
        trial.trained = true;
        trial.accuracy = model_evaluate(trial.model, experiment->validation, NULL);
    }
    return trial;
}
