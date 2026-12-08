# Feature Specification: `mg_evidence reproduce`: re-run everything on a build and compare (MG-954)

**Feature Branch**: `feat/mg-953-955-orchestration-2`

**Created**: 2026-12-07

**Status**: Draft

**Input**: Round 7 plan entry MG-954 (docs/lab/engineering/rounds/round7/round7-plan.md, group OB, Orchestration II):
port evidence.py reproduce (`Compare`, `shadow_root`, `reproduce` and `reproduce_main`,
scripts/experiments/evidence.py:2175-2345) to the repository's evidence tool, with the comparison of
docs/lab/paper/v2/reproduction-rules.md (Track A, B and C columns, the closed cause list, `library_unspecified` never
a pass); outputs go to a separate folder, never over a run of record. Acceptance is research's
docs/lab/paper/v2/equivalence-checklist.md section 5: row O7, inputs 5.1, record identity 5.3.

## Clarifications

### Session 2026-12-07

- Q: What does reproduce print on stdout when a track is asked for? → A: The reproduce report exactly as without `--track` (evidence.py's bytes), so old-vs-new stdout still compares; the track document goes to reproduce-track.json, and `--json` carries both in the envelope (`report`, `track`).
- Q: Which verdict sets the exit code when the report says differs but every track label passes (a float_order difference within Track B tolerance)? → A: With `--track` the track verdict sets the exit (0 when every entry is reproduced or reproduced within tolerance); the report keeps evidence.py's outcome word unchanged, so the record of the exact comparison is never rewritten.
- Q: How is a rendered table or inline-number difference attributed to an entry for the per-entry label? → A: To the entry the line names (`| E-NN |` / `| ENN |` table row or `r6:num E-NN/` marker); a line that names no entry goes to the pseudo-entry `rendered`, labelled by the same rules.
- Q: Which artifacts of reproduction-rules.md section 1 does the track layer compare beyond evidence.py's result.json and manifest.json? → A: Note hashes (`notes_sha256` / `identity_sha256`) wherever a compared result, raw or manifest file carries them, the stored SMF files through the songs/index.csv sha256 of both run folders, and raw.json where an entry writes one; these comparisons appear only in the track document and never change reproduce-report.json.
- Q: What does Track C compare? → A: The committed results of a development run made by the old code against the re-run on the new build, every column identical (the pre-freeze equivalence proof on development inputs); it is never called a reproduction of a result, and only Track B accepts float_order.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Re-run every entry on the evidence build and compare with the committed results (Priority: P1)

The evidence operator (the lead after the freeze, later the evidence.py thin wrapper of MG-964 and `release assemble`
of MG-955) names a build folder. The tool checks the build against the evidence-build record, re-runs every
registered entry with reuse off into a fresh folder, re-renders the claim table and the Results v2 tables in a shadow
root from the re-run results, and compares every value with the committed one under evidence.py's three classes
(timing: listed, never failing; volatile: ignored and counted; exact: every other value and rendered line). The verdict
is the report's outcome: reproduced, differs or wrong_build.

**Why this priority**: `reproduce` is the published way to rebuild every reported number (the release README names
it). A silent change in what is compared or how it is classed changes that claim (checklist section 5, row O7).

**Independent Test**: on a planted pipeline root (entries E81 and E82 with stand-in analyses, the development binaries
recorded as a synthetic evidence build, the results of one clean run committed as results of record in the planted
root's own git), the old (evidence.py) and the new (the evidence tool) `reproduce` run against the same build; the
reports compare identical under `mg_evidence equiv` apart from the declared fields.

**Acceptance Scenarios**:

1. **Given** the planted root and its own build, **When** reproduce runs, **Then** the outcome is reproduced with exit 0
   and the report equals evidence.py's (row O7: `reproduce` on a mock run on the same build gives identical).
2. **Given** a committed result whose estimate is changed, a rendered table line that is changed, and a committed
   result folder that is removed, **When** reproduce runs, **Then** the outcome is differs with exit 5 and the same
   first difference and difference list as evidence.py.
3. **Given** committed manifests with planted timing values (started_utc, wall_ms) and volatile values (host, an
   absolute path), **When** reproduce runs, **Then** the outcome is reproduced, the timing list and the volatile count
   equal evidence.py's, and a planted non-timing manifest change still gives differs.
4. **Given** a record whose source commit does not match the build, **When** reproduce runs, **Then** the outcome is
   wrong_build with evidence.py's reason, exit 5, and no entry ran; **Given** no record, **Then** exit 3; **Given** no
   `--build-dir`, **Then** exit 2; **Given** a missing build folder, **Then** exit 3.

---

### User Story 2 - Classify each mismatch by track and closed cause (Priority: P1)

The operator, or research's reproduction report, asks for a track (`--track A|B|C`). The tool then also writes
reproduce-track.json: per entry one label of reproduction-rules.md section 4 (reproduced, reproduced within tolerance,
failed with causes, not reproduced with reason), and per mismatch its artifact row, its value class and tolerance for
that track, and exactly one cause from the closed list (float_order, library_unspecified, toolchain_version,
input_drift, unexplained).

**Why this priority**: reproduction-rules.md is frozen research text; the report labels must come from it, and
`library_unspecified` must never read as a pass.

**Independent Test**: planted mismatches on the planted root (a ratio within 1e-9, a ratio outside its tolerance, a changed category, a changed input hash, a library_unspecified
note naming the call) give the expected label and cause per entry for Tracks A, B and C.

**Acceptance Scenarios**:

1. **Given** Track B and a planted float difference within its class tolerance, **When** reproduce runs, **Then** the
   cause is float_order and that entry is reproduced within tolerance, with the note naming the class and tolerance.
2. **Given** Track B and a planted float difference outside its class tolerance, **When** reproduce runs, **Then** the
   entry fails with cause unexplained.
3. **Given** a library_unspecified note naming the call, **When** reproduce runs, **Then** the entry is "not reproduced
   (library_unspecified)", never a pass, and the track exit is 5.
4. **Given** Track A or C, **When** any numeric value differs, **Then** the entry fails (identical required), and
   float_order is not accepted as a cause.
5. **Given** a manifest input hash that differs, **When** reproduce runs, **Then** the cause is input_drift and the entry
   is failed with the note "invalid run: re-run once on the frozen inputs".

---

### User Story 3 - Show equivalence before the Python driver is retired (Priority: P2)

Research checks at merge that the new reproduce gives the same records as evidence.py on allowed inputs only, through
the equivalence log, the path-map rows and the reproduce part of the orchestration section.

**Why this priority**: evidence.py stays the oracle until MG-964; without the log the group is returned before merge.

**Independent Test**: the equivalence log lists each comparison with its input class (S or P) and the per-field
verdict; a planted extra difference outside the declared fields is reported as different.

**Acceptance Scenarios**:

1. **Given** the equivalence run, **When** the comparator reports, **Then** every compared field is identical or a
   declared 5.3 field, and the log names each input and its class.
2. **Given** a planted extra difference, **When** the comparator runs, **Then** it reports it as different.

### Edge Cases

- No `--build-dir`: exit 2 (usage). The record is missing or has no source_commit: exit 3 with evidence.py's text
  ("... missing: no evidence build to reproduce (MG-769 pending)"). The build folder is missing: exit 3.
- The output folder exists and is not empty: exit 3 ("run folder <name> exists and is not empty").
- `--out` inside the results of record (docs/lab/engineering/rounds/round6/results), the evidence release folder
  (docs/lab/engineering/rounds/round6/evidence-release) or an existing run folder of run-all (a folder holding
  summary.json or journal.jsonl), checked on the folder and each of its parents: exit 2 "reproduce never writes over a run of record" (new guard, a declared difference
  seen only on that planted input; evidence.py would refuse a non-empty folder with exit 3 or write into an empty one).
- run-all exits non-zero or prints no JSON: exit 3 with the last 400 characters of its stderr, as evidence.py.
- A file present on one side only: one exact difference with `<absent>` / `present`.
- E46: every value is timing (its primary is a wall-time slope).
- Lists of different length: one difference at `<path>.length`; list items tagged by their `step` value when present.
- A `detail` key under the clean_tree step is volatile.
- The inventory or the table specs are absent: nothing is rendered for them; a rendered file with no committed
  counterpart is listed in not_committed.
- `--track` with a value other than A, B or C: exit 2. `--causes FILE` without `--track`: exit 2. A cause file entry
  naming a cause outside library_unspecified, toolchain_version and input_drift (float_order is assigned by the tool),
  a toolchain_version cause outside Track A, or a library_unspecified cause without the call named: exit 5 naming the entry and the field.
- `audio.*` values under Track B: not compared, listed as out of scope.
- Paths in every output are root-relative or folder names only.
- Any path option under out/r6-holdout, the holdout backup or a registered fixture set: refused before any process
  starts (MG-907 rules).

## Requirements *(mandatory)*

### Functional Requirements

Part 1 (the port, row O7):

- **FR-001**: `mg_evidence reproduce --build-dir DIR [--root DIR] [--out DIR] [--track A|B|C [--causes FILE]] [--json]`
  MUST accept evidence.py reproduce's options with its usage rules; `--track` and `--causes` are new. The root defaults
  to the current directory (G1 convention; declared difference: evidence.py defaults to its own repository, so the thin
  wrapper passes `--root`).
- **FR-002**: The default output folder MUST be `<root>/out/reproduce/<short HEAD, 10>-<n>` (`nogit` without git), the
  first n not present, as evidence.py.
- **FR-003**: The build check MUST be the evidence-build check of MG-916 (evidence.py's `check_evidence_build` over every
  configuration the record lists, sorted); a failed check MUST give outcome wrong_build with the reason and
  first_difference null, before any entry runs.
- **FR-004**: The re-run MUST be `mg_evidence run-all --rerun-all --bin-root DIR --out <out>/pipeline --root ROOT` as a
  child process through the process helper (MG-950); its summary is parsed from stdout.
- **FR-005**: For every entry of the experiments file (MG-914 parser, file order), result.json and manifest.json of the
  committed results and the re-run MUST be compared with evidence.py's `Compare` rules: timing keys (start_utc,
  end_utc, started_utc, ended_utc, wall_ms, duration_s, duration_ms; keys under `stages` ending in _s or _ms; every
  value of E46) listed and never failing; volatile keys (the MG-910 bundle volatile keys plus driving_commit, minus the
  timing keys; ISO-time and absolute-path strings; clean_tree `detail`) ignored and counted; every other value exact,
  including the type.
- **FR-006**: The shadow root MUST hold copies of the experiments file, frozen.json, the claim-table rules, the
  multiplicity registry, the inventory and the table specs, plus the re-run result.json and manifest.json (never the
  committed results); the claim table and tables MUST be rendered there through MG-911 and compared line by line with
  the committed evidence-release files (CRLF normalised; an E46 table row or inline number is timing).
- **FR-007**: The report MUST equal evidence.py's (schema midigenesis.r6.reproduce.v1; build_check, classes, outcome,
  run, pipeline, compared {entries, files, values}, first_difference, differences, timing, volatile_ignored,
  not_committed), written as `<out>/reproduce-report.json` in evidence.py's `dumps` form and printed; without `--track`
  the exit is 0 for reproduced and 5 otherwise.
- **FR-008**: Outputs MUST go only to the output folder; the committed results, the evidence release and any existing
  run folder are never written; `--out` inside them is refused (Edge Cases).

Part 2 (the reproduction-rules comparison):

- **FR-009**: With `--track T`, the tool MUST also write `<out>/reproduce-track.json` (schema
  midigenesis.r7.reproduce_track.v1) and leave reproduce-report.json byte-identical to the run without `--track`; stdout
  stays the report, and `--json` carries both (`report`, `track`).
- **FR-010**: Each exact difference MUST be mapped to its artifact row of reproduction-rules.md section 1 (note hashes,
  stored SMF, raw.json, result.json categories, result.json numbers, manifest input hashes) and value class of section 2
  (integer/categorical/boolean/id 0; ratio and share 1e-9; log or exp based 1e-7; correlation 1e-9; statistics 10x the
  largest input tolerance; audio not compared under Track B), using the value-class rule MG-907's `equiv compare`
  already applies (research rulings D1-D2: the class is decided by the last object key on the field path), so the
  Track C comparator and reproduce class every value the same way.
- **FR-011**: Each mismatch MUST get exactly one cause from the closed list, with MG-907's rules: float_order is
  assigned only by the tool, under Track B, to a float pair within its class tolerance (the note names the class and
  tolerance); input_drift is set mechanically when a manifest input hash differs; library_unspecified,
  toolchain_version and input_drift may also be named in a `--causes FILE` of MG-907's schema mg.evidence.equiv.causes/1
  (library_unspecified with the call named in its note; toolchain_version only under Track A, because a compiler that
  differs from the record already fails the build check as wrong_build on the same host); every other mismatch is
  unexplained.
- **FR-012**: Per entry the label MUST follow reproduction-rules.md section 3: any unexplained mismatch: failed; a
  library_unspecified mismatch and no unexplained one: "not reproduced (library_unspecified)" with the call; input_drift:
  failed with the note "invalid run: re-run once on the frozen inputs"; only float_order mismatches within 10x tolerance:
  reproduced within tolerance, with the note; none: reproduced. The labels are written as `reproduced`,
  `reproduced_within_tolerance`, `failed` and `not_reproduced` (with the reason in the notes). `library_unspecified` is
  never a pass. With `--track`
  the exit is 0 only when every entry is reproduced or reproduced within tolerance, else 5.
- **FR-012a**: A rendered-file difference MUST be attributed to the entry its line names (`| E-NN |`, `| ENN |` or
  `r6:num E-NN/`), else to the pseudo-entry `rendered`. The track layer MUST also compare the note hashes (`notes_sha256` / `identity_sha256`) wherever a
  compared file carries them,
  the stored SMF files through both run folders' songs/index.csv sha256 and raw.json where present; these results go
  only into the track document.
- **FR-013**: Under Track A and Track C every compared value is required identical (the table's Track A and Track C
  columns); stored SMF files are byte-compared under A and C and reported only under B (a writer difference with equal
  note hashes is a finding, not a failure).

Common:

- **FR-014**: Exit codes MUST be 0 reproduced (or every track label a pass), 2 usage, 3 io, 5 validation (not
  reproduced, wrong_build, a malformed cause file, a missing required key); `--json` wraps the report (and the track
  document when given) in the mg.evidence.cli/1 envelope with its schema under docs/cli/schema/.
- **FR-015** (research condition 10): every key read from another program's output MUST be classed required or
  optional from its emitter with a file:line citation in the contract: the record's `source_commit` (required: absent
  means exit 3, evidence.py's text), `configurations` (required by the build check; absent means wrong_build), the
  run-all summary's `outcome` (required), the build CLIs' `--version --json` keys (MG-916's census), and the compared
  files themselves (an absent file is a recorded difference, not a missing key). An optional key keeps evidence.py's
  default exactly. A missing required key MUST exit 5 naming the key and the file; in a run of record this means fix and
  rerun, never an exclusion. The equivalence report lists every old silent default (`read_json(...)` returning None,
  `summary.get("outcome")`, `record.get("configurations") or {}`) with its class.
- **FR-016** (research condition 5): every raise of evidence.py's reproduce path MUST map to a matching outcome:
  Fail(EXIT_IO) for the missing record, the missing build folder, the non-empty output folder and the failed run-all to
  exit 3 with the same text; argparse's missing `--build-dir` to exit 2; an exception inside the claims or tables render
  (evidence.py died with a traceback) to exit 3 `error: shadow render: <what>` with the run folder kept (declared
  difference).
- **FR-017**: The tool MUST stay Qt-free and network-free (the mg_evidence link guard), start run-all only through the
  process helper, and write root-relative paths or folder names only.
- **FR-018**: Equivalence MUST be shown only on allowed inputs (checklist 5.1): planted pipeline roots with synthetic
  entries and stand-in analyses, a synthetic evidence-build record that names the development binaries, and planted
  copies; never the repository's results, the holdout, its backup or the sealed briefs. reproduce always re-runs with
  `--bin-root` (as evidence.py); in tests that is allowed only on a planted root with a synthetic record (P class,
  MG-951 precedent), and the test harness refuses a run whose root is the repository checkout. Committed fixtures that
  need holdout path text carry `@HOLDOUT@`, replaced at run time. The comparison MUST be mechanical
  (`mg_evidence equiv`). Only the volatile fields (the output folder name, run-all's own declared fields) and the
  code-identity fields declared in the path map before merge may differ. The feature delivers the path-map rows,
  specs/954-mg-954-mg-evidence-reproduce/equivalence.md and the reproduce part of the orchestration section.
- **FR-019**: Verdict tests MUST print their OK line only on a full pass (or use FAIL_REGULAR_EXPRESSION), and each
  includes one planted failing-verdict case it expects to fail. Tests that start the studio CLI (midigenesis_ws) MUST be
  registered only `if(TARGET midigenesis_ws)`.
- **FR-020**: evidence.py MUST stay unchanged as the oracle; governance.r6_reproduce_rebuilds,
  governance.r6_reproduce_planted_difference, governance.r6_reproduce_timing_tolerated and
  governance.r6_reproduce_wrong_build keep their names, labels, timeouts and pass expressions and gain a pass over the
  new tool; reproduction-rules.md, frozen.json, the files it pins and the deviation-log registration rows stay
  byte-identical (read only).

### Key Entities

- **Reproduce report** (midigenesis.r6.reproduce.v1): as FR-007.
- **Difference**: where (E-NN/<file> or a rendered file), path, committed, rebuilt, class (exact or timing).
- **Track document** (midigenesis.r7.reproduce_track.v1): track, rules (reproduction-rules.md path and sha256), entries
  [{id, label, causes [..], notes [..], mismatches [{where, path, artifact, value_class, tolerance, delta, cause,
  note}]}], counts by label.
- **Cause file**: MG-907's mg.evidence.equiv.causes/1 ({file, path, cause, note}), written by the person investigating,
  read only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted root and its own build, both tools report reproduced and the reports differ only in
  declared fields (0 undeclared differences).
- **SC-002**: The four existing planted scenarios (rebuilds, planted difference, timing tolerated, wrong build) give the
  same outcome, exit code, first difference and lists old and new, 4 of 4.
- **SC-003**: The six planted track cases of User Story 2 give the expected label and cause, 6 of 6, and no
  library_unspecified entry is labelled a pass.
- **SC-004**: No test writes into a committed results folder, the evidence release or an earlier run folder (their file
  hashes before equal after).
- **SC-005**: `ctest --preset windows-msvc-release -R "^(evidence\.r7_reproduce|governance\.r6_reproduce_wrong_build|governance\.r6_reproduce_timing_tolerated)$"`
  passes (3 of 3), and after the proposed split `evidence\.r7_reproduce_tracks` passes too.

## Assumptions

- MG-953 (the clean-room helpers), MG-950 (run-all), MG-911 (claims and tables render), MG-914 (the experiments-file
  parser) and MG-916 (the build check) are on main before this feature implements; MG-950, MG-911, MG-914 and MG-916 are
  not in the plan's predecessor list and are added as dependency notes (reversible lead decision, applied in the daily
  amendment window).
- The track layer (Part 2) is new behaviour with no evidence.py counterpart: its old-vs-new equivalence is that
  reproduce-report.json stays byte-identical with and without `--track`; its own correctness is checked against the
  frozen reproduction-rules.md on planted cases (reversible lead decision).
- float_order is assigned by the tool within the class tolerance, as MG-907 already does under research rulings D1-D2;
  the recomputation that reproduction-rules.md section 3.1 asks for stays the reviewer's step in the per-track report
  (reversible lead decision; one classifier for Track C and reproduce).
- Estimate: 3.25 h (Part 1 the port 2.0 h; Part 2 the track layer 1.25 h, reusing MG-907's classifier). Over the 3 h limit, so the split below is
  proposed (cycle-time rule 7).
- Split proposal: MG-954 keeps Part 1 (FR-001..FR-008, FR-014..FR-020; CTests evidence.r7_reproduce and the two
  governance tests); a new MG-954b takes Part 2 (FR-009..FR-013; CTest evidence.r7_reproduce_tracks), predecessor
  MG-954. Both stay in this spec folder until the lead decides; if the split is taken, Part 2 moves to the new folder in
  the amendment window.
- When it can be implemented: Part 1 after MG-953, MG-950 (with MG-951 and MG-952), MG-911, MG-914 and MG-916 are on
  main; Part 2 right after Part 1. The plan's schedule puts group OB in slot S3 on Tue Dec 8 from 10:36.
