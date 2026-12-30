#include "dag.h"
#include "experiment.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Keep checks active in Release builds. */
#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
        return false; \
    } \
} while (0)

static bool test_dataset(void)
{
    Dataset dataset;
    char error[256];
    CHECK(dataset_load("tests/reordered.csv", &dataset, error, sizeof error));
    CHECK(dataset.count == 3);
    CHECK(dataset.rows[1].present && dataset.rows[1].minutes == 0);
    CHECK(dataset.rows[1024].minutes == 1440 && dataset.rows[1024].passed == 1);
    CHECK(strcmp(dataset.rows[1024].cluster, "extended") == 0);
    CHECK(!dataset.rows[2].present);

    CHECK(!dataset_load("tests/duplicate.csv", &dataset, error, sizeof error));
    CHECK(strstr(error, ":3: duplicate ID") != NULL);
    CHECK(dataset.count == 0);
    CHECK(!dataset_load("tests/invalid.csv", &dataset, error, sizeof error));
    CHECK(strstr(error, ":2: invalid row") != NULL);
    return true;
}

static bool test_merkle(void)
{
    Dataset before = {0};
    Dataset after;
    MerkleTree first;
    MerkleTree second;
    Change changes[VT_MAX_ID];
    char error[256];

    dataset_set(&before, 1, (Row){true, 0, 0, "foundation"});
    dataset_set(&before, 7, (Row){true, 45, 0, "foundation"});
    dataset_set(&before, 1024, (Row){true, 1440, 1, "extended"});
    CHECK(dataset_load("tests/reordered.csv", &after, error, sizeof error));
    merkle_build(&before, &first);
    merkle_build(&after, &second);
    CHECK(first.nodes[1] == second.nodes[1]);
    DiffStats stats = merkle_diff(&first, &second, &after, changes);
    CHECK(stats.count == 0 && stats.nodes_visited == 1);

    dataset_set(&after, 7, (Row){true, 45, 0, "transition"});
    merkle_build(&after, &second);
    stats = merkle_diff(&first, &second, &after, changes);
    CHECK(stats.count == 1 && stats.nodes_visited == 21);
    CHECK(changes[0].id == 7 && changes[0].kind == MODIFIED);

    dataset_set(&after, 1, (Row){0});
    dataset_set(&after, 15, (Row){true, 120, 1, "transition"});
    merkle_build(&after, &second);
    stats = merkle_diff(&first, &second, &after, changes);
    CHECK(stats.count == 3 && stats.nodes_visited < 2 * VT_MAX_ID - 1);
    CHECK(changes[0].id == 1 && changes[0].kind == REMOVED);
    CHECK(changes[1].id == 7 && changes[1].kind == MODIFIED);
    CHECK(changes[2].id == 15 && changes[2].kind == ADDED);
    return true;
}

static bool test_dag(void)
{
    Dag dag;
    bool marked[DAG_CAPACITY];
    unsigned order[DAG_CAPACITY];
    dag_training_pipeline(&dag);

    CHECK(dag_reachable(&dag, 0, marked));
    CHECK(marked[0] && !marked[1] && marked[2] && marked[3] && marked[4] && marked[5]);
    CHECK(dag_reachable(&dag, 1, marked));
    CHECK(!marked[0] && marked[1] && !marked[2] && !marked[3] && marked[4] && marked[5]);
    CHECK(!dag_reachable(&dag, DAG_CAPACITY, marked));
    CHECK(dag_topological_order(&dag, order));

    size_t positions[DAG_CAPACITY];
    for (size_t i = 0; i < dag.count; ++i) {
        positions[order[i]] = i;
    }
    for (size_t node = 0; node < dag.count; ++node) {
        for (size_t i = 0; i < dag.out_count[node]; ++i) {
            CHECK(positions[node] < positions[dag.outgoing[node][i]]);
        }
    }
    CHECK(!dag_add_edge(&dag, 0, 2));
    CHECK(!dag_add_edge(&dag, 0, 0));
    CHECK(dag_add_edge(&dag, 5, 0));
    CHECK(!dag_topological_order(&dag, order));
    return true;
}

static bool test_queue(void)
{
    PriorityQueue queue = {0};
    Candidate candidate;
    CHECK(!priority_pop(&queue, &candidate));
    CHECK(priority_push(&queue, (Candidate){9, 40}));
    CHECK(priority_push(&queue, (Candidate){4, 80}));
    CHECK(priority_push(&queue, (Candidate){2, 80}));
    CHECK(priority_push(&queue, (Candidate){6, 50}));
    CHECK(priority_pop(&queue, &candidate) && candidate.id == 2);
    CHECK(priority_pop(&queue, &candidate) && candidate.id == 4);
    CHECK(priority_push(&queue, (Candidate){3, 100}));
    CHECK(priority_pop(&queue, &candidate) && candidate.id == 3);
    CHECK(priority_pop(&queue, &candidate) && candidate.id == 6);
    CHECK(priority_pop(&queue, &candidate) && candidate.id == 9);
    CHECK(!priority_pop(&queue, &candidate));

    for (unsigned i = VT_MAX_ID; i > 0; --i) {
        CHECK(priority_push(&queue, (Candidate){i, 80}));
    }
    CHECK(!priority_push(&queue, (Candidate){1, 100}));
    for (unsigned i = 1; i <= VT_MAX_ID; ++i) {
        CHECK(priority_pop(&queue, &candidate) && candidate.id == i);
    }
    return true;
}

static bool test_model(void)
{
    Dataset training = {0};
    Model model;
    CHECK(!model_train(&training, &model));
    dataset_set(&training, 1, (Row){true, 1440, 0, "extended"});
    CHECK(model_train(&training, &model) && model.threshold == 1441);
    CHECK(model_predict(model, 1440) == 0);

    dataset_set(&training, 1, (Row){true, 120, 0, "transition"});
    dataset_set(&training, 2, (Row){true, 160, 1, "transition"});
    CHECK(model_train(&training, &model) && model.threshold == 121);
    CHECK(model_predict(model, 120) == 0 && model_predict(model, 121) == 1);
    Accuracy result = model_evaluate(model, &training, "transition");
    CHECK(result.correct == 2 && result.total == 2);
    CHECK(model_evaluate(model, &training, "other").total == 0);
    return true;
}

static bool test_experiments(void)
{
    Dataset before;
    Dataset after;
    Dataset validation;
    MerkleTree old_tree;
    MerkleTree new_tree;
    Change changes[VT_MAX_ID];
    char error[256];

    CHECK(dataset_load("data/before.csv", &before, error, sizeof error));
    CHECK(dataset_load("data/after.csv", &after, error, sizeof error));
    CHECK(dataset_load("data/validation.csv", &validation, error, sizeof error));
    merkle_build(&before, &old_tree);
    merkle_build(&after, &new_tree);
    DiffStats stats = merkle_diff(&old_tree, &new_tree, &after, changes);
    CHECK(stats.count == 6);

    Experiment experiment = {0};
    experiment.before = &before;
    experiment.updated = &after;
    experiment.validation = &validation;
    experiment.changes = changes;
    experiment.change_count = stats.count;
    CHECK(experiment_prepare(&experiment));
    CHECK(experiment.baseline_model.threshold == 181);
    CHECK(experiment.updated_model.threshold == 221);
    CHECK(experiment.baseline_accuracy.correct == 12);
    CHECK(experiment.updated_accuracy.correct == 8);

    PriorityQueue queue;
    Candidate candidate;
    CHECK(experiment_schedule(&experiment, BY_ROW, &queue) && queue.size == 6);
    CHECK(priority_pop(&queue, &candidate) && candidate.id == 6 && candidate.score == 9140);
    Trial first = experiment_run(&experiment, BY_ROW, candidate.id);
    CHECK(first.trained && first.reverted == 1 && first.accuracy.correct == 12);
    CHECK(priority_pop(&queue, &candidate) && candidate.id == 7);
    Trial second = experiment_run(&experiment, BY_ROW, candidate.id);
    CHECK(second.trained && second.reverted == 1 && second.accuracy.correct == 10);

    CHECK(experiment_schedule(&experiment, BY_CLUSTER, &queue) && queue.size == 3);
    CHECK(priority_pop(&queue, &candidate) && candidate.id == 6);
    Trial cluster = experiment_run(&experiment, BY_CLUSTER, candidate.id);
    CHECK(cluster.trained && cluster.reverted == 3 && cluster.accuracy.correct == 12);
    CHECK(after.rows[6].passed == 0 && after.rows[11].present);
    CHECK(strcmp(after.rows[11].cluster, "transition") == 0);
    CHECK(strcmp(experiment_cluster(&experiment, 2), "foundation") == 0);
    CHECK(strcmp(experiment_cluster(&experiment, 13), "extended") == 0);

    /* Removing the only training row in a trial should skip evaluation. */
    after = (Dataset){0};
    dataset_set(&after, 13, (Row){true, 510, 1, "extended"});
    changes[0] = (Change){13, ADDED};
    experiment.change_count = 1;
    Trial empty = experiment_run(&experiment, BY_ROW, 13);
    CHECK(empty.reverted == 1 && !empty.trained);

    experiment.change_count = 0;
    CHECK(experiment_schedule(&experiment, BY_ROW, &queue) && queue.size == 0);
    return true;
}

int main(void)
{
    if (!test_dataset() || !test_merkle() || !test_dag() ||
        !test_queue() || !test_model() || !test_experiments()) {
        return EXIT_FAILURE;
    }

    puts("All six core test groups passed.");
    return EXIT_SUCCESS;
}
