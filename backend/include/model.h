#ifndef VT_MODEL_H
#define VT_MODEL_H

#include "dataset.h"

typedef struct {
    int threshold;
} Model;

typedef struct {
    size_t correct;
    size_t total;
} Accuracy;

bool model_train(const Dataset *training, Model *model);
int model_predict(Model model, int minutes);
/* Use a null cluster pointer to evaluate all rows. */
Accuracy model_evaluate(Model model, const Dataset *validation, const char *cluster);
double accuracy_percent(Accuracy result);

#endif
