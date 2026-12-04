# Feature Specification: Evidence C02-R1 (hierarchical or cascaded generation and whole-song structure)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-042, P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-042 Evidence C02-R1. Raise C02-R1 ('Because hierarchical or cascaded generation
conditioned on a whole-song upper layer (a form plan or a lead sheet) is associated with better measured or rated
whole-song structure than flat generation ...') from 2 counted links (0 direct; Compose & Embellish partial pending
re-review) to >=3 verified full-text links with >=1 direct link if any exists, else a no_direct_search trail (>=6
queries, >=2 sources). Merge scout-music candidates (MusicFrameworks, Hierarchical RNN for conditional melody) after
own verification; update the argument note; concede the strongest counterevidence. Writes only lit/C02.json,
lit/search-log-C02.jsonl, lit/screening-C02.csv. Ends implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C02: "Hierarchical musical plans can improve
explicit long-form structural control." Pillar P1 (plan, then realise) in `docs/lab/paper/argument-map.md`.

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C01-C02-C03-C17.json`):

- Counted links: 2, both indirect: Wang et al. 2024 whole-song cascaded diffusion (arXiv 2405.09901) and MELONS
  (doi:10.1109/icassp43922.2022.9747802).
- Compose & Embellish (doi:10.1109/icassp49357.2023.10095098) is direct but judged *partial* against the earlier wording
  ("whole-song form layer"). The reviewer said it would count if the reason named "a whole-song upper layer (a form plan
  or a lead sheet)"; the current revised text in `lit/C02.json` already says so, so it needs a re-review only.
- Contrary entries: Jazz Transformer (structure events did not raise SI15), Museformer negative results (hierarchy
  tokens did not help), Yin et al. 2023 shallow gains (learned vs imposed repetition rated equal over 30 s), Museformer
  (attention prior without a plan), Naruse et al. 2022 (repeated phrase labels did not yield similar phrases), and
  PopMNet rated below an unconditioned baseline (inside MELONS, Table 3).
- Scout candidates (`lit/candidates/scout-music/C02-R1.json`, revision 3, unreviewed):
  - MusicFrameworks, Dai, Jin, Gomes, Dannenberg, ISMIR 2021 (doi:10.5281/zenodo.5625667, arXiv 2109.00663), proposed
    direct.
  - Hierarchical RNNs for conditional melody generation, IJCNN 2021 (doi:10.1109/ijcnn52387.2021.9533493, arXiv
    2102.09794), proposed indirect.
- `scout-contra/C02.json` holds no candidates.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` reused).

- Q: What makes a C02-R1 link "direct"? → A: The study generates symbolic music with a hierarchical or cascaded
  generator conditioned on a whole-song (or whole-piece) upper layer and compares measured or rated structure against a
  flat generator. A hierarchy over phrases or bars only, without a whole-song layer, is indirect.
- Q: MusicFrameworks already counts under C01-R1 with Zenodo DOI 10.5281/zenodo.5574609, while the scout cites
  10.5281/zenodo.5625667 for the same ISMIR 2021 paper. Which key is used? → A: One work, one key. The DOI that
  resolves (DataCite) to the ISMIR 2021 paper is used, and it must match the key already used in C01 unless that key
  is shown to be wrong; the other DOI is recorded in the link's notes. Reuse across reasons is allowed; within C02-R1
  it counts once.
- Q: Does Compose & Embellish count now? → A: Not by this feature. The reason wording already admits a lead-sheet
  upper layer; the link stays "partial" until the lead's independent re-review changes its verdict. Counts reported by
  this feature separate "counted", "newly merged (awaiting re-review)" and "partial".
- Q: May the reason wording change again? → A: Only if a verified link or contrary finding forces it; the original and
  each revision stay in the file's wording log. No change is planned.
- Q: What if a candidate's cached PDF is absent from `docs/pdf`? → A: Fetch the open-access copy lawfully (arXiv PDF
  via the OpenAlex-found ID, at least 3 s between fetches), store it under `docs/pdf`, record the sha256; if no lawful
  copy exists, drop the candidate and log why.

### Checklist review 2026-12-03

Recorded while closing the feature. These resolve wording gaps found by the requirements-quality checklist and align
the spec with what later review rounds did; they do not change what this feature delivered.

- Q: What does a merged entry carry? → A: All scout fields, plus `revision: 3`, `merged_from` (the scout source, or
  `search-RP-042` for a work found by this feature's own targeted search), and a `verification` block {identity_source,
  identity_ok, sha256_ok, locator_read, notes} (data-model.md). The cached copy is recorded as `cache_file` under
  `docs/pdf/` (the gitignored PDF cache this round's brief names; `out/paper-cache` is the round-1 cache with identical
  copies but is not the location of record), `cache_sha256` equal to that file's sha256, and `source_url` of the lawful
  copy.
- Q: What does a screening row hold? → A: The columns of `lit/screening-C02.csv`: work_key, title, year, stage
  (`full_text` for candidates read in full, `identity` for identity failures), decision (include or exclude), reason
  (prefixed with "RP-042:", naming the failed check, the placement or the because-test result) and claim_reason.
- Q: Which links may the argument note cite as support? → A: Admissible support is a link counted in
  `claim-evidence-matrix.csv` after review, or a link newly merged by this feature with `access: full_text` and a
  locator read by the worker. Links with verdict partial, abstract-only access or a dropped status may appear only as
  conceded limits, never as support.
- Q: What if a candidate's finding turns out contrary on reading? → A: It goes to `contrary` with a `bearing` that
  says which part of the reason it limits; if it neither supports nor limits the reason (fails the because test), it
  is dropped with a screening row.
- Q: How is the 4-sentence limit counted, and what governs later rounds? → A: A sentence is a text unit ending in '.',
  '?' or '!' followed by a space or the end of the field; abbreviations (et al., Sec., e.g.) and decimal points do not
  end sentences. The limit binds the note as this feature wrote it (end state "implemented, awaiting re-review").
  Later independent re-reviews (`lit/review-round3-C02.json`, `lit/review-round4-C02.json`,
  `lit/review-round5-C02.json`) and the red-team reconciliation (RP-139, `lit/redteam-C02.json`) lengthened the note
  with the concessions they required; those edits are governed by the review files and the RP-119 node budget, not
  by this feature's success criteria.
- Q: Which success criteria need files beyond the three lit files? → A: "Counted" status is read from
  `claim-evidence-matrix.csv` (built by `tools/integrate.py` from the review files) and the hash check needs the cached
  file in `docs/pdf/`; every other criterion is checked from `lit/C02.json`, `lit/search-log-C02.jsonl` and
  `lit/screening-C02.csv`.
- Q: Which access and privacy rules apply? → A: Lawful open access only (no paywall bypass); the OpenAlex key is read
  from file at call time and sent only as a bearer header, never printed, logged or written; arXiv fetches at least 3 s
  apart with a 60 s wait on HTTP 429; quotes under 15 words; no git writes and no `.specify/feature.json` edits (the
  lead commits). Reviewer labels from later rounds win over this feature's baseline labels.
- Q: What did later rounds change for C02-R1? → A: Review round 3 and the lead's music-claim rule (recorded in each
  link's `lead_fix`) relabelled Wang 2024 and MELONS direct and counted Compose & Embellish as direct. Both scout
  candidates were dropped with screening rows: MusicFrameworks under its C01 key doi:10.5281/zenodo.5574609 (the
  scout DOI is logged as an alias row), and the IJCNN study because its hierarchy is bar-level with no whole-song
  layer. The no-direct trail found CAST (doi:10.1038/s41598-026-46750-0, `merged_from: search-RP-042`), judged partial
  by review round 3, so a `no_direct_search` entry records the narrower gap.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - C02-R1 reaches three verified links with a direct one (Priority: P1)

The paper's integration lead needs C02-R1 to rest on at least 3 verified full-text studies, at least 1 of them direct,
so that a reviewer asking "why do you say hierarchy helps whole-song structure?" gets representative, checkable
evidence rather than two indirect studies.

**Why this priority**: C02-R1 is the main reason for claim C02 and has 0 counted direct links; the adversarial review
already flagged the manuscript sentence built on it (adversarial-review.md, C3).

**Independent Test**: Read the C02-R1 entry in `lit/C02.json`: it lists the counted links plus each newly merged link
with revision 3, `merged_from`, identity, sha256, locator, finding, directness and counterevidence; at least one link
is marked direct, or a `no_direct_search` trail is present.

**Acceptance Scenarios**:

1. **Given** the two scout-music candidates, **When** each passes identity, cache-hash and locator checks, **Then** it
   is merged into the C02-R1 links with "revision": 3 and "merged_from": "scout-music", all scout fields kept.
2. **Given** a candidate whose identity, cached copy or locator fails, **When** it is checked, **Then** it is dropped,
   logged in the screening file with the reason, and not merged.
3. **Given** a candidate already present in C02-R1 (same study, any ID), **When** merging, **Then** it is skipped.

### User Story 2 - The argument note follows only from admissible links and concedes counterevidence (Priority: P1)

A reader sees, in at most 4 sentences, how the counted and newly merged links jointly support the reason, and what the
strongest contrary evidence (structure tokens or graphs given to flat generators did not help; implicit attention
priors also improve repetition) means for it.

**Why this priority**: The owner's assertion-outline rules require reasons that pass the "why?" and "because" tests and
counterarguments answered, not ignored.

**Independent Test**: Each sentence of the argument note names only links that are counted in the matrix or newly
merged here, and the note states at least one contrary finding as answered or conceded.

**Acceptance Scenarios**:

1. **Given** the updated link list, **When** the note is rewritten, **Then** it has at most 4 sentences, no partial or
   abstract-only link is used as support, and the PopMNet/Jazz Transformer/Museformer evidence is answered or
   conceded.

### User Story 3 - The search is recorded (Priority: P2)

An auditor can see what was searched and screened for C02-R1 in this round.

**Independent Test**: The search log has one line per verification lookup or query for this round, and the screening
file has one row per candidate with stage and decision.

**Acceptance Scenarios**:

1. **Given** no direct link survives verification, **When** the feature closes, **Then** `no_direct_search` lists at
   least 6 logged queries across at least 2 sources.

### Edge Cases

- The same study appears under two DOIs (Zenodo versions) or as preprint and published: counted once, both IDs kept.
- A candidate's finding is accurate but its fit is weaker than claimed (e.g. hierarchy over bars, not a whole-song
  layer): merged with directness "indirect" and the limit stated, or dropped if it fails the "because" test.
- A candidate itself contains contrary results (MusicFrameworks: short phrases competitive without the basic melody):
  recorded in the link's counterevidence and weighed in the note.
- A candidate's PDF is not in `docs/pdf`: the open-access copy is fetched lawfully and hashed; with no lawful copy
  the candidate is dropped and logged.
- Another agent edits `lit/C02.json` concurrently: implementation waits for the lead's "proceed" and merges against the
  current file without overwriting other reasons.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every merged candidate MUST have its identity confirmed against OpenAlex and Crossref or DataCite
  (title, authors, year, venue as resolved).
- **FR-002**: Every merged candidate MUST have a lawful open-access full-text copy cached under `docs/pdf` with a
  recorded sha256 that matches the file.
- **FR-003**: Every merged candidate's locator MUST be read by this feature's worker, and the finding paraphrase (at
  most 2 sentences, quotes under 15 words) MUST match the text.
- **FR-004**: Merged links MUST keep all scout fields and add "revision": 3 and "merged_from": "scout-music".
- **FR-005**: Works already present in C02-R1 (links or contrary) MUST be skipped.
- **FR-006**: A failed candidate MUST be dropped and the reason logged in `lit/screening-C02.csv`.
- **FR-007**: The C02-R1 `argument_note` MUST be at most 4 sentences, cite only counted or newly merged links, and
  answer or concede the strongest counterevidence.
- **FR-008**: If no direct link survives, C02-R1 MUST gain a `no_direct_search` entry with at least 6 logged queries
  across at least 2 sources.
- **FR-009**: Every lookup and query MUST be logged in `lit/search-log-C02.jsonl`; every screening decision in
  `lit/screening-C02.csv`.
- **FR-010**: Writes MUST be limited to `lit/C02.json` (reason C02-R1 only), `lit/search-log-C02.jsonl` and
  `lit/screening-C02.csv`; no git writes, no master artifacts, no `.specify/feature.json`.
- **FR-011**: Merged links MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review".
  Counts are reported in three groups: counted, newly merged (awaiting re-review) and partial (Compose & Embellish).
- **FR-012**: Directness MUST follow the C02-R1 rule: direct only if a symbolic-music generator conditioned on a
  whole-song (or whole-piece) upper layer is compared with a flat generator on measured or rated structure.
- **FR-013**: A study already used under another claim with a different identifier (MusicFrameworks: Zenodo
  10.5281/zenodo.5574609 in C01, 10.5281/zenodo.5625667 in the scout) MUST use the one DataCite-resolving key shared
  with C01, with the other identifier noted.

### Key Entities

- **Reason C02-R1**: text, revised text, status (narrowed), links, contrary, argument note, optional no-direct search.
- **Link**: work key, identity fields, access, locator, finding, entailment, context, limitations, directness,
  counterevidence, cache sha256, revision, merged_from.
- **Scout candidate**: a proposed link from `lit/candidates/scout-music/C02-R1.json` with a proposed verdict.
- **Screening row**: work key, title, year, stage, decision, reason, claim_reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C02-R1 has at least 3 links that are counted or newly merged and verified (baseline 2 counted).
- **SC-002**: At least 1 of them is direct (baseline 0), or a `no_direct_search` trail of at least 6 queries across at
  least 2 sources is present.
- **SC-003**: 100% of merged links carry identity, sha256, locator, finding, directness and counterevidence; 0 merged
  links lack a cached file.
- **SC-004**: The argument note has at most 4 sentences and names at least 1 contrary finding.
- **SC-005**: 100% of scout candidates for C02-R1 appear in the screening file with a decision.

## Assumptions

- The lead commits; this feature makes no git writes.
- The independent re-review that turns merged links into counted ones is a separate step by the lead.
- 3 links is a target, not a cap; a fourth link is allowed when it adds a direct study or a different method.
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C02.json`.
- Access limits from `lit/WORKER-BRIEF.md` and the rp brief apply (OpenAlex bearer key from file, arXiv direct PDF
  fetch with 3 s spacing, open access only).
