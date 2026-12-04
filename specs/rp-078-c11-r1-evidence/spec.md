# Feature Specification: Evidence C11-R1 (common task contracts remove implementation confounds)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-078, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-078 (`docs/lab/paper/ledger.json`), "Evidence C11-R1", priority P1, ledger baseline
2 verified / 2 direct (progress field and matrix now 3 / 3). Reason C11-R1 (narrowed): "Because standardized
scenarios, prompts and evaluation code remove implementation differences that otherwise change scores and rankings; a
single fixed format can still bias comparisons."

## Context and baseline

Claim C11: a provider-neutral layer enables scoped local-versus-remote comparison (a design rationale; no study
evaluates such a layer itself). In `claim-evidence-matrix.csv` C11-R1 has 3 counted links, all direct: HELM
(arxiv:2211.09110), Biderman et al. (arxiv:2405.14782) and OLMES (doi:10.18653/v1/2025.findings-naacl.282). Kapoor et
al. (arxiv:2407.01502) is present but uncounted (re-review verdict "partial"). The contrary list holds Sclar et al.,
Tam et al., Mizrahi et al. and OLMES's per-model formulation choice. The round-2 review
(`lit/review-round2-C10-C11-C12-C14.json`) judged the argument note "follows", asking only that "reorder models" be
softened to "change relative standing" (already applied as `lead_fix`).

Scout round 3 offered three candidates for this reason:
- `candidates/scout-llm/C11-R1.json`: Holistic Agent Leaderboard (HAL, arxiv:2510.11977, ICLR 2026) and Zhu et al.,
  "Establishing Best Practices in Building Rigorous Agentic Benchmarks" (doi:10.52202/085713-5547, arXiv 2507.02825),
  both proposed as supporting, scout directness "indirect";
- `candidates/scout-contra/C11.json`: Cai et al., "Are You Getting What You Pay For? Auditing Model Substitution in
  LLM APIs" (arxiv:2504.04715), proposed as contrary with target C11-R1.

Definitions are inherited from `specs/rp-001-evidence-round2`, with the lead's standing decision for C10-C12: direct
= the mechanism tested in LLM agents or applications; a no-direct closure needs at least 6 logged queries across 2 or
more sources; argument note at most 4 sentences; 3 links is a target, not a cap.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: If HAL and Zhu et al. pass verification, are they supporting links or only context? → A: Supporting links of
  C11-R1, as the scout proposed, provided the locator shows that implementation choices outside the model (scaffold,
  task setup, reward code) change measured scores; HAL's own caveat (it exposes scaffold effects rather than removing
  them) goes into `limitations` and the note.
- Q: Which directness label do HAL and Zhu et al. get? → A: Assessed under the lead's C10-C12 definition (mechanism
  tested in LLM agents or applications). Both test evaluation-implementation effects on LLM agents, so the expected
  label is "direct"; the scout's "indirect" is kept in `directness_scout`. The lead's re-review decides finally.
- Q: Where does Cai et al. go, given it bears on serving identity (close to C11-R2)? → A: C11-R1 `contrary`, as the
  scout targeted (a common client-side contract cannot fix what the remote side serves); the screening row notes that
  it also bears on C11-R2 so the lead can cross-reference it.
- Q: Does this task run new searches for further support? → A: No: C11-R1 already meets 3 counted / 3 direct; only
  verification queries are logged. A new search runs only if verification drops a counted link.
- Q: How is identity checked for Zhu et al., whose DOI prefix 10.52202 is a proceedings DOI? → A: Crossref first; if it
  does not resolve, OpenAlex W7197047848 and arXiv 2507.02825; title, authors, year and venue must match or be
  corrected from the registry record.
- Q: (Lead decision) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored); `out/paper-cache` is only the legacy
  fallback named in the umbrella spec and the ledger acceptance text. Bare `cache_file` names resolve against
  `docs/pdf/` first.
- Q: (Lead decision) Which directness labels apply to existing links? → A: The round-2 review labels win over worker
  fields (Kapoor et al. stays uncounted, "partial"). Every merged link gets `music_domain` (false for all three here).
- Q: (Lead decision) Where does the query trail go? → A: `lit/search-log-C11.jsonl`, tagged `RP-078`; a
  `no_direct_search` one-liner is not needed because C11-R1 has direct links.
- Q (checklist review 2026-12-03): Do later review rounds and red-team merges change this feature's targets? → A: No.
  The FRs and SCs here judge what RP-078 delivered (its three merge decisions, its log lines and the `argument_note` as
  first written). Review rounds 3-7 (`lit/review-round3-C11.json`..`review-round7-C11.json`) and the RP-148 red-team
  merges (`merged_from: "redteam-RP-148"`, screening rows "RP-078 red team RP-148") later relabelled, moved or added
  entries and rewrote the note; those changes are governed by their review files. The 4-sentence `argument_note` limit
  applies to the note as first written; FR-001's counts are judged on the reviewed state that the lead's
  `tools/integrate.py` writes to `claim-evidence-matrix.csv` (C11-R1 after round 7: 4 counted, 2 direct; Kapoor et al.
  and Zhu et al. partial).
- Q (checklist review 2026-12-03): How is SC-003 judged? → A: A work is named when its first author, short title or
  acronym appears in the note. It passes when it is a C11-R1 link with `counted` True in `claim-evidence-matrix.csv`, a
  link or contrary item merged by this task (`merged_from: "scout-*"`), or an existing C11-R1 contrary item named as a
  concession; a partial link must carry "(partial)". Later notes (rounds 6-7) also name C11 works recorded under other
  reasons (Gao et al. under R2, Atil et al. under R4), which `review-round7-C11.json` accepted; that is governed by the
  review file, not by SC-003.
- Q (checklist review 2026-12-03): What if HAL's ICLR 2026 venue cannot be confirmed? → A: Per research.md D3, the
  entry keeps `version: preprint` and the arXiv venue. Delivered: the venue was confirmed from OpenAlex W4415257516 and
  recorded as `version: published`.
- Q (checklist review 2026-12-03): Is Cai et al. placed in two reasons? → A: Never at the same time. RP-078 merged it
  into C11-R1 `contrary` (screening row "RP-078 revision 3"); review round 3 judged it bears more on C11-R2, and it now
  sits once, in C11-R2 `contrary`; the C11-R1 note still names it as a concession, which the review files accept.
- Q (checklist review 2026-12-03): How is OpenAlex used? → A: Only with the key from `openalex_key` sent as a bearer
  header, never printed, logged or stored. On HTTP 429 no keyless or anonymous OpenAlex call is made; identity is then
  checked on Crossref, DataCite, the arXiv API or Europe PMC and the 429 is logged in `lit/search-log-C11.jsonl`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - New candidates are verified and merged or dropped (Priority: P1)

The integration lead needs every scout candidate for C11-R1 checked by the implementer (identity, cached full text,
locator) and either merged with full provenance or dropped with a logged reason, so that the reason's evidence base
can grow without unverified links.

**Why this priority**: The ledger acceptance asks for verified full-text links; unverified scout output must not enter
the claim file.

**Independent Test**: For each of the 3 candidates, `lit/C11.json` (C11-R1) or `lit/screening-C11.csv` shows the
outcome: merged with `revision: 3`, `merged_from` and `music_domain`, or dropped with the failing check named.

**Acceptance Scenarios**:

1. **Given** HAL or Zhu et al. pass identity, hash and locator checks, **When** merged, **Then** they enter C11-R1
   `links` with all candidate fields, `revision: 3`, `merged_from: "scout-llm"` and `music_domain: false`.
2. **Given** Cai et al. passes its checks, **When** merged, **Then** it enters C11-R1 `contrary` with
   `merged_from: "scout-contra"`.
3. **Given** a candidate fails any check, **When** verification runs, **Then** it is not merged and the reason is
   logged in the screening file.
4. **Given** a work already present under C11-R1, **When** merging, **Then** it is skipped.

### User Story 2 - The argument note follows only from counted or merged evidence (Priority: P1)

The lead needs the C11-R1 argument note to entail the reason from counted or newly merged links only, in at most 4
sentences, and to concede the strongest counterevidence (a single fixed prompt or format is itself a treatment; the
remote side may not serve the model it names).

**Independent Test**: Every work named in the note is a counted link or a merged item of C11-R1; the note has at most
4 sentences and names the strongest counterevidence.

**Acceptance Scenarios**:

1. **Given** Cai et al. merged as contrary, **When** the note is updated, **Then** it concedes that a common contract
   removes client-side integration differences only, not serving differences on the remote side.

### User Story 3 - Searches and decisions are logged (Priority: P2)

**Independent Test**: `lit/search-log-C11.jsonl` holds one entry per verification query tagged `RP-078`, and
`lit/screening-C11.csv` one row per candidate decision.

### Edge Cases

- A cached PDF hash differs from the recorded sha256: the candidate is dropped and logged (or re-fetched from the
  lawful OA source and re-hashed; the new hash is recorded only if the text at the locator still matches).
- The candidate's `cache_file` is a bare file name: it is resolved against `docs/pdf/` first, `out/paper-cache` second.
- Zhu et al.'s DOI prefix (10.52202) may not resolve on Crossref: identity is then confirmed through OpenAlex and the
  arXiv ID, and the result recorded.
- The locator does not support the finding as paraphrased: the finding is corrected from the text read, or the
  candidate is dropped.
- Another agent edits `lit/C11.json` concurrently: implementation waits for "proceed" and re-reads the file.
- Contrary items never raise the counted total.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C11-R1 MUST keep at least 3 verified full-text counted links and at least 1 direct link (current 3/3).
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref, the cached PDF in
  `docs/pdf/` with its sha256, and the locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged into `links` or `contrary` per its proposed role, keeping all its
  fields, with `revision: 3`, `merged_from: "scout-<name>"` and `music_domain: true|false`.
- **FR-004**: Directness of a merged supporting link MUST be assessed under the C10-C12 definition (mechanism tested
  in LLM agents or applications); a changed value keeps the scout's value in `directness_scout`.
- **FR-005**: Works already present under C11-R1 MUST be skipped.
- **FR-006**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C11.csv`.
- **FR-007**: The `argument_note` MUST be at most 4 sentences, cite only counted or newly merged items, explain the
  joint entailment and concede or answer the strongest counterevidence.
- **FR-008**: Every verification query MUST be logged in `lit/search-log-C11.jsonl`, tagged `RP-078`.
- **FR-009**: Writes MUST be limited to `lit/C11.json`, `lit/search-log-C11.jsonl` and `lit/screening-C11.csv`; no git
  writes; `.specify/feature.json` untouched.
- **FR-010**: Merged items MUST stay unreviewed until the lead's independent re-review; the task ends "implemented,
  awaiting re-review".
- **FR-011**: Quotes MUST be under 15 words; open-access full text only; no paywall bypass; the OpenAlex key only as
  a bearer header, with no keyless OpenAlex call on HTTP 429 (see Clarifications).

### Key Entities

- **Reason C11-R1**: id, text, revised text, status (narrowed), links, contrary, argument note.
- **Candidate**: scout source, work key, identity fields, locator, finding, bearing, cache file, sha256, proposed
  verdict.
- **Verification record**: identity result, hash match, locator read, decision (merge or drop) with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 scout candidates for C11-R1 have a logged decision (merged or dropped with reason).
- **SC-002**: C11-R1 ends with 3 or more counted full-text links and 1 or more direct links.
- **SC-003**: The argument note has 4 or fewer sentences and 100% of the works it names are counted or merged items of
  C11-R1.
- **SC-004**: 0 files written outside the three permitted lit files.

## Assumptions

- The matrix (3 counted / 3 direct) is the current baseline; the ledger's 2/2 baseline predates OLMES.
- The existing counted links keep their review verdicts; only new or flagged links are re-reviewed.
- All candidates are non-music LLM evaluation studies, so `music_domain` is false for each.
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C11.json`.
