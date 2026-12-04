# Feature Specification: Evidence C01-R3 (LLM run-to-run variation)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-040, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-040 (`docs/lab/paper/ledger.json`), "Evidence C01-R3", priority P1, ledger
baseline 2 verified / 0 direct (ledger progress and matrix: 3 / 0). Reason C01-R3 (narrowed): "Because LLM outputs
vary across runs in practice (hosted APIs, even at temperature 0 and fixed seed); that a seeded deterministic compiler
then keeps the note-level realisation of a given plan repeatable is a design property of this system (tested in X1),
not a literature finding. (Reproducibility property; does not bear on constraint adherence.)"

## Context and baseline

C01-R3 has 3 counted links in `claim-evidence-matrix.csv`, all indirect and all outside music: Atil et al. 2024
(arxiv:2408.04667), Ouyang et al. 2025 (doi:10.1145/3697010) and Yuan et al. 2025 (NeurIPS,
doi:10.52202/085713-5653). The round-2 reviewer downgraded Yuan et al. from direct to indirect (math and code text on
self-hosted models) and flagged one overreach: FP32 serving makes local greedy decoding near-deterministic, so the
variation is a hosted-API fact, not an irreducible one. The working copy of `lit/C01.json` still marks Yuan et al.
`directness: direct` (revision 3); the matrix and review say indirect. This is a reason with **no direct link**, which
is why it is P1.

Scout round 3 offered one supporting candidate: Music Atelier (Hu et al., IJCAI 2026, doi:10.24963/ijcai.2026/614,
`candidates/scout-music/C01-R3.json`), proposed **direct**: regenerating an ABC composition 11 times from the same
intent and reasoning trace realised stylistic ideas in only 9% and 18% of runs. If verified, it would be the first
music-domain direct link for this reason.

Definitions inherited from `specs/rp-001-evidence-round2`: direct = mechanism tested on symbolic music or LLM music
generation; no-direct closure needs at least 6 logged queries across 2 or more sources.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: Does Music Atelier count as direct when it measures realisation of musical ideas rather than note identity, and
  its passage gives no sampling settings? → A: Yes, if the passage shows repeated LLM runs from identical input
  giving different symbolic music: that is the reason's mechanism tested in LLM music generation. Its limitations
  must state idea-level measurement, one worked example and unknown sampling settings.
- Q: Is a no-direct search trail still needed if Music Atelier is merged as direct? → A: Yes. The task runs at least
  6 queries across 2 or more sources (OpenAlex, Crossref, arXiv listing via OpenAlex) for music-domain run-to-run
  variation studies either way, so the reason stays closed if the lead's re-review downgrades the link. The trail is
  stored as `no_direct_search` only if no direct link survives; otherwise it stays in the search log.
- Q: (Checklist review) What happens if the lead's re-review downgrades a merged Music Atelier link to indirect or
  uncounted? → A: The lead's fix writes the `no_direct_search` object from the trail queries already logged under
  `RP-040 trail` (contracts/no-direct-search.md), so FR-002 still holds without a new search; the reason's direct count
  returns to 0 and the note drops the direct-music wording.
- Q: Who corrects Yuan et al.'s directness label from "direct" to "indirect"? → A: This task does, to match the
  round-2 review and the matrix, with a screening-file note; the lead's re-review may override.
- Q: Which count is the working baseline, ledger (2/0) or matrix (3/0)? → A: The matrix (3/0); the ledger baseline
  predates round 2.
- Q: Does C01-R3's revised text change if a music link is merged? → A: No; the text already states the practical,
  hosted-API scope; the note carries the music evidence and its limits.
- Q: (Lead decision, Phase B) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored; owner instruction);
  `out/paper-cache` is only the legacy fallback named in the umbrella spec.
- Q: (Lead decision, Phase B) Is Yuan et al. 2025 direct or indirect for C01-R3? → A: Indirect; the round-2
  review is authoritative. T010 relabels the `directness` field and adds `lead_fix: "directness per
  review-round2-C01-C02-C03-C17"`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason gains a music-domain direct link or a documented absence (Priority: P1)

The integration lead needs C01-R3 to answer "does this happen in music?": either a verified study of LLM run-to-run
variation in symbolic music generation, or a logged search showing none exists.

**Why this priority**: All current evidence is from code, math and classification tasks; a reviewer can say music
generation was never shown to vary.

**Independent Test**: In `lit/C01.json`, C01-R3 has a link with `directness: direct` that passed verification, or a
`no_direct_search` record with at least 6 queries across 2 or more sources.

**Acceptance Scenarios**:

1. **Given** the Music Atelier candidate, **When** identity (Crossref/OpenAlex), cached PDF hash and the Sec 4.3
   locator are verified, **Then** it is merged into `links` with all fields, `revision: 3`, `merged_from:
   scout-music`, and its directness confirmed or lowered from what the text shows.
2. **Given** the candidate fails or its passage does not show repeated-run variation of LLM output, **When**
   verification ends, **Then** it is dropped with a logged reason and a `no_direct_search` trail is added.
3. **Given** the passage does not state sampling settings, **When** merging, **Then** the limitation says so and the
   note does not claim variation "at temperature 0" for music.

### User Story 2 - The directness label is consistent with the review (Priority: P1)

**Independent Test**: Yuan et al. 2025 is labelled indirect in `lit/C01.json`, matching the round-2 review and the
matrix, unless the lead re-review decides otherwise.

### User Story 3 - The argument note is honest about scope (Priority: P1)

**Independent Test**: The note has at most 4 sentences, names only counted or merged items, keeps "hosted APIs" as
the scope of the temperature-0 finding, concedes that local FP32 greedy decoding is near-deterministic, and says that
compiler repeatability is a system property (X1), not literature.

### Edge Cases

- Music Atelier measures idea realisation, not note identity: it supports "outputs vary", not "note-level variance";
  the note must not overstate.
- The IJCAI 2026 PDF is the publisher's open proceedings copy; if no open copy exists the link is uncounted.
- Concurrent edits of `lit/C01.json`: implement only after "proceed", re-reading the file first.
- Changing Yuan et al.'s directness is a correction to match the review, logged as such.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C01-R3 MUST end with at least 3 verified full-text links.
- **FR-002**: C01-R3 MUST end with at least 1 verified direct link, or a `no_direct_search` record of at least 6
  queries across 2 or more sources.
- **FR-003**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref, cached PDF in
  `docs/pdf/` with matching sha256, locator read by the implementer.
- **FR-004**: A verified candidate MUST be merged with all fields, `revision: 3` and `merged_from: "scout-<name>"`;
  works already present MUST be skipped; failures MUST be dropped and logged.
- **FR-005**: Directness labels MUST follow the umbrella definition; Yuan et al. MUST read indirect as reviewed.
- **FR-006**: The `argument_note` MUST be at most 4 sentences, cite only counted or merged items, and concede the
  strongest counterevidence (local FP32 determinism; idea-level rather than note-level variation). It MUST keep
  literature (LLM outputs vary) apart from system evidence: compiler repeatability is cited as a design property
  tested in experiment X1, never as a literature finding.
- **FR-007**: Queries and decisions MUST be logged in `lit/search-log-C01.jsonl` and `lit/screening-C01.csv`; each
  search-log line of the music-domain trail carries the tag `RP-040 trail` in its `notes` field (verification calls
  use `RP-040 verify`), so quickstart step 3 counts them reproducibly.
- **FR-008**: Writes limited to the three permitted lit files; no git writes; `.specify/feature.json` untouched.
- **FR-009**: Merged items stay unreviewed until the lead's re-review; the task ends "implemented, awaiting
  re-review".
- **FR-010**: Quotes under 15 words; open-access full text only.
- **FR-011**: At least 6 queries across 2 or more sources for music-domain run-to-run variation MUST be logged in
  every outcome; they become the `no_direct_search` record only if no direct link survives verification.

### Key Entities

- **Reason C01-R3**: id, text, revised text, status (narrowed), links, contrary, argument note, optional
  `no_direct_search`.
- **No-direct search record**: queries (date, source, query, returned, examined), conclusion.
- **Candidate / verification record**: as in RP-038.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C01-R3 direct links rise from 0 to 1, or a no-direct trail of 6 or more queries over 2 or more sources
  is recorded; in both cases 6 or more such queries appear in the search log.
- **SC-002**: C01-R3 ends with 3 or more counted full-text links (4 if Music Atelier is merged).
- **SC-003**: 0 directness labels in C01-R3 disagree with the round-2 review.
- **SC-004**: The note has 4 or fewer sentences; 100% of named works are counted or merged items.
- **SC-005**: 0 files written outside the three permitted lit files.

## Assumptions

- The ledger baseline 2/0 is stale; the matrix count (3/0) is the working baseline.
- A fourth link is allowed because it adds a direct study (umbrella rule).
- The seeded compiler's repeatability is evidenced by experiment X1, never by literature.
- Phase B starts only after the lead's "proceed".
