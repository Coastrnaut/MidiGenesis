# Feature Specification: Evidence C13-R2 (metric distributions need a matched reference)

**Feature Branch**: none (research ledger task RP-087; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-087 "Evidence C13-R2" (kind evidence, priority P1) from
`docs/lab/paper/ledger.json`, under the umbrella work package `specs/rp-001-evidence-round2` (RP-WP1). Claim C13:
"Symbolic metrics are diagnostics rather than universal musical-quality measures." Reason C13-R2 (narrowed): "Because
metric distributions differ markedly across genres and corpora, so a value is only interpretable against a matched
genre/corpus reference; whether the encoding alone shifts metric values is not established by the works found."

## Context and baseline

- Ledger baseline: 2 verified links, 2 direct. Progress after round 2: 3 counted links (Yang and Lerch 2020, direct;
  MusPy, direct; McKay and Fujinaga 2004, lowered to indirect by the round-2 reviewer), argument note present.
- Round-2 review (`lit/review-round2-C04-C05-C06-C13.json`): McKay and Fujinaga directness lowered to indirect
  (classification accuracy shows joint feature sets differ, not per-metric distributions); the R2 argument note was
  "slightly overstated" and the lead narrowed it on 2026-12-03. The worker field in `lit/C13.json` still says "direct"
  for McKay and Fujinaga.
- Revision 2 removed Pop Music Transformer from R2: the differences come from models trained on different encodings
  (a generation effect), not encoding-dependence of the metric; the "why" test failed. No contrary entries recorded.
- Unreviewed scout candidates (revision 3) in `lit/candidates/scout-eval/C13-R2.json`: Kumar and Sarmento 2023 "From
  Words to Music" (real-data reference values differ by corpus; tokenization shifts generated-output metrics) and Pop
  Music Transformer again (Huang and Yang 2020, representation shifts output rhythm metrics).

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-001-evidence-round2` (not re-asked): direct = mechanism tested on symbolic music
or LLM music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note
at most 4 sentences; 3 links is a target, not a cap.

Standing lead decisions (recorded, not re-asked):

- PDF cache is `docs/pdf/`; `out/paper-cache` is only a legacy fallback (the ledger acceptance text still names it).
- Directness labels in the round-2 review files win over worker fields; C13 keeps the umbrella definition of
  "direct". Every merged link also gets `"music_domain": true/false`.
- `no_direct_search` is a one-line string; the full query trail goes in `lit/search-log-C13.jsonl`, tagged RP-087.
- The reviewer checklist (`checklists/evidence.md`) stays open for the independent reviewer; when implement flags it,
  note it and proceed.
- `lit/C13.json` was updated by the review-fix pass (commit f274dff4); re-read it immediately before any edit.
- Closure counts only reviewed (counted) links; merged links end "awaiting re-review". Audit trace tables stay inside
  this feature directory.

Resolved autonomously with documented defaults (no owner questions asked):

- Q: Is Pop Music Transformer re-merged now that a scout re-offers it? → A: No. The scout's entry repeats the finding
  the revision-2 reviewer rejected and itself calls the effect model-mediated, so the objection is not answered; it is
  logged as a screening exclude for C13-R2 (reason: reviewer verdict stands), and `removed_links` is unchanged.
- Q: Which part of Kumar and Sarmento 2023 is merged? → A: The link is merged for its real-data reference values that
  differ by corpus (Folk, MAESTRO, DadaGP), which supports the reason as worded (direct, `music_domain: true`); the
  tokenization result is stated in `limitations` as model-mediated, and the reason's encoding concession is kept, not
  widened.
- Q: How is the McKay and Fujinaga directness fixed? → A: The worker field is set to "indirect" with a `lead_fix` note
  citing `review-round2-C04-C05-C06-C13.json`; counted direct links stay 2 (Yang and Lerch, MusPy).
- Q: What is the strongest counterevidence when the contrary list is empty? → A: The note names the conceded gaps
  instead (encoding alone not shown; McKay shows joint, not per-metric, differences); no new contrary search is
  required, but any contrary work met during verification is screened and logged.
- Q: Is a no-direct search needed? → A: No; R2 has 2 counted direct links.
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
- Q (checklist review 2026-12-03): Which checks does an excluded re-offered work need (Pop Music Transformer)? → A: The
  three checks of FR-003 are required before any merge; a candidate excluded on the recorded reviewer objection needs
  only identity matching the `removed_links` entry and a logged screening row, since no merge follows.
- Q (checklist review 2026-12-03): When does a re-offered work "answer the recorded objection"? → A: Only if the new
  entry shows a metric value shifting when the same fixed piece is re-encoded (an encoding effect not mediated by a
  model trained on that encoding); a scout entry that repeats the model-mediated finding does not.
- Q (checklist review 2026-12-03): How is SC-003 checked for new links the round-2 review file does not cover? → A:
  Each link's `directness` is compared with the label in the newest review file that covers it (round 2 for revision
  1-2 links; `review-round3-C13.json` or later for revision-3 links); before that re-review a new link's label is a
  proposal under the umbrella definition and SC-003 counts only reviewed links.
- Q (checklist review 2026-12-03): How is SC-004 judged? → A: The note contains a sentence that either states that an
  encoding-only effect on metric values is not shown, or names the link that shows it and for which metric family.
- Q (checklist review 2026-12-03): Is a contrary work met during verification merged? → A: It is screened and logged;
  it is merged into `contrary` only after the three FR-003 checks; otherwise it stays a screening row for the lead.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason's evidence is complete and verified (Priority: P1)

The integration lead needs C13-R2 to rest on at least 3 verified full-text links, with each scout candidate merged
after the worker's own verification or dropped with a logged reason, and with directness labels matching the round-2
review, so that a reviewer asking "why must a metric value be read against a matched reference?" gets checkable,
representative evidence.

**Why this priority**: Every metric result in the paper is reported against reference bands; this reason justifies
that practice.

**Independent Test**: Read `lit/C13.json` reason C13-R2: every link has identity fields, access full_text, locator,
paraphrase, directness matching the review file, `music_domain` on merged links, sha256 and source URL; every scout
candidate appears as merged link, contrary entry or logged drop in `screening-C13.csv`.

**Acceptance Scenarios**:

1. **Given** a candidate whose identity, cached PDF hash and locator check out and whose finding shows corpus- or
   genre-dependent metric values, **When** merged, **Then** it enters links with `revision: 3`,
   `merged_from: "scout-eval"` and `music_domain`, all fields kept.
2. **Given** a candidate previously removed from R2 by a reviewer verdict (Pop Music Transformer), **When** the scout
   re-offers it with the same finding, **Then** it is not re-merged unless the new entry answers the recorded
   objection, and the decision is logged.
3. **Given** a candidate whose finding supports only the conceded encoding part, **When** merged, **Then** the reason's
   wording is not widened beyond what the evidence shows (model-mediated, not fixed-piece re-encoding).
4. **Given** a candidate that fails verification, **When** screened, **Then** it is dropped with a logged reason.

### User Story 2 - The argument note follows only from counted evidence (Priority: P1)

The note must explain how counted and newly merged links jointly entail the narrowed reason, keep the lead's narrowing
of McKay and Fujinaga (joint, not per-metric), and concede the strongest counterevidence or gap.

**Independent Test**: At most 4 sentences; names only counted or newly merged links; states the remaining encoding gap
or what new evidence changes about it.

**Acceptance Scenarios**:

1. **Given** the merged evidence, **When** the note is rewritten, **Then** it passes the "why?" and "because" tests and
   does not claim encoding alone shifts metric values unless a link shows it.

### Edge Cases

- A scout re-offers a work removed by a reviewer: the reviewer verdict stands unless the candidate's finding answers
  the objection; at most it is recorded as a screening decision.
- A candidate's support is mixed (corpus part supports R2; representation part is model-mediated): merged for the part
  that passes; the other part is stated in `limitations`.
- No contrary evidence exists: the note says so and names the strongest gap instead.
- Directness in the worker field disagrees with the review file: the review label wins (lead decision).
- Concurrent edits to `lit/C13.json`: implementation waits for the lead's "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C13-R2 MUST end with at least 3 verified full-text links (currently 3 counted).
- **FR-002**: C13-R2 MUST keep at least 1 direct link (currently 2: Yang and Lerch, MusPy).
- **FR-003**: Every scout candidate for C13-R2 MUST be verified before merging: identity via OpenAlex or Crossref, the
  cached PDF in `docs/pdf` with sha256 recomputed, the locator read in the full text.
- **FR-004**: A verified candidate MUST be merged into `links` or `contrary` by its bearing with `revision: 3`,
  `merged_from: "scout-eval"` and `music_domain`; works already present or removed by a reviewer verdict MUST NOT be
  re-merged unless the objection is answered; no work in both lists.
- **FR-005**: The McKay and Fujinaga link's directness MUST match the round-2 review label (indirect), recorded as a
  lead fix.
- **FR-006**: Drops MUST be logged in `screening-C13.csv` and verification queries in `search-log-C13.jsonl`, tagged
  RP-087.
- **FR-007**: The `argument_note` MUST be at most 4 sentences, follow only from counted or newly merged links, keep the
  round-2 narrowing and concede the strongest counterevidence or gap.
- **FR-008**: Merged links stay unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-009**: Writes limited to `lit/C13.json`, `search-log-C13.jsonl`, `screening-C13.csv`, new PDFs in `docs/pdf/`,
  and this feature directory; no git writes. Quotes under 15 words; open access only; OpenAlex key only as a bearer
  header.

### Key Entities

- **Reason C13-R2**: text, revised text (narrowed), status, links, contrary (empty), removed_links, argument note.
- **Scout candidate**: identity fields, locator, finding, directness, scout; verification outcome.
- **Verification record**: identity result, PDF path and sha256, locator checked; logged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of C13-R2 scout candidates (2 entries, 2 works) end as merged link, merged contrary or logged drop.
- **SC-002**: C13-R2 has at least 3 counted (reviewed) full-text links and at least 1 counted direct link; merged
  links are reported separately as awaiting re-review.
- **SC-003**: 0 link directness labels disagree with the round-2 review file.
- **SC-004**: The argument note has at most 4 sentences and states the encoding gap or what changed it.
- **SC-005**: 0 writes outside the allowed files.

## Assumptions

- The lead's "proceed" gates implementation; another agent edits `lit/C13.json` in Phase A.
- Direct = mechanism tested on symbolic music or LLM music generation (umbrella definition; C13 is not in the
  LLM-application group).
- `tools/integrate.py` is rerun by the lead.
