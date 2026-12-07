# Feature Specification: Shared experiment helpers over `studio stats` and the recording step

**Feature Branch**: `feat/mg-906-909-evidence-core` (spec directory `909-mg-909-experiment-helpers-over-studio-stats`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-909, Round 7 group G1, amendment `round7pre1206`. Predecessors MG-899 (`studio stats paired`), MG-900
(`studio stats proportion`) and MG-906 (mg_evidence skeleton). Adds to scripts/experiments/run_experiment.py (no new
Python file, owner few-files rule) the shared helpers the migrated experiment scripts import: `write`, `S`,
`paired_test`, `one_sample_test` and `proportion_test`, the last three over the studio statistics commands, so the
migrated scripts carry no statistics of their own. They replace the duplicated `clean`, `write`, `mde_at`,
`one_sided`, `shift` and `tost_row` copies in the analyses as each migration wave converts an entry; until then the old
copies stay untouched. Also adds the recording step of row O10 (docs/lab/paper/v2/equivalence-checklist.md section 5
and 5.5): every studio call of an entry writes its result to a file in the run folder, listed in the run manifest with
path, sha256, argv and exit code, so a later C++ analysis reads recorded files instead of calling the studio itself.
Lead condition 9 applies: every field read from studio output appears in a fixture captured from the real studio on a
development or synthetic input.

## Clarifications

### Session 2026-12-07

Autonomous run: each question resolved with the documented default (lead rule "never ask"); nothing asked.

- Q: Where are recorded files written and how are they named? → A: In the run's output folder (beside result.json),
  as `recorded/call-NNNN.json` (call number, 4 digits, from 1) with the listing `recorded/index.jsonl` (one canonical
  JSON line per file, sorted keys); paths in the listing and manifest are relative to the run folder (FR-008, FR-009).
- Q: Does the recording step also run in registered mode? → A: Yes; it is part of the one studio path, so the run of
  record records its own files in its own run folder under its own run id (section 5.5). Tests exercise it only on
  development and synthetic dry or mock runs (FR-014).
- Q: Which runs prove row O10? → A: The E35 development dry run (seed 7, fixed clock, slot binaries; the MG-907
  condition 9 capture) against the runner of the pinned baseline commit through `mg_evidence equiv run`, plus a
  planted entry on a planted root whose analysis calls the new helpers against the real slot studio, which gives
  several calls in a known order for the call-log, reader and refusal cases (FR-013).
- Q: Which studio program serves the statistics helpers? → A: `midigenesis_studio_core` (Qt-free; `studio stats` is
  registered on both hosts), configuration `release`; `S` keeps `midigenesis_ws` as its default like the analyses'
  `call` copies (FR-002, FR-003).
- Q: What happens to the run when the reader refuses a recorded file? → A: The reader returns None and appends the
  technical-failure attempt line; the outcome follows the analysis's existing technical-failure rule (for example an
  exclusion), exactly as for a crashed call; the runner itself does not change the outcome (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One set of statistics helpers for every migrated script (Priority: P1)

An engineer converting an experiment script to the short step-list form calls `paired_test`, `one_sample_test` or
`proportion_test` instead of copying `one_sided`, `shift`, `mde_at` and `tost_row` into the script. The helpers ask
the studio for the numbers, report which method was used (Wilcoxon, or the sign test when the entry's registered
fallback is active), and give exactly the values the old copies give.

**Why this priority**: Every migration feature (MG-930 onward) depends on these helpers; without them each script keeps
its own statistics code, which is what the owner asked to remove.

**Independent Test**: On planted difference lists, compare the helpers' values with the old copies (computed by the
stats.py oracle) field by field as canonical JSON.

**Acceptance Scenarios**:

1. **Given** a planted list of paired differences and no fallback, **When** `paired_test` runs, **Then** its p values
   and method equal the old `one_sided` (`wilcoxon_signed_rank_exact`), its shift equals the old `shift`, its MDE
   equals the old `mde_at` and its TOST row equals the old `tost_row`.
2. **Given** the entry's fallback is active, **When** `paired_test` runs, **Then** the method is `sign_test` and the p
   values equal the old `one_sided` sign branch.
3. **Given** counts k of n (and the 2x2 forms), **When** `proportion_test` runs, **Then** the estimate, intervals,
   p value and MDE equal the stats.py functions the `studio stats proportion` contract names.
4. **Given** the studio call fails (non-zero exit, timeout or `ok: false`), **When** `S` or a statistics helper runs,
   **Then** it returns None and the failure stays in the attempt log.

---

### User Story 2 - Every studio result recorded in the run folder (Priority: P1)

A researcher reviewing a development run finds every studio result the analysis saw as a file in the run folder, each
listed in the run manifest with its path, sha256, the command words and the exit code, so the run can be re-analysed
from recorded files and a later C++ analysis can refuse anything not recorded by the same run.

**Why this priority**: Row O10 is the input-file contract every migrated entry relies on; the C++ analyses (MG-951 and
the migration features) read only these recorded files.

**Independent Test**: Dry-run a development entry with the slot binaries; check that each studio call has one recorded
file whose bytes equal the stdout the call returned (its sha256 equals the attempt log's `envelope_sha256`), that the
manifest lists every file, and that the run's other outputs equal those of the runner before this feature.

**Acceptance Scenarios**:

1. **Given** a development dry run, **When** it finishes, **Then** the number of recorded files equals the manifest's
   `studio_calls`, in call order, each with path, sha256, argv and exit code.
2. **Given** the same dry run on the runner before this feature, **When** both run folders are compared with
   `mg_evidence equiv run` (MG-907), **Then** the verdict is `identical` (only the default code-identity fields
   excluded) and the attempt log's call lines are equal (same calls, argv, order and count).
3. **Given** an analysis reads a recorded file, **When** the file is unlisted, its hash differs from the listing, it
   belongs to another run id, it is missing, or the run's listing itself is missing, **Then** the read is refused and
   one technical-failure record with the matching reason is appended to the attempt log.
4. **Given** an expected call sequence and a recorded one, **When** a planted extra or reordered call is present,
   **Then** the call-log check reports the first differing position and its kind.

---

### Edge Cases

- A studio call that times out or crashes writes an empty recorded file; it is listed with exit `timeout` (or the
  code) and its sha256 of zero bytes, never skipped.
- A statistics input with no finite value, or all zeros, gives the studio's not-estimable result; the helper passes it
  through unchanged (no Python fallback computation).
- The MDE search that does not reach the target power returns the search bound with a non-null note, as the old
  `mde_at` did.
- Non-finite floats in an object given to `write` are written as null (the old `clean`).
- Calls of kinds other than studio calls (`mcp`, `setup`, `legacy`) are not recorded files; they stay attempt-log
  lines only, as today (the manifest's `studio_calls` counts only studio calls).
- Two runs started in the same second get different run ids (the runner's existing never-reuse rule for run folders).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: run_experiment.py MUST provide `clean(x)` and `write(ctx, name, obj)` that write the run-folder JSON file
  byte for byte as the e02 and e43 copies do today (non-finite floats as null, indent 1, sorted keys, UTF-8, the same
  text-mode write).
- **FR-002**: run_experiment.py MUST provide `S(ctx, *command, **options)`. It runs one studio call through the
  Context's studio path: words first, then options as `--name value` (underscores become hyphens; True gives the bare
  flag; False and None are left out; lists and objects are passed as compact JSON text). Reserved options choose the
  configuration (default `release`), the program (default `midigenesis_ws`), a request body and a timeout. It returns
  the envelope's `result` when the exit code is 0 and `ok` is true, else None.
- **FR-003**: run_experiment.py MUST provide `paired_test(ctx, diffs, ...)` over `studio stats paired`. The test is
  `sign` when the entry's registered fallback is active (`ctx.fallback_active`), else `wilcoxon`. The Hodges-Lehmann
  row is requested by default (the shift view needs it; `hl=False` turns it off); clusters, alternative, MDE power,
  TOST margin, resamples, seed, level, alpha and reps are optional and, when left out, take the studio's registered
  defaults. It returns
  the studio result unchanged, which names the method used, or None when the call fails.
- **FR-004**: run_experiment.py MUST provide `one_sample_test(ctx, values, mu=0, ...)`, which is `paired_test` on the
  values minus `mu`, and `proportion_test(ctx, ...)` over `studio stats proportion` for the single (k, n, p0),
  paired (a, b, c, d) and independent (k1, n1, k2, n2) forms, returning the studio result or None.
- **FR-005**: run_experiment.py MUST provide views that give migrated scripts the old shapes from a `paired_test`
  result: `one_sided_of(r)` returns (p_greater, p_less, method); `shift_of(r)` returns {estimate, interval, method,
  zeros}; `mde_of(r)` returns (value, note), with the search bound and a non-null note when the power is not reached;
  `tost_row_of(field, family, r)` returns {field, family, n, estimate, interval90, equivalent, outcome, raw}, where
  `n` is the TOST row's `n` (the number of finite differences, equal to the old `len(d)` for the finite lists the
  analyses pass) and `raw` is the whole TOST row.
- **FR-006**: The helpers MUST contain no statistics implementation: run_experiment.py's helper block imports no
  statistics module and calls no statistics function; every number comes from a studio call. A source check in the
  tests fails on a planted statistics call in the helper block.
- **FR-007**: Statistics inputs MUST be passed to the studio as a data file in the run folder (not in the command
  line), written as `stats-inputs/NNNN-<command>.json` (the call number of the studio call that reads it), so the
  command length does not depend on the input size; the argv in the attempt log and the listing names it relative to
  the root. The studio result is recorded like any other call (FR-008).
- **FR-008**: Every studio call made through the Context MUST write its stdout bytes, unchanged, to a recorded file in
  the run folder and append one line to the run's recorded listing: run id, call number, attempt seq, path (relative
  to the run folder), sha256, program, configuration, argv (the program, `studio` and the shortened arguments as the
  attempt log writes them, so no absolute path inside the root and only the file name of a path outside it) and exit
  code (`timeout` on a timeout). The Context's return values and attempt-log lines
  MUST be unchanged.
- **FR-009**: The run manifest MUST carry a `recorded_inputs` block with the run id, the listing path, the listing's sha256
  and the count of recorded files (equal to `studio_calls`). No other manifest field changes value. The block MUST NOT
  add a top-level key ending in `_sha256`, so the MG-907 comparator's identity fields stay the same set.
- **FR-010**: run_experiment.py MUST provide a reader that, given a run folder, a path and the expected run id, returns
  the recorded bytes only when the listing exists in that run folder, the path is listed there, the listed run id
  equals the expected one, the file exists and its sha256 matches the listing. Otherwise it refuses with one of the
  reasons `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`, `recorded.missing` or
  `recorded.hash_mismatch` (checked in that order). Through the Context it appends one attempt line
  `{kind: technical_failure, source: recorded_input, path, reason}` and returns None.
- **FR-011**: run_experiment.py MUST provide a call-log check that compares an expected list of calls (program,
  configuration, argv) with the recorded listing and returns None when they are equal, or the first differing
  position with its kind (`extra`, `missing`, `reordered` or `changed`) and both sides.
- **FR-012**: Condition 9: every field the helpers and the reader read from studio output (envelope `ok`, `result`,
  `error.code`; paired `method`, `p_greater`, `p_less`, `n`, `hl.estimate`, `hl.interval`, `hl.method`, `hl.zeros`,
  `mde.value`, `mde.reached`, `mde.bound`, `mde.note`, `tost.n`, `tost.estimate`, `tost.interval90`,
  `tost.equivalent`, `tost.outcome`; the proportion fields the views and tests read) MUST appear in at least one
  fixture captured from the real studio on development or synthetic input (MG-899/MG-900 captures under
  tests/r6/stats/r7/captures and the tests' own live calls to the slot binaries). A key-presence check fails when a
  read key is absent from every real capture.
- **FR-013**: CTest MUST register `research.r7_helpers` (helpers against the old copies on the planted fixtures: at
  least six difference lists (positive shift, no shift, negative shift, with zeros, with ties, and one so short the MDE
  search does not reach the power) and three proportion cases (single, paired, independent), method
  choice with and without fallback, `S` None on failure, `write` bytes, the no-statistics source check, key presence)
  and `research.r7_recording_step` (development dry run, recorded files against the attempt log and the manifest, the
  equivalence with the runner before this feature through `mg_evidence equiv run`, the five refusal cases and the
  extra and reordered call cases), run with `python -I`, labelled `research`, with pass lines `r7_helpers: OK` and
  `r7_recording_step: OK`. The two CTest logs and the evidence notes in quickstart.md (counts, verdict, baseline
  revision) are the evidence of row O10 for this feature.
- **FR-014**: Inputs MUST be development, synthetic or planted only (equivalence-checklist 5.1 and 5.5): dry or mock
  runs with `--dev-bin`, seeds outside the fixture manifest's `run_seeds`, never `--bin-root`, never registered mode,
  never the holdout, its backup, the sealed briefs or tests/fixtures/r6/main.
- **FR-015**: The old helper copies in scripts/experiments/eNN/analysis.py MUST stay unchanged; no analysis calls the
  new helpers in this feature.

### Key Entities

- **Recorded file**: the stdout bytes of one studio call, in the run folder's recorded folder.
- **Recorded listing**: one line per recorded file (run id, call, seq, path, sha256, program, config, argv, exit).
- **Recorded block** of the run manifest: run id, listing path, listing sha256, count.
- **Technical-failure record**: an attempt line naming the refused path and the reason.
- **Call-log difference**: position, kind, expected and actual call.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every planted statistics fixture, 100% of the compared fields equal the old copies' values (0
  differing fields), with and without the fallback.
- **SC-002**: On the development dry run, recorded files = studio calls = listed files, and 100% of recorded files
  hash to the attempt log's `envelope_sha256`.
- **SC-003**: The equivalence with the runner before this feature gives verdict `identical` and equal call lines.
- **SC-004**: Each of the five refusal cases and the extra and reordered call cases is reported (7 of 7), each with
  its expected record.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(research\.r7_helpers|research\.r7_recording_step)$"` passes.

## Assumptions

- Bundle placement (D7, reversible lead decision): recorded envelopes carry the studio's time-based `revision`
  id, so files under a `recorded/` folder go to the bundle's environment part whole and `recorded_inputs` is a
  volatile manifest key; the content root stays deterministic. The C++ bundle port (MG-910) mirrors this rule.
- MG-899 and MG-900 are on main before implementation; their contracts (specs/899 and specs/900 contracts and
  data-model on their branch, field names as in the captures) are fixed and used here as given.
- The run id is the name of the run's songs folder (`out/experiments/E-NN/<stamp>[-n]`), which the runner already
  never reuses; MG-907 excludes `run_id` by name, so the comparator is unaffected.
- The equivalence baseline revision is the main commit this group branch last merged before the runner edit, pinned
  in the test; the gate and CI checkouts carry full history.
- The old `mde_at` copies differ in their note wording (e02 versus e43); the comparison covers the value and whether a
  note is present, not the note text.
- `write` keeps the old text-mode write, so line ends follow the platform as they do today (an observation for research,
  not changed here).
- The recording step moves into `mg_evidence run` with MG-951; this feature only adds it to the Python Context.
