#include "dataset.h"

#include <stdio.h>
#include <string.h>

#define LINE_CAPACITY 128

/* Returns 1 for a line, 0 for EOF, and -1 for an invalid or unreadable line. */
static int read_line(FILE *file, char line[LINE_CAPACITY])
{
    size_t length = 0;
    int character;

    while ((character = fgetc(file)) != EOF && character != '\n') {
        if (character == '\0' || length == LINE_CAPACITY - 1) {
            return -1;
        }
        line[length++] = (char)character;
    }
    if (character == EOF && ferror(file)) {
        return -1;
    }
    if (character == EOF && length == 0) {
        return 0;
    }
    if (length > 0 && line[length - 1] == '\r') {
        --length;
    }
    line[length] = '\0';
    return 1;
}

static bool parse_number(const char *text, int maximum, int *value)
{
    int number = 0;
    if (*text == '\0') {
        return false;
    }
    for (; *text != '\0'; ++text) {
        if (*text < '0' || *text > '9') {
            return false;
        }
        /* The previous iteration bounded number, so this cannot overflow. */
        number = 10 * number + (*text - '0');
        if (number > maximum) {
            return false;
        }
    }
    *value = number;
    return true;
}

static bool valid_cluster(const char *name)
{
    size_t length = strlen(name);
    if (length == 0 || length >= VT_CLUSTER_LEN) {
        return false;
    }
    for (; *name != '\0'; ++name) {
        if ((*name < 'a' || *name > 'z') &&
            (*name < '0' || *name > '9') && *name != '_' && *name != '-') {
            return false;
        }
    }
    return true;
}

static bool parse_row(char *line, int *id, Row *row)
{
    char *fields[4] = {line};
    for (size_t i = 1; i < 4; ++i) {
        char *comma = strchr(fields[i - 1], ',');
        if (comma == NULL) {
            return false;
        }
        *comma = '\0';
        fields[i] = comma + 1;
    }

    if (!parse_number(fields[0], VT_MAX_ID, id) || *id == 0 ||
        !parse_number(fields[1], VT_MAX_MINUTES, &row->minutes) ||
        !parse_number(fields[2], 1, &row->passed) ||
        !valid_cluster(fields[3])) {
        return false;
    }

    row->present = true;
    strcpy(row->cluster, fields[3]);
    return true;
}

void dataset_set(Dataset *dataset, unsigned id, Row row)
{
    if (row.present && !dataset->rows[id].present) {
        ++dataset->count;
    } else if (!row.present && dataset->rows[id].present) {
        --dataset->count;
    }
    dataset->rows[id] = row;
}

bool dataset_load(const char *path, Dataset *out, char *error, size_t error_size)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        snprintf(error, error_size, "%s: could not open file", path);
        return false;
    }

    char line[LINE_CAPACITY];
    unsigned line_number = 1;
    const char *problem = NULL;
    int status = read_line(file, line);
    if (status != 1 || strcmp(line, "id,study_minutes,passed,cluster") != 0) {
        problem = "expected header id,study_minutes,passed,cluster";
    }

    *out = (Dataset){0};
    while (problem == NULL) {
        ++line_number;
        status = read_line(file, line);
        if (status == 0) {
            break;
        }
        if (status < 0) {
            problem = "line is too long, contains a NUL byte, or could not be read";
            break;
        }
        if (*line == '\0') {
            continue;
        }

        int id;
        Row row = {0};
        if (!parse_row(line, &id, &row)) {
            problem = "invalid row (check ID, minutes, label, and cluster)";
        } else if (out->rows[id].present) {
            problem = "duplicate ID";
        } else {
            dataset_set(out, (unsigned)id, row);
        }
    }

    fclose(file);
    if (problem != NULL) {
        snprintf(error, error_size, "%s:%u: %s", path, line_number, problem);
        *out = (Dataset){0};
        return false;
    }
    return true;
}
