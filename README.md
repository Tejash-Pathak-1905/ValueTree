# ValueTree ML

ValueTree investigates how edits to student training records affect model accuracy. The lab compares dataset versions with a Merkle tree, traces downstream stages through a dependency DAG, and schedules reversion trials with a max-heap.

## Interactive lab

Open [dist/lab.html](dist/lab.html) in a browser. Choose a student, change the study minutes, outcome or cluster, and select **Run my edit**. Each run compares the new record with its previous version. The lab shows the changed leaf, affected stages, priority score and validation predictions.

The [homepage](dist/index.html) introduces the accuracy drop. The [solution walkthrough](dist/solution.html) explains the three data structures using the sample records.

The browser runs the C decision tree from [decision_tree.c](decision_tree.c) as embedded WebAssembly. It learns up to two levels of decisions using study minutes. Cluster names help schedule experiments.

## C command-line backend

The [backend guide](backend/README.md) covers the C17 CLI, build steps, test suite and scoring formula. The CLI uses a single learned threshold. The [sample CSVs](backend/data) contain the original and updated training data and the separate validation set.

From the repository root, run these commands in PowerShell with CMake and a C17 compiler installed.

```powershell
Set-Location backend
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\valuetree.exe demo row 3
```

For single-configuration builds, use the executable in the build folder directly.
