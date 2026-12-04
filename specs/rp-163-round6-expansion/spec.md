# Feature Specification: RP-163 Round 6 expansion: fully autonomous features, scriptable studio CLI, evidence release

**Feature Branch**: `research/paper` (research ledger feature RP-163; no new branch)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Owner requests 2026-12-03 (verbatim): "redesign the round6 speckit list and features so its more than just 60, design new research backed features that can add value to the paper and are good engineering, upgrade the round 6 deliverable to something meaningful"; "the feautres need to be fuly autonoumous"; "for the experiments and things, make the studio have a cli so things can be scripted by the claude session to execution exeperiments".

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults.

- Q: Is the "about 180-195 features" band a pass condition? → A: No; the binding gate is more than 60 features and 0 validator errors; the band is a target reported as observed.
- Q: What counts as a "clear defect" that RP-163 may fix in a block file? → A: Only an import failure, a validator error, a DOI that fails Crossref where the correct DOI is verified, a banned word, or an attribution line; content, scope and design are never changed; every edit is reported.
- Q: How are the 10 DOIs for the spot-check chosen? → A: Deterministically: the first DOI cited in each present block file (a0..a9 in filename order), topped up from the base tables to 10; each is checked at the Crossref works endpoint (never OpenAlex) for existence, first-author family name and year.
- Q: Is the a9 block included if another agent is still writing it? → A: Included only if the file exists and imports at implement time; it is never edited; its absence is reported, not an error.
- Q: Must every theme in the theme table (not only T1-T14) have a feature? → A: Yes; the validator checks theme sections in the plan for every present theme, and implement adds a one-off count check that every present theme has at least one feature (no validator edit in this feature).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Owner decides on an expanded, meaningful Round 6 (Priority: P1)

The owner opens the Round 6 plan and sees well over 60 research-backed features organised in themes, ending in one
named deliverable, the Round 6 evidence release: every reason of every paper claim is backed by a preregistered,
autonomously executed experiment or by a shipped, tested instrument, and results flow into the paper's tables.

**Why this priority**: It is the owner's primary request; without it the round stays at 60 features with no clear end
product.

**Independent Test**: count the features in the proposal (must exceed 60), read the plan's deliverable section, and
confirm every gapped inventory reason is mapped to at least one feature.

**Acceptance Scenarios**:

1. **Given** the rendered proposal, **When** the features are counted, **Then** there are more than 60 (target band
   about 180-195, not a gate) and every theme present in the theme table has at least one feature.
2. **Given** the inventory of 80 claim reasons, **When** coverage is checked, **Then** every reason with a gap is
   served by at least one feature.
3. **Given** the plan, **When** read, **Then** it names the Round 6 evidence release, its contents and the feature that
   produces it.

---

### User Story 2 - Engineering agent completes any feature with no human step (Priority: P1)

An engineering agent picks any Round 6 feature and can finish it end to end without owner approval, spending, a live
model, a listening judgement or a participant.

**Why this priority**: The owner requires full autonomy; a single owner-gated feature stalls a batch.

**Independent Test**: the validator rejects any feature whose cost is not offline, that has a blocker, whose
real-validation state is not "not applicable", or whose scope or acceptance contains owner-run wording.

**Acceptance Scenarios**:

1. **Given** every proposal record, **When** validated, **Then** cost is offline, blocker is empty and no banned
   owner-run wording appears.
2. **Given** every experiment entry, **When** validated, **Then** its cost class is offline.
3. **Given** a feature that names a paid or live-local arm, **When** read, **Then** that arm is described only as an
   optional extension that is not part of pass.

---

### User Story 3 - A Claude Code session scripts and runs experiments through a studio CLI (Priority: P1)

A Claude Code session runs any Round 6 experiment by calling the studio's command line only, with machine-readable
input and output, stable exit codes and a batch or script mode.

**Why this priority**: Owner request three; it makes the evidence release re-executable without the GUI.

**Independent Test**: the validator confirms every experiment feature depends (directly or transitively) on the studio
CLI core feature R6-061.

**Acceptance Scenarios**:

1. **Given** the proposal, **When** dependencies are walked, **Then** every experiment feature reaches R6-061.
2. **Given** the plan, **When** read, **Then** it states the scriptable studio CLI rule.

---

### User Story 4 - Research lead trusts the cited basis (Priority: P2)

The research lead spot-checks the research basis cited by the feature blocks and finds the cited works exist.

**Independent Test**: 10 DOIs sampled across the blocks resolve through Crossref with matching title and year.

**Acceptance Scenarios**:

1. **Given** 10 DOIs drawn from at least 8 different blocks, **When** queried at Crossref, **Then** each resolves and
   the first author and year match the citation text; any mismatch is fixed or reported.

### Edge Cases

- A block file written concurrently by another agent (a9) is absent or does not import: the proposal renders without
  it and the report says so; the RP-163 agent never edits it.
- A block declares a theme with no feature, an unresolved predecessor or a cycle: the validator reports it by name;
  only clear defects in blocks are fixed and every edit is reported.
- Theme numbers T1-T30 have gaps because a block is absent: allowed; every present theme must have a feature and a
  plan section.
- A DOI does not resolve at Crossref: it is retried at DataCite (arXiv and data DOIs are registered there); if it
  still fails or the metadata do not match, the citation is corrected only if the right DOI is verified, otherwise
  reported as a defect for the block owner.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The proposal MUST contain more than 60 features (target about 180-195, not a gate) generated from the base tables
  plus every importable block module, rendered deterministically into the four artefacts (ledger proposal, prompts,
  experiment preregistration, plan).
- **FR-002**: Every feature MUST have cost "offline", no blocker, real-validation "not applicable", and no owner-run
  wording in scope or acceptance; every experiment entry MUST have cost class "offline".
- **FR-002a**: Every theme present in the theme table MUST have at least one feature.
- **FR-003**: Every experiment feature MUST depend transitively on the studio CLI core R6-061; each experiment MUST be
  owned by exactly one experiment feature and vice versa.
- **FR-004**: Every gapped inventory reason (inventory rows with gap type other than "none") MUST be served by at
  least one feature, and the plan MUST map each of them.
- **FR-005**: The prompts file MUST hold, for every feature in order, a brief and exactly eight Spec Kit prompts
  (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
- **FR-006**: The plan MUST name the Round 6 evidence release deliverable, the full-autonomy rule and the scriptable
  studio CLI rule, and give every present theme a section with hypothesis, falsifier, baselines and ablations, cost
  class, why worth building and results back to the paper; its summary counts MUST match the rendered proposal.
- **FR-007**: The validator MUST report 0 errors on the rendered artefacts.
- **FR-008**: 10 DOIs cited in the blocks MUST be spot-checked against Crossref (never OpenAlex); sampled as the
  first DOI of each present block file, topped up from the base tables; results recorded in status.md. Each lookup
  sends only the DOI (read-only GET, generic client name, no user data, credentials or project details).
- **FR-009**: RP-163 MUST be recorded in the Round 6 research ledger with the same entry schema as RP-158..RP-162,
  status implemented_awaiting_review and an evidence list.
- **FR-010**: The feature MUST NOT change product code, build files, tests, MG specs, the paper directory or the
  concurrently written a9 block; only clear defects in other block files may be fixed, each edit reported.

### Key Entities

- **Feature record (R6-NNN)**: pending ledger record with kind, theme, cost, predecessors, files, paper reasons,
  experiments, prompt anchor.
- **Experiment entry (E-NN)**: preregistration with the 16 required fields, cost class and owning feature.
- **Theme (T-N)**: group of features tied to claim reasons, with the six plan fields.
- **Block module**: one table file adding themes, features and experiments in its own id range.
- **Research ledger entry (RP-163)**: id, title, kind, priority, acceptance, status, evidence, blockers, spec,
  progress.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Validator output: 0 errors.
- **SC-002**: Feature count > 60 (gate); observed feature and experiment counts reported against the target band
  (about 180-195 features, about 50-55 experiments), which is not a pass condition.
- **SC-003**: 100% of features offline with no blocker; 100% of experiment features reach R6-061.
- **SC-004**: Gapped reasons covered = gapped reasons total (79 of 79 at the current inventory).
- **SC-005**: Prompt sections = feature count, each with 8 prompts in order.
- **SC-006**: 10 of 10 spot-checked DOIs resolve at Crossref with matching first author and year (or every mismatch
  is fixed or reported).
- **SC-007**: Quality-gate scan of the changed files is clean (no attribution lines, no banned words).

## Assumptions

- The block modules a0-a8 written by design agents are the expansion; RP-163 integrates, validates and records them
  rather than redesigning them.
- Rendering and validation tools already exist (from RP-160..RP-162) and enforce the autonomy and studio-CLI rules.
- Round 6 stays backlog until the owner starts it; RP-163 proposes, engineering builds.
- Proposal content treats metrics as diagnostics only: no listening judgements, no participants, nulls and contrary
  results reported (golden principles in the plan narrative).
- Research-only feature: no native build; checks are the Python renderer, validator and Crossref spot-check.
- Persist step to the Spec Kit feature pointer is skipped by instruction (shared checkout); the feature directory is
  passed explicitly.
