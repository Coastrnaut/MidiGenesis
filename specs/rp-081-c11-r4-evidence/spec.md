# Feature Specification: Evidence C11-R4 (separate infrastructure and format failures from task failures)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-081, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-081 (`docs/lab/paper/ledger.json`), "Evidence C11-R4", priority P2, baseline
3 verified / 1 direct (ledger, progress field and matrix agree). Reason C11-R4 (narrowed): "Because separating
infrastructure/API and output-format failures from task failures prevents them being read as model-quality
differences."

## Context and baseline

Claim C11: a provider-neutral layer enables scoped local-versus-remote comparison (design rationale). In
`claim-evidence-matrix.csv` C11-R4 has 3 counted links: StableToolBench (doi:10.18653/v1/2024.findings-acl.664,
indirect per review), Chen et al. (doi:10.1162/99608f92.5317da47, Sec 3.5 Table 4, direct per review) and Tam et al.,
Let Me Speak Freely? (doi:10.18653/v1/2024.emnlp-industry.91, indirect per re-review). In `lit/C11.json` the worker
fields label all three "direct": a mismatch with the review labels, which win (lead's standing decision). Contrary items:
Atil et al. (arxiv:2408.04667, run-to-run nondeterminism) and Cemri et al. (arxiv:2503.13657, same surface failures
from different root causes).

The round-2 review judged the note "follows; numbers (10% to 70%) match". The first review also flagged non-scholarly
industry rebuttals of Tam et al. as uncountable but a reason to treat its effect sizes as contested.

No scout round 3 candidate targets C11-R4: there is no `candidates/scout-*/C11-R4.json`, and the two
`scout-contra/C11.json` entries target C11-R1 and C11-R2.

Definitions are inherited from `specs/rp-001-evidence-round2`, with the lead's standing decision for C10-C12: direct
= mechanism tested in LLM agents or applications; review directness labels win over worker fields.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: When review rounds disagree on a label, which one is the review label? → A: The latest reviewer recorded in the
  matrix `reviewer` column (StableToolBench: independent-review-1, indirect; Chen et al. and Tam et al.:
  independent-rereview-a, direct and indirect).
- Q: Is the worker value overwritten or kept beside the review value? → A: `directness` takes the review label;
  the worker's value moves to `directness_worker`; a `lead_fix`-style `change` note cites the standing decision.
- Q: StableToolBench tests tool-using LLM agents, which may meet the C10-C12 "direct" definition; does this task upgrade
  it? → A: No. Review labels win (standing decision); the screening row flags it for the lead's re-review as a possible
  "direct" under the C10-C12 definition.
- Q: May the note mention that Tam et al.'s effect sizes are contested, given the rebuttals are non-scholarly? → A: The
  note cites no non-scholarly source; it limits Tam et al. to what its locator shows (parsing errors are separable from
  format-related accuracy effects) and does not use its effect sizes.
- Q: (Lead decision) Where are cached PDFs kept and how is the query trail recorded? → A: `docs/pdf/` (gitignored;
  `out/paper-cache` legacy fallback); the empty-candidate check goes to `lit/search-log-C11.jsonl` tagged `RP-081`. No
  `no_direct_search` is needed (Chen et al. is direct).
- Q (checklist review 2026-12-03): Do later review rounds and red-team merges change this feature's targets? → A: No.
  The FRs and SCs here judge what RP-081 delivered (the label reconciliation against the matrix at that time, the
  empty-candidate log and the note as first written). Review round 3 later relabelled StableToolBench and Tam et al.
  direct (Tam et al. with verdict partial), merged HAL (`merged_from: "rereview-RP-081"`), and the RP-148 red team
  merged Reddy, Fraile Navarro et al. and Who&When (`merged_from: "redteam-RP-148"`); the latest matrix reviewer then
  defines the review label. Those changes and the rewritten note are governed by their review files
  (`lit/review-round3-C11.json`..`review-round7-C11.json`). The 4-sentence `argument_note` limit applies to the note as
  first written; FR-001's counts are judged on the reviewed state in `claim-evidence-matrix.csv` (C11-R4 after round 7:
  3 counted, 3 direct).
- Q (checklist review 2026-12-03): How are the SCs checked? → A: SC-001 compares each counted C11-R4 link's
  `directness` in `lit/C11.json` with its row in `claim-evidence-matrix.csv`; SC-002 counts matrix rows with `counted`
  True and `directness` direct; SC-003 counts sentences of the note and checks each named work against the C11-R4 links
  and contrary items; SC-004 is the RP-081 line in `lit/search-log-C11.jsonl` and `git status` showing no other file
  changed by this task.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Directness labels match the review (Priority: P1)

The integration lead needs the C11-R4 entries in `lit/C11.json` to carry the review's directness labels, so that the
argument node and the manuscript do not count 3 direct links where the review counts 1.

**Why this priority**: A label mismatch inflates the reason's strength in any tool that reads `lit/C11.json`.

**Independent Test**: Each counted C11-R4 link's `directness` equals its matrix label; changed links keep the worker's
value in `directness_worker`.

**Acceptance Scenarios**:

1. **Given** StableToolBench and Tam et al. labelled "direct" by the worker and "indirect" by the review, **When**
   reconciled, **Then** `directness` becomes "indirect" and `directness_worker` holds "direct".
2. **Given** Chen et al. labelled "direct" by both, **Then** it is unchanged.

### User Story 2 - The argument note follows from counted links and concedes its limits (Priority: P1)

**Independent Test**: The note has at most 4 sentences, names only counted links or listed contrary items, and concedes
nondeterminism (Atil et al.) and root-cause ambiguity (Cemri et al.); it does not present Tam et al.'s effect sizes as
settled.

**Acceptance Scenarios**:

1. **Given** the current note, **When** checked, **Then** it is left unchanged (recorded as verified) or rewritten with
   `argument_note_revision` raised.

### User Story 3 - The empty candidate set is logged (Priority: P2)

**Independent Test**: An `RP-081` entry in `lit/search-log-C11.jsonl` or `lit/screening-C11.csv` states that 0 scout
candidates exist for C11-R4, with the folders checked.

### Edge Cases

- A scout file for C11-R4 appears before Phase B: the RP-078 merge procedure applies.
- Relabelling leaves only 1 direct link: the reason still meets "at least 1 direct", so no no-direct closure is needed.
- C11-R4 meets 3/1; no new searches are run unless a counted link is dropped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C11-R4 MUST keep at least 3 verified full-text counted links and at least 1 direct link (current 3/1).
- **FR-002**: Each counted link's `directness` MUST equal its review label; changed values keep the worker's value in
  `directness_worker`.
- **FR-003**: The `argument_note` MUST be at most 4 sentences, cite only counted links or listed contrary items, and
  concede nondeterminism and root-cause ambiguity.
- **FR-004**: The absence of scout candidates for C11-R4 MUST be logged with the folders checked, tagged `RP-081`.
- **FR-005**: Writes MUST be limited to `lit/C11.json`, `lit/search-log-C11.jsonl` and `lit/screening-C11.csv`; no git
  writes; `.specify/feature.json` untouched.
- **FR-006**: Changed fields MUST stay unreviewed until the lead's re-review; the task ends "implemented, awaiting
  re-review".

### Key Entities

- **Reason C11-R4**: id, text, revised text, status (narrowed), links, contrary, argument note.
- **Directness label**: worker value, review value, reconciled value.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 counted links carry the review's directness label (expected: 1 direct, 2 indirect).
- **SC-002**: C11-R4 ends with 3 or more counted links and 1 or more direct links.
- **SC-003**: The note has 4 or fewer sentences; 100% of works named are counted links or listed contrary items.
- **SC-004**: 1 logged entry confirms the empty candidate set; 0 files written outside the three permitted lit files.

## Assumptions

- The matrix row labels are the review labels (round-1 review and re-review a for these three links).
- No new link is merged, so `music_domain` is not added here.
- Implementation starts only after the lead's "proceed".
