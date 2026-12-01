# Research: MG-546 Database scale

Sources S758 (SQLite, EXPLAIN QUERY PLAN), S759 (SQLite, query optimizer overview).

- Decision: judge "index queries" by the plan SQLite itself reports. Rationale: S758: SCAN visits every row (or every
  row in index order), SEARCH visits a subset through an index or rowid; "USE TEMP B-TREE FOR ORDER BY" means a sort.
  Limit: the output format is not a stable interface (S758), so the check tolerates format variants and the SQLite
  version is recorded with each report.
- Decision: fix scans with composite indexes (equality column first, ORDER BY column second). Rationale: S759 sections 2
  and 10: an index is usable on a left-most equality prefix and can satisfy ORDER BY to skip the sort.
- Decision: measure memory per size in separate processes (MG-542 S750 convention).
- Decision: no pruning, compaction or VACUUM (would rewrite history storage); only additive indexes.
