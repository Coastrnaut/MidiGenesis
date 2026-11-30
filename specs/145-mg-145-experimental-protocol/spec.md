# Feature Specification: MG-145 Experimental protocol

**Feature Branch**: `main` (spec directory `145-mg-145-experimental-protocol`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-145 Experimental protocol: Define original seed prompts, holdout set, baselines, ablations, blinded listening and statistical analysis before tuning. Acceptance: Versioned preregistration, reproducibility manifest and separate human evidence."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How is a change to a frozen version detected? → A: A version index records, for each frozen version, the SHA-256 of its file content (line endings normalised); any mismatch fails validation. Draft versions are not hashed.
- Q: Who freezes version 1, and when? → A: The lead session freezes version 1 in this feature, before any round-2 tuning feature (MG-273 onward) runs; the owner may supersede it with version 2 at any time, and the record says it was frozen by the lead session, not approved by the owner.
- Q: What counts as a tuning artifact "referencing" a holdout prompt? → A: Files under the tuning paths declared in the preregistration that contain a holdout prompt identifier as a whole word, or a holdout prompt's normalised text (lowercase, whitespace collapsed); the holdout file itself and the preregistration are excluded.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A frozen preregistration before any tuning (Priority: P1)

The owner and reviewers need the round-2 evaluation fixed in writing before anyone tunes strategies,
prompts or metrics: hypotheses, primary and secondary outcomes, the arms being compared (baselines and
ablations), sample sizes and the statistical analysis, so that later results cannot be explained by
choosing the analysis after seeing the data.

**Why this priority**: Every later evaluation feature (blind listening, human study, comparative
benchmark, metric validity) depends on a protocol that predates tuning; without it, reported
improvements are not credible.

**Independent Test**: Validate the preregistration: it passes when complete; a frozen version whose
content is changed afterwards is refused, naming the version; a new change is accepted only as a new
version that records what changed and why.

**Acceptance Scenarios**:

1. **Given** the preregistration, **When** it is validated, **Then** it names at least one hypothesis per primary outcome, every outcome maps to a registered metric or to a human rating scale, every arm is defined, and the analysis plan states the test, the significance level, the multiple-comparison correction and the minimum sample size per comparison.
2. **Given** a frozen version, **When** any of its content is changed, **Then** validation fails naming the version and instructs that a new version be created.
3. **Given** a new version, **When** validated, **Then** it must reference its predecessor and carry a change rationale; earlier versions remain unchanged.

---

### User Story 2 - A sealed holdout of original prompts (Priority: P1)

Evaluators need original seed prompts split into a tuning set and a holdout set, with the holdout
committed by a cryptographic hash before tuning, and an automatic guarantee that tuning material never
references holdout prompts.

**Why this priority**: Tuning on the test prompts would make held-out results meaningless.

**Independent Test**: The holdout file's hash matches the commitment in the frozen preregistration;
editing one holdout prompt makes validation fail; a tuning artifact that mentions a holdout prompt
identifier or its text makes validation fail naming the artifact.

**Acceptance Scenarios**:

1. **Given** the prompt sets, **When** validated, **Then** tuning and holdout are disjoint by identifier and by normalised text, and each prompt is original (written for this project, no lyrics, no artist or song names).
2. **Given** a changed holdout file, **When** validated, **Then** the hash mismatch is reported.
3. **Given** a tuning artifact that references a holdout prompt, **When** validated, **Then** the leak is reported with the artifact path.

---

### User Story 3 - Reproducible runs and separate human evidence (Priority: P2)

Anyone re-running an experiment needs a reproducibility manifest that pins everything that determines
the output (source revision, preregistration version, arm, prompt identifier, seed, engine/strategy
versions, metric registry version and output hashes). Human listening results must live in a
separate record that the machine pipeline can neither write nor fill in.

**Independent Test**: A manifest missing any required field is refused; the human-evidence record is
pending until an owner-run study adds results, and the checker refuses machine-authored entries in it.

**Acceptance Scenarios**:

1. **Given** a manifest, **When** validated, **Then** all required fields are present and the preregistration version it cites exists and is frozen.
2. **Given** the human-evidence record, **When** validated with no study run, **Then** it is reported as pending with zero results, and no document claims listening results.
3. **Given** a human-evidence entry marked as produced by a model or script, **When** validated, **Then** it is refused.

### Edge Cases

- A preregistration with no holdout, or a holdout smaller than the declared minimum, is refused.
- Duplicate prompt identifiers, duplicate texts across sets (after whitespace and case normalisation), and empty prompts are refused.
- An outcome that names an unknown metric identifier is refused.
- Ablation arms must each differ from their reference arm in exactly the components they declare.
- Deviations discovered after freezing are recorded as amendments in a new version, never by editing a frozen one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST keep a versioned, machine-readable preregistration containing hypotheses, primary and secondary outcomes, arms (baselines and ablations), blinding procedure, sample sizes and a statistical analysis plan with multiple-comparison control.
- **FR-002**: Once a version is frozen, its content MUST be immutable; changes MUST create a new version that references its predecessor with a rationale.
- **FR-003**: The project MUST keep original seed prompts in disjoint tuning and holdout sets; the holdout MUST be committed by hash in the frozen preregistration.
- **FR-004**: An automated check MUST refuse holdout hash mismatches and any tuning artifact that references a holdout prompt by identifier or text.
- **FR-005**: The project MUST define a reproducibility manifest format with required fields and an automated check of it.
- **FR-006**: Human listening evidence MUST be kept in a separate record that starts pending; machine-produced entries MUST be refused, and no result may be reported before an owner-run study supplies it.
- **FR-007**: Every outcome metric MUST exist in the metric registry; human outcomes MUST name a rating scale defined in the protocol.
- **FR-008**: The blinding procedure MUST state how stimuli are anonymised and ordered so that raters cannot identify the arm.

### Key Entities

- **Preregistration version**: version, status (draft or frozen), predecessor, rationale, hypotheses, outcomes, arms, blinding, sample sizes, analysis plan, holdout commitment.
- **Prompt**: identifier, set (tuning or holdout), text, intended genre/tempo hints.
- **Arm**: identifier, kind (baseline or ablation), reference arm, changed components.
- **Reproducibility manifest**: source revision, preregistration version, arm, prompt identifier, seed, engine versions, metric registry version, output hashes.
- **Human evidence record**: study identifier, status, rater count, results, provenance (owner-run).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The frozen preregistration validates; every seeded defect (edited frozen version, holdout hash mismatch, holdout leak into tuning material, unknown outcome metric, overlapping prompt sets, incomplete manifest, machine-authored human evidence) is detected, 7 of 7.
- **SC-002**: At least 40 original prompts with at least 25% in the holdout set.
- **SC-003**: 100% of outcomes resolve to registered metrics or defined rating scales.
- **SC-004**: The human-evidence record reports pending with zero results, and no project document claims listening results.

## Assumptions

- The repository is public, so the holdout is sealed by procedure (hash commitment and leak checks), not by secrecy; this limitation is documented.
- Running the human study and blind listening sessions is owner work in MG-284/MG-285; this feature defines the protocol only.
- Statistical tests are preregistered choices (for example paired non-parametric tests with Holm correction); computing them on real data belongs to the later study features.
- Prompts are written for this project and contain no copyrighted text, artist names or song titles.
