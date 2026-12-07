# Feature Specification: `mg_evidence results write/check` and `mg_evidence cards fold/check`

**Feature Branch**: `feat/mg-910-912-evidence-pack` (spec directory `912-mg-912-mg-evidence-results-and-cards`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-912, Round 7 group G2 (mg_evidence pack), amendment `round7pre1206`. Predecessor MG-908 (G1 mg_evidence
core). Ports of scripts/experiments/evidence.py `results write|check` (MG-679, the results registry the paper and the
claim tables read) and `validity write|check|summary-check` (MG-807, the fold of the E41, E43 and E44 results into
the metric-card results files, index.json, the shipped card renderer call and validity-summary.md). Uses the MG-901
C++ port of stats.py `clusters_at` (on main) for the E44 fold. Equivalence on planted results only (development and
synthetic inputs, docs/lab/paper/v2/equivalence-checklist.md section 1.3 and 5.1). The Python stays the oracle until
the removal features; this feature adds no caller switch.

## Clarifications

### Session 2026-12-07

Autonomous run: each question resolved with the documented default (lead rule "never ask"); nothing asked.

- Q: Which root do the commands use? → A: `--root DIR`, default the current directory (G1 convention); the results
  folder is `<root>/docs/lab/engineering/rounds/round6/results/`, the cards `<root>/docs/lab/engineering/rounds/round6/metric-cards/`,
  the summary `<root>/docs/lab/engineering/rounds/round6/validity-summary.md` (FR-001, FR-004).
- Q: How does the studio program get QT_QPA_PLATFORM=offscreen, and what about Python's 600-second renderer timeout?
  → A: mg_evidence sets QT_QPA_PLATFORM=offscreen in its own environment (the child inherits it) through mg_core's
  platform seam before the call; the tooling launch helper has no timeout, so the bound is the CTest timeout and the
  caller's; a renderer that exits non-zero or prints no JSON is exit 3 as Python's failure path (FR-004, FR-007).
- Q: What does `results check` print without `--json`, and what does `results write` report for problems? → A: The
  result object in the pretty form (G1 rule): `{schema, outcome, failures}` for check and `{schema, outcome, problems,
  written}` for write; the failure and problem strings are Python's exactly (FR-001, FR-002).
- Q: Where does the temporary render folder of `cards check` live? → A: `<root>/out/validity-check-<pid>` with the
  mg_evidence process id, removed on every path (success, refusal, exception), as Python (FR-005).
- Q: Is the fold's cluster label and partner rounding the C++ `clusters_at` plus Python's `round(x, 6)`? → A: Yes:
  `clusters_at` from MG-901 and Python's round-half-even to 6 decimals on the double (the same result as Python's
  `round`), NaN cells skipped (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Results registry (Priority: P1)

Research and the claim tables read one registry row per preregistered entry (status, outcome, primary values,
hashes) built only from the committed result files, and a check that the committed registry is complete and fresh.

**Why this priority**: the claim tables (MG-911), the tables and the cards all read this registry; it is the first
input of the paper's numbers.

**Independent Test**: On a planted root (a synthetic experiments file and result folders with each outcome, a missing
folder, problems), run `mg_evidence results write|check` and evidence.py `results write|check` on two copies; compare
registry.json and registry.md bytes and the failure lists.

**Acceptance Scenarios**:

1. **Given** a planted root, **When** `results write` runs, **Then** registry.json and registry.md are byte-identical
   to Python's, and the problems listed equal Python's.
2. **Given** the written registry, **When** `results check` runs, **Then** outcome `ok` with no failure, as Python.
3. **Given** planted breaks (a removed row, a changed outcome in the committed registry, a result changed after the
   write, a wrong entry hash, a wrong weight, a manifest outcome that differs, a missing manifest, a result folder of
   an unknown entry, a stale registry.md), **When** check runs, **Then** outcome `failed` with the same failure lines
   in the same order as Python.

---

### User Story 2 - Fold validity results into the metric cards (Priority: P2)

Research folds the E41 (relations), E43 (known groups, monotonicity) and E44 (redundancy) results, read through the
results registry, into card-results files with an index, re-renders the metric cards with the shipped renderer and
writes the validity summary; a check walks the citation chain and compares a fresh rendering with the committed
pages.

**Independent Test**: On a planted root (the experiments file and metric cards copied, planted E41/E43/E44 results),
run `mg_evidence cards fold|check` and evidence.py `validity write|check|summary-check` with the same studio program on
two copies; compare every written file and the results.

**Acceptance Scenarios**:

1. **Given** a root with no validity results, **When** `cards fold` runs, **Then** E41, E43 and E44 are `not_run`,
   index.json and validity-summary.md are byte-identical to Python's.
2. **Given** planted results (E41 contrary with held/violated/unchecked/outside rows, E43 not_estimable with a
   construct map, E43 support with H-stratum rows and a metric in two constructs, E44 support with a correlation
   matrix), **When** fold runs, **Then** every card-results file, index.json, the rendered card pages and
   validity-summary.md are byte-identical to Python's, and the result equals Python's (folded, refused, not_run,
   counts).
3. **Given** planted refusals (a result whose hash differs from the registry, a registry problem, a malformed side
   file, a metric not in the metric registry), **When** fold runs, **Then** the same refused entry and reason as
   Python.
4. **Given** a folded root, **When** `cards check` runs, **Then** outcome `ok`; with planted breaks (a changed
   card-results file, a changed source result, a changed side file, an edited card page, an extra page, a summary
   with wrong counts) the outcome (`broken` or `stale`) and findings equal Python's.
5. **Given** `cards check --summary-only`, **When** it runs, **Then** it equals `validity summary-check` (ok or stale,
   counts, findings).

### Edge Cases

- A result folder with a result.json but no manifest.json, and one with neither readable.
- Results with outcome None (no folder) and unknown outcomes.
- E44 correlation matrices with null cells (NaN) and single-metric clusters (cluster `none`, no partners).
- Card renderer refusal or a missing studio program (exit 5 or 3 as Python).
- CRLF in committed card pages (compared after CRLF to LF, as Python).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence results write [--root DIR]` MUST write registry.json and registry.md under
  `<root>/docs/lab/engineering/rounds/round6/results/` (root default the current directory) byte-identical to evidence.py `results write`; the result lists the
  problems; outcome `written` or `written_with_problems` (Python's exit 1 becomes this outcome, exit 0).
- **FR-002**: `mg_evidence results check [--root DIR]` MUST return the failures of evidence.py `results check` in the
  same order and wording, outcome `ok` or `failed` (exit 0, verdict in the outcome); it writes nothing.
- **FR-003**: The registry build MUST be one shared routine that MG-911 (claims, tables) and the card fold reuse, with
  freeze.py's entry parsing (title, weight, family, claims, moves, the entry text sha256).
- **FR-004**: `mg_evidence cards fold --studio EXE [--root DIR]` MUST fold E41, E43 and E44 exactly as evidence.py
  `validity write` (refusal reasons, not_run list, card-results files with indent 1, index.json, the two renderer calls
  `studio metrics card --all [--results ...] [--markdown ... --overwrite] --json` with QT_QPA_PLATFORM=offscreen, the
  summary page) and write byte-identical files.
- **FR-005**: `mg_evidence cards check --studio EXE [--root DIR]` MUST return the same object as evidence.py
  `validity check` (broken, stale, counts; outcome ok, stale or broken); `cards check --summary-only [--root DIR]`
  MUST equal `validity summary-check` and needs no studio program. The temporary render folder lives under out/ of
  the root and is always removed.
- **FR-006**: The E44 fold MUST use the MG-901 C++ `clusters_at`; no second implementation.
- **FR-007**: Refusals MUST keep Python's exit codes: missing `--studio` (2), studio program missing or renderer failed
  (3), renderer refusal (5), index.json missing or of the wrong schema (3), summary or index page missing (3).
- **FR-008**: The only process these commands start is the studio program named by `--studio`, through the tooling's
  allowlisted launch helper; no network, no Qt linked.
- **FR-009**: Equivalence MUST be shown by CTests `evidence.r7_results` and `evidence.r7_cards` on planted roots from
  synthetic inputs, with a short `python -I` oracle importing evidence.py run on a copy, comparing files byte for byte
  and results as canonical JSON; `evidence.r7_cards` uses the studio program of the same build.

- **FR-010**: registry.json MUST be Python's `json.dumps(indent=2, sort_keys=True, ensure_ascii=False)` + LF; the
  card-results files and index.json `json.dumps(indent=1, sort_keys=True)` + LF (non-ASCII escaped); registry.md and
  validity-summary.md UTF-8 text with LF.

### Key Entities

- **Registry row**: id, title, weight, family, claims, moves, status, outcome, estimate, interval, p_raw, mde, reason,
  of_record, result_sha256, manifest_sha256.
- **Card-results file**: `midigenesis.r6.metric_card_results.v1` (entry, entry_hash, metrics).
- **Validity index**: `mg.r6.validity_index/1` (files, refused, not_run, entries).
- **Validity summary**: validity-summary.md with the four counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: registry.json and registry.md are byte-identical to evidence.py's on the planted root, and every planted
  check break (at least 9 kinds) gives the same failure lines.
- **SC-002**: On the planted validity states (no results, the planted fold, at least 4 refusals), every card-results
  file, index.json, card page and the summary are byte-identical to evidence.py's (100%).
- **SC-003**: Every planted check break (at least 6 kinds) gives the same outcome and findings as evidence.py.
- **SC-004**: `ctest -R "^(evidence\.r7_results|evidence\.r7_cards)$"` passes, and the full Release suite stays green.
- **SC-005**: No test input comes from a registered input, the holdout or its backup; the repository's committed
  results, cards and summary are byte-unchanged after the tests (the tests work on copies).

## Assumptions

- G1 (MG-906..909) is merged before implementation.
- The studio program of the build (`midigenesis_ws`, its `studio metrics card` command) is the shipped renderer both
  sides call; the tests run it offscreen with a timeout, from this slot's own build tree.
- Python's self-test (`results self-test`, `validity test`) is replaced by the CTests; no `self-test` command is
  ported.
