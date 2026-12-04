# Feature Specification: Evidence C04-R2 (an explicit upstream plan improves downstream roles)

**Feature Branch**: none (research ledger task RP-051; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-051 "Evidence C04-R2" (kind evidence, priority P1) from
`docs/lab/paper/ledger.json`, under the umbrella work package `specs/rp-001-evidence-round2`. Claim C04: "Specialized
agents may improve multitrack coordination under matched inference budgets." Reason C04-R2 (narrowed): "Because an
explicit upstream plan or specification (analyst/leader/architect output) passed to downstream roles improves
downstream task completion; whether this coordinates parallel tracks is untested."

## Context and baseline

- Ledger baseline: 2 verified, 0 direct. Progress after round 2: 3 counted links (MetaGPT, Self-collaboration
  analyst row, Whole-Song Hierarchical Generation), 0 direct (Whole-Song lowered to indirect by the round-2 reviewer:
  its plan is a learned reduction in a diffusion cascade, not a role handoff).
- Round-2 review: note "acceptable with qualification"; say Whole-Song helps "by analogy", and only for chord and
  accompaniment phrase structure on the authors' own latent metric (ILS), not melody rhythm.
- Contrary already recorded: MAST (inter-agent misalignment 36.9% of annotated failures) and Tran and Kiela 2026
  (handoffs lose information under fixed budgets).
- Unreviewed scout candidates (revision 3): `lit/candidates/scout-llm/C04-R2.json`: Self-Planning Code Generation
  (TOSEM), MapCoder (ACL 2024), CodePlan (FSE 2024), Scalable Multi-Robot Collaboration with LLMs (ICRA 2024, HMAS).

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-001-evidence-round2` (not re-asked): direct = mechanism tested on symbolic music
or LLM music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note
at most 4 sentences; 3 links is a target, not a cap.

Resolved autonomously with documented defaults (no owner questions asked):

- Q: Does a plan that is not written by a separate role (Self-Planning: same model plans then implements; CodePlan: a
  deterministic planner) support a reason about analyst or architect output? → A: Yes, as an indirect link, if the
  entry states who wrote the plan; the mechanism under test is "explicit plan consumed downstream", and MidiGenesis's
  own typed plan is likewise not always a separate agent's output.
- Q: If the multi-robot study verifies (a central plan given to concurrently acting agents helps), does the clause
  "whether this coordinates parallel tracks is untested" change? → A: Yes, narrowed to "untested for parallel music
  tracks; one robotics study shows a shared plan helping concurrent agents"; the original wording is kept in `text`.
- Q: Which queries count toward the no-direct trail? → A: Only dated queries in `search-log-C04.jsonl` that target
  plan handoff in music or LLM music generation, across at least 2 sources (OpenAlex plus Crossref or arXiv via
  OpenAlex); earlier logged C04-R2 queries count if they meet this.
- Q: How is a gain bought with many more calls (MapCoder) recorded? → A: Merged as support for the mechanism, with the
  call count in `limitations` and conceded in the note; it is never presented as budget-matched.

### Session 2026-12-03 (lead decisions at "proceed")

- Q: Which definition of "direct" applies to C04? → A: Lead decision: the round-2 review labels win; for C04-C06 "direct" means the mechanism tested in LLM agents or applications (not only music). Existing labels are kept, not relabelled. Every merged link also gets `"music_domain": true/false`, and the argument note states the music-domain gap.
- Q: Do the unchecked reviewer checklists block implement? → A: No. Lead decision: they stay open for the independent reviewer and are waived as an implement gate.
- Q: Where is the PDF cache? → A: `docs/pdf/`; `out/paper-cache` is only a legacy fallback.
- Q: What form does `no_direct_search` take? → A: A one-line string; the full query trail goes in `lit/search-log-C04.jsonl`, tagged with the RP id.

### Session 2026-12-03 (checklist review 2026-12-03)

- Q (checklist review 2026-12-03): What must the one-line `no_direct_search` contain, given the structured form in
  data-model.md? → A: The lead decision above supersedes data-model.md's object form. The string states the gap, the
  number of queries, the sources, which RP ran them and the date, what was found and why none was direct, and points
  to `lit/search-log-C04.jsonl`; there each query is one line tagged `"rp": "RP-051"` (or an earlier dated C04-R2
  line) with source, query, filters, returned and examined. SC-002 is checked from that string plus those log lines.
- Q (checklist review 2026-12-03): What exactly is the Whole-Song qualification in FR-006 and SC-004? → A: Whole-Song is
  named only as an analogue ("by analogy" or "indirect analogue"), and nothing beyond its chord and accompaniment
  inter-level results is attributed to it; both parts are checked on the note.
- Q (checklist review 2026-12-03): Which datum concedes MapCoder's extra inference? → A: The cost multiple MapCoder
  reports, recorded in its `limitations` (delivered: about 33x tokens, not budget-matched); the 16.7% in research.md
  D2 is the Pass@1 drop of the planning-agent ablation, not a call count.
- Q (checklist review 2026-12-03): How is the multi-robot study (HMAS) kept consistent with RP-053? → A: Each reason
  cites a different arm of the same Table I: C04-R2 uses HMAS-1 (a central plan priming concurrent agents, which
  helped over pure dialogue but stayed below one central planner); C04-R4 uses HMAS-2 (local agents checking the
  central plan). Neither entry states the other's finding differently from the paper.
- Q (checklist review 2026-12-03): What if HMAS fails verification? → A: It is dropped with a logged reason and the
  "untested" clause in `revised_text` stays as it was (FR-010 does not apply).
- Q (checklist review 2026-12-03): What if a registry call fails or a DOI does not resolve? → A: The failure is logged
  in `lit/search-log-C04.jsonl`; identity is tried on another allowed source (Crossref, OpenAlex with the bearer key,
  DataCite, the arXiv API at least 3 s apart, Europe PMC); a candidate whose identity still cannot be resolved is not
  merged and its drop is logged in `lit/screening-C04.csv`. On OpenAlex HTTP 429 no keyless or anonymous OpenAlex call
  is made.
- Q (checklist review 2026-12-03): Do later review rounds change this feature's targets? → A: No. Review rounds 3-6
  (`lit/review-round3-C04.json`..`review-round6-C04.json`) and the RP-141 red-team merges (`merged_from:
  "redteam-RP-141"`) later rewrote `revised_text` and the note and added AECP and contrary works; SC-001 is this
  feature's snapshot. The 4-sentence `argument_note` limit (FR-006, SC-004) applies to the note as first written by
  this feature; later review rounds and red-team merges are governed by their review files.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason's evidence is complete and verified (Priority: P1)

The integration lead needs C04-R2 to rest on at least 3 verified full-text links, with each scout candidate merged
after the worker's own verification or dropped with a logged reason, and with an honest record of whether any direct
(music) study of plan handoff exists.

**Why this priority**: C04-R2 has no direct link; a reviewer will ask whether plan handoff was ever tested in music.

**Independent Test**: In `lit/C04.json`, C04-R2 shows at least 3 verified links with full fields and either a direct
link or a `no_direct_search` trail of at least 6 queries over 2 or more sources; every scout candidate appears as a
merged link, a contrary entry or a logged drop.

**Acceptance Scenarios**:

1. **Given** a scout candidate that passes identity, cached-PDF hash and locator checks, **When** it shows a plan
   passed downstream improving completion, **Then** it is merged into links with `revision: 3` and
   `merged_from: scout-llm`.
2. **Given** the multi-robot study (a central plan given to concurrently acting agents), **When** merged, **Then** its
   entry states that it bears on the "untested" parallel half by analogy only (robots, not music tracks).
3. **Given** no music study of plan handoff between roles is found, **When** the reason closes, **Then**
   `no_direct_search` lists the query trail.

### User Story 2 - The argument note follows only from counted evidence (Priority: P1)

The integration lead needs the note to explain the joint entailment from counted and newly merged links, apply the
round-2 Whole-Song qualification, and concede the strongest counterevidence (plans help only when consumed faithfully;
added planning costs inference).

**Independent Test**: The note has at most 4 sentences, cites only counted or merged links, says "by analogy" for
Whole-Song and names the strongest contrary result.

**Acceptance Scenarios**:

1. **Given** MapCoder's higher call count, **When** the note is written, **Then** the extra inference is conceded, not
   hidden.

### Edge Cases

- A candidate is already a link under another C04 reason (e.g. the multi-robot study also offered for C04-R4): may be
  added under C04-R2 if its finding bears on plan handoff; duplicates within C04-R2 are skipped.
- A planning gain bundled with extra calls (MapCoder) supports the mechanism but not budget parity: recorded in
  limitations and the note.
- A deterministic planner (CodePlan) or a same-model plan step (Self-Planning) rather than an analyst role: merged as
  indirect, with the plan's author stated in the entry (see Clarifications).
- The multi-robot study verifies: the reason's "untested" clause is narrowed to music tracks (see Clarifications).
- Cached PDF missing or hash mismatch: not merged until a lawful open-access copy is cached; no paywall bypass.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C04-R2 MUST end with at least 3 verified full-text links (currently 3 counted).
- **FR-002**: C04-R2 MUST gain a direct link if one exists; otherwise a `no_direct_search` trail of at least 6 logged
  queries over 2 or more sources MUST be recorded.
- **FR-003**: Each scout candidate MUST be verified by the worker before merging: identity via OpenAlex or Crossref,
  cached PDF in `docs/pdf` with sha256 recomputed, locator read in the full text.
- **FR-004**: Verified candidates MUST be merged into `links` or `contrary` by bearing, keeping all fields, with
  `revision: 3` and `merged_from: "scout-llm"`; works already under C04-R2 MUST be skipped.
- **FR-005**: Failures MUST be dropped with a logged reason in `screening-C04.csv`; queries logged in
  `search-log-C04.jsonl`.
- **FR-006**: The `argument_note` MUST be at most 4 sentences, follow only from counted or merged links, apply the
  Whole-Song qualification and concede the strongest counterevidence.
- **FR-007**: Merged links MUST stay unreviewed until the lead's re-review; the feature ends "implemented, awaiting
  re-review".
- **FR-008**: Writes MUST be limited to `lit/C04.json`, `lit/search-log-C04.jsonl`, `lit/screening-C04.csv`, new PDFs
  in `docs/pdf/` and this feature directory; no git writes.
- **FR-009**: Quotes under 15 words; open access only; no provider spend; OpenAlex key only as a bearer header.
- **FR-010**: If a verified link shows a shared plan helping concurrently acting agents, `revised_text` MUST narrow the
  "untested" clause to parallel music tracks, keeping the original in `text`.

### Key Entities

- **Reason C04-R2**: text, revised text, status (narrowed), links, contrary, removed links, argument note, optional
  `no_direct_search`.
- **Scout candidate**: work key, identity, locator, finding, directness; verification outcome.
- **No-direct trail**: list of queries with source, date, hits examined and why none was direct.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 C04-R2 scout candidates end as merged link, merged contrary or logged drop.
- **SC-002**: C04-R2 has at least 3 verified full-text links, and either at least 1 direct link or a no-direct trail of
  at least 6 queries over at least 2 sources.
- **SC-003**: 0 merged entries lack identity fields, locator, sha256 or source URL.
- **SC-004**: The note has at most 4 sentences, uses "by analogy" for Whole-Song, and names the strongest contrary
  result.
- **SC-005**: 0 writes outside the allowed files.

## Assumptions

- Implementation waits for the lead's "proceed"; another agent edits `lit/C04.json` during Phase A.
- All four scout candidates are software or robotics analogues (indirect); a direct music study is unlikely, so the
  no-direct trail is the expected outcome.
- `tools/integrate.py` is rerun by the lead.
