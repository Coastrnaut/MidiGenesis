# Feature Specification: Migrate E63 parser-only route on held-out phrasings and E57 LLM plan vs parser-only route to the CLI with their equivalence proofs

**Feature Branch**: `feat/mg-935-937-migration-wave2` (group M2, MG-935..MG-937)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-936: Migrate E63 parser-only route on held-out phrasings and E57 LLM plan vs parser-only route to the CLI with their equivalence proofs. E63 verdicts from the lab attributes rule, the two-set bootstrap through the stats module; tests use the synthetic stand-in, never the sealed units. E57 realised key vs sidecar from the lab attributes rule; grammar named per arm and parse vs realisation misses kept apart. Shared M1 migration design D1-D9."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-936; acceptance source:
docs/lab/paper/v2/equivalence-checklist.md section 1 conditions 1-9, row O10, section 5.5, the E63 and E57 rows and
section 6.3 (T3: E63 pinned behaviour, 29 assertions of tests/r6/e63/test_e63.py); research plan-v3 review B1 and B2.
Shared design: specs/930-mg-930-migrate-e02-to-cli/research.md D1-D9 and the MG-935 in-process decision.

## Clarifications

### Session 2026-12-07

- Q: Does the step list spawn `studio lab attributes` per realisation, or does the analysis apply the same rule in
  process to the recorded adherence documents? → A: In process (reversible lead decision, as MG-935): the analysis calls
  the MG-923 core rule (the code behind `studio lab attributes --mode e57|e63`) on the recorded `adherence` documents,
  so the old calls stay exactly as they are (row O10) and one realisation can be judged against its own, a deranged and
  every prompt's attributes; a test proves the in-process verdicts equal `studio lab attributes` on the same files.
- Q: The realised songs and plans live in a temporary folder whose path appears in argv; how is argv compared? → A: The
  step list keeps the old temporary-folder layout and file names (`NNN-SEED.mid`, `check-NNN.mid`, `neutral.mgl`, E57's
  `NNNNN.mid`, `ARM-PROMPT-SEED.mid`, `random-SEED-NNNN.mgl`) and the call-log comparison uses the MG-909 shortened argv,
  so the temporary root is not part of the comparison.
- Q: May the steps file carry the sealed brief text E63 passes to `lab arm`? → A: No. steps.json, prompts.json,
  derangement.json and result.json name sealed briefs by id only; the text appears only where the old run already put it
  (the `lab arm` argv in the attempts log and listing), so no new file holds sealed text.
- Q: Which inputs does the slot use for E57, whose row allows only I? → A: S and P only: the old test's synthetic
  recorded cells and plans (fixture providers, never real model output) and planted variants; no run on the recorded
  LLM cells in the slot. A class I comparison of realisation intermediates on the recorded cells is proposed to research
  (reversible lead decision; it needs MG-907's class I rules and research's go-ahead).
- Q: How is the old E63 `realise` helper's dependence on E57's script handled for the equivalence oracle? → A: The
  oracle export includes both old scripts (scripts/experiments/e63 and e57 at the oracle commit), so the old E63 keeps
  loading the old E57 helpers; the new E63 uses only the shared C++ rule and derangement.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read and run E63 as a short list of steps (Priority: P1)

A reviewer reads scripts/experiments/e63/analysis.py top to bottom and sees the experiment: check the committed
held-out prompts' hash, find the sealed briefs (verified holdout or the caller's folder; tests use a synthetic stand-in),
and stop with not_estimable before any studio call when they cannot be used; then for every prompt that states an
attribute in its text, for each of the three seeds, realise it with the parser-only stand-in and read its realised key,
tempo and metre with one adherence call; run the E57 equality check at seed 2026 on the tuning prompts; and ask the E63
analysis command for the result. No attribute judging, derangement, bootstrap, Wilcoxon, Holm or outcome rule is left
in the script, and it no longer loads E57's script.

**Why this priority**: readable experiment Python (owner amendment); E63's 387 lines are mostly scoring and statistics.

**Independent Test**: line count 50-120; a source scan finds no statistics or verdict rule and no import of E57's file;
a run on a planted root with a synthetic stand-in holdout writes the same files as the old script.

**Acceptance Scenarios**:

1. **Given** the migrated script, **When** a reviewer reads it, **Then** it is 50-120 lines and each step is one studio
   call, one recording, or one call of the E63 analysis command.
2. **Given** a planted root with dev prompts and a synthetic stand-in holdout, **When** E63 runs, **Then** prompts.json,
   derangement.json and result.json equal the old script's, and sealed briefs appear by id only (their text never leaves
   the holdout).
3. **Given** no verified holdout, or a committed held-out prompt file whose hash differs, **When** E63 runs, **Then**
   the result is not_estimable with the old reason and no studio call is made (the sealed briefs are never read).

---

### User Story 2 - Read and run E57 as a short list of steps (Priority: P1)

A reviewer reads scripts/experiments/e57/analysis.py and sees: stop with not_estimable before any studio call when the
recorded sources are absent; load the recorded LLM cells; realise each bindable cell's plan at its seed and read it with
one adherence call; run the six parser-only and engine stand-ins at every (prompt, seed) with an LLM cell, each followed
by one adherence call; draw the random-plan candidates from the E57 analysis command and try them in order (compile,
realise, read) until 30 are kept or 300 attempts are used; and ask the E57 analysis command for the result.

**Why this priority**: E57 shares the scoring rule with E63; both move together.

**Independent Test**: line count 50-120; source scan; a run on synthetic recorded cells writes the same files.

**Acceptance Scenarios**:

1. **Given** the migrated script, **When** a reviewer reads it, **Then** it is 50-120 lines with no judging, comparison,
   Wilson interval, derangement or random-plan generation code.
2. **Given** synthetic recorded cells (the old test's fixture corpus) on a planted root, **When** E57 runs, **Then**
   realisations.json, comparisons.json, controls.json, x8.json and result.json equal the old script's.
3. **Given** absent recorded sources, **When** E57 runs, **Then** not_estimable with the old reason and no studio call.

---

### User Story 3 - Prove old and new compute the same thing, and keep constants and pinned behaviours safe (Priority: P1)

Research checks every field old vs new on allowed inputs only, the constants census for both entries, the failure
paths, and the pinned behaviours of both rows.

**Why this priority**: an unproven move is a deviation; B1 and the rows' pinned behaviours.

**Independent Test**: mechanical comparator reports per entry; describe census; pinned and refusal tests.

**Acceptance Scenarios**:

1. **Given** E63 on D inputs (the tuning prompts P001-P030 and their attribute rows, dev seeds) and P cases (contrary,
   null, round1 grammar, crash, refusal, missing holdout, recorded E57 result equal and dry), **When** old and new run,
   **Then** every field is identical.
2. **Given** E57 on S inputs (synthetic recorded cells and plans) and P cases (P-hint key change, crash, absent
   sources, plan sha256 mismatch), **When** old and new run, **Then** every field is identical.
3. **Given** one planted technical failure, one not_estimable case and one not_run case per entry, **Then** the records
   match old and new.
4. **Given** describe for each entry, **Then** every registered constant appears with the old value; overrides are
   refused in registered mode.
5. **Given** the E57 outputs, **Then** the primary is at seed 2026 and seed 7 appears only as a description; the grammar
   each stand-in ran is named per arm; parse misses (parsed key) and realisation misses (key_miss) stay apart.

---

### Edge Cases

- E63: a `lab arm` crash or timeout excludes that (prompt, seed) with "timeout" or "crash exit N"; a non-zero exit with
  an envelope is a refusal scored as every stated attribute missed (intention to treat); an adherence crash excludes,
  an adherence refusal scores as missed.
- E63: a prompt with no text-stated attribute is `no_text_attribute` and is not realised; a prompt with no seed value is
  `no_seed`.
- E63: fewer than 2 held-out or tuning prompts with a value: not_estimable with both counts; a Round 1 grammar run:
  not_estimable `round1_grammar`.
- E63: E57 has no recorded result of record (absent, dry, or no seed-2026 P-text count) or the check is switched off:
  the e57 check is not_estimable and never enters the primary.
- E57: a cell with `mgl_sha256_mismatch` is excluded and listed; a non-bindable cell with a non-ok status is `failed`;
  any crash or timeout gives not_estimable "incomplete census"; no accepted claude-direct-mgl plan at seed 2026 gives
  not_estimable.
- E57: random plans that fail to compile, realise or read are skipped and counted as attempts.
- Either entry: a recorded file or steps file that is unlisted, from another run, missing or with another sha256 is
  refused with the MG-909 reason and a technical-failure record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e63/analysis.py and scripts/experiments/e57/analysis.py MUST each become a plain step
  list of 50-120 lines keeping their `analyze` signatures (`analyze(ctx, holdout=None)` and `analyze(ctx)`), with no
  attribute judging, statistics, derangement, random-plan generation or outcome rule, no network or process module, and
  E63 MUST NOT load E57's script.
- **FR-002**: The studio calls MUST keep their argv, order and count: E63 per prompt and seed `lab arm --arm P-text
  --prompt TEXT --prompt-id ID --seed S --out SMF --overwrite` then `adherence --plan NEUTRAL --score SMF`, then the
  E57 check's calls at seed 2026 on the tuning prompts; E57 per bindable cell `snapshot --input PLAN --seed S --out SMF
  --overwrite` then `adherence --plan PLAN --score SMF`, per (prompt, seed) unit and stand-in `lab arm ...` (with the
  tempo and genre hints for every arm but P-text) then `adherence`, and per random attempt `reproduce --mgl PLAN --seed
  S`, `snapshot`, `adherence`; the call-log comparison reports an extra, missing, reordered or changed call.
- **FR-003**: The attribute verdicts MUST equal the old rules: E63 judges only text-stated attributes (a mode dropped
  without its tonic; key tonic with a church mode only; tempo within 0.5 BPM; metre equal), E57 judges every stated
  attribute (tempo, metre, key; genre of the parsed constraint set for the stand-ins), using the same rule as `studio lab
  attributes --mode e63|e57` on the recorded adherence documents. The attribute rows are read unchanged from the committed sidecars
  (scripts/experiments/prompt_attributes.json, schema `midigenesis.r6.prompt_attributes.v1`, and the held-out sidecar),
  so the attribute rule and its version are those of prompt_attributes.json; a test pins the sidecar sha256 and schema.
- **FR-004**: The E63 analysis MUST compute the prompt rows (mean over seeds), the derangement (Sattolo shuffle from
  seed 20261203 over the held-out id order) with the deranged values, the per-attribute majority coverage with Wilson
  intervals, key and tempo miss tallies, the exploratory secondaries (matched minus deranged exact Wilcoxon with
  Hodges-Lehmann; per-source two-set bootstrap difference) with Holm step-down flags, the primary (held-out minus tuning
  mean, two-set percentile bootstrap with 10,000 resamples and seed 20261203, one-sided lower bound, bootstrap p at the
  margin -0.15, normal-theory MDE, values rounded to 6 places as today) and the outcome branches, equal to the old result.
- **FR-005**: The E57 analysis MUST compute the realisation rows, the comparisons per LLM arm, seed and stand-in (ITT
  and per protocol counts, Wilson intervals rounded to 6 places, discordants b and c), the derangement over the sorted
  tuning ids, the shuffled control per arm, the random control per seed, key misses, genre tallies, by-construction
  tallies, the X8 rows with `agrees`, the grammar per stand-in arm and the outcome (contrary when P-hint's parsed key
  differs from P-text's, else support; not_estimable rules as today), equal to the old outputs.
- **FR-006**: The E57 random-plan candidates MUST be generated by the E57 analysis command from the same seeded draw
  sequence as the old `random_plan` (string-seeded generator per seed, the grammar export's harmony sentences), so the
  attempted plans are byte-identical; the attempt loop stays in the step list.
- **FR-007**: Every analysis read MUST be of a listed recorded file or listed steps file of the same run with a matching
  sha256, refusing otherwise with the MG-909 reasons and a technical-failure record.
- **FR-008**: Every registered constant of each entry MUST have one source, the entry's analysis command (describe);
  overrides apply only in test mode (E63: MAX_PROMPTS, SEEDS, RESAMPLES, E57_CHECK; E57: RANDOM_PLANS), are written into
  the result and manifest, and are refused in registered mode or for any other name.
- **FR-009**: The old tests tests/r6/e63/test_e63.py and tests/r6/e57/test_e57.py MUST change only their load paths (to
  the oracle export) and keep passing; the new code MUST have its own test for each pinned behaviour of both rows and
  each E63 T3 assertion.
- **FR-010**: Every key the analyses read from studio output MUST appear in at least one fixture captured from the real
  studio on a development input (key-presence test, condition 9).
- **FR-011**: The equivalence reports docs/lab/engineering/rounds/round7/equivalence/e63.md and e57.md MUST list the
  oracle commit, inputs and classes, per-field verdicts, the constants census, the failure-path cases and the proposed
  path-map rows; S estimates, sealed brief text, holdout content and absolute paths are never written into them.
- **FR-012**: Comparisons MUST use only D, S and P inputs; never the sealed briefs, out/r6-holdout or its backup, a
  registered run, or a provider call; E57's LLM arms come only from synthetic fixture cells in this feature's runs and mocks never count as
  real models.
- **FR-013**: The steps file and the analysis' own files MUST name sealed briefs by id only; no new file in the run
  folder may hold sealed brief text.
- **FR-014**: Studio output MUST be read by the strict-reader rule (lead rule of 2026-12-07 and research's equivalence condition 10): whether a key is required or optional comes from the product's emitter, never from judgement. A key is optional only if a src/ path can omit it; each optional key is listed in the entry contract with that emitter's src file:line and the omission condition, and the new code keeps the old script's default for it exactly (no failure, no new default). A required key (written on every emitter path) that is missing fails with exit 5 and a technical-failure record naming the key and the recorded file; in a run of record that is fix-and-rerun, never an exclusion. An empty value the product emitted is reported as is. The equivalence report classifies every old silent default as required (a declared difference, seen only on planted input) or optional (default kept, with its citation). E63 and E57 each get one planted missing-required-key case that fails.

### Key Entities

- **Steps file**: run id, entry, context (seeds, fallback, mode, problem), units (E63 prompt units with set, source, id
  and text-stated attributes; E57 cells and stand-in units) and calls (call number, unit, arm, seed, step, status).
- **Recorded adherence document**: `realised_key.key`, `score_vs_plan.tempo.actual`, `score_vs_plan.metre.actual`.
- **Recorded lab arm result**: `manifest.grammar`, `defaulted`, `constraint_set.key`, `constraint_set.genre`.
- **Random-plan candidates**: per seed, the ordered plan texts the step list attempts.
- **Entry results**: E63 outcome, primary, secondaries, secondary, coverage; E57 outcome, primary, secondary, coverage.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both scripts read top to bottom in 50-120 lines with zero scoring or statistics code.
- **SC-002**: On every compared input, 100% of fields of the named run files of both entries are identical or within
  the Track B tolerance; zero different fields.
- **SC-003**: The three failure-path cases give the same records old and new for each entry (6 of 6).
- **SC-004**: The constants census of each entry lists every registered constant with identical values (100%).
- **SC-005**: `research.r7_equiv_e63`, `research.r6_e63`, `research.r7_equiv_e57` and `research.r6_e57` pass and
  `freeze --check` passes with the frozen text byte-unchanged.

## Assumptions

- MG-907 and MG-909 (G1) and MG-923 (G4, the lab attributes core) land on main before implementation; the statistics
  methods (MG-899 Wilson, Wilcoxon, Hodges-Lehmann, TOST; MG-900; MG-902 bootstrap and Holm) are on main (G7a).
- The holdout lookup (E63) and the recorded-source check and cell loader (E57) stay in the step lists through corpus.py
  until group G6 ports them; they compute no statistic.
- E57's row allows I inputs; the slot compares E57 only on S and P inputs (synthetic recorded cells), and a class I
  comparison of realisation intermediates on the recorded LLM cells is left to research (proposal).
- docs/lab/round6/experiments-path-map.md is research-owned; rows are proposed in the reports only.

## Implementation revision (2026-12-07)

Reversible lead decisions taken at implementation, before any gate (plan.md, research.md and the contracts carry the
full list):

- FR-001 and FR-006: E57's random-plan draw (`random_plan`, string-seeded PyRandom per seed, the grammar export's
  harmony sentences) stays in the step list as input preparation, the old code line for line; there is no `entry step`
  verb. The attempted plans are byte-identical because the code is unchanged, and the P and S call logs (every attempt's
  plan file name, in order) pin the sequence. All attribute judging, statistics, derangement and outcome rules are in
  C++.
- FR-009: besides its load path, tests/r6/e63/test_e63.py's bounded dry run plants the oracle E57 script beside the
  oracle E63 (the old E63 imported E57's file, which is now a step list). No assertion changed.
- FR-007: steps.json lists MG-909 call numbers and the facts the step list used to branch; `context.root` is a path
  relative to the run folder (no `--root`). A listing that is absent makes every recorded read a technical failure
  (`recorded.no_manifest`) and the result not_estimable, as neither entry has a single required read.
- FR-008: a fixed constant in the test overrides is refused with `entry.validation.override_fixed` (exit 5).
