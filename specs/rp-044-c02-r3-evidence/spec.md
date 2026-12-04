# Feature Specification: Evidence C02-R3 (boundary marking and explicit boundary timelines)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-044, P2)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-044 Evidence C02-R3. Boundaries are marked by cadential harmony and long notes in real
songs; generators without position information do not reproduce this; an explicit boundary timeline restores it.
Baseline 3 counted (Dai 2020, Naruse 2022, Dai 2022; 1 direct). Merge scout-theory (van Kranenburg 2020 rule mining
doi:10.5281/zenodo.4245421; Sears et al. 2018 JNMR cadence expectations doi:10.1080/09298215.2017.1367010) and scout-hci
(Sears et al. 2014 Perceiving the Classical Cadence doi:10.1525/mp.2014.31.5.397) after own verification; these support
the first (corpus/perception) clause only. Argument note <=4 sentences; concede same-lab POP909 dependence and listener
identification gap. Writes only lit/C02.json, search log, screening. Ends implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2`. Claim C02: "Hierarchical musical plans can improve explicit
long-form structural control."

The reason has three clauses:

- (a) In real songs, phrase and section boundaries are marked by cadential harmony and long notes.
- (b) Generators without explicit position information do not reproduce this marking.
- (c) A generator given an explicit timeline of boundary positions marks them more often than its ablations, though
  listeners still identify them less often than in real songs.

Counted links (matrix, 2026-12-03):

- Dai et al. 2020 (arXiv 2010.07518, direct): clause a on POP909.
- Dai, Yu, Dannenberg 2022 (arXiv 2209.00182, indirect): clause b; it is also listed as contrary for the "pasting"
  caveat.
- Naruse et al. 2022 (doi:10.5281/zenodo.7316611, indirect): clause c.

The adversarial review (C4) asks that the generator clause be attributed to Naruse alone.

Scout candidates (revision 3, unreviewed):

- scout-theory: van Kranenburg and Kearns 2020, rule mining for local boundary detection in folk and chorale melodies
  (ISMIR); Sears et al. 2018, IDyOM expectations at Haydn cadences (JNMR).
- scout-hci: Sears et al. 2014, perceived closure by cadence category (Music Perception); the scout restricts it to
  clause a.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` reused).

- Q: Are corpus and perception studies of boundary marking 'direct' for C02-R3? → A: Corpus studies of symbolic melodies or scores are direct for clause a only (it is a claim about symbolic music); the perception study (audio or performed excerpts rated by listeners) is indirect. No candidate is direct for clauses b or c.
- Q: The reason says 'in real songs'; do folk-song, chorale and Haydn-quartet corpora support it? → A: Yes for clause a, with the scope stated: they show the marking across genres other than pop, which answers the single-corpus concession; each link's `limitations` names its corpus and says it is not pop song generation.
- Q: Which year and venue are recorded for the Music Perception article whose Crossref issued date (2012) differs from its volume year (2014)? → A: The Crossref-resolved metadata is recorded as resolved, the volume and issue (31(5)) are kept, and the discrepancy is noted in `limitations`; the bibliographic year follows the volume (2014).
- Q: Dai, Yu and Dannenberg 2022 is both a counted link and a contrary entry; is that changed? → A: No. It supports clause b and its 'pasting into a template' caveat limits clause c; both uses stay, and the argument note states the caveat.
- Q: Must the argument note change if no candidate verifies? → A: Yes, still: the note must attribute clause c to Naruse et al. alone (adversarial review C4), even if no new link is merged.

### Checklist review 2026-12-03

Recorded while closing the feature. These resolve wording gaps found by the requirements-quality checklist and align
the spec with what later review rounds did; they do not change what this feature delivered.

- Q: What does a merged entry carry? → A: All scout fields, plus `revision: 3`, `merged_from` (the scout source, or
  `search-RP-044` for a work found by this feature's own targeted search), and a `verification` block {identity_source,
  identity_ok, sha256_ok, locator_read, notes} (data-model.md). The cached copy is recorded as `cache_file` under
  `docs/pdf/` (the gitignored PDF cache this round's brief names; `out/paper-cache` is the round-1 cache with identical
  copies but is not the location of record), `cache_sha256` equal to that file's sha256, and `source_url` of the lawful
  copy.
- Q: What does a screening row hold? → A: The columns of `lit/screening-C02.csv`: work_key, title, year, stage
  (`full_text` for candidates read in full, `identity` for identity failures), decision (include or exclude), reason
  (prefixed with "RP-044:", naming the failed check, the placement or the because-test result) and claim_reason.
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
- Q: Which version is recorded for a repository author copy? → A: `version: accepted manuscript`, with locators mapped
  to that copy, accepted only if the repository record shows public access (research.md R2).
- Q: What did later rounds change for C02-R3? → A: Review round 3 judged Sears et al. 2018 partial (context only,
  not counted); the lead's music-claim rule relabelled Naruse et al. and Dai, Yu and Dannenberg 2022 direct, and the
  Naruse entailment was limited to listener-judged boundaries.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Clause (a) gains independent corpus and perception evidence (Priority: P1)

The integration lead needs the first clause to rest on more than one lab and one pop corpus, so that "boundaries are
marked by cadence and long notes" is shown to be representative rather than a property of POP909 alone.

**Why this priority**: The reviewer's standing concession for C02-R3 is that two links share a lab and a corpus.
Independent corpus and perception studies answer it for clause a.

**Independent Test**: In `lit/C02.json`, each verified candidate is merged into C02-R3 `links` with "revision": 3,
"merged_from" (scout-theory or scout-hci), and an entailment and limitation that confine it to clause a.

**Acceptance Scenarios**:

1. **Given** a candidate passes identity, cache-hash and locator checks, **When** merged, **Then** its `entailment`
   names clause a only, and its `limitations` state the transfer gap (folk, chorale or Classical corpus, not pop song
   generation).
2. **Given** a candidate fails a check, **When** screened, **Then** it is dropped and the reason logged.
3. **Given** a candidate repeats a work already under C02-R3, **When** merging, **Then** it is skipped.

### User Story 2 - The argument note attributes each clause correctly (Priority: P1)

A reader sees, in at most 4 sentences, which links carry which clause. The generator clause rests on Naruse alone, the
corpus clause on Dai 2020 plus the independent studies, and the note concedes the remaining weaknesses: the generator
evidence comes from one lab, listener identification falls short of real songs, and harmony-frame causation is untested.

**Why this priority**: The adversarial review C4 flagged exactly this misattribution in the manuscript sentence.

**Independent Test**: The note has at most 4 sentences, attributes clause c only to Naruse et al., cites only counted
or newly merged links, and states at least the listener gap and the single-generator-study concession.

**Acceptance Scenarios**:

1. **Given** the merged links, **When** the note is rewritten, **Then** it follows only from them and concedes the
   strongest counterevidence (the "pasting into a template" caveat of Dai 2022 and the listener gap).

### User Story 3 - The round is recorded (Priority: P2)

**Independent Test**: The search log has one line per lookup; the screening file has one row per candidate (3).

**Acceptance Scenarios**:

1. **Given** the feature closes, **When** the logs are read, **Then** all 3 candidates appear with stage and decision.

### Edge Cases

- A candidate supports the boundary-marking clause only for melodies or for Classical cadences: kept as clause-a
  support, with the scope limit stated.
- The Music Perception item shows a Crossref issued date (2012) that differs from the print year (2014): the resolved
  values are recorded, and the difference is noted.
- A perception study supports listeners' sense of closure rather than corpus marking: allowed for clause a only if the
  "because" test passes ("boundaries are marked by cadences" because listeners hear cadences as phrase endings);
  otherwise it is dropped.
- Another agent edits `lit/C02.json` concurrently: implementation waits for "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each candidate MUST have its identity confirmed against OpenAlex and Crossref or DataCite.
- **FR-002**: Each merged candidate MUST have a lawful open-access copy in `docs/pdf` with a matching sha256.
- **FR-003**: Each merged candidate's locator MUST be read by this feature's worker and its paraphrase checked (at
  most 2 sentences, quotes under 15 words).
- **FR-004**: Merged links MUST keep all scout fields and add "revision": 3 and "merged_from": "scout-theory" or
  "scout-hci".
- **FR-005**: Merged links MUST state in `entailment` which clause they support. Clause a only for all three
  candidates, unless their text shows otherwise.
- **FR-006**: Works already under C02-R3 MUST be skipped.
- **FR-007**: The C02-R3 `argument_note` MUST be at most 4 sentences, attribute clause c to Naruse et al. alone, cite
  only counted or newly merged links, and concede the strongest counterevidence.
- **FR-008**: All lookups and decisions MUST be logged in `lit/search-log-C02.jsonl` and `lit/screening-C02.csv`.
- **FR-009**: Writes MUST be limited to the C02-R3 entry of `lit/C02.json`, the search log and the screening file; no
  git writes.
- **FR-010**: The feature MUST end "implemented, awaiting re-review".
- **FR-011**: Directness MUST be: corpus studies of symbolic music direct for clause a only; perception studies
  indirect; each link's `limitations` MUST name its corpus or stimuli.

### Key Entities

- **Reason C02-R3**: three clauses (a corpus marking, b generator failure, c timeline restores), links, contrary,
  argument note.
- **Link**: worker-brief schema plus revision, merged_from and the clause it supports.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C02-R3 keeps 3 counted links and at least 1 direct one; clause a gains up to 3 merged links from at
  least 1 lab other than the POP909 authors.
- **SC-002**: 3 of 3 candidates are screened with a recorded decision.
- **SC-003**: 100% of merged links carry identity, sha256, locator, finding and the clause they support.
- **SC-004**: The argument note has at most 4 sentences and attributes clause c to a single generator study.

## Assumptions

- Existing counted links keep their verdicts.
- More than 3 links is allowed here because the new ones add a different method (rule mining, probabilistic
  expectation, perception experiment) and an independent corpus.
- Phase B starts only after the lead's "proceed"; no git writes.
- Merged links count only after the lead's independent re-review; this feature reports them as merged, awaiting
  re-review.
