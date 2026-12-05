# Feature Specification: Evidence C16-R1 (meter-aware patterns constrain timing)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-098, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-098 (`docs/lab/paper/ledger.json`), "Evidence C16-R1", priority P1, ledger
baseline 2 verified / 2 direct. Reason C16-R1: "Because meter-aware patterns constrain timing." (revised text: same;
status supported).

## Context and baseline

Claim C16: explicit rhythmic and expressive parameters can improve control of measurable performance attributes
(revised claim in `lit/C16.json`: meter-aware rhythm representations and velocity/timing parameters make timing,
density and dynamics controllable and measurable; targets are style-relative ranges, not maxima; listening results
concern the cited systems only).

C16-R1 has 3 counted links in `claim-evidence-matrix.csv`, all direct: Huang and Yang 2020, Pop Music Transformer
(doi:10.1145/3394171.3413671), Makris et al. 2019 (doi:10.1007/s00521-018-3708-6) and von Rütte et al. 2023, FIGARO
(arxiv:2201.10936, counted after the round-2 re-review). The ledger baseline (2/2) predates the FIGARO re-review; the
matrix is authoritative and the difference is reported to the lead (ledger baselines are lead-owned). Contrary
items: Syncopation and the Score (doi:10.1371/journal.pone.0074692), Theme Transformer (doi:10.1109/tmm.2022.3161851)
and Pop Music Transformer's own Sec 5.3 (grid over-regularises timing). The round-2 review judged the argument note
"sound with edit" (say "removing the meta-information tokens, including time signature and density"; all three
links are learned models); the review-fix pass (commit 560379dd) appears to have applied that wording.

Scout round 3 offered one candidate (`candidates/scout-music/C16-R1.json`; `scout-contra/C16.json` targets C16-R3):
- BEAT (arxiv:2604.19532, Qian et al., ICML 2026), proposed supports, direct: a uniform beat-step tokenization gave
  groove-consistency distributions much closer to real music than event-based tokenizations with identical models,
  and kept time-shifted patterns precise where REMI degraded. Cached PDF `docs/pdf/pmlr2026-beat-tokenization.pdf`.

Definitions are inherited from `specs/rp-001-evidence-round2`: direct = mechanism tested on symbolic music or LLM
music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note at
most 4 sentences; 3 links is a target, not a cap.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: (Lead decision) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored); `out/paper-cache` is only a legacy
  fallback named in the umbrella spec and the ledger acceptance text. The BEAT PDF is present in `docs/pdf/`.
- Q: What does "closure" count? → A: Only reviewed (matrix-counted) links. A merged link carries `revision: 3` and
  `merged_from: "scout-music"`, does not raise the counted total, and the reason reports "counted 3 + merged pending
  M"; the task ends "implemented, awaiting re-review".
- Q: Which directness label does BEAT get? → A: Round-2 reviewer labels win where they exist; BEAT has none, so the
  umbrella definition applies: a tokenization tested in symbolic music generation is direct, matching the reviewer's
  direct labels for Pop Music Transformer and FIGARO on this reason. `music_domain: true`.
- Q: BEAT exists as an arXiv preprint and an ICML 2026 (PMLR) paper; which is cited? → A: The same study counts
  once. The published record is preferred for identity and venue; both IDs are kept, and the work key stays as the
  scout recorded it so later matching works. The locator names the version actually read (the cached PDF).
- Q: The ledger baseline says 2/2 but the matrix says 3/3; which wins? → A: The matrix (FIGARO was counted in the
  round-2 re-review). Ledger baselines are lead-owned: the difference is reported, not edited.
- Q: Which single item is "the strongest counterevidence" the note must concede? → A: Pop Music Transformer's own
  Sec 5.3 (a grid over-regularises timing), because it comes from a counted link and contradicts the reason's
  direction directly; Syncopation and the Score (syncopation measures only approximate perception) is the second
  item and is conceded if space allows. Other contrary items are optional.
- Q: Does the 4-sentence argument-note limit bind the note after later review rounds? → A: It binds the note this
  task writes (checked at this task's closure, SC-003). Later red-team (RP-153) and independent re-review rounds may
  lengthen the note to answer their findings; those changes are governed by the review files
  (`lit/review-round*-C16.json`, `lit/redteam-C16*.json`) and by the node's word budget in RP-133, not by this task.
- Q: Where do the per-candidate audit trace tables go? → A: Inside this feature directory (the plan's research and
  data-model files), not in `lit/`; `lit/` keeps only the three permitted files.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The scout candidate is verified and merged or dropped (Priority: P1)

The paper's integration lead needs the BEAT candidate verified (identity, cached full text, locator) and merged in
its proposed role, so the re-reviewer sees a complete, traceable item.

**Why this priority**: An unverified candidate cannot enter the evidence base; this is the feature's core work.

**Independent Test**: The candidate has a screening row with a decision; if merged it appears in the C16-R1 links
with all its fields, `revision: 3`, `merged_from: "scout-music"` and `music_domain: true`.

**Acceptance Scenarios**:

1. **Given** the arXiv ID and the PMLR record resolve to the recorded title, authors, year and venue, the cached PDF
   hash matches and the locator supports the finding, **When** verified, **Then** BEAT is merged as a link.
2. **Given** any check fails, **When** verified, **Then** BEAT is not merged and the reason is logged in the screening
   file.
3. **Given** the work is already present under C16-R1, **When** merging, **Then** it is skipped.

### User Story 2 - The argument note follows from counted or merged links and concedes the counterevidence (Priority: P1)

The lead needs the C16-R1 argument note to show, in at most 4 sentences, how the links jointly entail the reason and
to concede the strongest counterevidence (grid tokens over-regularise timing; syncopation measures only approximate
perception).

**Independent Test**: Every work named in the note is a counted link or a merged item of C16-R1; the note has 4 or
fewer sentences; it keeps the reviewer's FIGARO wording and the "all learned models" scope.

**Acceptance Scenarios**:

1. **Given** BEAT merged, **When** the note is updated, **Then** it states that BEAT's evidence is a learned
   representation, not rule-based meter-aware patterns, and that closer groove consistency is a fidelity measure,
   not a quality judgement.

### User Story 3 - Verification queries and decisions are logged (Priority: P2)

**Independent Test**: `lit/search-log-C16.jsonl` has one entry per verification query tagged RP-098, and
`lit/screening-C16.csv` has one row for the BEAT decision under C16-R1.

### Edge Cases

- The cached PDF hash differs from the recorded sha256: re-fetch from the recorded open-access URL and re-hash, or
  drop; both hashes are logged.
- The PMLR proceedings record and the arXiv record differ in title or authors: the published record wins; both IDs
  are kept (same study counts once).
- The locator pages (PDF pp. 5, 8, 9, 30) do not match the numbers in the finding: the finding is corrected from the
  text read, or the candidate is dropped.
- Another agent edits `lit/C16.json`: implement waits for "proceed" and re-reads the file before writing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C16-R1 MUST keep at least 3 counted full-text links and at least 1 direct link (matrix baseline 3/3).
- **FR-002**: The candidate MUST be verified before merging: identity via OpenAlex or Crossref and the arXiv record,
  the cached PDF in `docs/pdf/` with its sha256, and the locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged into `links` keeping all its fields, with `revision: 3`,
  `merged_from: "scout-music"` and `music_domain: true`.
- **FR-004**: Works already present under C16-R1 MUST be skipped.
- **FR-005**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C16.csv`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, name only counted or newly merged items, explain the
  joint entailment and concede the strongest counterevidence.
- **FR-007**: Every verification query MUST be logged in `lit/search-log-C16.jsonl` with the tag RP-098.
- **FR-008**: Writes MUST be limited to `lit/C16.json`, `lit/search-log-C16.jsonl`, `lit/screening-C16.csv` and this
  feature directory; no git writes; `.specify/feature.json` untouched.
- **FR-009**: Merged items MUST stay uncounted until the lead's independent re-review; closure reports "counted N +
  merged pending M" and the task ends "implemented, awaiting re-review".
- **FR-010**: Quotes MUST be under 15 words; open-access full text only.
- **FR-011**: The merged link's directness MUST follow the umbrella definition and any round-2 reviewer label (BEAT:
  direct); the scout label is kept in a note when it differs.
- **FR-012**: When a preprint and a published version exist, both IDs MUST be recorded and the published record used
  for identity; the locator MUST name the version read.
- **FR-013**: The audit trace (identity, hash, locator, decision per candidate) MUST be kept inside this feature
  directory.

### Key Entities

- **Reason C16-R1**: id, text, revised text, status, links, contrary, note, argument note.
- **Candidate**: scout source, work key, identity fields, locator, finding, entailment, cache file and sha256,
  proposed verdict.
- **Verification record**: identity result, hash match, locator read, decision with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 scout candidates for C16-R1 has a logged decision.
- **SC-002**: C16-R1 ends with 3 or more counted full-text links and 1 or more direct links.
- **SC-003**: The argument note has 4 or fewer sentences and 100% of the works it names are counted or merged items
  of C16-R1.
- **SC-004**: 0 files written outside the three permitted lit files and this feature directory.

## Assumptions

- The matrix (3 counted / 3 direct) is authoritative over the older ledger baseline (2/2).
- Existing counted links keep their review verdicts; only the new item is re-reviewed.
- No new literature search is needed (the reason already meets its target); only verification queries are logged.
  The ledger acceptance text asks for added evidence only "if any exists": the scout round 3 search already looked
  for it and returned one candidate (BEAT), so verifying that candidate discharges the clause.
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C16.json`.
