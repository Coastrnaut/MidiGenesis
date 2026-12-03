# Feature Specification: Evidence C05-R4 (traces permit error attribution)

**Feature Branch**: `research/paper` (no MG ID; research ledger feature RP-057, umbrella `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-057 Evidence C05-R4 (P2). Reason C05-R4 'Because recorded action-observation traces
allow failures to be classified and attributed by inspection, although automated attribution to a specific step is
still unreliable.' Baseline 3 verified links (ReAct indirect, MAST direct per matrix, Who&When direct per matrix).
Merge and verify scout-hci candidates: AI Chains CHI 2022 (proposed direct), Epperson et al. CHI 2025 AGDebugger
(indirect), Cococo CHI 2020 (proposed direct, music), HaLLMark CHI 2024 (optional/weak). No scout-contra entry targets
R4. Research only."

## Context and baseline

- Ledger: RP-057, kind evidence, priority P2, baseline verified 3, direct 2, status in_progress.
- Counted links (claim-evidence-matrix.csv rows 65-67): ReAct (indirect), MAST "Why do multi-agent LLM systems fail?"
  and Who&When (both labelled direct). Existing contrary: Who&When step-level accuracy (14.2%).
- Candidates: `lit/candidates/scout-hci/C05-R4.json` (4 links). Scout-hci labels AI Chains "direct" although it is a
  text-task study; by the umbrella definition only Cococo (music co-creation) can be direct.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Which candidates may be added beyond the 3 counted links? → A: Cococo (the only music study, direct) and AI Chains
  (a different method: a controlled within-subject user study of step-level inspection); at most 5 links.
- Q: What happens to AGDebugger (Epperson et al.), whose method overlaps AI Chains and whose study has no control
  condition? → A: Not added as a supporting link; its finding that trace inspection stayed laborious (2 of 8 reached
  the exact answer) is merged into `contrary` with `merged_from: "scout-hci"`, if verified.
- Q: Is AI Chains direct, as the scout proposed? → A: No; it studies text tasks, so it is merged as indirect and the
  label correction is logged in screening.
- Q: Does HaLLMark count? → A: No; it attributes authorship, not failures. Excluded with that reason.
- Q: How is Cococo's step-by-step generation (not a stored trace log) handled? → A: Merged as direct only if its
  `entailment` states the analogy (separately inspectable generation steps, not recorded traces) and the locator
  confirms that novices could attribute a discordant passage to one generated part.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A music-domain attribution link, if it holds (Priority: P1)

The integration lead needs to know whether any study shows, in symbolic music, that separately inspectable steps let
people attribute a problem to its cause, so the reason no longer rests only on text and code agents.

**Why this priority**: C05 is about musical revision diagnoses; a music link would be the only direct link by the
umbrella definition.

**Independent Test**: Cococo entry merged with `revision: 3`, `merged_from: "scout-hci"`, verified hash and locator, and
directness justified; or dropped with the reason logged.

**Acceptance Scenarios**:

1. **Given** the Cococo candidate (novices could tell which separately generated voice caused a discordant passage),
   **When** the locator is read and confirms it, **Then** it is merged as direct with its qualitative limitation kept.
2. **Given** that Cococo generates step-by-step rather than storing a trace log, **When** screened, **Then** the
   entailment states the analogy explicitly or the link is excluded.

### User Story 2 - Strongest supporting and weakest candidates sorted (Priority: P1)

The lead needs AI Chains and AGDebugger screened for the "why" test and the weak HaLLMark candidate (authorship
provenance, not failure attribution) decided.

**Independent Test**: Each of the 4 candidates has a screening decision with a reason; any fourth or fifth link is kept
only if it adds a music study or a different method (umbrella rule).

**Acceptance Scenarios**:

1. **Given** HaLLMark attributes authorship rather than failures, **When** screened, **Then** it is excluded unless its
   locator shows failure attribution.
2. **Given** AGDebugger's finding that only 2 of 8 participants steered to the exact answer, **When** verified,
   **Then** it is merged into `contrary` (inspection stays laborious) and reflected in the note.
3. **Given** AI Chains is proposed as direct, **When** merged, **Then** it is labelled indirect (text tasks) and the
   correction is logged.

### User Story 3 - Argument note keeps the step-attribution concession (Priority: P1)

**Independent Test**: Note of at most 4 sentences, cites only counted or newly merged links, concedes Who&When's low
step-level accuracy (or a stronger contrary).

### Edge Cases

- Cococo is also a C05-R3 candidate: screened separately per reason.
- A hash mismatch or unreadable locator: dropped and logged.
- Merging all 4 candidates would give 7 links: extra links beyond 3 need a music study or a different method.
- No direct link survives: `no_direct_search` with at least 6 queries across at least 2 sources.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the 4 C05-R4 candidates MUST receive a screening decision with a reason.
- **FR-002**: A merged candidate MUST pass identity, cached-PDF sha256 and locator checks done by the worker.
- **FR-003**: Merged entries MUST keep all candidate fields and add `revision: 3` and `merged_from: "scout-hci"`.
- **FR-004**: Works already present under C05-R4 MUST NOT be merged again.
- **FR-005**: Directness MUST follow the umbrella definition; a candidate's proposed label is corrected when it
  conflicts, with the correction logged.
- **FR-006**: Links beyond 3 MUST add a music study or a different method; C05-R4 ends with at most 5 links (3
  counted plus Cococo and AI Chains, if verified).
- **FR-007**: The argument note MUST be at most 4 sentences, follow only from counted or newly merged links, and concede
  or answer the strongest counterevidence.
- **FR-008**: Without a direct link, C05-R4 MUST carry `no_direct_search`.
- **FR-009**: Implement writes only `lit/C05.json`, `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`; merged links
  remain unreviewed ("implemented, awaiting re-review").
- **FR-010**: Research only: no product code, no MG IDs, no provider spend, no git writes by the worker.

### Key Entities

- As in `specs/rp-001-evidence-round2/data-model.md`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C05-R4 keeps at least 3 verified full-text links.
- **SC-002**: At least 1 direct link by the umbrella definition, or a `no_direct_search` trail.
- **SC-003**: 4 of 4 candidates have a screening decision with a reason.
- **SC-004**: The note has at most 4 sentences and names the conceded counterevidence.
- **SC-005**: 0 sha256 mismatches among merged entries.

## Assumptions

- Candidate files are read-only inputs; `docs/pdf/` holds the reading copies.
- Re-review and integration are the lead's steps; implement waits for "proceed".
