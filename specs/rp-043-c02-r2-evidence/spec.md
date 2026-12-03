# Feature Specification: Evidence C02-R2 (explicit themes and motifs with named development)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-043, P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-043 Evidence C02-R2. C02-R2: 'Because explicitly given themes/motifs, developed with
named development operations (rather than prompt continuation), make their recurrence and development controllable and
measurable.' Baseline 3 counted (Theme Transformer, MorpheuS, Yin-Yang; 2 direct; MeloForm partial). Merge scout-music
candidates (How Close to the Theme? arXiv 2611.01047 proposed supports; Collins et al. 2016 AIEDAM
doi:10.1017/s0890060414000687 proposed contrary) after own verification; argument note <=4 sentences conceding looping
inflation and the Collins null result. Writes only lit/C02.json, search log, screening. Ends implemented, awaiting
re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2`. Claim C02: "Hierarchical musical plans can improve explicit
long-form structural control." Ledger baseline: 2 verified, 1 direct; progress on 2026-12-03: 3 verified, 2 direct.

Matrix state (`claim-evidence-matrix.csv`):

- Counted: Theme Transformer (doi:10.1109/tmm.2022.3161851; matrix directness "indirect", `lit/C02.json` says
  "direct"), MorpheuS (doi:10.1109/taffc.2017.2737984, direct) and Yin-Yang (doi:10.1007/978-3-031-90167-6_1, direct).
- MeloForm (arXiv 2208.14345) is partial and not counted.
- Contrary: ChatMusician (end-to-end models also emit repeat signs), Naruse et al. 2022 (repeated phrase labels did not
  give similar phrases), MeloForm's POP909_lm (100% label repetition), and the looping inflation of motif-derivation
  scores (Music Transformer above Yin-Yang).

Scout candidates (`lit/candidates/scout-music/C02-R2.json`, revision 3, unreviewed):

- "How Close to the Theme? Similarity-label conditioning for game music generation" (arXiv 2611.01047, 2026
  preprint), proposed supports. Theme plus similarity label moves outputs in the requested direction, but covers only
  3-21% of the real gap, and the low label had no effect.
- Collins, Laney, Willis, Garthwaite 2016, AIEDAM (doi:10.1017/s0890060414000687), proposed contrary. Inheriting a
  source piece's repetition pattern was not rated more stylistically successful than a plain Markov model.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` reused).

- Q: Where does the Collins et al. 2016 study go if it verifies? → A: In `contrary`, with a `bearing`; it is evidence against the value of an imposed repetition pattern for rated style, not support. Its finding concerns inherited form (repetition structure), so the bearing must say it limits the reason only for perceived stylistic success, not for controllability or measurability.
- Q: Does a 2026 arXiv preprint with no published version count? → A: Yes, as `version: preprint`, once identity, full text and locator are verified; the preprint status and the small effect (3-21% of the real gap, low label inert) are stated in `limitations` and `counterevidence`.
- Q: Is the similarity-label preprint direct? → A: Yes, if verified: it gives a generator an explicit theme and measures controlled recurrence or similarity on symbolic music. It tests control of similarity to a given theme, not named development operations, so its entailment supports the 'controllable and measurable' half, not the 'named operations' contrast.
- Q: What happens to the Theme Transformer directness mismatch (matrix 'indirect', file 'direct')? → A: Not changed by this feature; recorded in the screening notes for the lead, because counted links keep their verdicts unless a reviewer flags them.
- Q: Is a fourth supporting link allowed when the reason already has 3? → A: Yes, because it adds a different method (a similarity-label control) from a different lab; it is reported as merged, awaiting re-review.

### Checklist review 2026-12-03

Recorded while closing the feature. These resolve wording gaps found by the requirements-quality checklist and align
the spec with what later review rounds did; they do not change what this feature delivered.

- Q: What does a merged entry carry? → A: All scout fields, plus `revision: 3`, `merged_from` (the scout source, or
  `search-RP-043` for a work found by this feature's own targeted search), and a `verification` block {identity_source,
  identity_ok, sha256_ok, locator_read, notes} (data-model.md). The cached copy is recorded as `cache_file` under
  `docs/pdf/` (the gitignored PDF cache this round's brief names; `out/paper-cache` is the round-1 cache with identical
  copies but is not the location of record), `cache_sha256` equal to that file's sha256, and `source_url` of the lawful
  copy.
- Q: What does a screening row hold? → A: The columns of `lit/screening-C02.csv`: work_key, title, year, stage
  (`full_text` for candidates read in full, `identity` for identity failures), decision (include or exclude), reason
  (prefixed with "RP-043:", naming the failed check, the placement or the because-test result) and claim_reason.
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
- Q: When is the Collins AIEDAM copy lawful? → A: Only when the Cambridge Core article page or the Crossref `license`
  field shows open access (gold OA or an OA licence); otherwise the candidate is dropped and logged (research.md R2).
  It verified as open access and went to `contrary`.
- Q: What did later rounds change for C02-R2? → A: Review round 3 judged the similarity-label preprint (arXiv
  2611.01047) partial (context only, not counted); the lead's music-claim rule relabelled the counted links direct,
  including Theme Transformer, which resolves the matrix/file mismatch recorded for the lead.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The scout candidates are verified and merged into the right list (Priority: P1)

The integration lead needs both scout candidates checked independently and placed where their findings belong: the
similarity-label study as a link if it passes the "because" test, the Collins study as contrary evidence.

**Why this priority**: The reason already meets the 3-link target. The value is a fourth, recent, direct study of
theme-conditioned control, and an honestly recorded null result.

**Independent Test**: In `lit/C02.json`, C02-R2 shows each candidate either merged (with "revision": 3 and
"merged_from": "scout-music"), in `links` or in `contrary`, or listed in the screening file as dropped with a reason.

**Acceptance Scenarios**:

1. **Given** the similarity-label preprint passes identity, cache-hash and locator checks, **When** merged, **Then** it
   enters `links` with its limits (preprint, small fraction of the real gap, low label inert) in `limitations` and
   `counterevidence`.
2. **Given** the Collins study passes the checks, **When** merged, **Then** it enters `contrary` with a `bearing` that
   says how it limits the reason.
3. **Given** a candidate fails a check, **When** screened, **Then** it is dropped and logged, not merged.

### User Story 2 - The argument note concedes the strongest counterevidence (Priority: P1)

A reader sees, in at most 4 sentences, how the counted and merged links jointly support the reason, and the concession
that recurrence scores reward looping and that an imposed repetition pattern was not rated better in one listening
study.

**Why this priority**: The owner's rules require counterarguments answered, not ignored. The reviewer rated the
current note "follows; honest", so this is an update, not a rewrite.

**Independent Test**: The note has at most 4 sentences, cites only counted or newly merged links, and names the
looping inflation and the Collins null result.

**Acceptance Scenarios**:

1. **Given** Collins is merged as contrary, **When** the note is updated, **Then** it states the null result and answers
   or concedes it.

### User Story 3 - The round is recorded (Priority: P2)

An auditor can see what was verified and screened for C02-R2 in this round.

**Independent Test**: The search log has one line per lookup, and the screening file has one row per candidate.

**Acceptance Scenarios**:

1. **Given** the feature closes, **When** the logs are read, **Then** both candidates appear with stage and decision.

### Edge Cases

- The 2026 preprint has no published version: it is counted as a preprint and says so.
- A candidate proposed as support is on reading contrary, or the other way round: it goes where its finding belongs.
- The Theme Transformer directness mismatch (matrix "indirect", file "direct") is recorded for the lead and not
  changed by this feature, because existing counted verdicts stand unless a reviewer flags them.
- Another agent edits `lit/C02.json` concurrently: implementation waits for the lead's "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each candidate MUST have its identity confirmed against OpenAlex and Crossref (or the arXiv listing via
  OpenAlex for preprints).
- **FR-002**: Each merged candidate MUST have a lawful open-access copy in `docs/pdf` whose sha256 matches the recorded
  value.
- **FR-003**: Each merged candidate's locator MUST be read by this feature's worker and the paraphrase checked (at
  most 2 sentences, quotes under 15 words).
- **FR-004**: Merged entries MUST keep all scout fields and add "revision": 3 and "merged_from": "scout-music".
- **FR-005**: Supporting findings MUST go to `links`; findings that limit the reason MUST go to `contrary` with a
  `bearing`.
- **FR-006**: Works already present under C02-R2 MUST be skipped.
- **FR-007**: The C02-R2 `argument_note` MUST be at most 4 sentences, cite only counted or newly merged links, and
  concede looping inflation and any merged null result.
- **FR-008**: All lookups MUST be logged in `lit/search-log-C02.jsonl` and all decisions in `lit/screening-C02.csv`.
- **FR-009**: Writes MUST be limited to the C02-R2 entry of `lit/C02.json`, the search log and the screening file; no
  git writes.
- **FR-010**: The feature MUST end "implemented, awaiting re-review"; merged links are not reported as counted.
- **FR-011**: A merged link's `entailment` MUST name which part of the reason it supports (controllable and measurable
  recurrence, or named development operations versus prompt continuation).

### Key Entities

- **Reason C02-R2**: revised text, status (narrowed), links, contrary, argument note.
- **Link / contrary entry**: as in the worker-brief schema, plus revision and merged_from.
- **Scout candidate**: a proposed entry with `verdict_proposed` (supports or contrary).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C02-R2 keeps at least 3 counted links and at least 2 direct ones; it gains up to 1 merged link awaiting
  re-review.
- **SC-002**: 2 of 2 candidates are screened with a recorded decision.
- **SC-003**: 100% of merged entries carry identity, sha256, locator and finding.
- **SC-004**: The argument note has at most 4 sentences and names at least 2 limiting findings (looping inflation and
  the strongest merged contrary result, or "none merged").

## Assumptions

- Existing counted links keep their verdicts (parent clarification).
- 3 links is a target, not a cap; a fourth is allowed because the preprint is a direct study with a different method
  (a similarity-label control).
- Phase B starts only after the lead's "proceed".
- No git writes; the lead commits and runs the re-review and integration.
