# Feature Specification: Evidence C16-R2 (conditioning parts on shared context yields measurable cross-part relations)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-099, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-099 (`docs/lab/paper/ledger.json`), "Evidence C16-R2", priority P1, baseline
2 verified / 0 direct. Reason C16-R2 (original "Because role rhythms coordinate tracks.", status narrowed), revised:
"Because, in learned generators, conditioning one part on other parts or on shared context yields measurable
cross-part relations (chord agreement with a shared progression in a symbolic system; beat alignment with the
accompaniment in an audio system); no symbolic evidence for rhythmic alignment between parts was found."

## Context and baseline

Claim C16: explicit rhythmic and expressive parameters can improve control of measurable performance attributes
(revised claim in `lit/C16.json` states that no symbolic evidence was found for rhythmic alignment between parts or
for rule-based role rhythms).

C16-R2 has 2 counted links in `claim-evidence-matrix.csv`, both indirect: PopMAG (doi:10.1145/3394171.3413721,
chord agreement, symbolic) and JukeDrummer (arxiv:2210.06007, beat alignment, audio). Two further links are in the
links list but not counted (verdict partial): SyncTrack (arxiv:2603.01101) and Lattner and Grachten 2019
(doi:10.1109/waspaa.2019.8937261, reconstruction with codes inferred from the target). Contrary items: MuseGAN
(doi:10.1609/aaai.v32i1.11312, coupling overshoots human values), Makris et al. 2019 (doi:10.1007/s00521-018-3708-6,
metre alone did as well) and JukeDrummer Sec 7 (one reference drum part understates valid alternatives). The round-2
review judged the argument note "overstated" and asked for the Lattner and Grachten rewrite; the review-fix pass
(commit 560379dd) appears to have applied it.

Scout round 3 offered one candidate (`candidates/scout-music/C16-R2.json`):
- Makris, Guo, Kaliakatsos-Papakostas and Herremans 2022, Conditional Drums Generation Using Compound Word
  Representations (doi:10.1007/978-3-031-03789-4_12; arXiv 2202.04464; EvoMUSART 2022), proposed supports, direct: a
  symbolic drum generator conditioned on bass and guitar tracks came closest to ground truth on high-level rhythm
  features including a groove-consistency measure that includes the conditioning tracks. Cached PDF
  `docs/pdf/arxiv-2202.04464.pdf`. It would be the first symbolic evidence for rhythmic fit between parts.

Definitions are inherited from `specs/rp-001-evidence-round2`: direct = mechanism tested on symbolic music or LLM
music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note at
most 4 sentences; 3 links is a target, not a cap.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: (Lead decision) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored); `out/paper-cache` is only a legacy
  fallback named in the umbrella spec and the ledger acceptance text. The candidate PDF is present in `docs/pdf/`.
- Q: What does "closure" count? → A: Only reviewed (matrix-counted) links. A merged link carries `revision: 3` and
  `merged_from: "scout-music"`, does not raise the counted total, and the reason reports "counted 2 + merged pending
  M"; the task ends "implemented, awaiting re-review". The two partial links (SyncTrack, Lattner and Grachten) stay
  uncounted.
- Q: Which directness label and verdict does Makris 2022 get? → A: No round-2 reviewer label exists, so the umbrella
  definition applies: drum generation conditioned on other symbolic tracks is direct; `music_domain: true`. The
  proposed verdict is "supports" only if a reported measure relates the generated drums to the conditioning tracks
  (cross-part); if every reported measure is within-track or against the reference drums, it is merged as
  "partial" with that reason, mirroring the reviewer's treatment of Lattner and Grachten.
- Q: When is a no-direct closure (`no_direct_search`) written? → A: Only if Makris 2022 is dropped or merged as
  partial or indirect; then at least 6 queries across 2 or more sources (OpenAlex plus Crossref or arXiv listing)
  are run and logged with tag RP-099 and the one-line string is added. If it is merged as a direct supporting link,
  no closure is written and the lead is told that a rejected re-review would reopen the closure search.
- Q: May the narrowed reason text or the claim's "no symbolic evidence" clause be updated after the merge? → A: Not
  before re-review. A proposed rewording is recorded in this feature directory for the lead.
- Q: Does the 4-sentence argument-note limit bind the note after later review rounds? → A: It binds the note this
  task writes (checked at this task's closure, SC-003). Later red-team (RP-153) and independent re-review rounds may
  lengthen the note to answer their findings; those changes are governed by the review files
  (`lit/review-round*-C16.json`, `lit/redteam-C16*.json`) and by the node's word budget in RP-133, not by this task.
- Q: Where do the per-candidate audit trace tables go? → A: Inside this feature directory (the plan's research and
  data-model files), not in `lit/`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The scout candidate is verified and merged or dropped (Priority: P1)

The paper's integration lead needs the Makris 2022 candidate verified (identity, cached full text, locator) and
merged in its proposed role, so the re-reviewer can decide whether C16-R2 gains its first direct, symbolic link.

**Why this priority**: The reason has no direct link and only 2 counted links; this candidate is the only route to
the target named in the acceptance text.

**Independent Test**: The candidate has a screening row with a decision; if merged it appears in the C16-R2 links
with all its fields, `revision: 3`, `merged_from: "scout-music"` and `music_domain: true`.

**Acceptance Scenarios**:

1. **Given** the DOI resolves to the recorded title, authors, year and venue, the cached PDF hash matches and the
   locator supports the finding, **When** verified, **Then** the candidate is merged as a link.
2. **Given** any check fails, **When** verified, **Then** the candidate is not merged, the reason is logged, and a
   no-direct closure is recorded (story 3).
3. **Given** the work is already present under C16-R2, **When** merging, **Then** it is skipped (the 2019 Makris
   paper is a different work and does not block the merge).

### User Story 2 - The argument note follows from counted or merged links and concedes the counterevidence (Priority: P1)

The lead needs the C16-R2 argument note to show, in at most 4 sentences, how the links jointly entail the narrowed
reason and to concede the strongest counterevidence (MuseGAN overshoot; metre alone did as well; one reference part
understates valid alternatives).

**Independent Test**: Every work named in the note is a counted link or a merged item of C16-R2; the note has 4 or
fewer sentences; Lattner and Grachten appear, if at all, only as "partial, not counted".

**Acceptance Scenarios**:

1. **Given** Makris 2022 merged, **When** the note is updated, **Then** it says the symbolic rhythmic-fit evidence is
   pending re-review and that its groove-consistency measure mixes within-track and cross-track similarity.

### User Story 3 - Verification queries, decisions and any no-direct closure are logged (Priority: P2)

**Independent Test**: `lit/search-log-C16.jsonl` has one entry per query tagged RP-099; `lit/screening-C16.csv` has
one row for the candidate decision under C16-R2; if no direct link is merged, `no_direct_search` is a one-line
string and the trail has at least 6 queries across 2 or more sources.

### Edge Cases

- The Springer chapter is not open access: the arXiv preprint (same study) is the read version; both IDs are kept and
  the published record is preferred for identity.
- The preprint's table numbers or values differ from the published chapter: the version read is named in the
  locator.
- The groove-consistency measure does not isolate cross-part alignment: the entailment is narrowed to what the
  measure shows, or the candidate is merged as partial.
- Another agent edits `lit/C16.json`: implement waits for "proceed" and re-reads the file before writing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C16-R2 MUST keep its 2 counted links and aim for at least 3 verified full-text links with at least 1
  direct link; otherwise the searches showing none MUST be recorded.
- **FR-002**: The candidate MUST be verified before merging: identity via Crossref and OpenAlex, the cached PDF in
  `docs/pdf/` with its sha256, and the locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged into `links` keeping all its fields, with `revision: 3`,
  `merged_from: "scout-music"` and `music_domain: true`.
- **FR-004**: Works already present under C16-R2 MUST be skipped.
- **FR-005**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C16.csv`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, name only counted or newly merged items, explain the
  joint entailment and concede the strongest counterevidence.
- **FR-007**: Every query MUST be logged in `lit/search-log-C16.jsonl` with the tag RP-099.
- **FR-008**: If no direct supporting link is merged (candidate dropped, partial or indirect), `no_direct_search` MUST
  be a one-line string, backed by at least 6 logged queries across 2 or more sources (OpenAlex plus Crossref or the
  arXiv listing), within the OpenAlex budget of at most 60 searches per worker named in plan.md.
- **FR-009**: Writes MUST be limited to `lit/C16.json`, `lit/search-log-C16.jsonl`, `lit/screening-C16.csv` and this
  feature directory; no git writes; `.specify/feature.json` untouched.
- **FR-010**: Merged items MUST stay uncounted until the lead's independent re-review; closure reports "counted N +
  merged pending M" and the task ends "implemented, awaiting re-review".
- **FR-011**: The reason's `revised_text` and the claim's "no symbolic evidence" clause MUST NOT be changed before
  re-review; a proposed rewording is recorded for the lead instead.
- **FR-012**: Quotes MUST be under 15 words; open-access full text only.
- **FR-013**: The merged link's verdict MUST be "supports" only if a reported measure relates generated drums to the
  conditioning tracks; otherwise "partial", with the reason stated.
- **FR-014**: The audit trace (identity, hash, locator, decision) and any proposed rewording MUST be kept inside this
  feature directory.
- **FR-015**: A direct link found by the closure search MUST pass the same checks, be cached open access in
  `docs/pdf/`, carry `revision: 3`, `found_by: "RP-099"` (no `merged_from`) and `music_domain`, and stay uncounted
  until re-review.
- **FR-016**: Listening or rating results of a merged work (Makris 2022's listener ratings) MUST be stated as results
  for that cited system only; neither the link, the note nor the proposed rewording may present them as a quality
  claim about MidiGenesis output.

### Key Entities

- **Reason C16-R2**: id, text, revised text, status, links (counted and partial), contrary, note, argument note,
  optional no-direct closure.
- **Candidate**: scout source, work key, identity fields, locator, finding, entailment, cache file and sha256,
  proposed verdict.
- **Verification record**: identity result, hash match, locator read, decision with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 scout candidates for C16-R2 has a logged decision.
- **SC-002**: C16-R2 ends with 2 counted links plus either 1 merged direct link pending re-review or a one-line
  no-direct closure backed by at least 6 queries across 2 or more sources.
- **SC-003**: The argument note has 4 or fewer sentences and 100% of the works it names are counted, partial or
  merged items of C16-R2, each labelled as such.
- **SC-004**: 0 files written outside the three permitted lit files and this feature directory.

## Assumptions

- The ledger baseline (2/0) and the matrix agree for C16-R2.
- Existing counted and partial links keep their review verdicts.
- If the candidate is merged, no new search is run beyond verification (the merged direct link answers the
  "if any exists" clause pending re-review).
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C16.json`.
