# Feature Specification: Migrate E17 seam baseline to the CLI with its equivalence proof

**Feature Branch**: `feat/mg-930-934-migration-wave1` (group M1, MG-930..MG-934)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-932: Migrate E17 seam baseline to the CLI with its equivalence proof. Inputs D (dev passages) and I (R6-004 seam rows); methods wilcoxon exact, Hodges-Lehmann, percentile bootstrap, TOST, Holm; pinned: --seed S on every call, realisation_ok, notes_sha256_mismatch refusal, mg766_differs None without transition_counts (C14), sep/1 scope fields (MG-890), TRANSITION variants exploratory. Rows from the studio lab seam-table logic (MG-921); E17 runs per seed so the loop stays in Python."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-932 and condition (a) (E17 pinned
behaviours); acceptance source: docs/lab/paper/v2/equivalence-checklist.md section 1 conditions 1-9, row O10, section
5.5, the E17 row and the T3 row of tests/r6/e17/test_e17.py; research plan-v3 review B1 and B2. Shared M1 design:
specs/930-mg-930-migrate-e02-to-cli/research.md D1-D9 and specs/931-mg-931-migrate-e06-to-cli/research.md E1-E2.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read and run E17 as a short list of steps (Priority: P1)

A reviewer reads scripts/experiments/e17/analysis.py and sees: check the binaries, the seeds and the studio route; for
each plan, seed and engine mode realise once to SMF and analyse twice (scored unhumanised, and the default user
realisation) with `--seed S` on every call; take the transition-off snapshot where the build offers it; ask the E17
analysis command for the record of that realisation; then run the exploratory variant set the same way and ask the
analysis command for the result. Boundary rows, density, realisation checks, song tables, statistics and the
attribution text are no longer in the script.

**Why this priority**: the owner asked for readable experiment Python; E17's 639 lines are mostly the seam analysis.

**Independent Test**: line count 50-120; source scan finds no boundary, density, statistics or attribution code; a
dry run writes the same files as the old script.

**Acceptance Scenarios**:

1. **Given** the migrated script, **Then** it is 50-120 lines of studio calls, recordings and analysis-command calls.
2. **Given** a dry run on a planted root of development plans, **When** E17 runs, **Then** the run folder holds the
   same realised SMFs, raw table and result.json as the old script, plus the recorded listing.

---

### User Story 2 - Prove old and new compute the same thing (Priority: P1)

Research checks the per-realisation records, the song tables, the primary (one-sided exact Wilcoxon, Hodges-Lehmann
with percentile bootstrap), the secondaries (two-sided Wilcoxon with the Holm family input, TOST), definability,
bounds, sensitivity, strata, the MG-766 check and attribution, and the exploratory block, old vs new, on development
and planted inputs and class I intermediates only.

**Why this priority**: unproven means deviation; a different field returns the group.

**Independent Test**: `mg_evidence equiv run --entry E17 --old-rev <oracle> --inputs dev|planted`, `equiv compare
--class I` for the R6-004 seam rows; every field identical.

**Acceptance Scenarios**:

1. **Given** development plans on a planted root, **When** old and new run with the same seed list, **Then** every
   record, table and result field is identical.
2. **Given** the R6-004 songs as class I, **When** only seam rows and realised-note hashes are compared, **Then**
   they are identical and no statistic, interval, p or outcome is computed on them.
3. **Given** one planted technical failure, one not_estimable case and one not_run case, **Then** old and new give
   the same records.

---

### User Story 3 - Keep the pinned behaviours and constants safe (Priority: P1)

The E17 pinned behaviours each have their own test against the new code, and every registered constant is reported by
describe.

**Why this priority**: condition (a) of the plan names E17's pins; research checks them at certificate B.

**Independent Test**: one test per pin with a planted violation; describe vs old constants.

**Acceptance Scenarios**:

1. **Given** any realisation, **Then** every studio call carries `--seed S` and none carries `--seeds`.
2. **Given** a planted record with humanize on, groove not 0, another seed or no scored-notes sha256, **Then** the
   result is not_estimable `m4a_assertion_missing`.
3. **Given** a planted analyse result whose scored-notes sha256 differs from the snapshot's, **Then** the result is
   not_estimable `notes_sha256_mismatch`.
4. **Given** a boundary-aware record without `transition_counts` and no transition-off mode, **Then** `mg766_differs`
   is null with the C14 reason (never false) and the attribution rests on the plan scan.
5. **Given** a polyphonic out-of-scope song and no sep/1 reported, **Then** the result is not_estimable `sep1_missing`
   with the strata; with sep/1, out-of-scope songs are excluded and listed.
6. **Given** the variant set, **Then** the TRANSITION variants appear only in the exploratory block, without p.

---

### Edge Cases

- No release binaries: not_estimable `no_binaries`; runner seeds other than the registered five: `seeds_differ`.
- Studio route incomplete: not_estimable `studio_route_missing` with the missing parameters; nothing realised.
- A crash or timeout on a call of a unit: the unit is excluded with "timeout" or "crash exit N" and the record is
  missing as today.
- Unhumanised and default realisations differ in note identity: the song is void.
- Density from the SMF differs from the reported seam density step: the problem is listed and the density fields stay
  null as today.
- Variant folder missing or hash mismatch: the exploratory block is `not_run` or `refused` with the old detail.
- Recorded or step files unlisted, from another run, missing, or with another sha256: refused with the MG-909 reason
  and a technical-failure record.

## Clarifications

### Session 2026-12-07

- Q: The plan says "rows from `studio lab seam-table`", but seam-table realises internally with `--seeds`, while the
  E17 pin is `--seed S` on every call and no `--seeds`, and row O10 needs the old calls. Which wins? -> A: The old
  calls stay (snapshot, scored analyze, default analyze, and the transition-off snapshot where offered, each with
  `--seed S`); the E17 analysis command builds each record with the same Qt-free core code that `lab seam-table`
  uses (MG-921) from the recorded analyze results and the SMF step file, and the tests show that record equals
  `lab seam-table`'s record for the same plan, seed and mode on development plans (reversible lead decision).
- Q: How can old and new be compared on the full computation when E17 refuses any seed list other than the registered
  one and the comparator refuses registered seeds? -> A: On development plans both sides run with a development seed
  list through the registered SEEDS override: the old side as the old test does (module constant set by the oracle
  harness), the new side through the test-overrides mode; the new result's `overrides` block is the only field
  allowed to differ and is listed as such in the report (reversible lead decision); the unmodified registered path is
  compared by the `seeds_differ` refusal records.
- Q: Which revision is the oracle? → A: The last group-branch commit before the E17 script is rewritten (the
  merge-base with main at implementation time), named in the report; the old test loads its export.
- Q: What is E17's not_run case? → A: The runner's own not_run record (a dry run whose preflight stops the entry
  before analysis), the same old and new; the exploratory block's own `not_run` (variant folder missing) is checked
  as a separate planted case.
- Q: Where do the realised SMFs of E17 live and are they compared? → A: Under the run folder's realised/<plan set>/
  with the old names `<song>_<mode>_s<seed>.mid`; they are stored songs, so their sha256 values must be identical old
  vs new (development plans only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e17/analysis.py MUST become a plain step list of 50-120 lines keeping `analyze(ctx)`,
  with no boundary-row, density, realisation-check, song-table, statistics, plan-scan or attribution code; a source
  check fails on a planted one.
- **FR-002**: Every studio call MUST keep the old argv, order and count per unit (`--help`; per plan, seed and mode
  `snapshot` to SMF, the scored `analyze --all ... --humanize off --groove 0`, the default `analyze --all`, and for
  boundary-aware the transition-off snapshot when the build offers a melody-only mode), each with `--seed S` and never
  `--seeds`; the analysis step calls are declared; the call-log check reports an extra, missing, reordered or changed
  call. The realised SMFs stay under the run folder's realised/ folder with the old names.
- **FR-003**: The per-realisation record (smf sha256, assert_ok, notes_sha256, smf_notes_match, identity_same,
  overlap_rewrites, identity_check, scope, default_scope, sep1 from `cadence_voice_separation`, `voice_separation` or
  the scope flags, boundary rows with PAC/IAC/HC hits and undefined counted 0, density from the SMF, metrics,
  transition_counts null when absent or empty, track notes, transition fallback, density problems, mg766_differs and
  mg766_reason) MUST be computed by the E17 analysis command from listed recorded files and the SMF step file, equal to
  the old record, using the core code of `lab seam-table` (MG-921).
- **FR-004**: The final analysis MUST compute what the old `analyze` computed: the refusals (`no_binaries`,
  `seeds_differ`, `studio_route_missing`, `m4a_assertion_missing`, `notes_sha256_mismatch`, `sep1_missing` with
  strata), voids, excluded songs, out-of-scope songs, the C13 raw table, the MG-766 check with the plan scan of the
  generated strategy catalog and the attribution text, the primary block (one-sided exact Wilcoxon, or sign test under
  the fallback; Hodges-Lehmann with percentile bootstrap; MDE 0.55), the grade, the definability rule (shift CI
  excludes 0 or |shift| > 0.10), defined-only, bounds, secondaries with the Holm family input and info, sensitivity
  without the related pairs, by-construction notes and the exploratory difference-in-differences block with its
  manipulation check and no p.
- **FR-005**: Every analysis read MUST be of a listed recorded file or listed step file of the same run with a
  matching sha256, refusing otherwise with the MG-909 reasons and a technical-failure record.
- **FR-006**: The E17 analysis command MUST report every registered constant through `describe` (SEEDS, MODES, HITS,
  PAIRS, ALPHA, VARIANT_DIR, VARIANT_SET_SHA256, MDE, MARGIN, DEFINABILITY_SHIFT, GLOBAL_OPTIONS, SNAPSHOT_PARAMS,
  ANALYZE_PARAMS, SECONDARIES, CATALOG, BY_CONSTRUCTION, NO_MG766_CHECK and the method notes); overrides only in the
  test mode that writes `overrides` into result.json and the run manifest, refused in registered mode and rejected by
  the registered result check, one planted case each.
- **FR-007**: Each pinned behaviour (User Story 3, scenarios 1-6) MUST have its own test against the new code with a
  planted violation where the pin is a refusal.
- **FR-008**: tests/r6/e17/test_e17.py MUST point at the oracle export of `mg_evidence equiv export --old-rev` with a
  load-path-only diff and keep its 58 assertions unchanged.
- **FR-009**: Equivalence MUST be mechanical (`mg_evidence equiv run|compare`) on development plans (at most 4 plans
  x 2 development seeds x both modes per dry run) and planted cases, plus class I intermediates of the R6-004 songs
  (seam rows and realised-note hashes only, no statistic); never registered mode, the holdout, its backup or the sealed
  briefs; estimates on development inputs are not written to a report or message beyond the comparator's per-field
  verdict; numbers differ only within reproduction-rules.md Track B tolerances where floating-point order differs.
- **FR-010**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e17.md: inputs and classes,
  per-field verdicts, failure records, constants census, the `overrides` field note, code-identity fields and proposed
  path-map rows.
- **FR-011**: Every field the E17 analysis reads from studio output MUST appear in a fixture captured from the real
  studio on a development input (condition 9); the key-presence test lists `cadence_voice_separation`, not the planted
  `voice_separation` alone (lesson C21).
- **FR-012**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST stay
  byte-unchanged; the variant folder and its manifest stay unchanged; `freeze --check` passes.
- **FR-013**: CTest MUST register `research.r7_equiv_e17` and keep `research.r6_e17` passing.

### Key Entities

- **Realisation record**: one plan, seed and mode (FR-003 fields).
- **Boundary row**: index, section_after, subtype, hit, defined, pitch jump, harmonic continuity, density steps.
- **Song table**: per song and mode the seed means of rate, undefined share and secondaries.
- **Exploratory block**: label, status, detail, set hash, difference-in-differences rows, manipulation check.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The E17 script is 50-120 lines with zero seam-analysis or statistics functions.
- **SC-002**: 100% of compared fields on D and P inputs identical (the `overrides` block excepted and listed); 0
  different; class I seam rows and hashes 100% identical.
- **SC-003**: 3 of 3 failure-path cases and 5 of 5 refusals plus the extra and reordered call cases give their records.
- **SC-004**: 6 of 6 pinned behaviours have passing tests; 100% of constants in describe with the old value; 2 of 2
  override cases refused.
- **SC-005**: `ctest -R "^(research\.r7_equiv_e17|research\.r6_e17)$"` passes; `freeze --check` passes.

## Assumptions

- MG-909, MG-907, MG-921 (seam-table core code), MG-902, MG-899 and the shared entry command (MG-930, MG-931 step mode)
  are on main or in this group before implementation.
- "31 dev passages" of the E17 row are development plans that are not registered inputs (tests/fixtures/mgl/genres and
  similar), placed on a planted root under the plan folder the entry reads; the repository's R6-004 folder is never a
  run input.
- The old script stays in git history as the oracle; shared Python modules are untouched.
- E17's `realise` stays an entry-specific step-list function until its equivalence report shows identical output
  (realise variant rule).
