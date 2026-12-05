# Feature Specification: Evidence C11-R3 (cost and latency records expose trade-offs)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-080, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-080 (`docs/lab/paper/ledger.json`), "Evidence C11-R3", priority P2, baseline
3 verified / 2 direct (ledger, progress field and matrix agree). Reason C11-R3: "Because cost and latency records
expose tradeoffs." (status supported, revised text "same").

## Context and baseline

Claim C11: a provider-neutral layer enables scoped local-versus-remote comparison (design rationale). In
`claim-evidence-matrix.csv` C11-R3 has 3 counted links: FrugalGPT (arxiv:2305.05176, direct), Kapoor et al., AI Agents
That Matter (arxiv:2407.01502, Sec 2.3, direct) and Hybrid LLM (arxiv:2404.14618, indirect). The contrary list holds
Tran and Kiela (provider-reported token counts), HELM Sec 4.9.2 (runtime mixes serving infrastructure with the model)
and Petrov et al. (token counts not comparable across tokenizers).

The round-2 review (`lit/review-round2-C10-C11-C12-C14.json`) judged the argument note "partly follows": the counted
works show cost, not latency, trade-offs, and Hybrid LLM's "cost" is the share of calls sent to the large model. It
asked for "per-call cost records are needed to see these trade-offs; latency is recorded descriptively". The current
note in `lit/C11.json` already carries that wording; this task verifies it against the review and the counted links.

No scout round 3 candidate targets C11-R3: there is no `candidates/scout-*/C11-R3.json`, and the two entries in
`candidates/scout-contra/C11.json` target C11-R1 and C11-R2. One C11-R2 candidate, CoIn (hidden reasoning-token
counts cannot be verified by the client), bears on cost records; RP-079 verifies it and reassigns it to the C11-R3
contrary list (see Clarifications).

Definitions are inherited from `specs/rp-001-evidence-round2`, with the lead's standing decision for C10-C12: direct
= mechanism tested in LLM agents or applications; review directness labels win over worker fields.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: Is CoIn, verified under RP-079, merged into C11-R3, and as what? → A: Yes, into C11-R3 `contrary` with
  `merged_from: "scout-llm"`, `target_reason_original: "C11-R2"`, `revision: 3` and `music_domain: false`, using
  RP-079's verification record (not verified twice). Its bearing: provider-reported reasoning-token usage cannot be
  checked by the client, so cost records built from it are unverified.
- Q: Must the argument note change if it already meets the review verdict? → A: Only if CoIn is merged (then one
  clause conceding unverifiable provider-reported usage is added, `argument_note_revision` raised to 4, still at most 4
  sentences); otherwise it stays unchanged and the check is logged.
- Q: Is latency evidence searched for to restore "cost and latency" support? → A: No. The reason text stays as worded
  and the note records latency descriptively only; a latency search is outside this task's acceptance (3/2 is met) and
  is listed as a gap for the lead.
- Q: (Lead decision) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored); `out/paper-cache` is only the legacy
  fallback.
- Q: (Lead decision) Which directness labels apply? → A: Review labels win over worker fields; for C11-R3 they already
  agree (FrugalGPT and Kapoor et al. direct, Hybrid LLM indirect), which Phase B confirms and logs.
- Q (checklist review 2026-12-03): What is the "review label" in FR-003 and SC-003? → A: The `directness` value of the
  link's row in `claim-evidence-matrix.csv`, written from the latest reviewer named in its `reviewer` column (same rule
  as RP-081).
- Q (checklist review 2026-12-03): How is SC-001 decided from the note text alone? → A: A latency statement is any
  clause of the note that mentions latency, speed, response time or time to first token. It is attributed to a counted
  link when it names that link as the source of the latency finding. SC-001 holds for the note as first written by
  RP-080 when no such clause names FrugalGPT, Kapoor et al. or Hybrid LLM.
- Q (checklist review 2026-12-03): Where is the latency gap recorded for the lead? → A: In this spec (Clarification
  above), in the RP-080 lines of `lit/search-log-C11.jsonl` and `lit/screening-C11.csv`, and in the `gaps` field of
  `lit/C11.json`.
- Q (checklist review 2026-12-03): Do later review rounds and red-team merges change this feature's targets? → A: No.
  The FRs and SCs here judge what RP-080 delivered (the empty-candidate log, the label check, the CoIn placement and the
  note as first written). Review round 3 later ran a latency search (search-log lines "latency search", screening rows
  "RP-080 latency search"), merged Lumer et al. and Gu et al. (`merged_from: "rereview-RP-080"`), and revised the reason
  text and note so that remote latency is attributed to Lumer et al. (counted) and Gu et al. (partial); the RP-148 red
  team merged Rajesh et al. and Li et al. (`merged_from: "redteam-RP-148"`). Those changes are governed by their review
  files (`lit/review-round3-C11.json`..`review-round7-C11.json`). The 4-sentence `argument_note` limit applies to the
  note as first written; FR-001's counts are judged on the reviewed state in `claim-evidence-matrix.csv`.
- Q (checklist review 2026-12-03): How is OpenAlex used? → A: Only with the key from `openalex_key` sent as a bearer
  header, never printed, logged or stored. On HTTP 429 no keyless or anonymous OpenAlex call is made; Crossref,
  DataCite, the arXiv API or Europe PMC are used instead and the 429 is logged in `lit/search-log-C11.jsonl`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The argument note claims no latency evidence (Priority: P1)

The integration lead needs the C11-R3 note to state only what the counted links show: cost (and the share of calls to
a large model) trade-offs, with latency recorded descriptively, and the tokenizer and serving-infrastructure caveats
conceded.

**Why this priority**: The review's only open point for C11-R3 is an overstatement about latency; an argument node
built on it would overclaim.

**Independent Test**: The note has at most 4 sentences, names only counted links or existing contrary items, and makes
no latency claim attributed to a counted link.

**Acceptance Scenarios**:

1. **Given** the current note, **When** checked against the review verdict, **Then** it either already meets it (left
   unchanged, recorded as verified) or is rewritten to meet it with `argument_note_revision` raised.

### User Story 2 - The empty candidate set and the labels are confirmed (Priority: P2)

The lead needs a logged confirmation that no scout candidate exists for C11-R3 and that the reason's directness labels
match the review.

**Independent Test**: `lit/screening-C11.csv` or `lit/search-log-C11.jsonl` holds an `RP-080` entry stating that 0
candidates were found for C11-R3 across all scout folders; each counted link's `directness` in `lit/C11.json` equals
its label in the matrix.

**Acceptance Scenarios**:

1. **Given** a link whose worker directness differs from the review label, **When** reconciled, **Then** the review
   label is written to `directness` and the worker value kept in `directness_worker`.
2. **Given** all labels already match, **Then** no link field is changed and the check is logged.

### Edge Cases

- A scout file for C11-R3 appears before Phase B: the task follows the RP-078 merge procedure for it.
- CoIn fails RP-079's verification: nothing is merged here and the note keeps Tran and Kiela as the only
  provider-accounting concession.
- C11-R3 already meets 3/2; no new searches are run unless a counted link is dropped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C11-R3 MUST keep at least 3 verified full-text counted links and at least 1 direct link (current 3/2).
- **FR-002**: The `argument_note` MUST be at most 4 sentences, cite only counted links or listed contrary items, state
  that per-call cost records are needed to see the trade-offs, record latency descriptively only, and concede the
  serving-infrastructure and tokenizer caveats.
- **FR-003**: Each counted link's `directness` MUST match its review label; any change keeps the worker's value in
  `directness_worker`.
- **FR-004**: The absence of scout candidates for C11-R3 MUST be logged with the folders checked, tagged `RP-080`.
- **FR-005**: Writes MUST be limited to `lit/C11.json`, `lit/search-log-C11.jsonl` and `lit/screening-C11.csv`; no git
  writes; `.specify/feature.json` untouched.
- **FR-005a**: CoIn, if verified under RP-079, MUST be merged into C11-R3 `contrary` with `target_reason_original`
  and `music_domain: false`, and the note MUST then concede unverifiable provider-reported usage.
- **FR-006**: Any changed note, field or merged item MUST stay unreviewed until the lead's re-review; the task ends "implemented,
  awaiting re-review".

### Key Entities

- **Reason C11-R3**: id, text, status (supported), links, contrary, argument note.
- **Review verdict**: countable links, direct links, argument-note verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 latency statements in the note attributed to a counted link.
- **SC-002**: C11-R3 ends with 3 or more counted links and 2 direct links.
- **SC-003**: 3 of 3 counted links have directness equal to the review label.
- **SC-004**: 1 logged entry confirms the empty candidate set; 0 files written outside the three permitted lit files.

## Assumptions

- The note's current wording was revised by the review-fix pass (commit 560379dd); Phase B re-reads it before deciding.
- `music_domain` is added only to the merged CoIn item (false); existing links are not changed.
- Implementation starts only after the lead's "proceed".
