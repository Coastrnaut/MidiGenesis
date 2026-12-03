# Feature Specification: Evidence C05-R3 (validation rejects invalid proposals)

**Feature Branch**: `research/paper` (no MG ID; research ledger feature RP-056, umbrella `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-056 Evidence C05-R3 (P2). Reason C05-R3 'Because validation rejects invalid
proposals.' Baseline 3 verified links (SWE-agent guardrail direct per matrix, Self-Debug direct per matrix, Kamoi et
al. survey indirect). Merge and verify scout candidates: scout-hci links Ferdowsi CHI 2024 (indirect) and Cococo CHI
2020 (optional, human approval); scout-hci contrary EvalGen UIST 2024 (criteria drift); scout-contra tau-bench
(contrary). Research only."

## Context and baseline

- Ledger: RP-056, kind evidence, priority P2, baseline verified 3, direct 2, status in_progress.
- Counted links (claim-evidence-matrix.csv rows 62-64): SWE-agent linter guardrail, Self-Debug (both labelled direct),
  Kamoi et al. TACL 2024 (indirect). Existing contrary: Kamoi et al. Sec 5.1 (unfair comparisons).
- Candidates: `lit/candidates/scout-hci/C05-R3.json` (2 links, 1 contrary) and the tau-bench entry of
  `lit/candidates/scout-contra/C05.json` targeting C05-R3.
- Reason text is short ("same" as the original); no narrowing so far.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Does human, execution-backed validation (Ferdowsi et al.) count for "validation rejects invalid proposals"? → A:
  Yes, as an indirect link with the human-validation limitation stated; as a fourth link it is allowed because it adds
  a different method (lab study with objective correctness coding).
- Q: Does Cococo (users audition and keep or discard AI alternatives) count for C05-R3? → A: No; it shows preference-based
  approval, not rejection of invalid proposals. Excluded for C05-R3 with that reason; screened separately for C05-R4.
- Q: Which contrary entry is the strongest for C05-R3? → A: EvalGen (validators reject only what their criteria capture,
  and criteria drift), because it limits the reason as stated; tau-bench is conceded as scope (validation bounds
  damage, not task success or repeatability).
- Q: Is a direct (music) link expected? → A: No candidate is musical; the worker runs the no-direct search (at least 6
  queries over OpenAlex and Crossref: validity checks for LLM-generated ABC/MIDI/notation, constrained decoding of music
  notation, symbolic music syntax errors) and records `no_direct_search` unless a verified direct study turns up, which
  is then logged as a lead candidate, not merged.
- Q: How are counted links labelled "direct" in the matrix (SWE-agent, Self-Debug) treated? → A: Labels unchanged;
  discrepancy with the umbrella definition reported to the lead.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Candidates screened against the reason's mechanism (Priority: P1)

The integration lead needs every candidate screened for whether it shows that a check rejects invalid proposals, and
only those that pass the "because" and "why" tests merged.

**Why this priority**: Two candidates are human-validation studies; merging them without that distinction would
overstate automated validation.

**Independent Test**: Screening log has one decision per candidate with a reason; merged entries carry
`revision: 3`, `merged_from` and verified hash and locator.

**Acceptance Scenarios**:

1. **Given** Ferdowsi et al. (execution evidence lets people reject wrong AI code), **When** screened, **Then** it is
   merged as indirect if the locator confirms the finding, with its human-validation limitation kept.
2. **Given** Cococo (user approval of auditioned alternatives), **When** screened, **Then** it is excluded for C05-R3
   (preference-based approval, not rejection of invalid proposals) with the reason logged.
3. **Given** any merge, **When** done, **Then** the reason may exceed 3 links only if the added link is a music study or
   a different method (umbrella rule).

### User Story 2 - Counterevidence answered (Priority: P1)

The lead needs the strongest contrary evidence (tau-bench: tool agents with rules still fail most tasks and vary
between runs; EvalGen: validators reject only what their criteria capture) recorded and answered or conceded.

**Independent Test**: Both contrary candidates are merged or dropped with reasons; the argument note concedes that
validation bounds damage but does not guarantee success.

**Acceptance Scenarios**:

1. **Given** tau-bench and EvalGen verified, **When** merged into `contrary`, **Then** the note (at most 4 sentences)
   names the strongest one and answers or concedes it.

### User Story 3 - Directness recorded honestly (Priority: P2)

**Independent Test**: A link that tests validation on symbolic music or LLM music generation, or `no_direct_search`
with at least 6 queries across at least 2 sources.

### Edge Cases

- Cococo is also proposed for C05-R4: a work may serve two reasons but is screened separately for each.
- Ferdowsi is also proposed for C05-R1: screened per reason; the R1 decision does not decide R3.
- A cached hash mismatch or unreadable locator: dropped and logged.
- Counted links labelled "direct" though they are code studies: discrepancy reported, not relabelled.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the 4 C05-R3 candidates MUST receive a screening decision with a reason.
- **FR-002**: A merged candidate MUST pass identity, cached-PDF sha256 and locator checks done by the worker.
- **FR-003**: Merged entries MUST keep all candidate fields and add `revision: 3` and `merged_from`.
- **FR-004**: Works already present under C05-R3 MUST NOT be merged again.
- **FR-005**: Directness MUST follow the umbrella definition; counted links keep their labels and discrepancies are
  reported to the lead.
- **FR-011**: The argument note MUST name EvalGen as the strongest contrary (or a stronger one found) and concede the
  tau-bench scope limit.
- **FR-012**: New works found during the no-direct search MUST be logged in screening as lead candidates, not merged.
- **FR-006**: The argument note MUST be at most 4 sentences, follow only from counted or newly merged links, and concede
  or answer the strongest counterevidence.
- **FR-007**: Without a direct link, C05-R3 MUST carry `no_direct_search` (at least 6 queries, at least 2 sources).
- **FR-008**: Implement writes only `lit/C05.json`, `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`.
- **FR-009**: Merged links remain unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-010**: Research only: no product code, no MG IDs, no provider spend, no git writes by the worker.

### Key Entities

- As in `specs/rp-001-evidence-round2/data-model.md`: reason entry, link, contrary entry, screening record, search-log
  line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C05-R3 keeps at least 3 verified full-text links.
- **SC-002**: At least 1 direct link by the umbrella definition, or a `no_direct_search` trail.
- **SC-003**: 4 of 4 candidates have a screening decision with a reason.
- **SC-004**: The note has at most 4 sentences and names the strongest contrary.
- **SC-005**: 0 sha256 mismatches among merged entries.

## Assumptions

- Candidate files are read-only inputs; `docs/pdf/` holds the reading copies.
- Re-review and integration are the lead's steps; implement waits for "proceed".
