# Feature Specification: MG-284 Blind listening protocol

**Feature Branch**: `worktree-agent-a1d3e992cc6fb61ad` (spec directory `284-mg-284-blind-listening-protocol`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-284 Blind listening protocol: Design randomized counterbalanced trials using same instruments, loudness matching and original prompts. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Trial manifest and data export, no fake participants. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker.

- Q: What does "counterbalanced" mean given that the frozen preregistration requires order randomized independently per rater? → A: the default (`independent`) follows the preregistration exactly; position balance is reported as a diagnostic (each arm's mean position and the largest deviation from the centre). An optional `reverse_pairs` mode gives exact position balance over rater pairs; using it in the study would be a deviation that needs a new preregistration version, and the documentation says so.
- Q: How is "loudness matching" measured? → A: RMS over the whole trimmed stimulus (all channels), matched to a target in dBFS, with the gain lowered when the peak would exceed the ceiling (stimulus marked peak-limited). This is stated as RMS matching, not an ITU-R BS.1770 loudness measurement; adding a perceptual loudness model would need a registered source.
- Q: What does "same instruments" mean? → A: every stimulus is rendered by the project's single offline renderer with its recorded instrument-set id and the General MIDI program map of the piece; stimuli with a different instrument-set id are refused.
- Q: Which prompts are used, and is the holdout read? → A: the owner supplies prompt ids and texts when preparing the study (the preregistration names the holdout prompts for the human study). The tool and its tests never read the sealed holdout file; tests use original test prompts written for the test.
- Q: How are "no fake participants" enforced? → A: the tool only creates rater slots (R001...), never names, demographics or ratings; the manifest's participant list is always empty; ratings enter only through filled forms whose provenance must be `owner-run` or `synthetic-test`; exports state their provenance, only all-owner-run exports are marked eligible as human evidence, and the tool never writes the protocol's human-evidence record. Tests use `synthetic-test` forms only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Prepare a blinded, randomized trial package (Priority: P1)

The project owner wants to run the listening study that the frozen MG-145 preregistration describes. They pick
the original prompts, the arms (for example A0 and A1), the generation seeds and the number of rater slots. The
tool renders every (arm, prompt, seed) piece with the same offline renderer and instrument set, trims all of them
to the same length with a short fade, matches their RMS loudness to one target (lowering the gain only when the
peak would exceed the ceiling), gives each stimulus a random code, writes the code-to-arm key into a separate
sealed file, and builds one stimulus order per rater slot: randomized independently per rater with no two
consecutive stimuli sharing a prompt. The manifest lists codes, files, durations, prompts, schedules and the
preregistered rating scales, and never names arms or seeds. It lists rater slots, not participants.

**Why this priority**: The acceptance criterion requires a trial manifest; blinding and order rules come from the
preregistration.

**Independent Test**: for 2 arms x 3 prompts x 1 seed and 4 rater slots, every stimulus has the same length and
an RMS within 0.05 dB of the target (or is reported as peak-limited); codes are unique and never contain arm ids;
each schedule contains every code once with no consecutive shared prompt; orders differ between raters; the
manifest contains no arm, seed or participant; repeated builds are identical.

**Acceptance Scenarios**:

1. **Given** stimuli rendered with different instrument sets or lengths, **Then** `blind.mixed_instruments` / `blind.unequal_length`.
2. **Given** a missing or duplicate (arm, prompt, seed) stimulus, **Then** `blind.incomplete_set`.
3. **Given** a design where no order avoids consecutive shared prompts (one prompt, two arms), **Then** `blind.order_infeasible`.
4. **Given** the optional reverse-pairs order, **Then** every second rater hears the reversed order of the previous one and every arm's mean position is exactly the centre.

---

### User Story 2 - Rating forms and data export (Priority: P1)

Each rater slot gets a blank form (CSV) with the two preregistered 7-point questions (R1 coherence, R2 match to
the written description), one row per stimulus in that rater's order, the prompt text, and a provenance line.
Filled forms are imported and validated (right rater, every code at its position, ratings 1..7, provenance
`owner-run` or `synthetic-test`). Only when every rater slot has a complete form is the key joined with the
ratings into a long-format export (CSV and JSON). The export states its provenance; only owner-run data are
eligible as human evidence, and the tool never writes the protocol's human-evidence record.

**Acceptance Scenarios**:

1. **Given** a blank or partly filled form, a rating of 8, the wrong rater or an unknown provenance, **Then** `blind.bad_form`.
2. **Given** forms for only some rater slots, **Then** `blind.not_locked` and the key stays sealed.
3. **Given** complete synthetic test forms, **Then** the export has one row per rating, provenance `synthetic-test`, `humanEvidenceEligible = false` and a note that it is not human evidence.

---

### User Story 3 - Write the package to disk (Priority: P2)

The owner writes the package to a folder: `manifest.json`, `stimuli/<code>.wav`, `forms/<rater>.csv` and
`sealed/key.json`, plus an analysis plan that repeats the preregistered analysis.

**Acceptance Scenarios**:

1. **Given** a package, **When** written, **Then** all files exist and each WAV has the trimmed length and the hash recorded in the manifest.

### Edge Cases

- A piece with no notes or a silent render: `blind.silent_stimulus` (cannot be loudness-matched).
- Design limits: 1..200 prompts, 2..8 arms, 1..10 seeds, 1..500 rater slots, 1..600 s trim, target -60..-6 dBFS, ceiling -20..0 dBFS, fade 0..5 s and shorter than the trim, at most 2 000 stimuli: otherwise `blind.bad_design`.
- Two response sets for the same rater: `blind.duplicate_rater`.
- The tool never reads the sealed holdout prompt file; prompts are supplied by the owner when the study runs.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The design MUST name the study, prompts (id, original text), arms, seeds, rater slots, trim length, RMS target, peak ceiling, fade, randomization seed and order mode, and MUST be validated.
- **FR-002**: Every stimulus MUST be rendered by the project's offline renderer (one instrument set), trimmed (or padded) to exactly the trim length with a linear fade-out, and RMS-matched to the target; if the peak would exceed the ceiling the gain is lowered and the stimulus is marked peak-limited.
- **FR-003**: Codes MUST be drawn from the randomization seed (6 characters from an alphabet without vowels and without 0/1/2/5/6/8) and be unique; the key (code -> arm, prompt, seed, gain) MUST be separate from the manifest.
- **FR-004**: Each rater schedule MUST contain every stimulus once, be randomized independently per rater (independent mode, preregistered) or reversed for every second rater (reverse-pairs mode), and never place two stimuli of the same prompt next to each other; the package MUST report each arm's mean position and the largest deviation from the centre.
- **FR-005**: The manifest MUST contain codes, files, durations, RMS, WAV hashes, prompts, schedules, scales, loudness method, instrument set, an empty participant list and the rater slot count, and MUST NOT contain arm ids, seeds or the key.
- **FR-006**: Rating forms MUST carry the preregistered scales R1 and R2 (7 levels) word for word, the rater slot, one row per stimulus in schedule order with the prompt text, and a provenance line.
- **FR-007**: Form import MUST validate rater, codes, positions, ratings (1..7) and provenance (`owner-run` | `synthetic-test`).
- **FR-008**: Data export MUST require complete forms for every rater slot, join with the key, produce long-format CSV (rater, position, code, arm, prompt, seed, R1, R2) and JSON with provenance, eligibility (owner-run only) and the preregistered analysis plan.
- **FR-009**: Errors: `blind.bad_design`, `blind.render_failed`, `blind.silent_stimulus`, `blind.incomplete_set`, `blind.mixed_instruments`, `blind.unequal_length`, `blind.order_infeasible`, `blind.bad_form`, `blind.not_locked`, `blind.duplicate_rater`.
- **FR-010**: The tool MUST NOT create participants or ratings, MUST NOT modify `docs/protocol/human-evidence.json` or the frozen preregistration, MUST NOT read the holdout prompt file, and runs offline without a GUI toolkit.

### Key Entities

- **StudyDesign**, **Prompt**, **RatingScale**, **PreparedStimulus**, **RaterSchedule**, **StudyPackage**, **Rating**, **ResponseSet**, **DataExport**.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of prepared stimuli have the trim length and RMS within 0.05 dB of the target unless marked peak-limited.
- **SC-002**: 100% of schedules contain every code once with no consecutive shared prompt; manifests contain no arm id, seed or participant.
- **SC-003**: Every invalid form case is refused; exports exist only after all rater slots are complete and are labelled by provenance.
- **SC-004**: The preregistered scale wording in forms matches the frozen preregistration exactly.

## Non-Goals

- Running the study, recruiting raters, collecting or reporting ratings (MG-285 and the owner).
- Statistical analysis of real ratings (preregistered plan restated only).
- ITU-R BS.1770 loudness measurement; the tool matches RMS and says so.

## Assumptions

- The MG-145 preregistration v1 (frozen) defines arms, scales, blinding and the analysis plan; this feature implements its blinding and ordering rules without amending it.
- Register sources S037/S038 (ITU-R listening-test recommendations) and S034 (critique of listening-based evaluation of generative music) inform blinding and randomization practice; S040 (reliability) informs later analysis.
