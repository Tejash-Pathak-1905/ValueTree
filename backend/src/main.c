#include "dag.h"
#include "experiment.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(FILE *stream)
{
    fputs("ValueTree ML\n"
          "  valuetree diff BEFORE.csv AFTER.csv\n"
          "  valuetree run BEFORE.csv AFTER.csv VALIDATION.csv [row|cluster] [budget]\n"
          "  valuetree demo [row|cluster] [budget]\n"
          "Budget defaults to 3. Use 0 to show the plan without running trials.\n",
          stream);
}

static bool parse_budget(const char *text, unsigned *budget)
{
    unsigned value = 0;
    if (*text == '\0') {
        return false;
    }
    for (; *text != '\0'; ++text) {
        if (*text < '0' || *text > '9') {
            return false;
        }
        value = 10 * value + (unsigned)(*text - '0');
        if (value > VT_MAX_ID) {
            return false;
        }
    }
    *budget = value;
    return true;
}

static bool load(const char *path, Dataset *dataset)
{
    char error[512];
    if (!dataset_load(path, dataset, error, sizeof error)) {
        fprintf(stderr, "%s\n", error);
        return false;
    }
    return true;
}

static size_t print_diff(const Dataset *before, const Dataset *after,
                         Change changes[VT_MAX_ID])
{
    MerkleTree old_tree;
    MerkleTree new_tree;
    static const char *const kinds[] = {"added", "removed", "modified"};

    merkle_build(before, &old_tree);
    merkle_build(after, &new_tree);
    DiffStats stats = merkle_diff(&old_tree, &new_tree, after, changes);

    printf("Before root  %016" PRIx64 "\n", old_tree.nodes[1]);
    printf("After root   %016" PRIx64 "\n", new_tree.nodes[1]);
    printf("Changes: %zu | Merkle nodes visited: %zu of %d\n",
           stats.count, stats.nodes_visited, 2 * VT_MAX_ID - 1);
    for (size_t i = 0; i < stats.count; ++i) {
        Change change = changes[i];
        const Row *row = after->rows[change.id].present
                             ? &after->rows[change.id] : &before->rows[change.id];
        printf("  ID %u %s (%s)\n", change.id, kinds[change.kind], row->cluster);
    }
    return stats.count;
}

static bool print_impact(size_t change_count)
{
    if (change_count == 0) {
        puts("Affected pipeline stages: none");
        return true;
    }
    Dag dag;
    bool marked[DAG_CAPACITY];
    unsigned order[DAG_CAPACITY];
    dag_training_pipeline(&dag);
    if (!dag_reachable(&dag, 0, marked) || !dag_topological_order(&dag, order)) {
        return false;
    }

    puts("Affected pipeline stages (dependency order):");
    for (size_t i = 0; i < dag.count; ++i) {
        unsigned node = order[i];
        if (marked[node]) {
            printf("  %s\n", dag.names[node]);
        }
    }
    return true;
}

static void print_accuracy(const char *name, Model model, Accuracy result)
{
    printf("%s accuracy: %.2f%% (%zu/%zu), threshold: %d min\n",
           name, accuracy_percent(result), result.correct, result.total,
           model.threshold);
}

static bool print_trials(const Experiment *experiment, ExperimentMode mode,
                         unsigned budget)
{
    PriorityQueue queue;
    if (!experiment_schedule(experiment, mode, &queue)) {
        return false;
    }

    size_t available = queue.size;
    size_t scheduled = available < budget ? available : budget;
    printf("%s candidates: %zu | trial budget: %u | scheduled: %zu\n",
           mode == BY_ROW ? "Row" : "Cluster", available, budget, scheduled);
    for (size_t i = 0; i < scheduled; ++i) {
        Candidate candidate;
        if (!priority_pop(&queue, &candidate)) {
            return false;
        }
        Trial trial = experiment_run(experiment, mode, candidate.id);
        if (mode == BY_ROW) {
            printf("  ID %u", candidate.id);
        } else {
            printf("  %s", experiment_cluster(experiment, candidate.id));
        }
        printf(" | priority %.2f | reverted %zu", candidate.score / 100.0,
               trial.reverted);
        if (!trial.trained) {
            puts(" | skipped: empty trial training data");
            continue;
        }

        double accuracy = accuracy_percent(trial.accuracy);
        double delta = accuracy - accuracy_percent(experiment->updated_accuracy);
        printf(" | accuracy %.2f%% (%zu/%zu) | %+.2f pp | threshold %d min\n",
               accuracy, trial.accuracy.correct, trial.accuracy.total, delta,
               trial.model.threshold);
    }
    return true;
}

int main(int argc, char *argv[])
{
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        usage(stdout);
        return EXIT_SUCCESS;
    }

    const char *before_path = "data/before.csv";
    const char *after_path = "data/after.csv";
    const char *validation_path = "data/validation.csv";
    bool diff_only = false;
    int option_index = 2;
    if (argc == 4 && strcmp(argv[1], "diff") == 0) {
        diff_only = true;
        before_path = argv[2];
        after_path = argv[3];
        option_index = 4;
    } else if (argc >= 5 && argc <= 7 && strcmp(argv[1], "run") == 0) {
        before_path = argv[2];
        after_path = argv[3];
        validation_path = argv[4];
        option_index = 5;
    } else if (argc < 2 || argc > 4 || strcmp(argv[1], "demo") != 0) {
        usage(stderr);
        return EXIT_FAILURE;
    }

    ExperimentMode mode = BY_ROW;
    unsigned budget = 3;
    if (argc > option_index) {
        if (strcmp(argv[option_index], "cluster") == 0) {
            mode = BY_CLUSTER;
        } else if (strcmp(argv[option_index], "row") != 0) {
            fputs("Mode must be row or cluster.\n", stderr);
            return EXIT_FAILURE;
        }
    }
    if (argc > option_index + 1 && !parse_budget(argv[option_index + 1], &budget)) {
        fprintf(stderr, "Budget must be an integer between 0 and %d.\n", VT_MAX_ID);
        return EXIT_FAILURE;
    }

    Dataset before;
    Dataset after;
    Dataset validation;
    Change changes[VT_MAX_ID];
    if (!load(before_path, &before) || !load(after_path, &after)) {
        return EXIT_FAILURE;
    }

    Experiment experiment = {0};
    if (!diff_only) {
        if (!load(validation_path, &validation)) {
            return EXIT_FAILURE;
        }
        experiment.before = &before;
        experiment.updated = &after;
        experiment.validation = &validation;
        experiment.changes = changes;
        if (!experiment_prepare(&experiment)) {
            fputs("Both training versions and the validation dataset need rows.\n", stderr);
            return EXIT_FAILURE;
        }
    }

    experiment.change_count = print_diff(&before, &after, changes);
    if (!print_impact(experiment.change_count)) {
        fputs("Invalid pipeline graph.\n", stderr);
        return EXIT_FAILURE;
    }
    if (!diff_only) {
        print_accuracy("Baseline", experiment.baseline_model, experiment.baseline_accuracy);
        print_accuracy("Updated", experiment.updated_model, experiment.updated_accuracy);
        if (!print_trials(&experiment, mode, budget)) {
            fputs("Could not schedule experiments.\n", stderr);
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}
