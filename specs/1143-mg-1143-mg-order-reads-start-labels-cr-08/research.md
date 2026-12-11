# Research: mg_order reads start labels (MG-1143)

## R1. Where graph closure comes from

- **Decision**: reuse today's two rules: every `predecessors` entry has state `pass`, and every enforced later-id edge
  from `laterIdEdges(features)` (`tools/ledger/commands.h`, MG-1001) whose `from` is the id points at a passed feature.
- **Rationale**: the spec keeps graph closure unchanged; premerge's `ORDER` finding already uses the same edges, so the
  recordable list and premerge cannot disagree on the graph.
- **Alternatives**: the backlog view's `open_predecessors` column alone (rejected: it ignores enforced later-id edges,
  so it would offer ids premerge refuses).

## R2. Label source

- **Decision**: `docs/lab/engineering/backlog/start-labels.tsv`, header `id\tlabel\treason`, one row per open id
  (clarification 1). Read relative to `--root`, so planted fixture roots work without git.
- **Rationale**: one reviewed file, diffable, no copy elsewhere; plain tab-separated text needs no regex to read.
- **Alternatives**: (a) the free-text `Start: ...` phrase the backlog view already extracts from plan scopes (rejected:
  free text, not in a fixed vocabulary, and missing for most ids); (b) a ledger field (rejected: ledger schema change and
  validator churn for a planning fact); (c) the coverage index `start_label` column (rejected by the spec: source ids,
  not MG ids).

## R3. Vocabulary and matching

- **Decision**: exact, case-sensitive match against PRE, WIN, X06, T6, AFTER-PAID-WINDOW; reasons are free text but must
  not be empty. `--open-labels` takes a comma-separated list from the same vocabulary; an unknown value is a usage
  error (exit 2).
- **Rationale**: a typo such as "X6" must refuse, not silently hold or open (story 2).

## R4. Rows for passed ids and unknown ids

- **Decision**: a row for a passed id is ignored silently (edge case); a row whose id is not in the ledger exits 1 naming
  the row number and id. An open id with no row is held as `unlabelled`.

## R5. Test layout

- **Decision**: a `cmake -P` driver over planted roots, each a folder with `.autonomy/ledger.json`, the label file and
  an expected-output file; the driver checks exit codes and byte-compares stdout, then runs once against the real
  checkout and requires exit 0 (no refused row in the real file). Registered in `tests/ledger_cpp/CMakeLists.txt`
  beside `governance.backlog_view`, label `governance;ledger_cpp`.
- **Rationale**: same pattern as `baseline_negative.cmake`; no Python (C++/CMake tooling rule).
- **Planted ledgers**: minimal ledgers that pass the JSON reader; they do not need to pass `validate` because the mode
  does not call the validator.

## R6. Real label rows

- **Decision**: the implement step writes one row per open id from steer §6's effective order (PRE closers, WIN after
  the paid window, the X06 chain, T6 ids) with the reason citing the steer line; the lead reviews the file in the commit.
- **Rationale**: assumption 3 of the spec; the file is data, so later label changes are reviewed commits (clarification 3).
