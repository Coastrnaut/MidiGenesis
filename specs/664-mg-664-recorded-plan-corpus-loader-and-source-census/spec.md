# Feature Specification: Recorded-plan corpus loader and source census

**Feature Branch**: `feat/mg-664-corpus-loader`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-664 (R6-220), preamble S1. Recorded-plan corpus loader and source census. Why: theme T31 (Recorded LLM plans); informs paper reasons C12-R1, C11-R1, C05-R1 (inventory.md; moves no claim reason). Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. Behaviour: every Round 6 entry sees one verified, deduplicated recorded set and one frozen attribute table per prompt set. Acceptance: the census equals the X8 counts (183 accepted plans: 54, 55, 46 and 28 per LLM arm; 0 hash mismatches); every record is yielded once; a planted duplicate, a planted hash mismatch and a planted unknown source are handled as specified; the attribute sidecar states key for 30 prompts and metre for 2 (P021 6/8, P028 7/8); the holdout sidecar states key for 10 prompts; the holdout file hash equals the preregistered holdout_sha256; no MG-286 cell uses P031..P040. Failure that must be detectable: any entry opens an evidence file directly, or the census differs from the files on disk."

## Context

Round 6 experiment entries (E02, E07, E13, E29, E44, E56-E60, E63-E65 and the critique entries) reuse LLM output that was
recorded in earlier rounds: the MG-286 comparative cells and their MGL plan files (Claude and local Qwen), the MG-375
plan-only and tool-use runs, the MG-642 real-song stages and the MG-201 real-client session. If each entry read those
files on its own, two entries could count different record sets (for example one counting a call twice because it is
stored both in a wire log and in a run summary). This feature provides one reader for all recorded LLM data, one
census of what is on disk, and one frozen table of the attributes each prompt states, so every entry counts the same
records and scores against the same targets. It spends 0 USD and contacts no provider: it only reads committed files.

The feature informs paper reasons C12-R1, C11-R1 and C05-R1 as a data foundation; it moves no claim reason.

## Clarifications

### Session 2026-12-04

- Q: Why one loader? → A: So E02, E13, E29, E44, E56-E60, E63-E65, E07 and the critique entries count the same records; a governance test fails if any scripts/r6 file other than the loader opens a path under .autonomy/evidence/.
- Q: Are attributes taken from the LLM's own plan? → A: No: attributes come from the prompt text and hints only, by a written rule, so the score cannot read the plan being scored.
- Q: Were the holdout prompts used before? → A: No MG-286 cell uses P031..P040 (checked by the census) and MG-286 never ran its sealed final evaluation; the prompts are committed and visible, so they are new units but not sealed ones.
- Q: How are A4 cells treated? → A: Kept as records; they share mgl_sha256 with the claude-direct-mgl cell of the same prompt and seed, which the census states.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One verified, deduplicated recorded set (Priority: P1)

An experiment runner (or an agent scripting the studio CLI) asks the corpus loader for the recorded LLM records. It
receives every recorded cell, call, stage and session exactly once, each labelled with its source, provider, recorded
model id and date, arm, prompt, seed and status, with every plan file verified against the hash recorded for it and
each record graded bindable or unbindable with a reason.

**Why this priority**: every recorded-data entry in Round 6 depends on it; without one reader, entries can disagree on
the record set and their counts cannot be compared.

**Independent Test**: run the loader over the committed evidence and over a small fixture tree that follows the cell
and wire schemas; check that the yielded records are unique and that the per-arm accepted plan counts are the X8
counts.

**Acceptance Scenarios**:

1. **Given** the committed MG-286 evidence, **When** the loader yields the records, **Then** the accepted plans per LLM
   arm are 54 (claude-direct-mgl), 55 (claude-tools), 46 (local-llm) and 28 (local-llm-tools), 183 in total, and 0 plan
   files differ from their recorded mgl_sha256.
2. **Given** the committed evidence of all listed sources, **When** the loader yields the records, **Then** no record
   identity occurs twice, even though some calls and cells are also stored a second time in run summaries and in the
   comparative report.
3. **Given** a fixture tree with a planted duplicate (the same cell or call stored twice with identical content),
   **When** the loader runs, **Then** the record is yielded once and the census counts one collapsed duplicate for
   that source.
4. **Given** a fixture tree with a planted duplicate whose two copies disagree in a recorded field, **When** the
   loader runs, **Then** it refuses with a conflicting-duplicate error naming the record identity and both files, and
   yields nothing.
5. **Given** a fixture tree with a plan file whose content no longer matches its cell's mgl_sha256, **When** the
   loader runs, **Then** that cell is yielded once, graded unbindable with reason `mgl_sha256_mismatch`, is not counted
   as an accepted plan, and the census lists the file under hash mismatches.
6. **Given** a source list that names a source of an unknown kind, or a source path that does not exist, **When** the
   loader runs, **Then** it refuses with an unknown-source error naming the source, exits non-zero and yields nothing.
7. **Given** any yielded record, **When** a runner labels LLM evidence, **Then** the record carries the label
   `recorded <model> <date>` built from its recorded model id and recording date.

---

### User Story 2 - Source census matching the files on disk (Priority: P1)

The lead verifying evidence (and every entry that reports per-source counts, such as E13) reads one committed source
census: records per source, provider, arm, prompt and seed; accepted plans per arm; files whose hash differs;
bindable and unbindable counts with reasons; collapsed duplicates; the A4 cells that share a plan with a
claude-direct-mgl cell; the output-cap counts per provider; and the prompt-set checks.

**Why this priority**: the census is how a runner proves its counts equal the loader's, and how the lead detects that
evidence on disk changed.

**Independent Test**: regenerate the census from the files on disk and compare it with the committed census; any
difference fails the check.

**Acceptance Scenarios**:

1. **Given** the committed census and the committed evidence, **When** the census is regenerated, **Then** it is
   byte-identical to the committed census.
2. **Given** a changed, added or removed evidence file in a listed source, **When** the census check runs, **Then** it
   fails and names the differing census fields.
3. **Given** the MG-286 cells, **When** the census lists the prompts they use, **Then** none of P031..P040 appears.
4. **Given** the A4 cells, **When** the census is written, **Then** it states how many A4 cells share their
   mgl_sha256 with the claude-direct-mgl cell of the same prompt and seed.
5. **Given** the recorded calls, **When** the census is written, **Then** it states per provider the number of calls
   whose stop reason is the output cap, and the share of recorded output lengths the shipped default output caps would
   truncate, with censored lengths (calls stopped at a lower recorded cap) counted separately as bounds, and the
   resulting verdict for red-team case RT-C12-1 (upheld when the share is above 20%).

---

### User Story 3 - Frozen prompt attribute tables (Priority: P2)

A scoring entry (for example E02, E57 or E58) needs the attributes each prompt states: tempo hint, key tonic, mode
where stated, metre where stated and genre hint, each marked with whether the prompt text states it (`text`) or only
a hint gives it (`hint`). It reads one frozen tuning attribute sidecar for the 30 tuning prompts P001..P030 and one
frozen holdout attribute sidecar for the 10 held-out prompts P031..P040, both written by one written rule from the
prompt text and hints only (never from any LLM plan) and pinned by sha256.

**Why this priority**: scoring needs fixed targets, but only some Round 6 entries score attributes.

**Independent Test**: regenerate both sidecars by the rule and compare them byte for byte with the committed files
and their pinned sha256; count the stated attributes.

**Acceptance Scenarios**:

1. **Given** the tuning prompts, **When** the tuning sidecar is read, **Then** it states a key for 30 prompts and a
   metre for exactly 2 (P021 6/8, P028 7/8), each attribute marked `text` or `hint`.
2. **Given** the held-out prompts, **When** the holdout sidecar is read, **Then** it states a key for all 10 prompts.
3. **Given** the held-out prompt file, **When** its LF-normalised sha256 is computed, **Then** it equals
   holdout_sha256 of preregistration v1; a different hash fails the check.
4. **Given** a sidecar edited by hand, or a sidecar whose sha256 differs from its pin, **When** the check runs,
   **Then** it fails and names the sidecar.

---

### User Story 4 - Single reader enforced (Priority: P2)

The lead needs assurance that no Round 6 script bypasses the loader.

**Why this priority**: the single-reader rule is what makes counts comparable across entries.

**Independent Test**: scan every Round 6 script other than the loader for a direct reference to the evidence tree.

**Acceptance Scenarios**:

1. **Given** the Round 6 scripts, **When** the single-reader check runs, **Then** no script other than the loader
   names a path under `.autonomy/evidence/`.
2. **Given** a planted Round 6 script that opens an evidence file directly, **When** the check runs, **Then** it fails
   and names that script.

### Edge Cases

- A call dispatched but never answered (killed in flight, or uncertain and not resent): yielded once, unbindable with
  reason `no_result`; never synthesised.
- A cell whose status is not ok (failed acceptance): yielded once, unbindable with reason naming the status; counted in
  the intention-to-treat totals, never in accepted plans.
- An accepted cell whose plan file is missing: unbindable with reason `plan_missing`; listed in the census.
- An A4 cell (critique refinement after the claude-direct-mgl plan, no request of its own): kept as a record,
  unbindable with reason `a4_refinement_not_replayable`, and linked to the claude-direct-mgl cell of the same prompt and
  seed whose mgl_sha256 it shares.
- The held-out prompts are committed and visible: the holdout sidecar treats them as new units, never as sealed ones.
- A stage output that is MGL text rather than JSON: yielded as a stage record with its content hash.
- A recorded-run directory (`real-*`) under the MG-286, MG-375, MG-642 or MG-201 evidence folders that the source list
  does not name: listed in the census as unlisted, never read.
- Line endings: plan files and evidence are compared as committed bytes; the holdout prompt file hash is taken over
  LF-normalised bytes, as preregistration v1 defines it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The loader MUST be the only Round 6 reader of recorded LLM data and MUST read only the sources named in
  its committed source list: the MG-286 Claude and Qwen runs (cells, plan files, wire logs, run results), the MG-286
  comparative report and run metadata, the MG-642 real-song stages and wire logs, the MG-375 real runs and the MG-201
  real-client session.
- **FR-002**: The loader MUST yield exactly one record per recorded cell, call, stage or session, identified by a
  stable record identity (cell: feature, arm, prompt and seed; call: the recorded wire id; stage: feature, campaign
  and stage file; session: the recorded session id); copies of the same record found in other files (run summaries,
  comparative report) MUST be collapsed and counted when every field both copies carry is equal, and copies in which
  any such field differs MUST make the loader refuse (exit 2) naming the identity and both files.
- **FR-003**: Every record MUST carry: source, kind, provider, recorded model id, recording date, arm, prompt, seed,
  status, mgl_sha256, midi_sha256, requests, repairs, input/output/reasoning tokens, millis and stop reasons (absent
  fields as null, never invented), the label `recorded <model> <date>`, and a grade `bindable` or `unbindable` with a
  reason. Bindable means the record holds everything an entry needs to use it as an observation of its kind (a cell:
  an accepted plan with a verified hash; a call: a recorded result; a stage: a usable stage output; a session: its
  recorded usage). The unbindable reasons are a closed list: `status_<recorded status>`, `plan_missing`,
  `mgl_sha256_mismatch`, `a4_refinement_not_replayable`, `no_result`, `stage_refused`, `stage_unusable`,
  `stage_file_mismatch`.
- **FR-004**: The loader MUST verify every plan file against its cell's recorded mgl_sha256; a mismatch MUST grade the
  cell unbindable (`mgl_sha256_mismatch`) and list the file in the census.
- **FR-005**: A source of unknown kind, or a listed source path that does not exist, MUST make the loader refuse
  (exit 2) naming the source; it MUST NOT skip it silently.
- **FR-006**: The loader MUST write the source census: records per source, kind, provider, arm, prompt and seed;
  accepted plans per arm; hash mismatches; bindable and unbindable counts with reasons; collapsed duplicates; the A4
  cells sharing mgl_sha256 with their claude-direct-mgl cell; unlisted recorded directories; the prompt-set checks;
  and the output-cap section of FR-007. The census MUST be deterministic (no run time stamp) so it can be compared
  byte for byte.
- **FR-007**: The census MUST state per provider the calls whose stop reason is the output cap, and the share of
  recorded output lengths that the shipped default per-request output caps would truncate, as a lower and upper bound
  (censored lengths counted separately), with the RT-C12-1 verdict `upheld` (lower bound above 20%), `not_upheld`
  (upper bound at most 20%) or `undetermined`.
- **FR-008**: The census MUST check that the MG-286 cells use none of P031..P040 and that the held-out prompt file's
  LF-normalised sha256 equals holdout_sha256 of preregistration v1.
- **FR-009**: The feature MUST freeze a tuning attribute sidecar (P001..P030) and a holdout attribute sidecar
  (P031..P040), written by one written rule from prompt text and hints only, each attribute marked `text` or `hint`,
  each sidecar pinned by sha256 in the source list; regeneration by the rule MUST reproduce them byte for byte.
- **FR-010**: Test `governance.r6_corpus_loader` MUST check FR-002..FR-005 and the record label on a fixture tree
  (planted duplicate, planted conflicting duplicate, planted hash mismatch, planted unknown source and missing source
  path), the sidecars of FR-009 (counts, byte regeneration, pins, a planted hand edit) and the single-reader rule (no
  Round 6 script other than the loader names or opens a path under `.autonomy/evidence/`, with a planted violation).
- **FR-011**: Test `governance.r6_corpus_census` MUST regenerate the census from the files on disk, compare it with the
  committed census (and fail on a planted change in a temporary copy), and check the X8 counts, 0 hash mismatches,
  unique record identities, the A4 statement, the output-cap section and the checks of FR-008.

### Test traceability

| Scenario | Test |
|---|---|
| US1-1, US1-2 | governance.r6_corpus_census |
| US1-3..US1-7 | governance.r6_corpus_loader |
| US2-1..US2-5 | governance.r6_corpus_census |
| US3-1..US3-4 | governance.r6_corpus_loader (US3-3 also in governance.r6_corpus_census) |
| US4-1, US4-2 | governance.r6_corpus_loader |
- **FR-012**: The feature MUST run offline with `python -I` and the standard library only, contact no provider, spend
  0 USD, read no credential file and copy no prompt, reply text, request key or credential into the census.

### Key Entities

- **Source list**: the committed list of recorded sources (path, kind, provider, recording date) plus the pinned
  sidecar hashes and the shipped default caps used by FR-007.
- **Record**: one recorded cell, call, stage or session with the fields of FR-003 and a unique identity.
- **Source census**: the committed summary of FR-006..FR-008.
- **Attribute sidecar**: the per-prompt stated attributes of one prompt set, with source marks and the rule version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The census reports 183 accepted plans (54, 55, 46, 28 per LLM arm) and 0 hash mismatches, equal to X8.
- **SC-002**: 0 record identities are yielded more than once over the committed evidence.
- **SC-003**: Each of the four planted defects (duplicate, conflicting duplicate, hash mismatch, unknown source) is
  handled as specified in 4 of 4 cases, and the planted direct evidence reader is detected in 1 of 1 case.
- **SC-004**: The tuning sidecar states key for 30 of 30 prompts and metre for 2 (P021 6/8, P028 7/8); the holdout
  sidecar states key for 10 of 10.
- **SC-005**: The held-out file hash equals the preregistered holdout_sha256, and 0 MG-286 cells use P031..P040.
- **SC-006**: The regenerated census equals the committed census byte for byte; both named tests pass.

## Assumptions

- The X8 counts in docs/lab/paper/exp/x8-results.md are the reference; the loader recomputes them, it does not copy
  them.
- An accepted plan is an LLM-arm cell (claude-direct-mgl, claude-tools, local-llm, local-llm-tools) with status ok
  whose plan file exists and matches its recorded mgl_sha256, as in X8.
- MG-494 and MG-607 recorded runs are outside the source list of this feature; they are listed as unlisted only if
  they sit under a listed feature's evidence folder.
- Out of scope (P2): Debug builds, provider calls, paper edits, ledger and evidence-index writes, pushes.
