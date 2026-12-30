# ValueTree

Edit one or more student records and see how that change affects a pass/fail classifier.

**Run the demo:** open `dist/lab.html` in a browser. The compiled C module is included. For the introduction and guided solution, open `dist/index.html`.

## Four algorithms to present

| File | What to show |
| --- | --- |
| `algorithms/merkle.c` | Each ID has a stable leaf. Compare the root hashes and descend into differing branches to find the edited row. |
| `algorithms/dag.c` | Five directed edges describe the training pipeline. A breadth-first traversal follows affected stages from training data to the accuracy report. |
| `algorithms/priority_queue.c` | Insert candidate IDs and scores into a binary max-heap. Remove the highest priority to schedule the next reversion trial. Smaller IDs win ties. |
| `algorithms/decision_tree.c` | Learn up to two levels of decisions on study minutes. Each split reduces training mistakes, and each leaf predicts its majority label. |

## A two-minute demonstration

1. Open the lab and click **Restore label flips**. The updated model gets 8 of the 12 validation students correct.
2. For student **6**, change **Fail** to **Pass** and click **Run edits**. Use **Find ID 6 in the tree** to inspect the changed leaf.
3. Open **Trace dependencies** and step from the training data through preparation, training, evaluation and reporting.
4. In **Schedule trials**, step through insertion and removal. For this edit, ID 6 has priority 80.00. The score combines change magnitude (30%), baseline model disagreement (50%), and updated cluster error (20%).
5. Open **Review results**. The updated model recovers four predictions and scores 12/12. Reverting the edit in a separate trial shows its measured effect.

## How the files connect

The website lives in `dist/`. All three pages read the same student records from `sample.js`. The lab uses `bridge.js` to pass values to C and collect snapshots for the diagrams. `lab.js` handles editing, candidate scores, trial setup and presentation. `runtime.js` contains the compiled C module.

After changing the C files, run `.\build.ps1` with Zig installed (or pass `-Zig` followed by the compiler path). Refresh the lab. JavaScript and HTML edits only need a refresh.
## Excel presentation

Open **dist/index.html** and select **Run the decision tree**. Click **Run all three datasets** to compare the three examples at once. Select a dataset name for student-level predictions. You can also choose one of the three workbooks in [dist/datasets](dist/datasets), or download it from the page. Each contains Original, Updated and Validation tabs. Click **Train original**, then **Train updated**, and compare each prediction with the actual outcome. To present your own edits, save a copy in Excel and load it using **Use an edited Excel workbook**.

The Overview page includes a static campus analytics example. The green branch identifies the downstream computations affected by a corrected attendance upload.
