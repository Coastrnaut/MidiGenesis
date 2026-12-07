# Feature Specification: Migrate E51, E48 and E49 to the CLI with equivalence proofs (MG-940)

**Feature Branch**: `feat/mg-940-941-migration-wave4` (Round 7 group M4; spec folder `940-mg-940-migrate-e51-e48-e49-to-cli`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-940: migrate E51 theory-checker precision and recall, E48 critique checker validity and
E49 MGL grammar-fuzz census to the CLI with their equivalence proofs (round7-plan.md MG-940; research
equivalence-checklist.md rows E51, E48, E49, section 1 conditions 1-10, section 5.5, row O10; shared M1 design D1-D9 in
specs/930-mg-930-migrate-e02-to-cli/research.md)."

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision (no question asked).

- Q: Which revision is the oracle for the old side of the comparison? → A: the merge-base of the group branch before
  the first script rewrite commit, exported with `mg_evidence equiv export --old-rev`; each report names its sha.
- Q: How does the E51 analysis get the reference findings and the detector keys, given that the reference stays Python
  and the analysis reads only listed files? → A: the step list runs the unchanged Python reference per passage and per
  song note list and writes its findings as run files listed in steps.json with their sha256 (the analysis refuses a
  missing or mismatched one with the recorded-input reasons); the exhaustive detector and match key run inside the
  analysis from the fixture generator's ported code (MG-924), which never uses the product checker
  (`governance.r7_generator_independence`), and a pinned test shows its keys equal validity.py's on the dev split.
- Q: How do the old and new sides run bounded dry runs when the old scripts have no override mechanism? → A: the same
  overrides on both sides (E51 SPLIT dev, LIMIT, SONGS, SONG_SEEDS, RESAMPLES; E48 LIMIT; E49 TARGET and
  MAX_CASES_PER_CALL): new side `--test-overrides`, old side a test-only shim setting the module constants before
  `analyze(ctx)`; the old scripts stay unedited.
- Q: Which concrete inputs stand in for the registered songs, set and seed documents in each class? → A: E51 the
  committed dev split (D) and, for the song stratum, development MGL songs (tests/fixtures/mgl/genres) placed under the
  `main-NN` names on a planted root; E48 a statement set written by `studio validity critique-set write` from a seed on
  no registered list (S), placed with its manifest and facts at the frozen set's path on a planted root, and no
  recorded corpus (the stored arm's not-run path) plus a planted stored-items case; E49 development MGL documents under
  the seed-document names with a small development subset under the Round 5 path, at a reduced target (S). The 24
  R6-004 songs, the frozen R6-211 set and the stored corpus are never inputs to an old or new run here.
- Q: What is the not_run failure-path case? → A: the runner's not_run record for the entry selected on a planted root
  with a missing predecessor, compared old and new.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - E51 theory-checker precision and recall as a step list (Priority: P1)

The research lead runs E51 through the repository runner. Today scripts/experiments/e51/analysis.py (289 lines)
regenerates the labelled split in Python, scores the product checker against construction labels, computes Wilson
intervals, the two controls, Cohen's kappa with a passage-cluster bootstrap and the disagreement categories. After the
migration the script is a step list: it obtains the split from `studio theory fixtures generate` (the committed dev
files for the dev split), makes the same `theory check` calls per passage (voice rules from the note list, `cad.type`
from the MGL file) and the same `theory export-notes` plus `theory check` calls per song and seed, records every result,
runs the independent Python reference (which stays in Python) and records its findings, and the E51 analysis command of
`mg_evidence entry` computes every table and the outcome exactly as before.

**Why this priority**: E51 is the validity bar for the theory checker that other entries rely on.

**Independent Test**: on the dev split (class D) with test-mode overrides of the split, passage limit, songs and seeds,
old and new give identical result.json, per-rule.json and disagreements.json; the song stratum runs on development
songs placed under the R6-004 file names on a planted root.

**Acceptance Scenarios**:

1. **Given** the dev split on a planted root and the slot's binaries, **When** old and new run in dry mode, **Then**
   result.json, per-rule.json and disagreements.json are byte-identical.
2. **Given** the dev split, **When** E51 runs, **Then** the two known development-label defects (the
   `hn.seventh_held_chord_tone-chorale-k00maj-0180` and `-k01min-0183` passages, MG-877 FR-018, limitation L14) appear
   in old and new output with the same rows and categories, and the equivalence report lists them.
3. **Given** a planted fixture group whose hash differs from the frozen manifest, **When** E51 runs, **Then** both give
   the same not_estimable `fixture_mismatch` record; **Given** a catalog without `theory check` or `theory
   export-notes`, **Then** both give the same not_estimable `no_theory_commands` record.
4. **Given** a pass bar planted at 0 in test mode, **When** E51 runs, **Then** both give the same not_estimable record
   naming the controls inside the passing range.

### User Story 2 - E48 critique checker validity as a step list (Priority: P1)

E48 keeps stage 1 (one `critique check --critique FILE --facts FACTS --facts-song SONG` call per statement of the frozen
R6-211 set), stage 2 when stage 1 passes (the stored items through the existing recorded-corpus loader, the faithful and
planted mock commentary, the deterministic critic's findings stated as text through `critique run` then `critique
check`) and the consistency secondary (`critique consistency` over five seeds per song). The step list keeps the text
assembly of each checked file as the old script did; the E48 analysis command builds statement-verdicts.json, the
recall and false-flag census, the stage 2 counts, the consistency totals and the outcome.

**Why this priority**: E48 decides whether critique statements can be trusted as weights.

**Independent Test**: on a synthetic statement set (class S) generated by `studio validity critique-set write` from a
non-registered seed, placed at the frozen set's path on a planted root with its manifest and facts, with reduced
statement and song counts in test mode, old and new give identical statement-verdicts.json and result.json.

**Acceptance Scenarios**:

1. **Given** the synthetic set on a planted root, **When** old and new run, **Then** both files are byte-identical.
2. **Given** a statement whose label the splitter cannot check, **When** stage 1 runs, **Then** both count it in the
   not-checkable share with the same parts and labels.
3. **Given** a set file whose sha256 differs from its manifest, **When** E48 runs, **Then** both give the same
   not_estimable `hash_mismatch` record; **Given** a catalog without `critique check` or `critique consistency`,
   **Then** both give the same `no_commands` record.
4. **Given** a stage 1 that fails its bars, **When** E48 runs, **Then** both give contrary with the same reason and stage
   2 not described; **Given** no recorded corpus in the tree, **Then** both record the stored arm as not run with the
   same reason text.

### User Story 3 - E49 MGL grammar-fuzz census as a step list (Priority: P1)

E49 keeps its adaptive loop in the step list: each arm (grammar, uniform) calls `mgl fuzz` with successive seeds until
the replies' cases add up to the target or a call fails; the byte arm spreads the target over the seed documents; `mgl
roundtrip` runs on every seed document. The E49 analysis command builds calls.json, counterexamples.json, the arm
summaries, the predicate counts, the roundtrip rates, the bounded-failure rate with its rule-of-three bound and the
outcome.

**Why this priority**: E49 is the robustness census of the MGL grammar the whole tool chain depends on.

**Independent Test**: on development MGL documents placed under the seed-document names on a planted root, with a
reduced target (class S, reduced n) in test mode, old and new give identical calls.json, counterexamples.json and
result.json.

**Acceptance Scenarios**:

1. **Given** development seed documents and a reduced target, **When** old and new run, **Then** the three files are
   byte-identical and the calls are the same in argv, order and count.
2. **Given** a planted finding of each kind (exception, timeout, unbounded, unsanitized, disagreement, roundtrip,
   expectation, stability) and one unknown kind, **When** E49 runs, **Then** both classify them identically (the unknown
   kind as unclassified) and give the same predicate counts and outcome.
3. **Given** no release binaries, a catalog without `mgl fuzz` or `mgl roundtrip`, no seed documents, or an excluded
   call, **When** E49 runs, **Then** both give the same not_estimable record and reason text.

### User Story 4 - Evidence the research lead checks at merge (Priority: P2)

Per entry: the equivalence report (inputs, classes, per-field verdicts), the failure-path cases, the constants census,
the required-versus-optional key census, the pinned-behaviour tests, the proposed path-map rows and `freeze --check`.

**Why this priority**: a group with any different field or an input outside the allowed classes is returned before
merge.

**Independent Test**: read equivalence/e51.md, e48.md and e49.md and run the six named CTests.

**Acceptance Scenarios**:

1. **Given** the merged branch, **When** `research.r7_equiv_e51`, `research.r7_equiv_e48`, `research.r7_equiv_e49`,
   `research.r6_e51`, `research.r6_e48` and `research.r6_e49` run, **Then** they pass and `freeze --check` prints OK.
2. **Given** a result with an `overrides` block, **When** it is checked as registered, **Then** it is rejected; a
   registered-mode run asking for the override test mode is refused.
3. **Given** an equivalence verdict planted as failing, **When** the equivalence CTest runs, **Then** the test fails
   (a failed verdict never passes silently).

### Edge Cases

- A recorded file unlisted, from another run id, missing or with a different sha256, or no listing: the analysis
  refuses with the MG-909 reason and a technical-failure record.
- An extra, missing, reordered or changed studio call against the expected call plan: reported by the call-log check.
- A studio call that times out or crashes (no envelope): the unit is excluded and listed exactly as the old script did
  (E51 `timeout` or `crash exit N`; E48 `timeout`, `crash exit N`, `refused <code>` and for consistency `timeout` or
  `consistency exit N`; E49 `excluded:timeout`, `excluded:exit N` or `refused:exit N`).
- E51: a `theory check` family that is absent or carries an `error`, or a cadence reading whose findings are absent or
  whose whole-passage not-applicable entries come with no findings, is a refusal of that family (`voice_refused`,
  `cadence_refused`), never a crash; a label without an MGL file gives `no_mgl`; an undefined interval or kappa is
  written as null.
- E48: a stored corpus missing from the tree leaves the stored arm not run with the loader's reason text; a fact whose
  text matches no alias is left out and listed; a song where `critique run` refuses is listed in `songs_refused`.
- E49: an `mgl roundtrip` exit 4 marks the document not loadable (not excluded); a fuzz reply with zero cases ends the
  arm's loop; a mode that does not emit a count key leaves it out of the arm summary.
- A recorded studio result that lacks a required key: technical failure (exit 5) naming the key and the recorded file
  (no default, no dropped row); an optional key (per the emitter citation) keeps the old default; an empty value the
  product emitted (empty list, null, empty string) is kept as is.
- Where an old entry raised (for example a malformed label file in E51 or a malformed statements line in E48), the new
  technical-failure record matches the class of unit the old raise produced (condition 5): a crash never becomes an
  excluded unit and an excluded unit never becomes a crash.
- No registered entry runs on registered inputs in this feature; the holdout, its backup and the sealed briefs are
  never read; any search under out/ or the repository root prunes out/r6-holdout first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e51, e48 and e49 analysis.py MUST each become a plain step list of 50-120 lines that
  keeps the runner interface (`analyze(ctx)`) and contains no scoring, statistics, census, classification or tally
  code; a source check fails on a planted statistics or tally function in any of them. Writing the text of a file that
  is an argument of a studio call (E48 `stored_facts`, `item_text`, the mock and critic sentences) stays allowed by
  name (research W5).
- **FR-002**: E51 MUST keep the old studio calls with the same argv, order and count per unit: the catalog check, per
  passage the voice `theory check --notes FILE --rules LIST --json` and the `theory check --input MGL --rules cad.type
  --json` calls, and per song and seed `theory export-notes --input SONG --seed S --out FILE --json` followed by the
  voice `theory check`; the test split MUST come from one declared `theory fixtures generate --split test --out DIR`
  call whose group hashes are compared with the frozen manifest, and the dev split from the committed dev files as
  today.
- **FR-003**: The E51 independent reference MUST stay in Python and unchanged: the step list runs it on each passage and
  song note list (version 1) and records its findings as listed run files; the exhaustive detector and the match key
  MUST give the same keys as the fixture generator's (validity.py `detect`, `match_key`).
- **FR-004**: The E51 analysis command MUST compute every record as the old script: per-rule product tallies (true and
  false positives, misses, precision, recall, Wilson 95% intervals, F1, hard negatives and their false alarms), the
  verdict per rule (`holds`, `fails`, `undetermined`, `unscored`) against the 0.90 bar, the permissive and strict
  controls, the reference tallies, per-rule Cohen's kappa (the entry's local formula, 1.0 when chance agreement is 1)
  with its passage-cluster percentile bootstrap (10,000 resamples, seed 20261203, level 0.95, effect `cohen_kappa`), the
  three-way agreement, the cadence subtypes, the disagreement rows and categories on the labelled split and the songs,
  the coverage, per-rule.json, disagreements.json and the outcome (not_estimable on missing commands, a fixture
  mismatch, a control inside the passing range or an unscored rule; contrary on a failing rule; null on an undetermined
  rule; support otherwise) with the old reason texts.
- **FR-005**: E48 MUST keep the old calls with the same argv, order and count: the catalog check, one `critique check`
  per stage 1 statement, and when stage 1 passes the stored-item, faithful and planted mock and critic `critique check`
  calls and the `critique run` calls, then the `critique consistency --input SONG --seeds LIST --json` call per song;
  the checked text files MUST be byte-identical to the old ones.
- **FR-006**: The E48 analysis command MUST compute every record as the old script: the set verification, the stage 1
  verdicts (flagged, not checkable, parts) and the recall, false-flag and not-checkable proportions, the pass rule
  (recall >= 0.9 and false-flag rate <= 0.02), statement-verdicts.json, the stage 2 arm counts (stored with models,
  facts left out and splitter recall; mock faithful and planted labelled mock; critic with refused songs), the
  consistency totals and repeat identity, the coverage and the outcome (not_estimable on missing commands, a set
  mismatch or an empty primary denominator; support when stage 1 passes; contrary otherwise) with the old reason texts.
- **FR-007**: E48's stored arm MUST keep the existing recorded-corpus loader (corpus.py and the stored-subset helper,
  unchanged) in the step list, which writes the loaded items or the loader's reason text into the steps file for the
  analysis.
- **FR-008**: E49 MUST keep its adaptive loop in the step list with the old argv, order and count: successive seeds
  from 20261203 per grammar and uniform arm until the cases reach the target or a call fails or returns no case (at
  most 2,000 calls, at most 5,000 cases per call, timeout 3,600 s), the byte arm's target split over the seed documents
  in order, then `mgl roundtrip --mgl DOC` (timeout 600 s) per seed document.
- **FR-009**: The E49 analysis command MUST compute every record as the old script: the finding classes (unknown kinds
  as unclassified), calls.json, counterexamples.json, the arm summaries (calls, cases, the count keys a mode emits,
  coverage minimum and maximum, findings by kind, distinct findings), the roundtrip held and failed counts and rates,
  the predicate counts, the expected-code match, the stability count, the unmeasured list, the bounded-failure rate of
  arms 1-3 with the rule-of-three upper bound when no case failed, the coverage and the outcome (not_estimable on no
  binaries, a missing command, no seed documents or an incomplete census; contrary on any predicate count; support
  otherwise) with the old reason texts.
- **FR-010**: Every studio call MUST go through the runner's recording step (MG-909), listed with run id, path, sha256,
  argv and exit code; new calls (E51's fixture generation) are declared in the entry's expected call plan; the call-log
  check reports an extra, missing, reordered or changed call.
- **FR-011**: Each analysis command MUST read only recorded files listed in the same run's listing whose sha256
  matches, refusing otherwise with `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`,
  `recorded.missing` or `recorded.hash_mismatch` and a technical-failure record.
- **FR-012**: Each entry's registered constants MUST have one source reported by `describe` (E51: RULES, VOICE_RULES,
  SPLIT, PASS, SONGS, SONG_DIR, SONG_SEEDS, RESAMPLES, BOOT_SEED, LIMIT; E48: SET_DIR, STORED_DIR, FACT_MAP, SONG_DIR,
  SONGS, SEEDS, RECALL_BAR, FALSE_FLAG_BAR, MOCK_FACTS, MOCK_SHIFT, LIMIT, FLAGGED; E49: TARGET, SEED0,
  MAX_CASES_PER_CALL, MAX_CALLS, TIMEOUT, SONGS, ROUND5, CLASS, FAILING, PREDICATE, UNMEASURED, DEVIATIONS); step lists
  and new tests read constants only from it.
- **FR-013**: Overrides MUST exist only in a test mode that writes an `overrides` block into the result and the run
  manifest; the runner refuses the mode in registered mode and the registered result check rejects a result carrying
  `overrides`, with one planted case each per entry.
- **FR-014**: tests/r6/e51, e48 and e49 test files MUST be pointed at the pre-migration analysis exported by
  `mg_evidence equiv export --old-rev` with a diff that changes only the load path; new tests MUST cover each pinned
  behaviour (E51: the two known development-label defects listed; E48: the statement splitter and its labels; E49: the
  mutant classes and their mapping to failure classes) and each assertion of the old test that concerns moved logic.
- **FR-015**: The equivalence comparison MUST be mechanical (`mg_evidence equiv`), with the same overrides on both
  sides (new `--test-overrides`, old a test-only shim setting the module constants, old scripts unedited), the
  merge-base oracle and the runner's missing-predecessor not_run case, only on the classes the rows allow: E51 D (the
  dev split; development songs under planted names for the song stratum), E48 S (a synthetic statement set from a
  non-registered seed), E49 S (development documents under planted names, reduced target), plus P planted cases on
  those inputs; never registered mode, the holdout, its backup or the sealed briefs, and estimates on S inputs are never
  written into a summary, message or report.
- **FR-016**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e51.md, e48.md and e49.md: inputs
  and classes, per-field verdicts, failure-path records (technical failure, not_estimable, not_run), constants census,
  required-versus-optional key census, code-identity fields that may differ and proposed path-map rows.
- **FR-017**: Every field the analyses read from studio output MUST appear in at least one fixture captured from the
  real studio on a D or S input; a key-presence test fails if an analysis reads a key no real capture contains.
- **FR-018**: Every key the analyses and step lists read from studio output MUST be classed from the product's emitter
  (equivalence condition 10), never by judgement. Required (the emitter writes it on every path): a missing one is a
  technical-failure record with exit 5 naming the key and the recorded file, no default and no dropped row; in a run of
  record it stops the run for a fix and rerun and is never an exclusion. Optional (the emitter can omit it): the
  contract lists it with the src file:line of the omitting path and the condition, and the new code keeps the old
  script's default value for it exactly. Each equivalence report lists every old silent default as required (a
  declared, rule-driven difference seen only on planted missing-key inputs) or optional (default kept, with the emitter
  citation); the per-field comparison runs on real-shaped inputs that carry every required key. Each entry gets one
  planted missing-key case on a required key.
- **FR-019**: Where an old entry raised, the new technical-failure record MUST match the unit class the old raise
  produced (condition 5); one planted case per entry shows it.
- **FR-020**: Any CTest that runs an `mg_evidence` verdict MUST print its OK line only on an ok outcome or check the
  verdict with a failure pattern, so a failed verdict cannot pass silently; each equivalence CTest has a planted
  failing-verdict case that makes it fail.
- **FR-021**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST stay
  byte-unchanged and `freeze --check` MUST pass.
- **FR-022**: CTest MUST register `research.r7_equiv_e51`, `research.r7_equiv_e48` and `research.r7_equiv_e49` and keep
  `research.r6_e51`, `research.r6_e48` and `research.r6_e49` passing, plus the guard tests
  `research.r7_equiv_e51_failing_verdict`, `research.r7_equiv_e48_failing_verdict` and
  `research.r7_equiv_e49_failing_verdict`, each passing only because its planted failing verdict fails the wrapped
  check (FR-020).
- **FR-023**: The feature MUST make no provider or paid call (E48's mock arms are labelled mock and never a model
  result) and MUST keep the Qt-free core rule.

### Key Entities

- **Passage row** (E51): passage id, scored rules, status, product, reference, detector and expected keys per rule.
- **Disagreement row** (E51): unit, rule, key, product, reference and detector flags, category.
- **Statement verdict** (E48): id, song, class, label, parts, flagged, not checkable.
- **Arm count** (E48): label counts, statements, items, rate, not-checkable share, per-item rows.
- **Fuzz call row** (E49): arm, seed, document and the reply's counts; **finding row**: arm, mode, seed, document,
  index, stage, kind, class.
- **Recorded input**, **steps file**, **constants description**, **equivalence report** as in the shared design.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The three scripts are 50-120 lines each with zero scoring, statistics, census or classification
  functions.
- **SC-002**: 100% of compared fields on the allowed inputs are identical or within the Track B tolerance where only
  floating-point order differs; 0 fields different.
- **SC-003**: Per entry 3 of 3 failure-path cases match old and new; 5 of 5 recorded-input refusals and the extra and
  reordered call cases give their record; 1 of 1 planted missing-key case fails with a diagnostic naming the key and the
  file; 1 of 1 planted raise case keeps its unit class.
- **SC-004**: 100% of registered constants of each entry appear in `describe` with the old value; 2 of 2 planted
  override cases per entry are refused.
- **SC-005**: Each pinned behaviour has its own passing test; the six named tests pass, each equivalence test fails on
  its planted failing verdict, and `freeze --check` passes.

## Assumptions

- MG-907 (equivalence tool) and MG-909 (recording step) are on main; MG-924..926 (`studio theory fixtures`), MG-927
  (`studio validity critique-set`), MG-900/901/902 (statistics: Wilson, proportions, rule of three, cluster bootstrap,
  Cohen's kappa) are on main. Implementation waits for M1's shared entry files (tools/evidence/entries/).
- The shared M1 design D1-D9 applies (specs/930-mg-930-migrate-e02-to-cli/research.md).
- The theory reference (theory_reference), the recorded-corpus loader and the stored-subset helper stay Python and
  unchanged; they are not migrated by this feature.
- docs/lab/round6/experiments-path-map.md is research-owned; rows are proposed in the equivalence reports.
