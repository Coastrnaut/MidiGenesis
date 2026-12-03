# Feature Specification: Evidence C11-R2 (per-provider capability checks)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-079, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-079 (`docs/lab/paper/ledger.json`), "Evidence C11-R2", priority P1, ledger baseline
2 verified / 1 direct (progress field and matrix now 3 / 1). Reason C11-R2 (narrowed): "Because providers and model
versions differ in which structured-output features they actually support and in the behaviour they serve under a
declared model name (differences in budget-control enforcement are documented by providers, not measured), so
declared capabilities must be checked per provider and pinned version."

## Context and baseline

Claim C11: a provider-neutral layer enables scoped local-versus-remote comparison (design rationale). In
`claim-evidence-matrix.csv` C11-R2 has 3 counted links: JSONSchemaBench (arxiv:2501.10868, direct), Chen et al.
(doi:10.1162/99608f92.5317da47, indirect) and Gao et al., Model Equality Testing (arxiv:2410.20247, indirect). Tran and
Kiela (arxiv:2604.02460) is present but uncounted ("partial"). The only contrary item is Gao et al.'s moderate
correlation between distribution distance and task accuracy. The round-2 review judged the note "partly follows": the
budget-control half rests only on provider documentation quoted by Tran and Kiela, so it must stay "documented, not
measured" unless a counted link measures it.

Scout round 3 offered four candidates:
- `candidates/scout-llm/C11-R2.json`:
  - Verma, "Why Does Structured Output Fail?" (arxiv:2610.33949, single-author 2026 preprint), scout directness
    "direct";
  - ReasonIF, Kwon et al. (doi:10.18653/v1/2026.findings-acl.1456), "indirect";
  - CoIn, Sun et al. (recorded DOI `10.18653/2026.findings-emnlp.363`, arXiv 2505.13778), "indirect";
- `candidates/scout-contra/C11.json`: ToolBeHonest, Zhang et al. (doi:10.18653/v1/2024.emnlp-main.637), proposed as
  contrary with target C11-R2.

Definitions are inherited from `specs/rp-001-evidence-round2`, with the lead's standing decision for C10-C12: direct
= the mechanism tested in LLM agents or applications; no-direct closure needs at least 6 logged queries across 2 or
more sources; argument note at most 4 sentences; 3 links is a target, not a cap.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: Does Verma's single-author 2026 preprint count as a supporting link, and is it direct? → A: Yes, if verified: it
  measures per-provider and per-alias differences in accepted request parameters and schema-validation failures in LLM
  API calls, which is the C11-R2 mechanism tested in LLM applications, so "direct" under the C10-C12 definition. Its
  preprint and single-author status go in `limitations`; its own counterevidence (validation retries let 948 of 973
  runs complete) is conceded in the note.
- Q: Does ReasonIF support C11-R2, given it tests instruction-level length compliance in open models, not provider
  budget parameters? → A: Merge as an indirect supporting link only if the locator shows per-model differences in
  compliance with stated limits or formats; its entailment is then limited to "declared or instructed limits are not
  uniformly followed across models". It never counts as a measurement of provider budget enforcement. If the
  per-model difference is not shown at the locator, drop it.
- Q: Where does CoIn go, since its finding (hidden reasoning-token counts cannot be verified by the client) bears on
  cost records more than on capability support? → A: Not under C11-R2. After verification under this task it is merged
  into C11-R3 `contrary` (`merged_from: "scout-llm"`, `target_reason_original: "C11-R2"`), and the reassignment is
  logged in the screening file under both RP-079 and RP-080. C11-R2's budget clause stays "documented, not measured".
- Q: How is CoIn's DOI handled, since the recorded `10.18653/2026.findings-emnlp.363` lacks the usual `v1/` segment and
  the record says "preprint"? → A: Resolve via Crossref (both forms) and OpenAlex W4415020634; record the DOI exactly as
  the registry resolves it. If no published record resolves, keep `version: preprint`, cite arXiv 2505.13778 and clear
  the unresolved DOI into a `doi_unresolved` field.
- Q: Does ToolBeHonest go to C11-R2 contrary? → A: Yes, as the scout targeted: a declared capability (tool calling) does
  not predict functional capability, so capability checks prevent unsupported requests, not weak answers.
- Q: (Lead decision) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored); `out/paper-cache` is only the legacy
  fallback. Bare `cache_file` names resolve against `docs/pdf/` first.
- Q: (Lead decision) Which labels apply? → A: Round-2 review labels win over worker fields; every merged link gets
  `music_domain` (false for all four); a scout directness that the implementer changes is kept in `directness_scout`.
- Q (checklist review 2026-12-03): Do later review rounds and red-team merges change this feature's targets? → A: No.
  The FRs and SCs here judge what RP-079 delivered (its four decisions, log lines and the `argument_note` as first
  written). Review rounds 3-7 (`lit/review-round3-C11.json`..`review-round7-C11.json`) later dropped ReasonIF from
  C11-R2 (screening row "RP-079 round 3": fails the why test), moved Cai et al. into C11-R2 `contrary`, and the RP-148
  red team merged Reddy and Zhang et al. (`merged_from: "redteam-RP-148"`); those changes and the rewritten note are
  governed by their review files. The 4-sentence `argument_note` limit applies to the note as first written; FR-001's
  counts are judged on the reviewed state in `claim-evidence-matrix.csv`.
- Q (checklist review 2026-12-03): What does "measures provider budget enforcement" mean? → A: The work's locator
  reports requests sent to named provider APIs with a budget parameter set (maximum output tokens, thinking or
  reasoning budget, effort level) and measures whether the served output, reported usage or billing stays within it. A
  work that only quotes provider documentation, simulates billing, or tests instruction-level length compliance (ReasonIF,
  CoIn) does not measure it.
- Q (checklist review 2026-12-03): How is SC-003's budget part judged? → A: A budget statement is any clause of the note
  about budget, token-limit or thinking-budget controls. It passes when every work it cites measures provider budget
  enforcement (above) or when it says "documented, not measured" and cites the documenting work as documentation only
  (Tran and Kiela, partial). Works named elsewhere in the note pass when they are C11-R2 links counted in the matrix,
  items merged by this task, or existing C11-R2 contrary items named as concessions.
- Q (checklist review 2026-12-03): How is OpenAlex used? → A: Only with the key from `openalex_key` sent as a bearer
  header, never printed, logged or stored. On HTTP 429 no keyless or anonymous OpenAlex call is made; identity is then
  checked on Crossref, DataCite, the arXiv API or Europe PMC and the 429 is logged in `lit/search-log-C11.jsonl`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - New candidates are verified and merged or dropped (Priority: P1)

The integration lead needs each of the four candidates checked (identity, cached full text, locator) and merged with
provenance or dropped with a logged reason.

**Why this priority**: C11-R2 has only one direct link; a verified direct link measuring per-provider differences in
request parameters and structured output would strengthen the reason, but only if it survives verification.

**Independent Test**: For each of the 4 candidates, `lit/C11.json` (C11-R2) or `lit/screening-C11.csv` shows the
outcome.

**Acceptance Scenarios**:

1. **Given** Verma or ReasonIF pass all checks, **When** merged, **Then** they enter C11-R2 `links` with all
   candidate fields, `revision: 3`, `merged_from: "scout-llm"` and `music_domain: false`; CoIn, if it passes, enters
   C11-R3 `contrary` instead.
2. **Given** ToolBeHonest passes, **When** merged, **Then** it enters C11-R2 `contrary` with
   `merged_from: "scout-contra"`.
3. **Given** CoIn's recorded DOI lacks the `v1/` segment used by ACL DOIs, **When** identity is checked, **Then** the
   DOI is corrected from the registry record, or, if no published record resolves, the work is recorded as the arXiv
   preprint with version and venue fields matching what was verified.
4. **Given** a candidate fails any check, **Then** it is not merged and the reason is logged.

### User Story 2 - The budget clause is stated only as strongly as the evidence allows (Priority: P1)

The lead needs the argument note to keep "budget-control differences documented, not measured" unless a merged link
actually measures provider-side budget enforcement.

**Independent Test**: The note's budget statement cites only works whose locator shows a measurement of provider-side
budget controls; otherwise it keeps the "documented, not measured" wording.

**Acceptance Scenarios**:

1. **Given** ReasonIF tests instruction-level length compliance in open models and CoIn simulates token inflation,
   **When** the note is updated, **Then** neither is presented as measuring provider budget enforcement.
2. **Given** ToolBeHonest merged as contrary, **When** the note is updated, **Then** it concedes that capability checks
   prevent unsupported requests, not weak answers from models that declare a capability.

### User Story 3 - Searches and decisions are logged (Priority: P2)

**Independent Test**: `lit/search-log-C11.jsonl` holds one entry per verification query tagged `RP-079`;
`lit/screening-C11.csv` one row per candidate decision.

### Edge Cases

- Verma is a single-author 2026 preprint naming model versions (e.g. GPT-5.6, Claude Sonnet 5) that the implementer
  cannot check independently: the paper's own reported configuration is recorded as reported, and the preprint status
  stated in `limitations`.
- A cached PDF hash differs from the record, or the cache file is missing in `docs/pdf/`: drop and log, or re-fetch
  from the lawful OA source and record the new hash only if the locator text still matches.
- The locator does not support the finding as paraphrased: the finding is corrected from the text read, or the
  candidate is dropped (checklist review 2026-12-03; same rule as RP-078).
- ReasonIF has no arXiv ID: identity via Crossref and the ACL Anthology page; full text from the Anthology PDF.
- A candidate fits another C11 reason better: CoIn (cost-record verifiability) is verified here and merged into C11-R3
  `contrary`, with the reassignment logged under RP-079 and RP-080.
- Contrary items never raise the counted total.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C11-R2 MUST keep at least 3 verified full-text counted links and at least 1 direct link (current 3/1).
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref, the cached PDF in
  `docs/pdf/` with its sha256, and the locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged into `links` or `contrary` per its proposed role, keeping all its
  fields, with `revision: 3`, `merged_from: "scout-<name>"` and `music_domain: true|false`.
- **FR-004**: Directness of a merged supporting link MUST be assessed under the C10-C12 definition; a changed value keeps
  the scout's value in `directness_scout`.
- **FR-004a**: CoIn, if verified, MUST be merged into C11-R3 `contrary` (not C11-R2) with `target_reason_original`
  recorded.
- **FR-005**: Works already present under C11-R2 MUST be skipped.
- **FR-006**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C11.csv`.
- **FR-007**: The `argument_note` MUST be at most 4 sentences, cite only counted or newly merged items, keep the budget
  clause "documented, not measured" unless a merged link measures it, and concede the strongest counterevidence.
- **FR-008**: Every verification query MUST be logged in `lit/search-log-C11.jsonl`, tagged `RP-079`.
- **FR-009**: Writes MUST be limited to `lit/C11.json`, `lit/search-log-C11.jsonl` and `lit/screening-C11.csv`; no git
  writes; `.specify/feature.json` untouched.
- **FR-010**: Merged items MUST stay unreviewed until the lead's re-review; the task ends "implemented, awaiting
  re-review".
- **FR-011**: Quotes MUST be under 15 words; open-access full text only; no paywall bypass; the OpenAlex key only as
  a bearer header, with no keyless OpenAlex call on HTTP 429 (see Clarifications).

### Key Entities

- **Reason C11-R2**: id, text, revised text, status (narrowed), links, contrary, argument note.
- **Candidate**: scout source, work key, identity fields, locator, finding, bearing, cache file, sha256, proposed
  verdict.
- **Verification record**: identity result, hash match, locator read, decision with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 scout candidates for C11-R2 have a logged decision.
- **SC-002**: C11-R2 ends with 3 or more counted full-text links and 1 or more direct links.
- **SC-003**: The argument note has 4 or fewer sentences; 100% of the works it names are counted or merged items of
  C11-R2; 0 budget statements cite a work that does not measure provider budget controls.
- **SC-004**: 0 files written outside the three permitted lit files.

## Assumptions

- The matrix (3 counted / 1 direct) is the current baseline; the ledger's 2/1 baseline predates Gao et al.
- Existing counted links keep their review verdicts.
- All candidates are non-music LLM studies, so `music_domain` is false for each.
- Implementation starts only after the lead's "proceed".
