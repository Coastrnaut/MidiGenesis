# Feature Specification: Brief-perturbation robustness harness on the plan path

**Feature Branch**: `feat/mg-716-740-robust-replay` (group branch; lead rule 2026-12-05: about 5 related features per slot branch)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-716 (R6-142), theme T24 (metamorphic and property-based robustness); Spec Kit prompts
docs/lab/round6/prompts.md#r6-142. Predecessors MG-713 (R6-141 paraphrase set), MG-656 (R6-032 mock provider), MG-662,
MG-685, MG-696 (R6-064 `studio song create`), MG-651, MG-652. Informs paper reasons C01-R1, C01-R3, C03-R3
(inventory.md); moves no claim reason. Offline, 0 USD.

## Clarifications

### Session 2026-12-06

- Q: Is there a replay arm? → A: None: no stored plan responses exist for these briefs; recorded LLM plans are studied
  by the A10 block on their own prompts.
- Q: Are live models part of this feature? → A: Optional extension (not part of pass; needs a new owner cap): the same
  harness against a pinned paid or local model.
- Q: How are fields compared? → A: Exact for tempo, metre and section count; key by pitch class and mode; length within
  one bar; genre by catalog id.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Measure the plan step under meaning-preserving paraphrase (Priority: P1)

An experiment runner (or an agent scripting the studio CLI) runs the harness over the 24 frozen R6-004 briefs and their
240 frozen paraphrases. Every original and every paraphrase goes through the studio's headless song flow
(`midigenesis_ws studio song create`) up to and including the plan step, on the offline provider (the measured path).
The harness reads the explicit fields the plan carries (tempo, metre, key, length, section count and names, genre),
compares each paraphrase with its original, and reports per pair: field flips (the paraphrase's plan differs from the
original's plan on a field), silent defaults (a field the brief states that the plan filled from a default instead of
the brief) and parse failures (the plan step refused or failed).

**Why this priority**: this is the measurement itself; E42 (MG-799) runs it on the evidence build.

**Independent Test**: `cli.r6_brief_robustness` runs the harness on a bounded subset of briefs on the offline path and
checks the report's shape, labels and counts.

**Acceptance Scenarios**:

1. **Given** a frozen brief and its paraphrases, **When** the harness runs them on the offline path, **Then** the report
   lists, for every paraphrase, each compared field with its original value, its paraphrase value, its target value and
   a verdict (`same`, `flip`), plus a `silent_default` flag per stated field and a `parse_failure` entry when the plan
   step fails.
2. **Given** the same inputs run twice on the same build, **When** the two reports are compared, **Then** they are
   byte-identical (deterministic, no clock or host in the report body).
3. **Given** a brief the plan step refuses, **When** the harness runs it, **Then** the pair is reported as a
   `parse_failure` with the studio diagnostic code, and the run continues with the next brief.

---

### User Story 2 - A planted parser defect is found exactly (Priority: P1)

The lead verifying evidence needs to know the harness would see a real defect. The self-test plants a defect in the
extraction (one paraphrase template's tempo form ignored, so the tempo falls back to a default) and runs the
comparison.

**Why this priority**: a harness that misses a planted flip proves nothing; the failure line of the feature.

**Independent Test**: `governance.r6_brief_robustness_selftest`.

**Acceptance Scenarios**:

1. **Given** a planted defect that ignores one template's tempo form, **When** the self-test runs the comparison,
   **Then** exactly the paraphrases that applied that template (and state a tempo whose target differs from the planted
   default) are reported with a tempo flip, and no other paraphrase gains a tempo flip.
2. **Given** the planted defect is removed (control run), **When** the comparison runs on the same inputs, **Then** no
   planted tempo flip is reported.
3. **Given** a harness change that misses the planted flips (or reports extra ones), **When** the self-test runs,
   **Then** it fails and names the missed and the extra paraphrase ids.

---

### User Story 3 - Mock results are always labelled (Priority: P2)

The mock provider (`--provider mock:<script>`) with authored replies runs as a labelled pipeline check only. Its
results are never model results.

**Why this priority**: an unlabelled mock result could be read as evidence about a model (constitution: mocks never
count as real models).

**Independent Test**: `cli.r6_brief_robustness` checks the label on every mock row.

**Acceptance Scenarios**:

1. **Given** the mock arm, **When** the harness runs it, **Then** every row and the arm summary carry the label `mock`
   and the report states the arm is a pipeline check, not a model result.
2. **Given** a report with a mock row lacking the label (planted), **When** the harness's own report check runs,
   **Then** it fails naming the row.
3. **Given** any run, **When** it completes, **Then** zero outbound connections were made: only the offline provider
   and the local mock script are used, and no provider name other than `offline` or `mock` appears in the report.

### Edge Cases

- A paraphrase whose template set changes no field the plan reads still counts as a compared pair (all `same`).
- A field the brief does not state in its text (`stated_in_text: false`) is compared between original and paraphrase
  but never flagged as a silent default.
- A target the plan cannot express (for example a genre hint that names no genre profile) is reported with the studio's
  announced genre fallback, not as a silent default.
- Two studio runs need distinct clock values (known issue of duplicate event ids under equal `--seed` and `--clock`);
  every run uses its own project directory.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The harness MUST run each original brief text and each of its frozen paraphrases through
  `midigenesis_ws studio song create` as a prose-only brief with JSON in and out, on the offline provider, and read the
  explicit fields of the plan the plan step made: tempo (BPM), metre, key (tonic pitch class and mode), length in bars,
  section count and section names, genre. Because the plan step's result names no field values, the fields are read
  from the generation plan the same flow writes after review; for a prose-only brief review restores nothing, and a
  run where review restored a field is a harness failure.
- **FR-002**: The harness MUST compare fields per pair (original, paraphrase) with the rules of the Clarifications:
  exact for tempo, metre and section count; key by pitch class and mode; length within one bar; genre by catalog id.
- **FR-003**: The harness MUST report per pair the field flips, the silent defaults (a field stated in the brief text,
  `stated_in_text: true` in the sidecar, whose plan value differs from the target and equals the plan's default, where
  the default is the value the plan takes for a neutral brief text that states no field, measured by a default probe
  on the same build, and no announcement names that field), misses (a stated field whose plan value differs from the
  target and is not the default), and parse failures with the studio diagnostic code as reported (no new codes).
- **FR-004**: The report MUST include totals per field (flips, silent defaults) and per template (flips among
  paraphrases that applied it), and the hash of the paraphrase set manifest it read.
- **FR-005**: The mock arm MUST run with authored replies through `--provider mock:<script>`, and every mock row and
  summary MUST carry the label `mock`; the offline arm's rows carry `offline`. No other arm exists in this feature (no
  replay arm; a live paid or local model arm is an optional extension outside the pass that needs a new owner cap).
- **FR-006**: The self-test MUST plant a defect (one named template's tempo form ignored) and pass only when the tempo
  flips reported equal exactly the paraphrases that applied that template and state a tempo; it MUST also run a control
  without the defect.
- **FR-007**: The harness MUST make zero outbound connections and spend 0 USD; it is run with `python -I`.
- **FR-008**: The report body MUST be deterministic for the same inputs and build (sorted keys, no times, no absolute
  paths, no host names).
- **FR-009**: The feature MUST change no product code; it adds a harness, test fixtures and test registration only.

### Key Entities

- **Pair record**: brief id, paraphrase id, templates applied, arm (`offline` | `mock`), per field the original,
  paraphrase and target values and the verdict, silent default flags, parse failure code.
- **Robustness report** (`mg.r6.brief_robustness/1`): arm summaries, per-field and per-template totals, pair records,
  paraphrase manifest hash.
- **Self-test fixture**: the planted template id and the expected affected paraphrase ids.

## Success Criteria *(mandatory)*

- **SC-001**: With the planted defect, 100% of the affected paraphrases are reported with a tempo flip and 0 others.
- **SC-002**: 100% of mock rows and the mock summary carry the label `mock`; 0 mock rows are counted in the offline
  totals.
- **SC-003**: 0 outbound connections and 0 USD in every run.
- **SC-004**: Two runs on the same inputs and build produce byte-identical reports.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(cli\.r6_brief_robustness|governance\.r6_brief_robustness_selftest)"`
  reports 2 tests, both passing.

## Assumptions

- The paraphrase set of MG-713 (tests/r6/metamorphic/briefs/, generator version 2) is frozen and its targets equal the
  R6-004 sidecar targets.
- Measured findings (flips, silent defaults) are reported, not fixed here; a defect found in the plan path goes to the
  lead as a new Round 6 id.
- The full 24 x 10 run is E42's (MG-799) registered run on the evidence build; this feature's tests run bounded subsets.
