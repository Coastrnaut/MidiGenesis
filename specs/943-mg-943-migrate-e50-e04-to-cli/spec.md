# Feature Specification: Migrate E50 diagnostic fix effectiveness and E04 detector calibration to the CLI with their equivalence proofs

**Feature Branch**: `feat/mg-942-944-migration-wave5` (group M5, MG-942..MG-944)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-943 (Round 7 group M5): Migrate E50 diagnostic fix effectiveness and E04 detector calibration to the CLI with their equivalence proofs. scripts/experiments/e50/analysis.py (261 lines) and scripts/experiments/e04/analysis.py (301 lines) become short step scripts (50-120 lines) over the shared M1 mg_evidence entry command (D1-D9) plus the M5 shared --root/--stage arguments of MG-942. E50: items seeded from the diagnostic registry examples into the 24 R6-004 songs, four information arms A-D through studio mgl repair --provider mock, primary C minus B code-level cluster_mean_t with sign-test fallback, cluster bootstrap interval, McNemar secondaries, raw.json for E39; its freeze sizing stays not_sized with searches=False and any oracle raise keeps the refusal record. E04: 672 planted cases through lab plant, lab detect and screen, negatives from three sources, motif-finder per-song recall cluster_mean_t vs 0.8, cluster bootstrap recall and AUC, Youden calibration on the E04 folds, related_by_construction pairs never negatives, refused plantings excluded from the primary. Statistics from the C++ stats port only. Equivalence on D, S, P only; reports equivalence/e50.md and e04.md; conditions 1-10, O10, 5.5, B1, B2; verdict CTests print OK only on ok or use FAIL_REGULAR_EXPRESSION with a planted failing verdict; no provider or paid call; never out/r6-holdout."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-943 (group M5); acceptance source:
docs/lab/paper/v2/equivalence-checklist.md section 1 conditions 1-10, section 5 row O10 and section 5.5, section 6.3
(T3: the E04 pinned behaviour) and the E50 and E04 rows; research plan-v3 review B1 and B2. Shared design: M1's D1-D9
(MG-930 research.md) and MG-942's R1 (`--root`, `--stage`) and R8 (analysis_error record), followed as written.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read E50 and E04 as short lists of steps (Priority: P1)

A researcher opens scripts/experiments/e50/analysis.py or scripts/experiments/e04/analysis.py and reads what the entry
does. E50: check the catalog, list the diagnostic codes, seed each code's items, validate them, run four repair turns
per item, then hand the recorded results to the E50 analysis command. E04: check the catalog, get the case and negative
plan, plant each case, run both detectors and the screen per case and per negative, then hand the recorded results to
the E04 analysis command. Neither script holds statistics, seeding text rules, selection rules or calibration.

**Why this priority**: the owner's amendment ("the python experiments are too complex to follow").

**Independent Test**: count each script's lines (50-120); source scan for statistics, regex, hashing and selection
code; dev dry run on a planted root produces the old run files.

**Acceptance Scenarios**:

1. **Given** each migrated script, **When** a reviewer reads it, **Then** it is 50-120 lines and every step is one
   studio call, one recording, one input-file preparation the next studio call needs, or one call of the entry's
   analysis command.
2. **Given** a development dry run on a planted root, **When** the runner runs each entry, **Then** the run folder
   holds the same files as the old script writes (E50: items/, items.json, per-code.json, raw.json, result.json; E04:
   cases/, cases.json, result.json) plus the recorded listing, steps.json and E04's plan.json (a new run file listed
   as a code-identity addition in the path map).

---

### User Story 2 - Prove old and new compute the same thing (Priority: P1)

Research checks at merge that each migrated entry computes exactly what the frozen Python computed, from the
equivalence reports docs/lab/engineering/rounds/round7/equivalence/e50.md and e04.md.

**Why this priority**: an unproven move is a logged deviation and M-4 gives "holds".

**Independent Test**: `mg_evidence equiv run` per entry against the pre-migration revision on the allowed inputs.

**Acceptance Scenarios**:

1. **Given** E50 on S inputs (the full code registry with items seeded into three dev songs placed as the SONGS
   folder of a planted root, never the 24 R6-004 songs, RESAMPLES lowered in test mode; plus a MAX_CODES 3 run for the
   too-few-codes path) and P inputs (recordings of the old test's simulated outcomes), **When** old
   and new run in a development dry run, **Then** result.json, raw.json, items.json, per-code.json, the item files and
   the recorded calls compare identical (code-identity fields excepted and listed).
2. **Given** E04 on D (dev songs placed on a planted root, never the R6-004 songs, bounded BRIEFS, USE_TRANSFORMS and LEVELS in test mode) and P
   (planted flags, missed transform type, crashes), **When** old and new run, **Then** result.json, cases.json and the
   recorded calls compare identical.
3. **Given** one planted technical failure, one not_estimable case and one not_run case per entry, **When** old and new
   run, **Then** the records are the same, with the same unit class (condition 5).

---

### User Story 3 - Constants, pinned behaviours and refusals (Priority: P2)

A reviewer sees every registered constant from describe, each pinned behaviour of both rows guarded by its own test,
and no silent default on studio output.

**Why this priority**: B1, B2 and conditions 9-10.

**Independent Test**: describe, override, planted missing-key and failing-verdict cases.

**Acceptance Scenarios**:

1. **Given** describe, **When** called, **Then** E50 lists ARMS (A code, B locator, C hint, D fix), MIN_CODES 25,
   MAX_CODES null, ALPHA 0.05, MDE 0.51, RESAMPLES 10000, SONGS, TAXONOMY, REPAIRER, COMMANDS and the four deviations;
   E04 lists RELATED_BY_CONSTRUCTION, RELATED_SOURCE, SONGS, SEEDS, GENRES, ALL_SONGS, TRANSFORMS, DETECTORS, BRIEFS,
   USE_TRANSFORMS, LEVELS [1, 2, 3, 4], MU 0.8, D_MDE 0.52, FOLD_SEED 20261203, RESAMPLES 10000 and
   RAW_TABLE_NOT_REPRESENTABLE, all with the old values.
2. **Given** E50 items, **When** the analysis runs, **Then** every item has the four arms A-D paired by item and the
   repairer pin (sha256 of src/mgl/repair_turn.cpp and include/midigenesis/mgl/repair_turn.h with CRLF read as LF) is
   recorded (E50 pinned behaviours: four arms paired by item; mechanical repairer).
3. **Given** E04 with a refused planting (`transform.no_source`), **When** the analysis runs, **Then** the case is
   excluded from the primary per-song recall and named in the exclusions (E04 pinned behaviour, primary half).
4. **Given** a planted guard or detector output missing a key the emitter always writes, **When** the analysis reads it,
   **Then** it exits 5 naming the key and file; an optional key keeps the old default.
5. **Given** each verdict CTest and its planted failing verdict, **When** the test runs, **Then** the failing verdict
   makes the test fail.

---

### Edge Cases

- E50 without release binaries: not_estimable "no binaries for configuration release".
- E50 catalog missing `mgl diagnostics`, `mgl validate` or `mgl repair`: not_estimable naming the first missing command,
  coverage listing each.
- E50 code whose explain has no plan example: not_seedable with the example kind; example not reproducing its own code:
  unreachable, and its song candidates are never validated; song candidate not reproducing it: dropped (counted).
- E50 fewer than 25 reachable codes, or fewer than 25 codes with paired B and C after exclusions: not_estimable with the
  old texts.
- E50 repair timeout or nonzero exit: that item and arm excluded with the old status text.
- E50 cluster_mean_t without a p (reason) or the method gate fallback active: sign test on code means, with the old
  fallback_reason.
- E50 contrary: estimate < 0 and interval upper < 0, negative_codes listed.
- E04 catalog missing `lab plant`, `lab detect` or `screen`: not_estimable naming them.
- E04 labels without a planted occurrence: excluded "no planted occurrence in the labels"; detect output whose matches
  and report.occurrences do not pair: excluded "adapter: matches and report.occurrences do not pair".
- E04 MG-286 sources absent: source c not_estimable with the reason; fewer than two songs with a motif recall:
  not_estimable; all per-song recalls equal: limit p with the old note.
- E04 related negatives (main-02/main-03, main-13/main-15) left out of the primary view and added back in the
  sensitivity view, and listed in related_flags when flagged.
- E50 freeze sizing: `size_entry(E50 units, searches=False)` stays not_sized as today; the migration does not change
  freeze or its sizing.
- Any statistic raising (for example the McNemar overflow: the oracle raises, the C++ port throws, `studio stats` exits
  1 with studio.stats.oracle_error): the runner record not_run "analysis_error: <type>", never a computed value.
- Recorded files unlisted, from another run, missing or with a different hash: refused with the MG-909 records.

## Clarifications

### Session 2026-12-07

- Q: The E04 pre-run row says refused plantings are excluded from the primary, listed by song, and counted as misses in
  a sensitivity view with denominator 672; the old script only excludes them. What does the migration do? → A: It ports
  the old behaviour exactly (excluded from the primary, named in the exclusions); the listing by song and the
  sensitivity denominator are not computed by the oracle, so adding them would make result.json differ. The gap is
  reported in equivalence/e04.md and to the lead as a pre-run-row compliance finding for its own id (a reserved
  freeze-critical MG-994..999 fix or a chore) before E04's run of record; the pinned test covers the excluded-from-primary
  half and names the missing half.
- Q: E50's next calls depend on each validate result (a code whose example is unreachable has no song candidates
  validated); where does that rule live? → A: In the E50 analysis command's `seed` stage, called once per code after the
  explain and example validate are recorded: it writes the code's candidate files (registry-example unescaping, body
  extraction, song + body text) and answers whether the code is reachable; the step list only loops and calls.
- Q: E04's case and negative lists come from the seed fixture, the genre list and the MG-286 corpus; where are they
  computed? → A: In the E04 analysis command's `plan` stage, from `--root` files and a recorded `studio corpus census`
  and `studio corpus read --kind cell` (MG-913), declared as new calls replacing corpus.py (D3); the step list iterates
  the plan. The one control check that stays in the step list is "labels.json has at least one occurrence" before the
  detect calls, because the next calls depend on it; the analysis re-reads the same file for the targets.
- Q: Which constants may a test override? → A: E50 MAX_CODES and RESAMPLES; E04 BRIEFS, USE_TRANSFORMS, LEVELS and
  RESAMPLES (the old "bounded development run, never of record" knobs). Only through `--test-overrides`, refused in
  registered mode.
- Q: Where do E04's AUC and E50/E04 bootstrap rows come from, given E04 bootstraps a statistic over (label, score)
  units? → A: From the stats port: the cluster bootstrap over indexed units (the same draw order as `_resample`) with the
  port's limits and effect row; E04's own mid-rank AUC function (oracle code, equal to auc_mann_whitney) is ported
  unchanged so the estimate and draws are byte-identical; the cluster counts are returned to the runner's MG-721 gate.
- Q: What tolerance applies where only floating-point order differs? → A: The reproduction-rules.md Track B tolerance per
  field via `mg_evidence equiv`; outcome, sign, p, Holm input, units counted and every not_estimable, not_run and
  technical_failure record exactly equal; any within-tolerance field is named in the report with its largest difference.
- Q: What are the P inputs, since both old tests drive a simulated studio? → A: Recordings of the old tests' simulated
  cases (E04: all found, one transform type missed, missing command, planted flag on main-02/main-03, crashes; E50: the
  simulated repair outcomes giving support, contrary, null and too-few-codes) written as MG-909 recordings under one test
  run id; the old side runs the exported analysis on the same simulated studio.
- Q: How do runner facts the old scripts read from ctx (release binaries present, fallback_active, the path shortening
  of items.json) reach the C++? → A: Through steps.json `context` (D2): `bin_release`, `fallback_active`, `dry_run`; the
  analysis applies the runner's `short` rule (path relative to the root, or the file name for an absolute path outside
  it) when writing items.json, so no absolute or home path is written.
- Q: Who writes E04's screen reference folder (ref.mgl copy and refs.json)? → A: The step list, as input preparation for
  the `screen` call, with the same bytes as today (`json.dumps` default separators, write_text); the file is a studio
  input, not an analysis output, and is written only for the cases the old script wrote it for.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e50/analysis.py and scripts/experiments/e04/analysis.py MUST each become a plain step
  list of 50-120 lines keeping analyze(ctx), with no statistics, regex, hashing, selection, calibration or result
  construction of their own; the only branch on studio output left in a step list is E04's "labels.json has an
  occurrence" check (Clarifications).
- **FR-002**: E50's analysis MUST move into `mg_evidence entry analyze --entry E50` (stages `seed` and `full`),
  reproducing build_items (registry order by code, MAX_CODES, example and song candidates, first error equal to the
  seeded code, items/<code>--<origin>.mgl, item sha256, fixed_sha256 when exactly one fix), the repairer pin, the mined
  taxonomy codes, items.json, the item-set sha256 and check line, attempts per item and arm, raw.json (unit = code,
  reference B, C minus B, permutation substitute level, aggregation skipped), the primary and secondary contrasts,
  McNemar rows, per-code.json, rates by arm, stage, new error and collateral proxy, and the outcome rules.
- **FR-003**: E50's four arms MUST stay `studio mgl repair --mgl F --provider mock --info code|locator|hint|fix`: the
  mechanical repairer on the in-process mock provider, 0 USD, never resent and never another provider.
- **FR-004**: E04's analysis MUST move into `mg_evidence entry analyze --entry E04` (stages `plan` and `full`),
  reproducing the case grid (song x transform x level, seeds from the frozen fixture), the negative targets (song
  ((s + t) mod 24) + 1, genre (7s + t) mod 5, MG-286 plan (7s + t) mod n), positive_result, the screen flag and score,
  cases.json, recall rows with the song-cluster bootstrap, recall by transform, false positives per source in primary
  and sensitivity views, AUC rows, Youden calibration on the E04 folds, the primary test (limit p) and the outcome.
- **FR-005**: E04 MUST never treat a related_by_construction pair as an unrelated negative; refused plantings MUST be
  excluded from the primary recall and named in the exclusions.
- **FR-006**: Every R6-127 method the entries use MUST come from the C++ stats port in process (D4) and MUST have passed
  its stats feature on the MG-721 fixtures before this migration (condition 7); the only numeric routine written in the
  entries is E04's mid-rank AUC, ported unchanged from the oracle.
- **FR-007**: Every studio call MUST go through the MG-909 recording step with the old argv, order and count per unit
  (plus the declared E04 corpus calls; the seed, reachable and plan stages are analysis calls, logged by the runner as
  such and not counted as studio calls); the analysis MUST read only listed recorded files of the same run whose sha256
  matches; studio-written output files the analysis reads (E04 labels.json, E50 item files) MUST lie inside the run
  folder and their sha256 MUST be reported in the analysis envelope.
- **FR-008**: Every key read from studio output MUST be classed required or optional from its emitter with a src
  file:line citation; a missing required key gives exit 5 naming key and file and a technical-failure record (in a run
  of record a fix-and-rerun, never an exclusion); optional keys keep the old default exactly (condition 10).
- **FR-009**: Every key read MUST appear in at least one fixture captured from the real studio on a D input, with a
  key-presence test (condition 9).
- **FR-010**: Where the old analysis raised (including the McNemar overflow), the runner record MUST be the old one
  (not_run, "analysis_error: <type>") with the same unit class (condition 5); E50's freeze sizing MUST stay not_sized
  with searches=False.
- **FR-011**: Each entry MUST report its registered constants through `describe`; overrides only in test mode (listed in
  Clarifications), written to result and manifest, refused in registered mode, rejected by the result check (B1);
  E04's RAW_TABLE_NOT_REPRESENTABLE MUST come from describe as the runner reads it today.
- **FR-012**: tests/r6/e50/test_e50.py and tests/r6/e04/test_e04.py MUST point at the `--old-rev` export with a
  load-path-only diff (B2).
- **FR-013**: Equivalence MUST be mechanical and use only the classes the rows allow (E50: S, with P for the planted
  simulated outcomes as failure-path and outcome-branch cases; E04: D, P); never
  registered entries on registered inputs, never out/r6-holdout, its backup or the sealed briefs; any find or grep under
  out/ or the repository root prunes out/r6-holdout first; S-input estimates never written into a report.
- **FR-014**: The feature MUST deliver equivalence/e50.md and e04.md (inputs and classes, per-field verdicts, constants
  census, old-silent-default census, failure-path records, path-map proposals, the E04 pre-run-row gap); an unproven
  field or condition is a deviation and the group is returned before merge (condition 8).
- **FR-015**: CTest MUST register new-code tests for each pinned behaviour of both rows and the E04 T3 behaviour; every
  CTest running an mg_evidence verdict prints OK only on an ok outcome or uses FAIL_REGULAR_EXPRESSION, with a planted
  failing-verdict case; tests finish within the old timeouts (E50 1800 s, E04 600 s).
- **FR-016**: Frozen text (entries, claim-table rules, registry, decision-rules.md, pre-run rows) MUST stay
  byte-unchanged with `freeze --check` OK; no provider or paid call; mg_core Qt-free; no attribution lines and no user
  home paths in committed files.

### Key Entities

- **E50 item**: id, code, stage, origin, file, sha256, fixes, fixed_sha256, mined.
- **E50 attempt**: item, arm, success (errors_after 0), outcome, worse, same_as_fix.
- **E04 case**: id, song, transform, level, seed, targets, motif, development, screen results.
- **E04 negative**: id, source (a, b, c), motif_song, transform, against, related, detector results.
- **Plan / seed stage outputs**: the per-code candidate list and reachability (E50), the case and negative plan (E04).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both scripts are 50-120 lines with zero statistics, regex, hashing or selection code.
- **SC-002**: 100% of compared fields identical or within the Track B tolerance where only floating-point order
  differs; 0 different.
- **SC-003**: 3 of 3 failure-path cases per entry give the same records old and new, same unit class.
- **SC-004**: 100% of registered constants in describe with old values; 2 of 2 planted override cases refuse.
- **SC-005**: Each pinned behaviour has its own passing test; each verdict test fails on its planted failing verdict.
- **SC-006**: 100% of keys read appear in a real capture and are classed with a citation; each planted missing required
  key exits 5 naming key and file.

## Assumptions

- M1's entry framework and MG-942's shared R1/R8 additions reach the branch before implementation; MG-913 (`studio
  corpus census|read`) is on main for E04's plan stage, else E04 waits on it with a divergence note.
- G7a/G7b stats (MG-899..905) validated on the MG-721 fixtures; G1 (MG-906..909), G6, G4 on main.
- The raw-table writer is the one shared port (MG-942 T005).
- Specification work is doc-only; the implementing build slot runs builds and ctest.
