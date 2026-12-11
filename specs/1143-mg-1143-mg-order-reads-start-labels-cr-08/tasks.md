# Tasks: MG-1143 mg_order reads start labels (CR-08)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/backlog-recordable.md, quickstart.md
**Tests**: `governance.mg_order_start_labels` (FR-007) is written first, with its planted roots and expected outputs,
and must fail before the `--recordable` mode exists.
**Start condition**: none beyond CR-19 (merged). Builds through the build token, tests through the test pool, `-j 8`
below-normal; stop only processes you started (own recorded PIDs).

## Phase 1: Setup

- [ ] T001 Create the planted-root folder tests/ledger_cpp/start_labels/ with a README.md naming each case and its
  expected exit code (cases from spec FR-007: closed-x06, closed-t6, closed-pre, pre-graph-open, unknown-label,
  duplicate-id, unknown-id, unlabelled, x06-opened)

## Phase 2: Foundational

- [ ] T002 Add tools/ledger/start_labels.h and tools/ledger/start_labels.cpp: read
  `<root>/docs/lab/engineering/backlog/start-labels.tsv` (UTF-8, first line exactly `id\tlabel\treason`, LF or CRLF,
  blank lines ignored); label "exactly one of PRE, WIN, X06, T6, AFTER-PAID-WINDOW"; reason "not empty; no tab or line
  end"; errors `bad header`, `missing field`, `unknown label`, `duplicate id`, `id not in ledger`, each as
  `start-labels.tsv:LINE: <error> <value>`; a row for a passed id is ignored without error; add both files to
  tools/ledger/CMakeLists.txt
- [ ] T003 In tools/ledger/backlog.cpp add the graph-closure helper: an open id is graph-closed when every `predecessors`
  entry has state `pass` and every enforced edge from `laterIdEdges` (tools/ledger/commands.h) with `from` == id points
  at a passed feature; soft edges are ignored as today; return the first open predecessor for graph-open ids

## Phase 3: User Story 1 - recordable list leaves out held ids (P1) MVP

**Independent test**: planted closed-x06, closed-t6, closed-pre and pre-graph-open roots give the expected sections.

- [ ] T004 [P] [US1] Write planted roots closed-x06, closed-t6, closed-pre and pre-graph-open under
  tests/ledger_cpp/start_labels/ (each: `.autonomy/ledger.json`, `docs/lab/engineering/backlog/start-labels.tsv`,
  `expected.txt`) per data-model.md section order
- [ ] T005 [US1] Write tests/ledger_cpp/start_labels.cmake (`-DMG_LEDGER -DCASES_DIR -DREPO -DSCRATCH`): for each case
  run `mg_ledger --root <case> backlog --recordable [args from the case's args.txt]`, check the exit code from the
  README table, byte-compare stdout with expected.txt, run twice and compare (SC-004), print
  `start_labels.cmake: all cases ok`; register `governance.mg_order_start_labels` in tests/ledger_cpp/CMakeLists.txt
  (PASS_REGULAR_EXPRESSION that line, TIMEOUT 120, LABELS `governance;ledger_cpp`); confirm it fails before T006
- [ ] T006 [US1] Implement `--recordable` in tools/ledger/backlog.cpp and the command form in tools/ledger/backlog.h and
  the usage text in tools/ledger/main.cpp: four sections `open labels:`, `recordable:`, `held:`, `graph open:` sorted by
  numeric id then suffix; held lines `MG-N\tlabel\treason`, unlabelled as `MG-N\tunlabelled\t-`; graph-open lines
  `MG-N\t<first open predecessor>`; passed ids not listed; writes nothing; `--recordable` with `--state`, `--write`,
  `--check` or `--out` is exit 2

## Phase 4: User Story 2 - labels from one place, checked (P1)

**Independent test**: unknown-label, duplicate-id, unknown-id roots exit 1 naming the row; unlabelled root holds the id.

- [ ] T007 [P] [US2] Write planted roots unknown-label (value `X6`), duplicate-id, unknown-id and unlabelled (plus one
  empty-file variant) under tests/ledger_cpp/start_labels/ with expected stderr fragments in expected-stderr.txt
- [ ] T008 [US2] Wire the T002 reader errors into `--recordable` (exit 1, nothing on stdout, error line on stderr) and
  extend tests/ledger_cpp/start_labels.cmake to check stderr fragments for exit-1 cases
- [ ] T009 [US2] Write the real docs/lab/engineering/backlog/start-labels.tsv: one row per open ledger id, label from
  steer §6's effective order (PRE closers, WIN after the paid window, the X06 chain, T6 ids), reason naming the steer
  line; add the real-checkout run (exit 0 required) to tests/ledger_cpp/start_labels.cmake

## Phase 5: User Story 3 - open labels stated per run (P2)

**Independent test**: x06-opened root with `--open-labels PRE,X06` offers the X06 id and holds the T6 id.

- [ ] T010 [P] [US3] Write planted root x06-opened (same inputs as closed-x06 plus a T6 id, args.txt
  `--open-labels PRE,X06`) and a usage case with `--open-labels X6` (exit 2)
- [ ] T011 [US3] Implement `--open-labels LIST` (comma-separated, exact case, vocabulary of FR-003, default PRE; header
  lists the open labels in vocabulary order; unknown value exit 2) and `--json` (keys `open_labels`, `recordable`,
  `held`, `graph_open` in that order, two-space indent, LF) in tools/ledger/backlog.cpp; add one JSON expected file to
  the x06-opened root

## Phase 6: Polish

- [ ] T012 Update the header comment of tools/ledger/backlog.h with the new command form and exit codes (contract)
- [ ] T013 Run the targeted tests: `^governance\.(mg_order_start_labels|backlog_view)$`, `^(governance|docs)\.` and the
  ledger_cpp label; save logs under specs/1143-mg-1143-mg-order-reads-start-labels-cr-08/evidence/
- [ ] T014 Run quickstart.md steps 2-4 on the real checkout and record the output head in the evidence folder

## Dependencies

T001 -> T002, T003 -> US1 (T004..T006) -> US2 (T007..T009) and US3 (T010..T011, independent of US2) -> Polish.
T005 must fail before T006 (constitution V).

## Parallel examples

- T004, T007 and T010 (fixture folders, disjoint) can be written together after T001.
- T002 and T003 touch different files and can run together.

## Implementation strategy

MVP is US1 (T001..T006): the recordable list with the default PRE label already stops X06 and T6 ids from being offered.
US2 adds the refusals and the real label rows; US3 adds the per-run open labels and JSON.
