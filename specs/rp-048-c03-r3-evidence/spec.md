# Feature Specification: Evidence C03-R3 (algorithm families have differing inductive biases)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-048)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-048 Evidence C03-R3. Reason C03-R3 'Because algorithm families have differing
inductive biases.' Priority P1; baseline 3 verified, direct count disputed. Merge scout-music candidates Brown 2004,
Collins et al. 2015, Hsu and Greer 2023 after verification (identity, cached PDF sha256, locator), revision 3 and
merged_from scout-music; argument note; log. Writes only lit/C03.json, lit/search-log-C03.jsonl,
lit/screening-C03.csv."

## Context and baseline

Umbrella: `specs/rp-001-evidence-round2` (definitions reused). Baseline in `docs/lab/paper/evidence/literature/C03.json` (revision 2):
C03-R3 status `supported`; counted links Fernandez and Vico 2013 (labelled direct), Briot et al. 2017 (indirect),
Carnovalini and Roda 2020 (labelled direct; round-2 review lowered it to indirect: a narrative review tests no
mechanism). Ledger baseline says 2 verified, 1 direct; the ledger progress and the round-2 review say 3 counted, 1
direct. This spec uses the review count (3 counted, 0 primary studies) as the baseline; the ledger's "2 verified"
predates the round-2 count and is superseded. All three are secondary, qualitative reviews; the rule-versus-GA comparison they cite (Phon-Amnuaisuk and
Wiggins 1999) was read second-hand only. Scout candidates in `lit/candidates/scout-music/C03-R3.json`:

| Candidate | Proposed directness | Note |
|-----------|---------------------|------|
| Brown 2004, Organised Sound 9(2), rule-based vs GA melodies | direct | author manuscript (QUT ePrints); qualitative judgement |
| Collins et al. 2015, AIEDAM, EMI recombinancy vs constrained Markov | indirect | listening study; EMI excerpts chosen by its author |
| Hsu and Greer 2023, arXiv 2309.08027, Markov vs RNN jazz | indirect | tiny data, preprint; fallback only |

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Is Brown 2004 direct although its judgement is qualitative? → A: Yes. It compares two algorithm families on one
  symbolic melody task, which tests the mechanism; the missing statistics go into `limitations`, not directness.
- Q: Is Hsu and Greer 2023 merged when Brown and Collins verify? → A: Yes, if it verifies. The brief requires merging
  verified candidates, and it adds a different method (objective metrics on Markov vs RNN), which meets the umbrella
  rule for a fourth link; its fallback status is kept in `limitations`.
- Q: Do the existing review links keep their directness? → A: No. Fernandez and Vico 2013 and Carnovalini and Roda
  2020 are set to indirect (narrative reviews), as the round-2 review did for Carnovalini.
- Q: Which year is recorded for Collins et al.? → A: The year as resolved by Crossref; the other year goes in a note.
- Q: Where are PDFs cached? → A: In the gitignored `docs/pdf/`, sha256 recomputed (brief supersedes `out/paper-cache`).

### Session 2026-12-03 (checklist review, after delivery)

- Q: What is a "primary comparison of algorithm families" (FR-001, SC-001)? → A: A study that itself generates output
  with at least two different algorithm families (for example rules, genetic search, Markov/statistical, neural) on the
  same symbolic music task and compares the outputs by a stated procedure. It is direct when the compared families
  differ in mechanism and the outputs compared were not selected by one system's author. Brown 2004 meets this (rules
  vs GA on one melody task; qualitative judgement noted in `limitations`). Collins et al. 2015 is indirect because the
  EMI excerpts were chosen by EMI's author and both compared systems are corpus-based recombination/Markov models in a
  single style. Hsu and Greer 2023 is indirect (tiny data, preprint).
- Q: What happened to C03-R3 after delivery? → A: Lead decision after `review-round4-C03.json` (T023, T024): the
  original reason ("algorithm families have differing inductive biases") fails "because" against the revised claim, so
  it moved with all its links (including the three scout-music merges), contrary and redteam_response to top-level
  `displaced_reasons` of `lit/C03.json`, and C03-R3 was replaced by a checkability reason (`replaces` field). FR-001 to
  FR-010 were met by the original reason at RP-048 delivery and apply to the replacement from then on (4 counted links,
  1 direct: Liu and Tang 2026; `no_direct_search` records the trail).
- Q: Which `merged_from` values are allowed after the replacement? → A: `scout-music` for the original candidates;
  `redteam-RP-140`/`redteam-RP-140-R3` for red-team works and a "gap search RP-048 round N" tag for works found by this
  feature's own later searches; each still needs the three FR-002 checks and an independent re-review.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Primary comparative studies replace review-only support (Priority: P1)

The integration lead needs C03-R3 backed by at least one primary study that compares algorithm families on the same
music task, so the reason no longer rests only on reviews and a second-hand citation.

**Why this priority**: The round-2 review flagged all links as secondary; this is a P1 reason.

**Independent Test**: `lit/C03.json` C03-R3 holds at least 3 counted full-text links, at least 1 direct primary
comparison, each merged item with revision 3 and `merged_from: "scout-music"`.

**Acceptance Scenarios**:

1. **Given** Brown 2004 verifies (identity, cached PDF hash, locator read), **When** merged, **Then** it is a direct
   link with all scout fields kept, marked unreviewed.
2. **Given** a candidate fails a check (identity mismatch, hash mismatch, locator not supporting the finding),
   **When** processed, **Then** it is dropped and the reason logged in the screening file.
3. **Given** the existing directness labels, **When** reconciled, **Then** narrative reviews are indirect by the strict
   definition and the direct count reflects primary comparisons only.

### User Story 2 - Argument note names primary evidence and its limits (Priority: P1)

The lead needs a note (at most 4 sentences) that shows how the counted and merged links jointly entail "differing
inductive biases", and concedes that the comparisons are small, qualitative or single-style and that none measures
complementarity with general LLMs.

**Independent Test**: The note is 4 sentences or fewer, cites only counted or newly merged works and contains a
concession.

**Acceptance Scenarios**:

1. **Given** the final set, **When** the note is rewritten, **Then** it passes the "because" and "why" tests.

### Edge Cases

- Hsu and Greer 2023 is a weak, unreviewed preprint: merged if verified (different method: objective metrics on
  Markov vs RNN), with its fallback status in `limitations`; dropped and logged if any check fails.
- Collins et al. 2015 published year vs issue year (2015 online, 2016 issue): recorded as resolved by Crossref.
- Brown 2004 read from the author's accepted manuscript: allowed as lawful OA; version recorded.
- A cached file is missing from `docs/pdf/`: re-fetched from the candidate's source URL, or dropped and logged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C03-R3 MUST end with at least 3 verified full-text counted links and at least 1 direct link (a primary
  study comparing algorithm families on symbolic music).
- **FR-002**: Each candidate MUST be identity-checked (OpenAlex or Crossref), its cached PDF in `docs/pdf/` hashed and
  compared with the candidate's sha256, and its locator read by the worker.
- **FR-003**: A verified candidate MUST be merged with all fields kept, `"revision": 3`,
  `"merged_from": "scout-music"` (other tags as in Clarifications); works already present MUST NOT be duplicated.
- **FR-004**: A failing or unneeded candidate MUST be logged in `lit/screening-C03.csv` with the reason.
- **FR-005**: Directness labels of existing links MUST follow the strict umbrella definition.
- **FR-006**: The `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works and concede the
  strongest limit.
- **FR-007**: Verification queries MUST be logged in `lit/search-log-C03.jsonl`.
- **FR-008**: Writes limited to `lit/C03.json`, `lit/search-log-C03.jsonl`, `lit/screening-C03.csv` (plus PDFs in the
  gitignored `docs/pdf/`); no git writes.
- **FR-009**: Merged items stay unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-010**: Quotes under 15 words; open access only.

### Key Entities

- **Reason C03-R3**, **Link**, **Contrary entry**, **Screening row** as in the umbrella spec; links add `revision`,
  `merged_from`, `source_url`, `cache_file`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C03-R3 has 3 or more counted full-text links, at least 1 of them a direct primary comparison
  (baseline: 0 primary studies).
- **SC-002**: 3 of 3 scout candidates are either merged or logged as dropped/not merged with a reason.
- **SC-003**: The argument note is 4 sentences or fewer and names the strongest limit.
- **SC-004**: 0 merged items lack identity check, recomputed sha256 or read locator.

## Assumptions

- Definitions from `specs/rp-001-evidence-round2` apply.
- The cached PDFs named in the candidates (`brown2004-rule-vs-ga.pdf`, `collins2016-aiedam-style.pdf`,
  `arxiv-2309.08027.pdf`) live in `docs/pdf/`.
- Implementation waits for the lead's "proceed".
