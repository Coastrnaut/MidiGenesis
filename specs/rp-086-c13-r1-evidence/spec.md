# Feature Specification: Evidence C13-R1 (metrics capture selected constructs)

**Feature Branch**: none (research ledger task RP-086; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-086 "Evidence C13-R1" (kind evidence, priority P1) from
`docs/lab/paper/ledger.json`, under the umbrella work package `specs/rp-001-evidence-round2` (RP-WP1). Claim C13:
"Symbolic metrics are diagnostics rather than universal musical-quality measures." Reason C13-R1 (unchanged):
"Because metrics capture selected constructs."

## Context and baseline

- Ledger baseline: 2 verified links, 2 direct. Progress after round 2 (`lit/C13.json`, `claim-evidence-matrix.csv`):
  3 counted links (Lerch et al. 2025 survey, direct; Yang and Lerch 2020, direct; Theis et al. 2016, indirect),
  argument note present.
- Round-2 review (`lit/review-round2-C04-C05-C06-C13.json`): Theis link supports (indirect, images); the C13-R1
  argument note is "sound". No reviewer wording fix is outstanding for R1.
- Contrary already recorded: Sequence Tutor (rule metrics preferred by raters in a small study) and the Jazz
  Transformer (symbolic metrics consistent with a blind listening test).
- Unreviewed scout candidates (revision 3) in `lit/candidates/scout-eval/C13-R1.json`: Huang et al. 2025 "Aligning
  Text-to-Music Evaluation with Human Preferences" (audio, MusicPrefs), Yin et al. 2023 "Deep learning's shallow gains"
  (symbolic generation), Urbano, Schedl and Serra 2013 "Evaluation in Music Information Retrieval". `scout-contra/C13.json`
  offers NotaGen only for C13-R3, not R1.

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-001-evidence-round2` (not re-asked): direct = mechanism tested on symbolic music
or LLM music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note
at most 4 sentences; 3 links is a target, not a cap.

Standing lead decisions (recorded, not re-asked):

- PDF cache is `docs/pdf/`; `out/paper-cache` is only a legacy fallback (the ledger acceptance text still names it).
- Directness labels in the round-2 review files win over worker fields; C13 keeps the umbrella definition of
  "direct" (it is not in the C04-C06 / C10-C12 LLM-application group). Every merged link also gets
  `"music_domain": true/false`.
- `no_direct_search` is a one-line string; the full query trail goes in `lit/search-log-C13.jsonl`, tagged RP-086.
- The reviewer checklist (`checklists/evidence.md`) stays open for the independent reviewer; when implement flags it,
  note it and proceed.
- `lit/C13.json` was updated by the review-fix pass (commit 560379dd); re-read it immediately before any edit.
- Closure counts only reviewed (counted) links; merged links end "awaiting re-review". Audit trace tables stay inside
  this feature directory, not scratch.

Resolved autonomously with documented defaults (no owner questions asked):

- Q: Is Huang et al. 2025 (audio text-to-music metrics against listener preference) "direct" for C13-R1? → A: The
  scout label "direct" is kept as a proposal, matching the round-2 precedent that music-evaluation studies outside
  symbolic generation were labelled direct (Urbano et al. 2011, audio similarity, C13-R4); the entry records
  `music_domain: true` and states the audio-not-symbolic limit; the lead's re-review label wins.
- Q: Does a methodological argument (Yin et al. 2023 review section; Urbano et al. 2013 survey) count as evidence for
  a selected-construct reason? → A: Yes, as for the counted Lerch et al. survey, if the locator states the point
  explicitly; its `limitations` must say it is a reasoned position, not a measured correlation.
- Q: Where does Huang et al.'s partly contrary result (a better-designed metric tracks preference moderately, tau
  0.62) go? → A: In the link's `counterevidence` field, not a separate contrary entry (no work in both lists); the
  argument note folds it into the existing concession (metrics can track quality in narrow settings).
- Q: Is a no-direct search needed? → A: No; C13-R1 already has 2 counted direct links, so FR-002 holds without new
  searches; only verification queries are logged.
- Q: What closes the feature? → A: Implemented when every candidate is merged or dropped and the note is updated; the
  link count for closure uses only counted links (3 now), and new links are reported as "merged, awaiting re-review".
- Q (checklist review 2026-12-03): Do later review rounds change this feature's targets? → A: No. Review rounds 3-5
  (`lit/review-round3-C13.json`..`review-round5-C13.json`), `lit/review-rereview-C04-C05-C06-C10-C11-C12-C13-C14.json`
  and the RP-150 red-team merges (`merged_from: "redteam-RP-150"`) later relabelled directness, replaced the
  true/false `music_domain` with a descriptive domain string (round 3: state the domain wherever the work is cited),
  moved or added entries and revised the argument note (`argument_note_revision`). The counts, placements and labels in
  this spec are this feature's revision-3 snapshot; FR-001/FR-002 are judged on the reviewed state the lead's
  `tools/integrate.py` produces. The 4-sentence `argument_note` limit applies to the note as first written by this
  feature; later revisions and red-team merges are governed by their review files.
- Q (checklist review 2026-12-03): Is every candidate decision logged, or only drops? → A: Every candidate decision
  (merge to links, merge to contrary, drop) gets one row in `lit/screening-C13.csv` whose `reason` names this
  feature's RP ID, and every registry call gets one line in `lit/search-log-C13.jsonl` whose `notes` name the RP ID.
- Q (checklist review 2026-12-03): How is SC-003 checked from recorded fields alone? → A: A merged entry (link or
  contrary) passes when it has a resolved identifier (`doi`, `openalex` or `arxiv`), `cache_file`, `cache_sha256`,
  `source_url`, a non-empty `locator` and `finding`, and a `music_domain` value (true/false as first written, or the
  descriptive string later review rounds substituted); merged contrary entries also carry `bearing`. The hash is
  confirmed by recomputing the sha256 of `docs/pdf/<cache_file>`; the decision is the RP-tagged screening row.
- Q (checklist review 2026-12-03): What if every candidate fails verification? → A: Nothing is merged; each candidate
  gets a logged drop; the reason keeps its counted links (3, so FR-001 and FR-002 still hold) and the note may not cite
  a dropped work; the feature still closes as implemented.
- Q (checklist review 2026-12-03): What if OpenAlex is unavailable? → A: The OpenAlex key is sent only as a bearer
  header and never printed or written; on HTTP 429 no keyless or anonymous OpenAlex call is made; identity checks and
  searches fall back to Crossref, DataCite, the arXiv API or Europe PMC, and the 429 is logged in
  `lit/search-log-C13.jsonl`.
- Q (checklist review 2026-12-03): Which counterevidence is "strongest" for the note (FR-006, SC-004)? → A: The
  in-domain result closest to contradicting the reason: when this feature wrote the note, the Jazz Transformer
  (symbolic metrics consistent with a blind listening test), with Huang et al.'s MAD (tau 0.62) as the measured
  narrow-setting case; after the RP-150 red team the system-level ranking results (Lehmkuhl et al.; Grotschla et al.)
  supersede them under the review files. SC-004 is met when the note names at least one of these works as conceded or
  answered.
- Q (checklist review 2026-12-03): Is an accepted manuscript cached under a published DOI admissible (Urbano et al.
  2013)? → A: Yes (research.md D2): identity comes from the published Crossref record; the cached repository accepted
  manuscript is accepted if title and authors match and the locator exists in it; manuscript pagination is recorded
  in `version` and the screening row says the accepted manuscript was cached.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason's evidence is complete and verified (Priority: P1)

The paper's integration lead needs C13-R1 to rest on at least 3 verified, full-text links, with every scout candidate
either merged after the worker's own verification or dropped with a logged reason, so that a reviewer asking "why do
you say each metric captures only a selected construct?" gets checkable, representative evidence.

**Why this priority**: C13 sets what the paper may conclude from metrics (pillar P5); weak or mis-sorted evidence here
undermines every claim that reports metric results.

**Independent Test**: Read `lit/C13.json` reason C13-R1: every link has identity fields as resolved, access full_text,
locator, paraphrase, directness, `music_domain`, cache sha256 and source URL; every scout candidate appears as a merged
link, a contrary entry or a logged drop in `screening-C13.csv`.

**Acceptance Scenarios**:

1. **Given** a scout candidate whose identity, cached PDF hash and locator all check out, **When** it supports the
   reason, **Then** it is merged into links with `revision: 3`, `merged_from: "scout-eval"` and `music_domain`, all its
   fields kept.
2. **Given** a candidate whose finding cuts against the reason (a metric that tracks overall preference well), **When**
   merged, **Then** the contrary part is stated in its `counterevidence` field or, if contrary overall, it goes into
   `contrary`, not `links`.
3. **Given** a candidate that fails identity, PDF or locator verification, **When** screened, **Then** it is dropped
   and the reason is logged in the screening file.
4. **Given** a candidate already present under C13-R1 (same study, any version), **When** merging, **Then** it is
   skipped.

### User Story 2 - The argument note follows only from counted evidence (Priority: P1)

The integration lead needs C13-R1's argument note to explain how the counted and newly merged links jointly entail
the reason and to concede the strongest counterevidence (metrics that agree directionally with listening tests).

**Why this priority**: The owner's assertion-outline definition requires argumentation and answered
counterarguments, not a citation list.

**Independent Test**: The note has at most 4 sentences, names only counted or newly merged links, and names the
strongest contrary result as answered or conceded.

**Acceptance Scenarios**:

1. **Given** the merged evidence, **When** the note is rewritten, **Then** it passes the "why?" and "because" tests for
   the reason and does not say metrics are unrelated to quality.

### Edge Cases

- A candidate is a survey or position statement rather than an experiment (Urbano et al. 2013; Yin et al. review
  section): merged only if the locator states the point explicitly; its `limitations` say it is argument, not
  measurement.
- A candidate is in the audio, not symbolic, domain (Huang et al. 2025): the scout's directness is kept as a proposal
  consistent with round-2 precedent (see Clarifications), `music_domain` records the domain, and the lead's re-review
  label wins.
- A candidate's finding is partly contrary (Huang et al.: a better metric tracks preference moderately): stated in its
  `counterevidence` field and conceded in the note.
- A candidate is already counted under another C13 reason or another claim (Yin et al. under C02, C03, C17; Urbano 2013
  offered also for C13-R4): it may be added under C13-R1 only for a finding that bears on R1.
- The cached PDF is missing or its hash differs: the candidate is not merged until a lawful open-access copy is cached
  and hashed; no paywall bypass.
- Another agent edits `lit/C13.json` concurrently: implementation waits for the lead's "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C13-R1 MUST end with at least 3 verified full-text links (currently 3 counted); 3 is a target, not a cap.
- **FR-002**: C13-R1 MUST keep at least 1 direct link (currently 2); if none remained, a `no_direct_search` trail of at
  least 6 queries over 2 or more sources would be required.
- **FR-003**: Every scout candidate for C13-R1 MUST be verified by the worker before merging: identity via OpenAlex or
  Crossref (arXiv ID through OpenAlex), the cached PDF in `docs/pdf` with its sha256 recomputed, and the locator read
  in the full text.
- **FR-004**: A verified candidate MUST be merged into `links` or `contrary` by its bearing, keeping all its fields,
  with `revision: 3`, `merged_from: "scout-eval"` and `music_domain: true/false`; works already present under C13-R1
  MUST be skipped; no work MUST appear in both `links` and `contrary`.
- **FR-005**: A candidate that fails any check MUST be dropped and the reason logged in `screening-C13.csv`; every
  verification query MUST be logged in `search-log-C13.jsonl` tagged with RP-086.
- **FR-006**: The `argument_note` MUST be at most 4 sentences, follow only from counted or newly merged links, and
  concede or answer the strongest counterevidence.
- **FR-007**: Merged links MUST stay unreviewed (no verdict written by the worker) until the lead's independent
  re-review; the feature ends "implemented, awaiting re-review".
- **FR-008**: Writes MUST be limited to `docs/lab/paper/evidence/literature/C13.json`, `search-log-C13.jsonl`, `screening-C13.csv`,
  new PDFs in gitignored `docs/pdf/`, and this feature directory; no git writes, no master-artifact edits.
- **FR-009**: Quotes MUST be under 15 words; open access only; no provider spend; the OpenAlex key only as a bearer
  header, never printed or written.

### Key Entities

- **Reason C13-R1**: text, revised text (same), status (supported), links, contrary, argument note, optional
  `no_direct_search`.
- **Scout candidate**: work key, identity fields, locator, finding, directness, scout name; verification outcome
  (merge to links, merge to contrary, drop with reason).
- **Verification record**: identity source and result, PDF path and sha256, locator checked; logged in the search log
  and screening file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of C13-R1 scout candidates (3 entries, 3 distinct works) end as merged link, merged contrary or
  logged drop.
- **SC-002**: C13-R1 has at least 3 counted (reviewed) full-text links and at least 1 counted direct link; merged
  links are reported separately as awaiting re-review.
- **SC-003**: 0 merged entries lack identity fields, locator, sha256, source URL or `music_domain`.
- **SC-004**: The argument note has at most 4 sentences and names the strongest contrary result.
- **SC-005**: 0 writes outside the allowed files.

## Assumptions

- The lead's "proceed" message gates implementation; another agent is editing `lit/C13.json` in Phase A.
- Scout candidates are unreviewed leads, not evidence, until the worker verifies them and the lead re-reviews them.
- C13 is not among C04-C06 or C10-C12, so "direct" keeps the umbrella definition (mechanism tested on symbolic music
  or LLM music generation).
- `tools/integrate.py` is rerun by the lead, not by this feature.
