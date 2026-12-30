#include "model.h"

#include <string.h>

int model_predict(Model model, int minutes)
{
    return minutes >= model.threshold;
}

bool model_train(const Dataset *training, Model *model)
{
    if (training->count == 0) {
        return false;
    }

    int passes[VT_MAX_MINUTES + 1] = {0};
    int fails[VT_MAX_MINUTES + 1] = {0};
    int correct = 0;
    for (unsigned id = 1; id <= VT_MAX_ID; ++id) {
        const Row *row = &training->rows[id];
        if (row->present) {
            if (row->passed) {
                ++passes[row->minutes];
                ++correct;
            } else {
                ++fails[row->minutes];
            }
        }
    }

    /* At threshold zero every row predicts pass. Raising the threshold
       flips only the rows at the previous minute. Keep the lowest tie. */
    int best_correct = correct;
    model->threshold = 0;
    for (int minutes = 0; minutes <= VT_MAX_MINUTES; ++minutes) {
        correct += fails[minutes] - passes[minutes];
        if (correct > best_correct) {
            best_correct = correct;
            model->threshold = minutes + 1;
        }
    }
    return true;
}

Accuracy model_evaluate(Model model, const Dataset *validation, const char *cluster)
{
    Accuracy result = {0};
    for (unsigned id = 1; id <= VT_MAX_ID; ++id) {
        const Row *row = &validation->rows[id];
        if (row->present && (cluster == NULL || strcmp(row->cluster, cluster) == 0)) {
            ++result.total;
            if (model_predict(model, row->minutes) == row->passed) {
                ++result.correct;
            }
        }
    }
    return result;
}

double accuracy_percent(Accuracy result)
{
    if (result.total == 0) {
        return 0.0;
    }
    return 100.0 * (double)result.correct / (double)result.total;
}
