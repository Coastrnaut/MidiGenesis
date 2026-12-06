# Feature Specification: E48 critique checker validity, stored-critique support and explanation consistency (MG-804, pre-build)

**Feature Branch**: `feat/mg-747-804-critique-check`

**Created**: 2026-12-06

**Status**: Draft (pre-build; run of record pending MG-769)

**Input**: MG-804 (R6-164), preregistered entry E48 (docs/lab/round6/experiments-r6.md#e48, entry sha256
`e418ede11842bc714625fd99802838059ef0d8699dc885362f242f7e4130bd8c`), weight check, no claim family, moves no claim
reason. Pre-build under CLAUDE.md schedule rule 1: the open predecessor that blocks the run of record is MG-769 (the
R6-230 evidence build); MG-747 (critique check) and MG-749 (critique consistency) are in this branch; MG-672 (stored
subset), MG-701 (R6-211 statement set) and MG-656 are on main. Question (E48): does the critique checker recover the
construction labels of statements written by a separate frozen generator, what share of stored and mock critique
statements is unsupported or contradicted by the facts they cite (described with its n), and do critic findings flip
when their local facts do not change?

## Clarifications

### Session 2026-12-06

Answers recorded from the R6-164 Spec Kit prompt (Q1-Q5); nothing asked.

- Q: Is stage 2 gated on checker validity? -> A: Yes; the stored-critique rate (and every stage 2 arm) is described
  only if the checker passes its validation on the R6-211 set (FR-004, US2-2).
- Q: Are stored critiques the primary? -> A: No: the stored set is a few MG-642 findings (n = 6 items from 2 texts),
  so that arm is descriptive with its n; the primary is the checker validation on independently generated statements
  (FR-002).
- Q: What is the unit of analysis? -> A: The statement, clustered by critique item. E48 registers counts and
  proportions with no interval (a census for stage 1, descriptive with n for stage 2), so no bootstrap is drawn; the
  result lists per-item counts so the clustering stays visible (lead decision: the registered analysis wins over the
  prompt's bootstrap wording; recorded as a wording note for research).
- Q: How are not-checkable statements handled? -> A: Reported as their own share; excluded from the denominator of the
  primary rate (FR-002).
- Q: Does this feature contact a provider or change offline behaviour? -> A: No. Offline only, zero outbound
  connections, 0 USD; LLM evidence only from recorded data (the R6-220 corpus loader) labelled with model and date;
  the mock arm is a pipeline check (SC-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Checker validation on independently generated statements (Priority: P1)

The research lead reads the checker's recall of contradicted-or-unsupported statements and its false-flag rate on
supported statements of the frozen R6-211 set (600 statements, labels from construction), and whether the check
passes (recall >= 0.9 and false-flag rate <= 0.02). The product is reached only through `studio critique check`.

**Why this priority**: it is E48's primary; the descriptive stage 2 runs only if it passes.

**Independent Test**: `research.r6_e48` runs the analysis on a simulated studio CLI over the frozen set with planted
checkers (perfect, blind to contradictions, over-flagging) and checks counts, proportions and the outcome.

**Acceptance Scenarios**:

1. **Given** a simulated checker that returns every statement's construction label, **When** the analysis runs,
   **Then** recall is 1, the false-flag rate is 0 and the outcome is support (the check passes).
2. **Given** a simulated checker that labels every contradicted statement supported, **When** the analysis runs,
   **Then** recall is below 0.9, the outcome is contrary (the check fails) and stage 2 is not described.
3. **Given** a simulated checker that flags 3% of supported statements, **When** the analysis runs, **Then** the
   false-flag rate is above 0.02 and the outcome is contrary.

---

### User Story 2 - Descriptive support of stored, mock and critic text (Priority: P2)

When stage 1 passes, the lead reads, each with its n and as counts and proportions only: the splitter's recall on the
real stored critique text with fact-derived references; the unsupported-or-contradicted count and rate of the stored
critique items (R6-160) against the facts they were given; the same for faithful and planted mock commentary; the
deterministic critic text (sanity, expected all supported); and the not-checkable share of each arm.

**Independent Test**: a synthetic stand-in for the stored items (the recorded corpus is not in the build tree)
yields the expected counts; planted mock text yields contradicted statements; stage 2 is withheld when stage 1 fails.

**Acceptance Scenarios**:

1. **Given** a planted mock commentary that states a wrong value for a fact, **When** checked, **Then** the planted arm
   reports contradicted statements and the faithful arm reports none.
2. **Given** stage 1 failed, **When** the result is written, **Then** stage 2 is listed as not described with that
   reason.

---

### User Story 3 - Explanation consistency (Priority: P2)

The lead reads, over the 24 R6-004 songs at 5 seeds each (10 seed pairs per song, unit song), the critic's
flip-without-local-change count and rate and the repeat identity count, from `studio critique consistency`.

**Independent Test**: simulated consistency envelopes give the expected song-level totals.

**Acceptance Scenarios**:

1. **Given** a song whose pairs report 2 flips over 40 unchanged slices and identical repeats, **When** summed,
   **Then** the song contributes 2/40 and one repeat-identical song.

---

### User Story 4 - Registered run of record (Priority: P1, open)

After MG-769 passes, the lead runs `python -I scripts/experiments/run_experiment.py E48` on the evidence build from a
clean tree with the recorded corpus present; the result is recorded under
docs/lab/engineering/rounds/round6/results/E-48/ (result.md, result.json, manifest.json, attempts.jsonl,
deviations.md). This task stays open in this pre-build.

### Edge Cases

- The R6-211 set is loaded only after its manifest's sha256 values verify; a mismatch is not_estimable, never a
  regenerated set.
- A statement the checker splits into several statements counts as flagged when any part is contradicted or
  unsupported, and as not checkable when no part is checkable; a statement the splitter drops counts as not flagged.
- The recorded corpus (stored critiques) may be absent in the build tree: the stored arm is then reported not run with
  that reason; it never blocks the check outcome, which rests on stage 1.
- A crash or timeout of one statement, item or song is an excluded technical failure, counted and listed in
  attempts.jsonl; no exclusion on a metric value.
- No provider contact: offline, 0 USD; recorded LLM text only through the R6-220 corpus loader, labelled with its
  model and date; mock text is a pipeline check and never counts as a model.
- The pre-build never reads out/r6-holdout and never runs on the evidence build.
- No reply or prompt text of a recorded critique is copied into the run files; items are referenced by id and hash and
  reported as counts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST reach the product only through `midigenesis_ws studio critique check`,
  `studio critique consistency`, `studio critique run` (critic text arm) and the studio catalog.
- **FR-002**: Stage 1 (primary): on the frozen R6-211 set, recall of contradicted-or-unsupported statements (the
  share of statements labelled contradicted or unsupported that the checker flags) and the false-flag rate (the share
  of statements labelled supported that it flags), as counts and proportions (a census: no interval); the not-checkable share reported
  on its own and excluded from both denominators.
- **FR-003**: Outcome (weight check, no p): `support` when recall >= 0.9 and false-flag rate <= 0.02; `contrary` when
  either threshold fails; `not_estimable` with a reason when the commands are missing or the set does not verify.
- **FR-004**: Stage 2 (only when stage 1 passes; descriptive, counts and proportions with n, no test): splitter recall
  on real stored text, stored-critique unsupported-or-contradicted count and rate, faithful and planted mock rates,
  deterministic critic text rate, not-checkable share per arm. Arms: stored = each R6-160 item's text against the facts
  it was given; mock faithful = per song, five measured facts stated with their values; mock planted = the same
  statements with each value moved by 0.25; critic = the deterministic critic's own findings stated as text and
  checked against the song.
- **FR-005**: Consistency secondary: per song over 10 seed pairs the flip-without-local-change count over unchanged
  slices, totals and rate over songs, and the repeat identity count.
- **FR-006**: `research.r6_e48` MUST test the analysis on a simulated studio CLI, cover the planted outcomes of
  stories 1-3, refuse network and process modules in the analysis, and dry-run the real entry with the slot binaries
  on a bounded subset when `midigenesis_ws` is present (never of record), printing `skip: ...` otherwise.
- **FR-007**: The run-of-record task stays open with a divergence note: pass needs the frozen-build run after MG-769.

### Key Entities

- **Statement verdict**: statement id, construction label, checker labels of its parts, flagged, not checkable.
- **Item tally**: critique item (stored item, mock song text), statements, flagged, not checkable (the cluster unit).
- **Arm rate**: arm (stored, mock faithful, mock planted, critic), n statements, contradicted, unsupported,
  not checkable, rate.
- **Song consistency**: song, pairs, unchanged slices, flips, repeat identical.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a simulated perfect checker, recall is 1 and the false-flag rate 0 over the 600 statements.
- **SC-002**: Each planted failure (blind to contradictions, over-flagging, missing command, unverified set) yields the
  registered outcome.
- **SC-003**: The analysis makes no network or process call and contacts no provider (0 outbound connections, 0 USD).
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e48)$"` passes.

## Assumptions

- The R6-211 set (tests/r6/critique/validation_set/) and the R6-160 stored subset (tests/r6/critique/stored/) are
  frozen on main; E48 reads them, never edits them.
- `studio critique check` accepts the full MG-701 facts.json with `--facts-song`, so each statement is checked against
  its own song's facts.
