# Assertion map: tests/r6/runner/test_unvalidated_method.py -> r6_runner_harness unvalidated_method (MG-1083b)

Old file at f905f94db. New: tests/r6/runner/runner_harness.cpp (caseUnvalidatedMethod). Evidence record: the same
keys and values (test, failures, runs.{min_clusters, inside_*, unlisted, clusters_<k-1>, clusters_<k>}), compact JSON.

| Old line | Old assertion | New id | Subject old -> new | Expected source | Caught by |
|---|---|---|---|---|---|
| 59-62 | validated_methods.json ids == stats.VALIDATED_METHODS | UM-001 | stats.py constant -> hand-written list of the 20 ids | hand list | m_um_bca |
| (new) | `studio stats describe` validated ids == the same hand list | UM-002 | native successor of VALIDATED_METHODS (C++ port) | hand list | tool constant (see note) |
| 65-73 | a cluster resample inside hodges_lehmann / bca_ci / rank_biserial_row is recorded once with 5 clusters (stats.CLUSTER_BOOTSTRAPS == [5]) | UM-003 | stats.py in process -> the same stats.py through the runner, whose cluster_count step reads "1 cluster bootstrap(s), smallest 5 >= 5" with a planted minimum of 5 | hand literal | m_um_counts |
| 78-82 | E92 naming bca_ci: exit 7, reason method_not_validated: bca_ci, no primary | UM-004 | runner (unchanged) | hand | m_um_bca |
| 83-84 | min_clusters present (gate can be exercised) | UM-005 | validated_methods.json | hand rule | m_um_min |
| 95-99 | k-1 clusters: exit 7, reason "... below <k> clusters" | UM-006 | runner | hand template, k from the file | m_um_counts |
| 99-100 | withheld result logged in deviations.md | UM-007 | runner | hand literal | m_um_counts |
| 101-102 | k clusters: exit 0, outcome support | UM-008 | runner | hand | m_outcome |
| 104-107 | `--evidence FILE` record | (record) | same keys and values | - | evidence/new-run.txt and the written file |

Note: UM-002 is an added native check (the C++ statistics port's list); the studio output is fixed by the build, so no
planted input changes it.
