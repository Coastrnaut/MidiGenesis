# Feature Specification: `mg_evidence equiv` — Track C old-vs-new runner and comparator

**Feature Branch**: `feat/mg-906-909-evidence-core` (spec directory `907-mg-907-mg-evidence-equiv-comparator`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-907, Round 7 group G1, amendment `round7pre1206`. Predecessor MG-906 (the mg_evidence skeleton, same
branch). The Track C equivalence proof of docs/lab/paper/v2/reproduction-rules.md (section 1 Track C column, section 2
tolerances, section 3 closed cause list) and docs/lab/paper/v2/equivalence-checklist.md (section 1 conditions 1-9,
input classes D, S, P and I of 1.3, mechanical comparison of condition 4, condition 9 real-shaped inputs). Research
plan-v3 review B2: every migration points its old entry test at the pre-migration copy of the analysis produced by the
`--old-rev` export of this command, so the export must be a stable, reproducible tree.

## Clarifications

### Session 2026-12-07

Autonomous run: each question resolved with the documented default (lead rule "never ask"); nothing asked.

- Q: Which verdict wins when files disagree in different ways? → A: The worst one, in the order different >
  not_reproduced > within_tolerance > identical; only `identical` and `within_tolerance` (cause float_order) count as a
  pass (FR-004).
- Q: Which difference is "the first" one? → A: Files in byte order of their relative path, then fields in canonical
  order (sorted object keys, array indices ascending); paths are written as `$.key[3].key` (FR-004).
- Q: Which Python runs the two runners? → A: `--python EXE` when given, else `python` on PATH, always started with
  `-I` (isolated mode, constitution); the interpreter path is recorded in the run record's `environment` block (FR-006).
- Q: What may a causes file name? → A: A JSON file `{schema: mg.evidence.equiv.causes/1, causes: [{file, path, cause,
  note}]}` whose cause is one of library_unspecified, toolchain_version or input_drift; float_order is assigned only by
  the tool and unexplained is the default; any other cause or a malformed file is refused (exit 5). A named field is
  reported `not_reproduced` with that cause, never as a pass (FR-005).
- Q: Where does `equiv report` write without `--out`? → A: To standard output (the Markdown alone; with `--json` the
  envelope result holds `{markdown, sha256}`); with `--out` the file is written atomically and the result names it
  relative to the current folder (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compare two run folders mechanically (Priority: P1)

A migration agent (or research at merge) compares an old run folder with a new run folder of the same entry on the
same inputs, and gets per file and per field identical, within tolerance (float_order) or different, with the first
differing value named, without reading estimates by eye.

**Why this priority**: Condition 4 (mechanical comparison) and the Track C identity are the acceptance of every
migration group (M1-M8); nothing else in Round 7 can be accepted without it.

**Independent Test**: Planted pairs of run folders (result.json, raw.json, songs/index.csv, manifest.json) compared
with `mg_evidence equiv compare A B`.

**Acceptance Scenarios**:

1. **Given** two identical planted run folders, **When** they are compared, **Then** the verdict is `identical`, every
   compared file is listed as identical and the exit code is 0.
2. **Given** a pair that differs in one note hash, one count, one outcome category, the sign of the primary estimate
   or a not_estimable reason, **When** compared, **Then** the verdict is `different` and the report names the file,
   the JSON path and both values of the first difference.
3. **Given** a pair whose only difference is a float inside the reproduction-rules tolerance of its value class,
   **When** compared, **Then** the field is `within_tolerance` with cause `float_order`, and the verdict is
   `within_tolerance`; a difference outside the tolerance is `different`.
4. **Given** a pair that differs only in run-specific fields (wall time, dates, host, run ids, absolute paths, and the
   code-identity fields declared by name), **When** compared, **Then** the verdict is `identical` and the excluded
   field names are listed.
5. **Given** the same pair compared twice, **When** the output is captured, **Then** both outputs are byte-identical.

### User Story 2 - Run old and new code on the same allowed inputs (Priority: P1)

A migration agent runs the pre-migration code (the scripts/experiments tree at a named revision) and the current code
for one entry on the same build and the same development, synthetic or planted inputs, each in its own run folder,
then compares them, in one command.

**Why this priority**: The equivalence report of every migration (condition (b), equivalence-checklist section 4)
needs old and new outputs produced the same way.

**Independent Test**: `equiv run` on a planted git repository holding an entry and two revisions of a tiny analysis
(an unchanged one and one with a planted behaviour change), with a stand-in runner, gives identical and different.

**Acceptance Scenarios**:

1. **Given** an entry, an old revision, an allowed input class and a binary folder, **When** `equiv run` runs, **Then**
   the old tree and the new tree run in separate run folders through the repository runner in dry or mock mode only,
   and the comparison report is written beside them.
2. **Given** an input path under out/r6-holdout, its backup, the sealed holdout fixtures or the registered R6-004 set,
   **When** `equiv run` starts, **Then** it refuses (exit 7) before any process starts or any file is written.
3. **Given** class S with a seed on the registered seed list (the fixture manifest's run_seeds), **When** it starts,
   **Then** it refuses (exit 7) before anything runs.
4. **Given** class I, **When** `equiv run` is asked to run, **Then** it refuses (exit 7): class I compares only recorded
   intermediates through `equiv compare --class I` and never computes a statistic.

### User Story 3 - Export the pre-migration tree (Priority: P1)

A migration agent exports scripts/experiments (or named paths below it) at a revision into a folder, with a manifest
of every file's sha256, so the old entry test can load the pre-migration analysis (B2) and research can check that the
export is the tree at that revision.

**Why this priority**: B2 makes the export the oracle of every old entry test between migration and HD/HE.

**Independent Test**: export a planted revision twice; byte-identical files and manifest; a path outside
scripts/experiments refused.

**Acceptance Scenarios**:

1. **Given** a revision, **When** `equiv export --old-rev REV --out DIR` runs, **Then** DIR holds every file of
   scripts/experiments at REV byte for byte (no line-end conversion) and export-manifest.json lists rev (full commit),
   path, size and sha256 per file, sorted by path.
2. **Given** `--path scripts/experiments/e02`, **When** export runs, **Then** only that subtree is written.
3. **Given** a path outside scripts/experiments or an unknown revision, **When** export runs, **Then** it refuses
   (exit 7 for the path, exit 5 for the revision) and writes nothing.

### User Story 4 - The per-entry log (Priority: P2)

Research reads a short per-entry equivalence log: inputs and their classes, per-file and per-field verdicts, causes,
and excluded fields, without any estimate value of an S run in the text.

**Independent Test**: `equiv report` on a comparison JSON produces Markdown with the counts and no number taken from
an estimate, interval or p field.

**Acceptance Scenarios**:

1. **Given** a comparison JSON, **When** `equiv report` runs, **Then** the Markdown lists inputs, classes, per-file
   verdicts and the first difference by path only (values of estimate, interval, p and outcome fields are written as
   `<withheld>`), and is byte-identical on repeat.

### Edge Cases

- A file present in one folder and absent in the other is `different` (missing on one side).
- A JSON file that does not parse on one side is `different` with the parse error; both unparsable compare as bytes.
- NaN never appears (Python's allow_nan=False); a NaN string is compared as a string.
- An integer compared with a float of equal value is `different` (type change), as canonical JSON shows.
- A value whose difference traces to library behaviour cannot be shown by this tool; the comparison never reports
  `library_unspecified` as a pass: such a value is `different` unless a cause file written by the agent names it, in
  which case it is reported `not_reproduced` with cause `library_unspecified`.
- songs/index.csv rows are compared as text lines after CRLF normalisation; the run-folder-specific `file` column
  path prefix is excluded by name.
- .mid files listed in songs/index.csv are compared by sha256.
- A runner that exits non-zero on one side only makes the comparison `different` (file `<exit>`); both run folders are
  still compared when present.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence equiv compare A B [--class D|S|P|I] [--exclude FIELD]... [--causes FILE] [--out FILE]` MUST
  compare (and with `--out` also write atomically to FILE) the
  run folders A and B: result.json, raw.json, manifest.json identity fields (every key ending in `_sha256` plus `seeds`, `outcome`, `exit_code` and
  `raw_tables`, except the excluded ones; the runner's manifest has no `inputs` key, condition 9), songs/index.csv and the song files it lists; with `--class I` only intermediate artifacts
  (files other than result.json, raw.json and result.md; see FR-007).
- **FR-002**: Comparison MUST be on parsed canonical JSON per field (JSON path), with these classes from
  reproduction-rules.md section 2, decided by the last object key on the field's path: integers, strings, booleans,
  null and ids exact (0); floats within 1e-7 when the key contains log, exp, entropy, information, tension or fit;
  within 1e-9 when the key contains corr, rate or ratio or both values lie in [0, 1]; exact otherwise; a statistic
  field (key estimate, interval, lo, hi, p, p_raw, hl or mde) within 10x the tolerance of its class (1e-8, or 1e-6
  with a log/exp key). A float pair inside its tolerance is `within_tolerance` with cause `float_order`.
- **FR-003**: Run-specific fields MUST be excluded by name and listed in the output: wall time, dates and times
  (`started_utc`, `ended_utc`, `utc`, `timestamp`, `duration_s`, `duration_ms`, `elapsed_s`, `elapsed_ms`), host
  (`host`, `hostname`), process id (`pid`), working directory (`cwd`), run ids (`run_id`, `run_utc`), absolute paths
  (any string value that is an absolute path is compared after replacing the run folder prefix by `<run>`), plus the
  names given with `--exclude` (code-identity fields of the path map, rule 5.3).
- **FR-004**: The verdict MUST be one of `identical`, `within_tolerance`, `different`, `not_reproduced`, with per-file
  verdicts and the first difference (file, path, old value, new value, cause) and counts per verdict; the overall verdict
  is the worst per-file verdict (different > not_reproduced > within_tolerance > identical) and the first difference is
  the first in file byte order then canonical field order, with paths written `$.key[3].key`; exit 0 when the
  comparison ran (the verdict is in the result), 3 when a folder is missing, 2 on usage errors.
- **FR-005**: `library_unspecified` MUST never count as a pass: a difference is reported `not_reproduced` with that
  cause only when `--causes FILE` (`mg.evidence.equiv.causes/1`: causes [{file, path, cause, note}], cause one of
  library_unspecified, toolchain_version, input_drift; anything else exit 5) names the file and field; otherwise it is
  `different` (cause `unexplained`). `float_order` is assigned only by the tool.
- **FR-006**: `mg_evidence equiv run --entry Exx --old-rev REV --inputs dev|synthetic|planted|intermediate --bin DIR [--seeds
  LIST] [--input PATH]... [--mock] [--python EXE] [--runner-arg ARG]... [--exclude NAME]... [--root DIR] --out WORK`
  MUST: check the refusals of FR-007 and FR-008 and refuse a non-empty WORK (exit 7) first; export the old tree (FR-009); create two detached checkouts of the current commit under WORK (new and old,
  the old one with scripts/experiments replaced by the export); run the repository runner of each checkout
  (`run_experiment.py Exx --dry-run` or `--mock`, `--dev-bin DIR`, `--out WORK/<side>/run`, `--root <checkout>`,
  `--seeds` when given, the fixed `--clock 2000-01-01T00:00:00+00:00`) with the same arguments, under `--python EXE` or `python` on PATH, always with `-I`; copy each run's songs folder (the manifest's `songs` block) into
  its run folder; compare the two run folders with the default code-identity exclusions `scripts_r6_sha256` and
  `driving_clean` (the old side differs by design, rule 5.3) plus `--exclude`; write WORK/comparison.json and
  WORK/run.json; remove both checkouts, also after a failing step (the error message names the failing step; no run.json
  is written for a failed run). It never uses
  `--bin-root` (registered mode).
- **FR-007**: `--inputs intermediate` (class I) MUST be refused by `equiv run` (exit 7, `evidence.refused.class_i_run`);
  `equiv compare --class I` MUST refuse a folder that contains result.json, raw.json or any JSON field named `p`,
  `p_raw`, `interval`, `estimate`, `outcome` or `holm_p` (exit 7, `evidence.refused.class_i_statistic`).
- **FR-008**: Before anything runs or is written, `equiv run` and `equiv compare` MUST refuse (exit 7) any input path,
  folder or `--input` that resolves under out/r6-holdout, C:/GIT/MidiGenesis-holdout-backup (or any folder named
  `MidiGenesis-holdout-backup`), tests/fixtures/r6/holdout/ or tests/fixtures/r6/main/ (the registered R6-004 set), or a folder that contains one of them
  (`evidence.refused.contains_registered`);
  and for class S any `--seeds` value on the fixture manifest's `run_seeds` list; and a `--runner-arg` naming
  `--bin-root` (registered mode, `evidence.refused.registered_mode`). The refusal names the rule and the argument
  position, never lists or opens the refused location.
- **FR-009**: `mg_evidence equiv export --old-rev REV --out DIR [--path P]...` MUST write the files of
  scripts/experiments (or the given subpaths, each under scripts/experiments) at REV byte for byte and
  DIR/export-manifest.json `{schema: mg.evidence.export/1, rev: <full commit>, paths, files: [{path, size, sha256}]}`
  sorted by path, reading git objects (no checkout, no line-end or filter conversion); refuse a path outside
  scripts/experiments (exit 7), an unknown revision or a symlink or submodule entry (exit 5) and a non-empty DIR
  (exit 7).
- **FR-010**: `mg_evidence equiv report COMPARISON [--out FILE]` MUST write the per-entry Markdown log of FR-004 data
  with every value of a field named estimate, interval, p, p_raw, hl, mde, outcome or holm_p, and every value under
  result.json's `$.primary` and `$.secondary` blocks, replaced by `<withheld>`,
  to standard output (`--json`: result `{markdown, sha256}`) or atomically to FILE.
- **FR-011**: Every output MUST be byte-identical on repeat and contain no clock time, host or absolute path outside an
  `environment` block (paths relative to WORK; a compared folder is written relative to the current folder when it lies
  below it, else by its last component).
- **FR-012**: Schemas `mg.evidence.equiv.compare/1`, `mg.evidence.export/1`, `mg.evidence.equiv.run/1` and
  `mg.evidence.equiv.causes/1` and `mg.evidence.equiv.report/1` MUST be files
  under docs/cli/schema/.
- **FR-013**: Fixtures for the comparator tests MUST include at least one pair of run folders captured from a real
  dry or mock run of a registered entry's runner on development inputs (condition 9 real-shaped inputs), so every
  field the comparator classifies appears in real output; a key-presence test fails when a field name the comparator
  treats specially (FR-002, FR-003, FR-007) is absent from every real fixture.
- **FR-014**: CTest MUST register `evidence.r7_equiv_compare` (planted pairs and the real-shaped pair; identical,
  each different case, tolerance in and out, exclusions, repeat identity, report withholding, export) and
  `evidence.r7_equiv_refuses_registered` (holdout, backup, sealed and R6-004 paths, registered seeds, class I run and
  class I statistic, all refused before any process starts), with pass lines `<name without prefix>: OK`.

### Key Entities

- **Comparison** (`mg.evidence.equiv.compare/1`): class, folders (relative), files [{path, verdict, first_difference}],
  verdict, counts, excluded fields, tolerances used.
- **Export manifest** (`mg.evidence.export/1`): rev, paths, files [{path, size, sha256}].
- **Run record** (`mg.evidence.equiv.run/1`): entry, old_rev, new_commit, class, inputs, runner argv per side (anchored),
  exit codes, comparison.

## Success Criteria *(mandatory)*

- **SC-001**: Every planted different case (note hash, count, category, sign, reason, missing file) is reported
  `different` at the planted path (6 of 6); identical and excluded-field pairs are `identical`.
- **SC-002**: The in-tolerance float pair is `within_tolerance` (float_order) and the out-of-tolerance pair is
  `different` (2 of 2).
- **SC-003**: Every registered, holdout, backup, sealed, registered-seed and class I case is refused before any process
  starts (8 of 8), and no refused path is opened.
- **SC-004**: Repeat runs of compare, export and report give byte-identical outputs.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(evidence\.r7_equiv_compare|evidence\.r7_equiv_refuses_registered)$"`
  passes (2 of 2).

## Assumptions

- `equiv run` compares committed code: the new side is the current commit (a dirty tree is reported in the run record,
  not refused), the old side the export at REV over the same commit's other files, so inputs are the same files.
- The runner's dry and mock modes are the only modes used; registered mode is never reachable from this command.
- Value-class tolerance by field name is the conservative reading of reproduction-rules.md: a float field not in a named
  class must be exactly equal; Track C expects byte identity, so tolerance applies only as a reported exception.
