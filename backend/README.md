# ValueTree ML

ValueTree ML is a C17 backend for investigating how changes to training data affect a model. It finds changed records, traces affected pipeline stages, and uses a fixed trial budget to measure what happens when selected changes are reverted. All model runs use the same validation records.

## Build and run on Windows

Use CMake 3.21 or later and a C17 compiler. For Visual Studio 2022 or later, install the **Desktop development with C++** workload. It includes the MSVC C compiler.

From PowerShell in the repository root, enter the backend folder and build the CLI.

```powershell
Set-Location backend
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\valuetree.exe demo row 3
.\build\Release\valuetree.exe demo cluster 3
```

For single-configuration generators such as Ninja or MinGW Makefiles, the executable is typically `build\valuetree.exe`. With GCC on your path, you can also build directly:

```powershell
New-Item -ItemType Directory -Path build -Force | Out-Null
gcc -std=c17 -Wall -Wextra -Wpedantic -Iinclude src/main.c src/dataset.c src/merkle.c src/dag.c src/model.c src/priority_queue.c src/experiment.c -o build/valuetree.exe
.\build\valuetree.exe demo
```

## CLI

Run `demo` from the project folder so it can find the bundled data. Use `run` for your own CSV files.

```text
valuetree --help
valuetree diff BEFORE.csv AFTER.csv
valuetree run BEFORE.csv AFTER.csv VALIDATION.csv [row|cluster] [budget]
valuetree demo [row|cluster] [budget]
```

`diff` prints Merkle roots, changed IDs, and affected stages. `run` and `demo` also report baseline and updated accuracy, then measure each scheduled trial. The default mode is `row`, with a budget of 3. Budget 0 prints the candidate count and baseline metrics without training trial models. A skipped trial still uses one budget slot.

## Demo data

| File | Purpose |
| --- | --- |
| `data/before.csv` | Synthetic baseline student training records |
| `data/after.csv` | Six changes, including two label flips, one study-time edit, one cluster move, one addition, and one removal |
| `data/validation.csv` | Twelve separate records used for every evaluation |

The CSV header is `id,study_minutes,passed,cluster`. Use unique integer IDs from 1 to 1024 within each file, integer minutes from 0 to 1440, and labels 0 or 1. Cluster names use 1 to 23 lowercase ASCII letters, digits, underscores, or hyphens. The demo clusters are `foundation`, `transition`, and `extended`. The CSV reader accepts LF and CRLF, ignores blank data lines, and expects unquoted fields without surrounding spaces. Keep the same ID for a record across training versions.

The baseline gets **12/12** and the updated version gets **8/12**. With a budget of 1, row mode tests ID 6 and cluster mode tests the `transition` group. Both recover **12/12**, a gain of **33.33 percentage points** on this validation set.

## How the backend works

| Module | What it does |
| --- | --- |
| `dataset.c` | Parses CSV into an array indexed by record ID so updates and reversions can address individual rows directly. |
| `merkle.c` | Builds an array-backed Merkle tree with one stable leaf per ID. Equal subtree hashes stop the comparison early. Empty slots identify additions and removals. The demo uses 64-bit FNV-1a, a non-cryptographic hash. |
| `dag.c` | Stores stage dependencies as adjacency lists. Breadth-first search finds downstream stages and Kahn's algorithm orders them and detects cycles. The CLI displays the impact of training-data changes. |
| `priority_queue.c` | Uses an array-backed binary max-heap. Push and pop take O(log n). The smaller record ID wins ties. |
| `model.c` | Trains a one-feature classifier that predicts pass at or above a study-time threshold. It maximizes training accuracy and chooses the lowest threshold on ties. |
| `experiment.c` | Scores candidates and starts each trial from a fresh copy of the updated training dataset. It restores selected rows to their prior state, retrains, and reports the validation difference from the updated model. |
| `main.c` | Connects the modules and formats CLI output. |

The graph has two inputs. A training-data change reaches preparation, training, evaluation, and reporting. Validation feeds evaluation directly.

```text
training dataset -> prepare training rows -> train model -> evaluate accuracy -> report metrics
validation dataset ---------------------------------------> evaluate accuracy
```

The rule-based priority is `0.30 x magnitude + 0.50 x disagreement + 0.20 x cluster error`. All inputs range from 0 to 100.

- Magnitude is 100 for a label flip, addition, or removal. For other edits, take the absolute minute change capped at 100, with a minimum of 25 for a cluster move.
- Disagreement is 100 when the baseline classifier disagrees with the candidate row's label, and 0 otherwise.
- Cluster error is the updated model's validation error percentage for that cluster, rounded down. Clusters with no matching validation rows receive 0.

A removal is scored and grouped using its original row. Other candidates use the updated row. Cluster mode uses the highest member priority and the lowest member ID for tie-breaking. One cluster trial reverts every change assigned to that cluster, including cluster moves into it. A trial removes newly added records, restores deleted records, and restores the old values for modified records.

## Tests

The C test executable covers CSV parsing, duplicate IDs, Merkle pruning and all three change types, DAG traversal and cycles, heap ordering and capacity, deterministic model fitting, and independent row and cluster trials. CTest also checks the row demo, cluster demo, and identical-version diff through the CLI.
