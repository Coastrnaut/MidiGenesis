# Contract: construct-validity functions (scripts/experiments/stats.py)

`auc_mann_whitney(high, low)`, `cliffs_delta(high, low)`, `known_groups(groups, resamples, seed)`,
`monotonicity(rows, direction=1, resamples, seed)`, `pearson_r(x, y)`, `correlation_matrix(table, max_unknown=0.2)`,
`jacobi_eigenvalues(matrix)`, `average_linkage(names, rho)`, `clusters_at(names, rho, min_abs_rho=0.8)`,
`effective_number(matrix)`, `effective_number_ci(table, resamples, seed)`, `song_means(records)`,
`mtmm(table, traits, methods)`, `levels_rows(docs, construct, metric)`, `matrix_table(docs)`.
All pure; no file writes; undefined values are NaN in rows (with a `reason`) and None in tables.
