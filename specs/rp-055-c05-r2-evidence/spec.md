# Feature Specification: Evidence C05-R2 (bounded edit actions)

**Feature Branch**: `research/paper` (no MG ID; research ledger feature RP-055, umbrella `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-055 Evidence C05-R2 (P1). Reason C05-R2 'Because edits expressed as range- or
diff-bounded actions can be applied and checked mechanically and, in two code-repair studies, resolved more tasks than
whole-file rewrites; not shown for JSON tool calls, and whole-file generation can win for non-local edits'. Baseline 2
verified links (SWE-agent direct per matrix, SWE-bench indirect). Raise to >=3 verified links; merge and verify
scout-llm candidates (Diff-XYZ arXiv 2510.12487 supports; Cheng et al. arXiv 2604.27296 contrary, same study as the
contrary already present doi:10.18653/v1/2026.findings-acl.1483). Research only."

## Context and baseline

- Ledger: RP-055, kind evidence, priority P1 (fewer than 3 links), baseline verified 2, direct 1, status in_progress.
- Counted links (claim-evidence-matrix.csv rows 60-61): SWE-agent (labelled direct), SWE-bench (indirect).
- Existing contrary entries (4): CodeAct, "Let Me Speak Freely?", Andrejev 2026 (diffs vs whole files), Cheng et al.
  (Findings ACL 2026, verified in round 2 as the strongest contrary).
- Candidates: `lit/candidates/scout-llm/C05-R2.json` (Cheng et al. arXiv preprint, proposed contrary; Diff-XYZ,
  proposed support). No scout-contra entry targets C05-R2.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Does Diff-XYZ (diff application and generation accuracy, no task resolution) pass the "why" test for C05-R2? → A:
  Yes, as an indirect link for the clause "can be applied and checked mechanically", if its locator confirms that
  content-anchored edit formats are applied more reliably; it must not be cited for "resolved more tasks".
- Q: If Diff-XYZ fails verification, does the worker search for a replacement third link? → A: Only within the
  no-direct search trail; any new hit is logged in screening as a lead candidate and not merged in this feature (merges
  come from scout candidates only, per the brief).
- Q: How is the Cheng et al. preprint (arXiv 2604.27296) recorded given the published contrary entry already present?
  → A: Skipped as a duplicate (screening decision "exclude: duplicate of doi:10.18653/v1/2026.findings-acl.1483");
  the existing contrary entry gains the missing `arxiv` identifier, no other change.
- Q: Which count of direct links applies after implement? → A: The umbrella definition: SWE-agent stays labelled
  "direct" in the matrix (discrepancy reported), but the reason has no music link, so `no_direct_search` is required.
- Q: Where may the no-direct searches run? → A: OpenAlex (key as bearer header) and Crossref, at least 6 queries,
  covering symbolic-music editing by LLMs, bar-range or infilling edits, and ABC/MIDI edit formats.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Reason reaches 3 verified links (Priority: P1)

The integration lead needs C05-R2 raised from 2 to at least 3 verified full-text links, so a reviewer asking "why do
bounded edits help?" does not meet a two-study reason.

**Why this priority**: C05-R2 is the only C05 reason below the 3-link target; it is P1 in the ledger.

**Independent Test**: Read C05-R2 in `lit/C05.json`: at least 3 links, each merged link verified (identity, cached
PDF sha256, locator) with `revision: 3` and `merged_from`.

**Acceptance Scenarios**:

1. **Given** the Diff-XYZ candidate, **When** identity, hash and locator are verified and its finding passes the
   "because" and "why" tests for C05-R2, **Then** it is merged with `merged_from: "scout-llm"`; otherwise it is dropped
   and logged, and the reason stays at 2 links with the shortfall recorded.
2. **Given** the Cheng et al. preprint, **When** screened, **Then** it is skipped as a duplicate of the published
   contrary already present (counted once; published version preferred) and the skip is logged.

### User Story 2 - Argument note reflects the anchoring concession (Priority: P1)

The lead needs the argument note to say how the links jointly entail the reason and to keep conceding that the
advantage depends on how edits are anchored.

**Independent Test**: Note of at most 4 sentences; cites only counted or newly merged links; names Cheng et al. (or a
stronger contrary) as conceded counterevidence.

**Acceptance Scenarios**:

1. **Given** a merged Diff-XYZ link, **When** the note is rewritten, **Then** it states what Diff-XYZ adds (format
   dependence of applying and generating diffs) without claiming a general win over regeneration.

### User Story 3 - Directness recorded honestly (Priority: P2)

If no link tests bounded edits on symbolic music or LLM music generation, the lead needs a `no_direct_search` trail.

**Independent Test**: Either a direct link by the umbrella definition, or `no_direct_search` with at least 6 logged
queries across at least 2 sources.

### Edge Cases

- A candidate supports the reason only weakly (diff understanding rather than task resolution): it may be merged as
  indirect only if it passes the "why" test; otherwise it is excluded with the reason.
- Fewer than 3 links survive: the reason stays at its verified count, the shortfall and searches are recorded, never
  padded.
- The matrix labels SWE-agent "direct" though it is not music: the label discrepancy is reported to the lead; the worker
  does not relabel counted links.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each scout candidate targeting C05-R2 MUST be screened and merged, skipped as duplicate, or dropped, with
  the decision and reason in the screening log.
- **FR-002**: A merged candidate MUST pass identity (OpenAlex or Crossref/arXiv), cached-PDF sha256 in `docs/pdf`, and a
  locator read by the worker.
- **FR-003**: A merged entry MUST keep all candidate fields and add `revision: 3` and `merged_from: "scout-llm"`.
- **FR-004**: Preprint and published versions of one study MUST be counted once; a skipped duplicate adds its missing
  identifier (e.g. `arxiv`) to the existing entry.
- **FR-011**: Diff-XYZ, if merged, MUST be cited only for mechanical applicability and format dependence, not for task
  resolution.
- **FR-012**: New works found during the no-direct search MUST be logged in screening as lead candidates, not merged.
- **FR-005**: Directness MUST follow the umbrella definition (symbolic music or LLM music generation).
- **FR-006**: The argument note MUST be at most 4 sentences, follow only from counted or newly merged links, and concede
  or answer the strongest counterevidence.
- **FR-007**: Without a direct link, C05-R2 MUST carry `no_direct_search` backed by at least 6 logged queries across at
  least 2 sources.
- **FR-008**: Implement writes only `lit/C05.json`, `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`; quotes under
  15 words; open access only.
- **FR-009**: Merged links remain unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-010**: Research only: no product code, no MG IDs, no provider spend, no git writes by the worker.

### Key Entities

- **Reason entry (C05-R2)**, **Link**, **Contrary entry**, **Screening record**, **Search-log line**: as defined in
  `specs/rp-001-evidence-round2/data-model.md`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C05-R2 has at least 3 verified full-text links, or exactly its verified count with the shortfall and
  searches recorded.
- **SC-002**: A `no_direct_search` trail of at least 6 queries across at least 2 sources (no music link is expected),
  unless a verified direct link is found.
- **SC-003**: Both C05-R2 candidates have a screening decision with a reason.
- **SC-004**: The argument note has at most 4 sentences and names the conceded counterevidence.
- **SC-005**: 0 sha256 mismatches among merged entries.

## Assumptions

- Candidate files are read-only inputs.
- `docs/pdf/` holds the reading copies; recorded hashes are of those files.
- Re-review and `tools/integrate.py` are the lead's steps.
- Implement starts only after the lead's "proceed".
