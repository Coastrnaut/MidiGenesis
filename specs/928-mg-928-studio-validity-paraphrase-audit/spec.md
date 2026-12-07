# Feature Specification: `studio validity paraphrase-audit`, `studio validity plan-fields` and `studio theory key --batch`

**Feature Branch**: `feat/mg-927-929-validity-sets` (spec directory `928-mg-928-studio-validity-paraphrase-audit`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-928, Round 7 group G5b "Validity sets" (docs/lab/engineering/rounds/round7/round7-plan.md section G5b,
binding conditions (a), (b), (e), (f) I2). Move three pieces of experiment logic into the Qt-free core behind studio
commands, proven equivalent to the Python on development and planted inputs only:
(1) the MG-713 audit of the frozen brief paraphrase set (`scripts/experiments/validity.py` `mentions`,
`audit_paraphrase`, `para_target_problems`, `para_set_problems`); (2) the MG-716 plan field extraction and pair
comparison that E42 uses (`plan_fields`, `key_parts`, `section_name`, `target_fields`, `same`, `compare`); (3) a batch
form of `studio theory key` that replaces the E52 per-passage loop over the product estimators, with the `as` profile
still refused and the reference key finder left in `scripts/experiments/theory_reference/` (inventory review I2).

## Clarifications

### Session 2026-12-07

Resolved by the agent with documented defaults (autonomous run, CLAUDE.md "never stop a run to ask"); reversible.

- Q: Does paraphrase-audit regenerate the paraphrases or audit the frozen files? -> A: It audits the frozen files
  (per-paraphrase problems, per-brief problems, set sha256 against the manifest); generation is not ported (the set is
  frozen, the acceptance names audit rows and the set sha256).
- Q: Where does the audit find a brief's text and sidecar? -> A: By the base names of the set file's `source` and
  `sidecar` fields inside `--briefs DIR` and `--sidecars DIR`; the repository-relative fields are never opened as paths.
- Q: Is a problem a failing exit? -> A: No: a verdict of an audit that ran is `result.outcome` (`clean` | `problems`)
  with exit 0; usage 2, input 3, parse 4 keep their codes.
- Q: How does a batch row relate to the single call? -> A: Each listed file is estimated by running the single
  `theory key --input FILE` command in process with the same options; the row copies its key result, and a failing
  input keeps the single call's error code in the row (the batch itself still exits 0).
- Q: What does plan-fields print without `--targets`? -> A: The fields of each plan and the per-field verdicts only;
  target checks need `--targets` and `--text` together (one without the other is `studio.usage.plan_fields`, exit 2).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Audit the frozen paraphrase set (Priority: P1)

The research lead (or the migrated E42 script) checks with one command that every frozen paraphrase keeps every
explicit constraint of its brief (tempo, metre, key, numbers, genre and section words), that the targets equal the
sidecar, and that the set's files still match the frozen manifest hash.

**Why this priority**: E42 is not estimable when the set differs from its manifest; today this check lives in Python.

**Independent Test**: Run `studio validity paraphrase-audit` on the committed set (tests/r6/metamorphic/briefs, the
briefs and sidecars of tests/fixtures/r6/main) and on planted copies.

**Acceptance Scenarios**:

1. **Given** the committed set, briefs and sidecars, **When** `validity paraphrase-audit --briefs B --sidecars S
   --paraphrases P` runs, **Then** the outcome is `clean`, 240 rows (one per paraphrase) carry no problem, and the
   recomputed set sha256 equals the manifest's `set_sha256`.
2. **Given** a planted paraphrase with a changed tempo, a dropped metre, a changed key or added bars, **When** the audit
   runs, **Then** that row lists the same problem text the Python `audit_paraphrase` gives and the outcome is
   `problems` (exit 0).
3. **Given** a planted set file (one byte appended), **When** the audit runs, **Then** the set block names the file
   whose manifest hash does not match and `set_matches` is false.

---

### User Story 2 - Read and compare generation-plan fields (Priority: P1)

The migrated E42 script reads the tempo, metre, key, length, section count, section names and genre of two generation
plans and gets per field `same` or `flip`, and, given the brief's targets, the target check (`match`,
`silent_default`, `miss`, `not_stated`) exactly as `validity.compare` does.

**Why this priority**: The plan field rules decide every E42 pair verdict.

**Independent Test**: Run `studio validity plan-fields --a P --b Q` on hand-built plan MGL files with and without
`--targets`, `--text`, `--probe` and `--announced`, and compare with the Python helpers on the same files.

**Acceptance Scenarios**:

1. **Given** two plan files, **When** `plan-fields --a P --b Q` runs, **Then** the result holds the fields of each
   plan and per field the verdict `same` or `flip` by the MG-716 rules (exact tempo, metre and section count; key by
   pitch class and mode; length within one bar; genre by catalog id).
2. **Given** targets, the brief text and a probe plan, **When** plan-fields runs, **Then** each field block equals
   `validity.compare(a, b, targets, text, defaults)` with defaults the probe's fields.

---

### User Story 3 - Estimate keys for many passages in one call (Priority: P2)

The migrated E52 script asks for the product key estimate of every passage with one call per estimator instead of one
process per passage, and gets per input the key, the tie flag and tied keys, and whether the estimate hits the
passage's acceptable keys.

**Why this priority**: Replaces about 5 x N process launches of E52; the rows must equal the one-by-one calls.

**Independent Test**: Run `studio theory key --batch --inputs list.json --estimator kk` on development key passages
and compare each row with `studio theory key --input <passage> --profile kk` run alone.

**Acceptance Scenarios**:

1. **Given** a list of passage files with acceptable keys, **When** the batch runs with `--estimator kk` or
   `temperley`, **Then** each row's key, tied flag and tied keys equal the single call's result and `acceptable_hit`
   follows the E52 rule (any of the estimate and its tied keys in the acceptable set; with an empty set, a hit only
   when no key is defined).
2. **Given** `--estimator as`, **When** the batch runs, **Then** it is refused with `key.unknown_option` (exit 2)
   before any input is read.
3. **Given** a list naming a missing file, **When** the batch runs, **Then** that row carries the single call's error
   code and the other rows are still estimated.

### Edge Cases

- A paraphrase file, brief or sidecar that is missing: `studio.io.paraphrase_audit` (exit 3); not JSON:
  `studio.parse.paraphrase_audit` (exit 4).
- A plan file without TEMPO, METER or KEY lines: those fields are null (as the Python).
- A plan TEMPO with a fraction rounds half to even (Python `round`).
- An empty inputs list or more than 10,000 inputs: `studio.usage.key_batch` (exit 2).
- `--batch` together with `--input` or `--project`: `studio.usage.key_batch` (exit 2); `theory key` without `--batch`
  and without a song still fails with `studio.usage.song` (exit 2) as before.
- CRLF line endings in every input are read as LF.
- `--targets` without `--text` (or the reverse): `studio.usage.plan_fields` (exit 2).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio validity paraphrase-audit` MUST compute, per paraphrase, the problems of `audit_paraphrase`
  (targets differ from the sidecar, text equals the original, explicit mentions differ with the lost and added tokens,
  tempo no longer stated) and, per brief file, the problems of `para_target_problems` (10 distinct paraphrases, original
  text equals the brief, 1 to 3 templates), in the Python wording and order.
- **FR-002**: The audit MUST recompute the set sha256 by the MG-713 rule (sha256 of the sorted "name sha256" lines of
  the brief files and README.md) and report each listed file whose LF bytes do not match its manifest hash, the
  manifest's `set_sha256` and whether they match.
- **FR-003**: The canonical mentions MUST follow `validity.mentions`: metre forms (longest first per metre, removed
  after counting), keys (letter, accidental spelling, `m` or a mode word), number words 0..200, digit runs, genre and
  section words, as a sorted token list.
- **FR-004**: `studio validity plan-fields --a P --b Q` MUST extract the MG-716 fields of each plan and return per
  field the verdict `same`/`flip` (fields read from the plan's `TEMPO`, `METER`, `KEY` and `SECTION name bars BARS`
  lines: length is the sum of section bars; genre comes from `--genre-a`/`--genre-b`, null when not given), and the
  outcome `agree` (no flip) or `differ`; with `--targets F --text F` it MUST add the target, stated flag and target check of
  `validity.compare`, with defaults from `--probe` (and `--genre-probe`) and the announced fields of `--announced`.
- **FR-005**: `studio theory key --batch --inputs L --estimator kk|temperley` MUST estimate every listed input with
  the same options and code path as a single `theory key --input` call (mode and bass weight as given, profile from the
  estimator) and return per input id, file name, outcome (`defined`, `undefined` or `error`), key, tied, tied keys,
  `acceptable_hit` (null when the entry lists no acceptable keys) and any error, with counts and the batch outcome
  `scored`.
- **FR-006**: `--estimator as` MUST be refused with `key.unknown_option` (exit 2); only the product estimator moves:
  the reference key finder stays in `scripts/experiments/theory_reference/` and is not called.
- **FR-007**: Every command MUST be registered once in the studio command table (both hosts) with the mg.studio.cli/1
  envelope, the exit-code table, a closed parameter schema, an output schema, catalog examples, the regenerated catalog
  page and the generated client wrapper; side effect `read`; no song needed for the two validity commands and for the
  batch.
- **FR-008**: Results MUST be canonical JSON (sorted keys, LF, shortest round-trip floats) with no clock, host name or
  absolute path (files are named by base name or list id).
- **FR-009**: Tests MUST use only committed development fixtures, hand-built and planted inputs; never registered
  evaluation inputs, the test split of the theory fixtures, out/r6-holdout or its backup.
- **FR-010**: The equivalence evidence MUST be committed in the feature's `equivalence.md`: inputs with their classes
  (D development, P planted), old (Python) and new (C++) results per case and the verdict identical or different.

### Key Entities

- **Paraphrase set file**: `midigenesis.r6.paraphrase_set.v1` per brief: brief id, source, sidecar, original, the 10
  paraphrases (id, text, targets, templates).
- **Audit row**: paraphrase id, brief id, problems.
- **Plan fields**: tempo, metre, key [pitch class, mode], length_bars, section_count, section_names, genre.
- **Batch input list**: `{"inputs": [{"id", "file", "acceptable": [{"tonic_pc", "mode"}]}]}`, files relative to
  the list.
- **Batch row**: id, file, outcome, key, tied, tied_keys, acceptable_hit, error.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The audit of the committed set gives 0 problems on 240 of 240 paraphrases and a set sha256 equal to the
  manifest.
- **SC-002**: 5 of 5 planted audit cases (changed tempo, dropped metre, changed key, added bars, changed targets) give
  the Python's problem text.
- **SC-003**: Plan-field results equal the Python helpers on every hand-built and development plan pair tested.
- **SC-004**: Batch rows equal the single calls on every development passage tested, for both estimators.
- **SC-005**: `ctest -R "^(core\.r7_paraphrase_audit|core\.r7_plan_fields|cli\.r7_paraphrase_audit|core\.r7_key_batch|cli\.r7_key_batch)$"`
  passes.

## Assumptions

- The committed paraphrase set, briefs, sidecars and theory development fixtures stay byte-unchanged.
- Paraphrase generation (`paraphrase_brief`) is not ported: the set is frozen and the acceptance names the audit and
  the set hash; regeneration stays in Python until the removal group decides.
- The E42 report aggregation and the E52 scoring (relations, kappa, McNemar) stay in the entry scripts; only the
  per-input pieces move.
- The Python remains until the removal group (MG-963..965); this feature does not edit it.
