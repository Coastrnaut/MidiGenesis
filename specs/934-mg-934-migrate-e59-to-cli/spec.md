# Feature Specification: Migrate E59 trivial-generator contrast to the CLI with its equivalence proof

**Feature Branch**: `feat/mg-930-934-migration-wave1` (group M1, MG-930..MG-934)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-934: Migrate E59 trivial-generator contrast to the CLI with its equivalence proof.
Inputs S (controls for non-R6-004 lengths) and I; methods permutation, Mann-Whitney AUC, percentile bootstrap, cluster
bootstrap, Holm; pinned: trivial controls byte-identical SMF for every kind and seed, the composite read from the
studio result only (D7), MG-895 composite parity. Controls from `studio lab control` (MG-919), no SMF writer left in
the script; composite from studio analyze (MG-895)."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-934 and condition (a) (E59 pinned
behaviours); acceptance source: docs/lab/paper/v2/equivalence-checklist.md section 1 conditions 1-9, row O10, section
5.5, the E59 row and the T3 row of tests/r6/e59/test_e59.py (35 assertions); research plan-v3 review B1 and B2. Shared
M1 design: specs/930-mg-930-migrate-e02-to-cli/research.md D1-D9 and specs/931-mg-931-migrate-e06-to-cli/research.md
E1-E2.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read and run E59 as a short list of steps (Priority: P1)

A reviewer reads scripts/experiments/e59/analysis.py and sees: realise each reference song to SMF; ask `studio lab
control` for each trivial control (kind, song, seed) at the song's shape; read the metric directions; score every
reference and control with `studio analyze --all --input`; realise and score the accepted recorded plans; then ask the
E59 analysis command for the result. The SMF writer, the control generators, the shape reader, the AUC and bootstrap
code and the tables are no longer in the script.

**Why this priority**: the owner asked for readable experiment Python; most of E59's 386 lines are SMF writing and
statistics.

**Independent Test**: line count 50-120; source scan finds no SMF-writing, generator, shape, AUC, bootstrap or table
code; a dry run writes the same files as the old script.

**Acceptance Scenarios**:

1. **Given** the migrated script, **Then** it is 50-120 lines of studio calls, recordings and analysis-command calls.
2. **Given** a dry run on a planted root, **When** E59 runs, **Then** the run folder holds byte-identical controls,
   controls.json, per-metric.json, stored songs and result.json as the old script, plus the recorded listing.

---

### User Story 2 - Prove old and new compute the same thing (Priority: P1)

Research checks the controls, the controls listing, the per-metric rows (AUC, bootstrap interval, share at or below
0.75, above-median flags), the summaries, the composite rows per generator, the recorded-plan sets with prompt-cluster
bootstrap, the secondaries and the outcome, old vs new, on synthetic inputs and class I intermediates only.

**Why this priority**: unproven means deviation; a different field returns the group.

**Independent Test**: `mg_evidence equiv run --entry E59 --old-rev <oracle> --inputs synthetic|planted --dev-bin` and
`equiv compare --class I` for the controls made from R6-004 song shapes; every field identical.

**Acceptance Scenarios**:

1. **Given** development songs of non-R6-004 lengths on a planted root, **When** old and new run, **Then** every run
   file and result field is identical.
2. **Given** the R6-004 songs as class I, **When** only the realised reference SMFs and the controls made at their
   shapes are compared, **Then** they are byte-identical and no AUC, interval, p or outcome is computed on them.
3. **Given** one planted technical failure, one not_estimable case and one not_run case, **Then** old and new give the
   same records.

---

### User Story 3 - Keep the pinned behaviours and constants safe (Priority: P1)

The E59 pinned behaviours each have their own test against the new code, and every registered constant is reported by
describe.

**Why this priority**: condition (a) of the plan names E59's pins; research checks them at certificate B.

**Independent Test**: one test per pin; describe vs old constants.

**Acceptance Scenarios**:

1. **Given** every kind (chord, arpeggio, random) and every seed of SEEDS, **When** a control is made at a song's
   shape, **Then** the `lab control` SMF is byte-identical to the old write_smf(make_control(...)) file.
2. **Given** a studio analysis result without a composite, **Then** the primary is not_estimable with the D2 reason and
   no composite is computed by the analysis (D7); a planted result whose metrics would allow a composite does not
   change that.
3. **Given** a real `studio analyze` result that carries the MG-895 composite block, **Then** the composite the
   analysis reads equals that block's score exactly, as the old reader read it.

---

### Edge Cases

- A reference realisation fails or writes no file: its controls get `no_reference_shape` and the primary is
  not_estimable with the count, as today.
- A crash or timeout on a call: the unit is excluded with "timeout" or "crash exit N" and the status is as today.
- A studio analysis result without a report list: status `no_report`.
- A headline metric unknown after the import: its row is not_estimable with the unknown count and stays in the list.
- Recorded sources absent or the corpus sources file missing: the recorded block is not_estimable with the old reason.
- A provider whose prompt clusters differ from 30: the result names it in the prompt-cluster notes.
- Recorded files unlisted, from another run, missing, or with another sha256: refused with the MG-909 reason and a
  technical-failure record.

## Clarifications

### Session 2026-12-07

- Q: The plan says the composite comes from `studio analyze` (MG-895), but MG-895 prints it only with the opt-in
  `--composite`, today's E59 call has no such option, and row O10 needs today's argv. Does the migrated script add
  `--composite`? -> A: No. The call keeps its argv (`analyze --all --input F`); the analysis reads `result.composite.score`
  (else a `composite` report metric) exactly as the old reader did, so on a build without the block the primary stays
  not_estimable (D2/D7). Adding `--composite` changes the registered run's outcome on the evidence build and is
  proposed to research in e59.md, not done here (reversible lead decision).
- Q: Which inputs prove the controls pin, given SONGS are the R6-004 songs (registered)? -> A: Class S: development
  songs of other lengths and metres placed on a planted root at the song paths, realised with the old snapshot call;
  class I: controls made at the shapes of the R6-004 realised references, compared byte for byte with no score. Every
  kind (chord = `lab control --kind constant`, arpeggio, random) and every seed of SEEDS is covered.
- Q: How are the controls listing fields reproduced when `lab control` reports a shape with an extra `bars` key and
  the old listing printed `quarters` as a Python float? -> A: The analysis writes the old listing keys only (tempo_usec,
  metre, quarters) from the recorded `lab control` result and prints quarters in the Python float form (for example
  16.0); the sha256 is the recorded file's.
- Q: Which revision is the oracle? -> A: The last group-branch commit before the E59 script is rewritten (the
  merge-base with main at implementation time), named in the report; the old test loads its export.
- Q: What is E59's not_run case? -> A: The runner's own not_run record (a dry run whose preflight stops the entry
  before analysis), the same old and new.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e59/analysis.py MUST become a plain step list of 50-120 lines keeping `analyze(ctx)`,
  with no SMF-writing, control-generator, shape, AUC, bootstrap, table or outcome code; a source check fails on a
  planted one.
- **FR-002**: Every studio call of today MUST keep its argv, order and count (`snapshot --input --seed --out
  --overwrite` per reference and recorded plan, `metrics card --all`, `analyze --all --input` per item); the `lab
  control` calls that replace the Python generators are declared; the call-log check reports an extra, missing,
  reordered or changed call. Controls keep their paths `controls/<kind>-<song>-s<seed>.mid` and are kept as songs as
  today.
- **FR-003**: The E59 analysis command MUST compute what the old `analyze` computed: controls.json (generator seed
  family and the listing with unit, kind, song, seed, shape and sha256), coverage, the per-metric rows with
  Mann-Whitney AUC, the 10,000-resample percentile bootstrap (each sample resampled on its own; recorded plans by
  prompt cluster) and the share at or below 0.75, above-median flags, summaries and registry shares, composite rows
  per generator, the recorded-plan sets per provider (never pooled) with prompt-cluster counts and notes,
  per-metric.json, the secondaries with raw p and ids, the permutation note (not computed, D4), and the outcome rule
  (not_estimable for unobserved items or a missing composite; contrary, support, null with the binding generator)
  with every old field and reason text, and the prompt-cluster counts used by cluster bootstraps, handed to the
  runner's MG-721 check as today.
- **FR-004**: Every analysis read MUST be of a listed recorded file of the same run with a matching sha256, refusing
  otherwise with the MG-909 reasons and a technical-failure record.
- **FR-005**: The E59 analysis command MUST report every registered constant through `describe` (SONGS, SONG_DIR,
  SEEDS, GENERATORS, RESAMPLES, BOOT_SEED, NULL_AUC, MDE_AUC, PPQ, SCALE, DIRECTED, HEADLINE, PLANNED_PROMPTS,
  RAW_TABLE_NOT_REPRESENTABLE and the DEVIATIONS notes); overrides only in the test mode that writes `overrides` into
  result.json and the run manifest, refused in registered mode and rejected by the registered result check, one
  planted case each.
- **FR-006**: Each pinned behaviour (User Story 3, scenarios 1-3) MUST have its own test against the new code.
- **FR-007**: tests/r6/e59/test_e59.py MUST point at the oracle export of `mg_evidence equiv export --old-rev` with a
  load-path-only diff and keep its 35 assertions unchanged.
- **FR-008**: Equivalence MUST be mechanical (`mg_evidence equiv run|compare`) on synthetic inputs (development songs
  of non-R6-004 lengths, at most 3 songs x the three seeds per dry run) and class I intermediates of the R6-004 songs
  (realised references and controls only, no statistic), plus planted cases used only for the failure paths and
  refusals that section 1 requires; SONGS is overridden to the development ids on both sides and SEEDS to development
  seeds if the comparator refuses the registered generator seeds (only `overrides` may differ); the controls pin over
  the registered SEEDS is a direct comparison with no statistic; never registered mode, the holdout, its backup or the sealed briefs; estimates on
  these inputs are not written to a report or message beyond the comparator's per-field verdict; numbers differ only
  within reproduction-rules.md Track B tolerances where floating-point order differs.
- **FR-009**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e59.md: inputs and classes,
  per-field verdicts, failure records, constants census, code-identity fields and proposed path-map rows.
- **FR-010**: Every field the E59 analysis reads from studio output (snapshot output, lab control sha256/out/notes/shape,
  analyze report metrics and composite, metric cards) MUST appear in a fixture captured from the real studio on a
  development input (condition 9), checked by a key-presence test.
- **FR-011**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST stay
  byte-unchanged; `freeze --check` passes.
- **FR-012**: CTest MUST register `research.r7_equiv_e59` and keep `research.r6_e59` passing.

### Key Entities

- **Item**: set (songs, a generator, or a provider), unit, status, metric values, composite.
- **Control**: kind, song, seed, shape, path, sha256.
- **Per-metric row**: metric, direction, generator, reference set, headline flag, AUC, interval, share at or below the
  null, counts, status, above-median flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The E59 script is 50-120 lines with zero SMF-writing, generator or statistics functions.
- **SC-002**: 100% of compared fields on S and P inputs identical (the `overrides` block excepted and listed); 0
  different; class I references and controls 100%
  byte-identical.
- **SC-003**: 3 of 3 failure-path cases and 5 of 5 refusals plus the extra and reordered call cases give their records.
- **SC-004**: 3 of 3 pinned behaviours have passing tests (the control pin over 3 kinds x 3 seeds on every shape
  used); 100% of constants in describe with the old value; 2 of 2 override cases refused.
- **SC-005**: `ctest -R "^(research\.r7_equiv_e59|research\.r6_e59)$"` passes; `freeze --check` passes.

## Assumptions

- MG-909, MG-907, MG-919 (`lab control`), MG-902, MG-899, MG-901 and the shared entry command (MG-930) are on main or in
  this group before implementation.
- Development songs (tests/fixtures/mgl/genres and similar) are placed on a planted root at the song paths the entry
  reads; the repository's R6-004 folder is used only for class I intermediates.
- The old script stays in git history as the oracle; shared Python modules (corpus.py, smf.py, stats.py) are untouched.
- E59 keeps no entry-specific `realise` variant beyond the snapshot call it has today.
