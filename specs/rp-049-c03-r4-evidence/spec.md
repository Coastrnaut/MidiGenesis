# Feature Specification: Evidence C03-R4 (seeds, variance and reproducible exploration)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-049)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-049 Evidence C03-R4. Reason C03-R4 narrowed (seed-controlled randomness as source of
outcome variance; recording the seed necessary, not sufficient; several seeds for fair comparison). Priority P1;
baseline 4 counted, 0 direct, all non-music. Review: 'major source' overstated for a training-free engine; add the FID
Lottery SAME-SEED nuance to the Yuan et al. contrary. Merge scout-music candidates Gui et al. 2024 and Retkowski et
al. 2024; if no direct music seed study, add a no_direct_search trail."

## Context and baseline

Umbrella: `specs/rp-001-evidence-round2` (definitions reused). Baseline in `docs/lab/paper/evidence/literature/C03.json` (revision 2):
C03-R4 status `narrowed`, original "Because seeded sampling enables reproducible exploration." kept. Counted links (all
indirect, none from music): Henderson et al. 2018 (AAAI, deep RL), Bouthillier et al. 2021 (MLSys, benchmark
variance), Dodge et al. 2020 (fine-tuning seeds), Dufour, Efros and Perez 2026 "FID Lottery" (arXiv 2606.20536, image
generation). Contrary: Bouthillier (other variance sources), Yuan et al. (numerical non-determinism in LLM inference),
FID Lottery SAME-SEED control. Round-2 review (`lit/review-round2-C01-C02-C03-C17.json`, claims[2], missed_contrary[1]):
the revised text's "substantial source of outcome variance" holds for trained models; for a fixed model the sampling
share is about a third; the SAME-SEED control found hardware non-determinism negligible for FID, so the Yuan et al.
limit is task-dependent. Scout candidates in `lit/candidates/scout-music/C03-R4.json`:

| Candidate | Domain | Bearing |
|-----------|--------|---------|
| Gui et al. 2024, ICASSP (arXiv 2311.01616), FAD sample-count bias | music audio | few samples bias comparisons in model-dependent ways |
| Retkowski et al. 2024, arXiv 2412.07948, Frechet Music Distance | symbolic music | metric stabilises only above a sample count |

Both concern the number of sampled outputs, not seed recording; both are indirect.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Which part of C03-R4 do the sample-count candidates support? → A: Only the clause that several sampled outputs
  (not one) make comparisons fair; their `entailment` and the argument note say so, and they are indirect.
- Q: Is the revised text narrowed again? → A: Only if the final links contradict it; the current revised text already
  separates trained models (substantial) from fixed-model sampling (smaller), so by default it is kept.
- Q: Does experiment X1 (repository determinism) count as a link? → A: No. Repository experiments are not literature;
  X1 belongs in the argument node (RP-120), not in C03-R4's links.
- Q: Are the reviewer's missed Bouthillier contrary items added as new entries? → A: No duplicates; the existing
  Bouthillier contrary entry is extended to cover both (randomize seeds; one case irreproducible with all seeds fixed).
- Q: Which sources make up the no-direct trail? → A: OpenAlex and Crossref, at least 6 queries (seed variance or
  reproducibility in symbolic music generation, LLM music generation sampling, 2023-2026 filter, one chaining step).

### Session 2026-12-03 (checklist review, after delivery)

- Q: What is a "music-domain link" (SC-001)? → A: A link whose study generates or evaluates music, symbolic or audio;
  both count toward SC-001 and are marked `"music_domain": true`. Music domain does not make a link direct: a link is
  direct only if it measures seed variance or seed reproducibility of symbolic or LLM music generation, so the two
  sample-count studies (Gui et al., audio FAD; Retkowski et al., symbolic FMD) are music-domain and indirect.
- Q: How is Gui et al. recorded when the published ICASSP version is preferred but the arXiv preprint was read? → A:
  `work_key` and identity fields use the published ICASSP DOI; `version` records "preprint" because the lawful OA copy
  read (and hashed) is arXiv 2311.01616; the preprint is not a second entry.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Music-domain evidence enters the reason (Priority: P1)

The integration lead needs at least one music-domain link under C03-R4 so the "several sampled outputs make comparisons
fair" part no longer rests only on RL, NLP and image studies.

**Why this priority**: P1; the round-2 review notes "no music evidence at all for this reason".

**Independent Test**: `lit/C03.json` C03-R4 holds the verified music candidates with revision 3 and
`merged_from: "scout-music"`, or the screening file explains why they were dropped.

**Acceptance Scenarios**:

1. **Given** a candidate verifies (identity, cached PDF hash, locator read), **When** merged, **Then** it keeps all
   fields, is indirect, and is marked unreviewed.
2. **Given** a candidate fails any check, **When** processed, **Then** it is dropped and logged.

### User Story 2 - The direct-link gap is documented (Priority: P1)

The lead needs evidence that a music-generation seed study was searched for, so the 0-direct status is defensible.

**Independent Test**: C03-R4 carries `no_direct_search` with at least 6 logged queries across at least 2 sources, or
a verified direct link.

**Acceptance Scenarios**:

1. **Given** no study tests seed variance or seed reproducibility on symbolic music or LLM music generation, **When**
   the search closes, **Then** `no_direct_search` lists the query trail and the conclusion.

### User Story 3 - The note and contrary entries carry the review's nuances (Priority: P2)

The lead needs the argument note (at most 4 sentences) to concede that the sampling-seed share is small for a fixed
model and to state the SAME-SEED nuance, and the Yuan et al. contrary entry to note that its effect is task-dependent.

**Independent Test**: The note is 4 sentences or fewer, cites only counted or newly merged works, and names both
nuances; the Yuan et al. contrary bearing mentions task dependence.

**Acceptance Scenarios**:

1. **Given** the final link set, **When** the note is rewritten, **Then** it passes the "because" and "why" tests and
   does not call seed variance "major" for a training-free engine.

### Edge Cases

- Gui et al. preprint (arXiv 2311.01616) and ICASSP version are one study: recorded once, published preferred.
- The candidates support "several outputs", not "record the seed": the note states which part of the reason each
  link supports.
- The reason's wording overstates the evidence: the revised text is narrowed further, with the original kept.
- A direct study is found during the gap search: verified and added as a link with revision 3.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C03-R4 MUST keep at least 3 verified full-text counted links.
- **FR-002**: Each scout candidate MUST be identity-checked (OpenAlex or Crossref), its cached PDF in `docs/pdf/`
  re-hashed against the recorded sha256, and its locator read by the worker before merging.
- **FR-003**: A verified candidate MUST be merged with all fields kept, `"revision": 3`, `"merged_from": "scout-music"`;
  no duplicates.
- **FR-004**: A failing candidate (identity mismatch, hash mismatch, or a locator that does not support the scout's
  finding) MUST be dropped and logged in `lit/screening-C03.csv`; a locator that supports only part of the finding is
  merged with the finding narrowed to what was read.
- **FR-005**: If no direct link exists, C03-R4 MUST gain `no_direct_search` with at least 6 queries across at least 2
  sources, each also in `lit/search-log-C03.jsonl`.
- **FR-006**: The Yuan et al. contrary entry MUST state that the FID Lottery SAME-SEED control found numerical
  non-determinism negligible for FID, so its effect is task-dependent.
- **FR-007**: The `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works, concede the
  small sampling-seed share for a fixed model, and say which part of the reason the music links support.
- **FR-008**: If the revised text still says "substantial"/"major" without qualification for fixed models, it MUST be
  narrowed (original kept).
- **FR-009**: Writes limited to `lit/C03.json`, `lit/search-log-C03.jsonl`, `lit/screening-C03.csv` (plus PDFs in
  the gitignored `docs/pdf/`); no git writes.
- **FR-010**: Merged items stay unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-011**: Quotes under 15 words; open access only.

### Key Entities

- **Reason C03-R4**, **Link**, **Contrary entry**, **no_direct_search**, **Screening row** as in the umbrella spec.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C03-R4 has 3 or more counted full-text links and at least 1 music-domain link (baseline 0 music).
- **SC-002**: 2 of 2 scout candidates merged or logged as dropped with a reason.
- **SC-003**: Either 1 direct link or a no-direct trail of 6 or more queries over 2 or more sources.
- **SC-004**: Argument note 4 sentences or fewer with both review nuances; 0 merged items lack verification.

## Assumptions

- Definitions from `specs/rp-001-evidence-round2` apply.
- Cached PDFs `arxiv-2311.01616.pdf` and `arxiv-2412.07948.pdf` are in `docs/pdf/`.
- Implementation waits for the lead's "proceed".
