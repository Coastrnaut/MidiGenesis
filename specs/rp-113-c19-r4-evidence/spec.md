# Feature Specification: Evidence C19-R4 (novelty differs from aesthetic merit)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-113, P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-113 Evidence C19-R4 (novelty differs from aesthetic merit). Merge the scout-eval
candidates for C19-R4 (Novelty and cultural evolution in modern popular music, EPJ Data Science 2023,
doi:10.1140/epjds/s13688-023-00377-7; The association between liking, learning and creativity in music, Scientific
Reports 2024, doi:10.1038/s41598-024-70027-z; Context changes judgments of liking and predictability for melodies,
Frontiers in Psychology 2023, doi:10.3389/fpsyg.2023.1175682) after own verification (identity, cached PDF in docs/pdf
with sha256, locator read). Set revision 3, merged_from, music_domain. Update the argument note (4 sentences or fewer,
counted or newly merged links only, concede the strongest counterevidence). Writes only lit/C19.json (C19-R4),
lit/search-log-C19.jsonl, lit/screening-C19.csv. Ends implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C19: "Provenance and similarity screening support
auditable overlap-risk assessment, not proof of originality." Pillar P5 in `docs/lab/paper/argument-map.md`. C19-R4
explains why a low-overlap (novel) result says nothing about quality.

Reason C19-R4 (text unchanged, `revised_text: "same"`): "Because novelty differs from aesthetic merit."

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C15-C16-C18-C19.json`):

- Counted links: 3, of which 2 direct.
  - Ritchie 2007, empirical criteria for attributing creativity (doi:10.1007/s11023-007-9066-2), direct by the round-2
    label (a conceptual framework; the review label wins).
  - Peeperkorn et al. 2024, temperature and LLM creativity (arXiv 2405.00492), indirect (text).
  - Madison and Schiolde 2017, repeated listening increases liking (doi:10.3389/fnins.2017.00147), direct (audio
    listening study; novelty is listener unfamiliarity, not corpus dissimilarity).
- No contrary entries.
- Ledger baseline 2 verified, 1 direct predates round 2 (progress: 3 verified, 2 direct); acceptance is met by counted
  links. The baseline is lead-owned; the difference is reported, not edited.
- Round-2 note verdict: "sound with edit" (state Madison's novelty meaning; drop the unsourced inverted-U sentence or
  cite a work). The current note has applied the first edit and has no inverted-U sentence; it ends "No counterevidence
  that novelty predicts merit was found."

Scout candidates (revision 3, unreviewed):

| Candidate | Source file | Scout verdict | Scout directness |
|---|---|---|---|
| O'Toole and Horvat 2023, novelty and cultural evolution in modern popular music, EPJ Data Science 12:3 (doi:10.1140/epjds/s13688-023-00377-7) | `scout-eval/C19-R4.json` | supports | direct |
| Zioga et al. 2024, liking, learning and creativity in music, Scientific Reports 14 (doi:10.1038/s41598-024-70027-z) | `scout-eval/C19-R4.json` | supports | direct |
| Albury et al. 2023, context changes liking and predictability for melodies, Frontiers in Psychology 14 (doi:10.3389/fpsyg.2023.1175682) | `scout-eval/C19-R4.json` | supports | direct |

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` and the lead's standing decisions reused).

- Q: What does "direct" mean for C19? → A: Measured on music, audio or symbolic, modality recorded. O'Toole and Horvat
  (audio features and lyrics; observational), Zioga et al. (symbolic note probabilities from a computational model;
  listener ratings) and Albury et al. (melodies; listener ratings) are all measured on music, so all are direct if
  verified. The round-2 labels of counted links (Ritchie direct) are not changed.
- Q: The three candidates report inverted-U (non-monotonic) relations between novelty or unexpectedness and liking or
  success. Do they support "novelty differs from merit" or contradict it? → A: Both, and the note says so. They
  support the reason in that novelty cannot rank merit (more novelty is not monotonically better, and the optimum
  depends on context); they also show that novelty is related to judged value within a range. Therefore they go in
  `links` (supports), each with the relation stated in its `counterevidence` field, and the note replaces "No
  counterevidence that novelty predicts merit was found" with a concession that novelty is non-monotonically related
  to liking and success. This also supplies the sources the round-2 reviewer asked for if an inverted-U statement is
  made.
- Q: Are liking and chart success "aesthetic merit"? → A: No; they are proxies. Each link's limitations say so
  (success is commercial reception; liking is one facet of merit), and the note says "judged value" or "liking and
  success", never "merit" as measured.
- Q: Is the novelty measured the same as the corpus-dissimilarity novelty C19 screens? → A: Only O'Toole and Horvat
  measure novelty against a reference set (genre and year); Zioga et al. measure note-level unexpectedness under a
  learned model and Albury et al. rated predictability. The note states this transfer limit.
- Q: Where is the PDF cache? → A: `docs/pdf/` (standing lead decision); `out/paper-cache` is only a legacy fallback.
- Q: How is closure reported? → A: The feature ends "implemented, awaiting re-review" and reports "counted N + merged
  pending M".
- Q: How are screening rows tied to this feature, given `screening-C19.csv` has no RP column? → A: The existing seven
  columns are kept; the `reason` text starts with "RP-113:" and states the verification outcome; search-log lines carry
  notes starting "RP-113".
- Q: C19.json has no `argument_note_revision` field; what value is set? → A: The field is created on C19-R4 with value 4
  (the note has had revisions 1-3: worker, round 2, lead review), matching the other claims after this pass.
- Q: Three passing candidates would give six links against a target of 3; are all kept? → A: Yes, all that pass: 3 is a
  target, not a cap, and each adds a different method (observational chart corpus, model-based expectation experiment,
  context manipulation of rated predictability).
- Q: The claim-level `gaps` text still says novelty-and-pleasure studies were not read; is it updated here? → A: No.
  `gaps` lies outside the C19-R4 object; the needed update is reported to the lead in the hand-off.

### Checklist review 2026-12-03

Added in the checklist pass before closing (no owner questions; the delivered files were read).

- Q: Which files decide the success criteria? → A: `lit/C19.json` (the C19-R4 object), `lit/search-log-C19.jsonl`,
  `lit/screening-C19.csv`, the reviewer files `lit/review-round*-C19.json` (a link is "counted" only when the lead's
  independent re-review gives it verdict `supports`, as read by `tools/integrate.py`), the cached PDFs in `docs/pdf/` and
  this feature's `verification.md` (the per-candidate audit table). No other source is needed.
- Q: Later review rounds and the red team changed C19-R4 after this feature closed; are FR and SC re-judged against the
  current file? → A: No. The FR/SC counts and the 4-sentence argument-note limit bind this feature's own output (the
  revision-4 note and the merges recorded in `screening-C19.csv` rows starting "RP-113:"), as checked in
  `review-round3-C19.json`. Later changes by review rounds 3-5 (`review-round3/4/5-C19.json`) and red team RP-156
  (`redteam-C19.json`): relabels, moves between reasons, red-team contrary merges, the narrowed `revised_text` and
  longer notes (current revision 6) are governed by those review files and by the RP-136 node word budget; the
  reviewer's label always wins over this feature's label (FR-008). For C19-R4: Ritchie was restated indirect in review round 3 (the later reviewer label wins over the round-2 label kept by this feature), and Pichot et al. was added as a link from red team RP-156.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - C19-R4 rests on several music-measured studies (Priority: P1)

The integration lead needs C19-R4 to show, with music measurements, that novelty and judged value come apart, so a
reviewer asking "why should a novel (low-overlap) output not count as good?" gets music evidence beyond one framework
paper and one listening study.

**Why this priority**: the ledger marks the reason P1; it is the reason C19 refuses to read originality as quality.

**Independent Test**: open `lit/C19.json` reason C19-R4; every new link has identity fields, a `docs/pdf` cache path
with a matching sha256, a locator, a paraphrased finding, directness, `music_domain`, `revision: 3` and `merged_from`.

**Acceptance Scenarios**:

1. **Given** a scout candidate, **When** it passes identity, cache and locator checks, **Then** it is merged into
   `links` with all scout fields kept and the three added fields.
2. **Given** a candidate fails any check, **When** screening runs, **Then** it is not merged and the reason is logged in
   `screening-C19.csv` and `search-log-C19.jsonl`.
3. **Given** a candidate already present in C19-R4 (by work key or twin), **When** merging, **Then** it is skipped and
   logged.

### User Story 2 - The relation between novelty and value is conceded, not denied (Priority: P1)

The note must state how the links jointly entail the reason and concede that novelty is related to liking and success
non-monotonically, replacing the "no counterevidence" sentence.

**Independent Test**: the note has at most 4 sentences, names only counted or newly merged works, contains the
non-monotonic concession, and no longer claims an absence of counterevidence.

**Acceptance Scenarios**:

1. **Given** the merged set, **When** the note is rewritten, **Then** it is 4 sentences or fewer, cites only counted or
   newly merged works, and concedes the strongest counterevidence.

### Edge Cases

- O'Toole and Horvat also exists as arXiv 2206.07754: one work, keyed by the published DOI.
- The scout file gives page-level locators with statistics (for example F(1,39)=21.97); numbers are checked against
  the text before merging; a recorded statistic that does not match the text is corrected in the merged
  finding and the correction is logged in `verification.md`.
- A candidate whose reading shows a monotonic positive relation (novelty predicts value) goes to `contrary` instead,
  with a bearing.
- A cached PDF is missing or its sha256 differs: re-fetch the lawful open-access copy into `docs/pdf`; if impossible,
  drop the candidate and log why.
- Another agent edits `lit/C19.json` concurrently: implementation waits for "proceed" and edits only C19-R4 of the
  freshly re-read file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every merged candidate MUST have its identity confirmed against OpenAlex and Crossref: title, authors,
  year and venue as resolved.
- **FR-002**: Every merged candidate MUST have a lawful open-access full text cached under `docs/pdf` (legacy fallback
  `out/paper-cache`) whose recomputed sha256 equals the recorded value; the
  entry's `source_url` records where the copy was fetched.
- **FR-003**: Every merged candidate's locator MUST be read by this feature's worker; the finding is a paraphrase of at
  most 2 sentences with quotes under 15 words, and numbers match the text.
- **FR-004**: Merged entries MUST keep all scout fields and add `"revision": 3`, `"merged_from": "scout-eval"` and
  `"music_domain": true`.
- **FR-005**: Entries that support the reason go to `links`; an entry whose finding is a monotonic positive novelty-value
  relation goes to `contrary` with a `bearing`.
- **FR-006**: Works already present in C19-R4 MUST be skipped and logged.
- **FR-007**: A failed candidate MUST be dropped, with the reason logged in `screening-C19.csv` and
  `search-log-C19.jsonl` (entries tagged RP-113).
- **FR-008**: Directness MUST follow the C19 rule (measured on music; modality recorded); round-2 labels of counted
  links are not changed.
- **FR-009**: The C19-R4 `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works, state
  how they jointly entail the reason, concede the non-monotonic relation, and state the proxy (liking, success) and
  novelty-meaning limits; `argument_note_revision` is created with value 4.
- **FR-010**: C19-R4 already has counted direct links, so no `no_direct_search` entry is added.
- **FR-011**: Writes MUST be limited to the C19-R4 object of `lit/C19.json`, `lit/search-log-C19.jsonl` and
  `lit/screening-C19.csv`, plus this feature directory (`verification.md`); no git writes, no `.specify/feature.json`, no master artifacts.
- **FR-012**: Merged entries MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review" and
  reports "counted N + merged pending M".
- **FR-013**: Screening rows MUST keep the existing seven CSV columns, with the `reason` text starting "RP-113:".

### Key Entities

- **Reason C19-R4**: text, revised text, status, links, contrary, note, argument note and its revision.
- **Link**: work key, identity fields, access, locator, finding, entailment, context, limitations, directness,
  counterevidence, cache file and sha256, revision, merged_from, music_domain.
- **Screening row / search-log line**: the decision trail for each candidate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 3 scout candidates for C19-R4 have a screening decision (merged or dropped, with reason).
- **SC-002**: C19-R4 keeps 3 counted links (2 direct) and gains up to 3 merged music-measured entries (in
  `links`, or in `contrary` under FR-005).
- **SC-003**: 100% of merged entries carry identity, sha256, locator, finding, directness, `music_domain`, revision 3
  and merged_from; 0 merged entries lack a cached file.
- **SC-004**: The argument note has at most 4 sentences, concedes the non-monotonic relation, and contains no
  "no counterevidence" claim.
- **SC-005**: No file outside the three permitted lit files and this feature directory changes during implement.

## Assumptions

- The lead commits; this feature makes no git writes; the ledger baseline mismatch is reported, not edited.
- Merged entries become counted only after the lead's independent re-review.
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C19.json`.
- Access limits from `lit/WORKER-BRIEF.md` and the RP brief apply; the OpenAlex key is sent only as a bearer header and is never printed, logged or stored; when keyed OpenAlex returns HTTP 429 the worker never falls back to keyless calls and uses Crossref, DataCite, the arXiv API or Europe PMC instead, logging the 429 in `search-log-C19.jsonl`; no Semantic Scholar, no paywall bypass, quotes under 15 words.
