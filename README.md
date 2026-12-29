# Speed Dating ML (KNN in C)

A **from-scratch K-Nearest Neighbors classifier in pure C** (no external Machine Learning libraries) that predicts whether a speed date ends in a **match (1)** or **no match (0)**, using 18 numerical attributes from the real *Speed Dating* dataset.

## Results

Evaluated on 1,353 held-out dates that keep the real class ratio (17% matches). `k` is chosen by 5-fold cross-validation on the training set only (k = 51, seed 42).

| Metric | KNN | Baseline |
|---|---|---|
| Balanced accuracy | **0.742** | 0.500 (chance) |
| Recall (matches found) | **0.880** | |
| Specificity | 0.604 | |
| Precision | 0.316 | 0.172 (match rate) |
| F1 | 0.465 | |
| Accuracy | 0.652 | 0.828 (always "no match") |

Balanced accuracy is the reference metric. Training on balanced classes favours finding matches over plain accuracy, which always answering "no match" would win without learning anything. Across seeds 1-5 and 42, balanced accuracy ranges from 0.720 to 0.742.

## How it works

1. **Loading** (`knn.c`): reads 6,766 dates, rejects incomplete rows, and restores decimals lost in the original export (`65` -> `6.5` on 0-10 scores).
2. **Split**: stratified 80/20, shuffled with a fixed seed. Only the training set is balanced (931 / 931) by random undersampling.
3. **Min-Max normalization**: fitted on training data only, then applied to test data.
4. **KNN**: Euclidean distance and majority vote among the `k` nearest neighbors.
5. **Evaluation** (`precision.c`): confusion matrix, recall, specificity, precision, F1 and balanced accuracy.
6. **Interactive mode** (`interactivo.c`): predicts a date typed in the console.

## Build and run

```bash
make
./precision          # choose k by cross-validation and evaluate
./precision 7        # fixed k
./precision 0 123    # choose k, different random seed
./interactivo
```

## Limitations

- Each date appears twice in the original data, once per participant, and the file has no identifiers to group them. The two halves of a date can land on different sides of the split, so results may be slightly optimistic.
- `interests_correlate` also lost its decimals in the export and cannot be fully recovered (`5` may be 0.05 or 0.5), so it is used as is.
