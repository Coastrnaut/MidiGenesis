# Feature Specification: Evidence C04-R3 (critics that bring independent information expose errors)

**Feature Branch**: none (research ledger task RP-052; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-052 "Evidence C04-R3" (kind evidence, priority P2) from
`docs/lab/paper/ledger.json`, under the umbrella work package `specs/rp-001-evidence-round2`. Claim C04: "Specialized
agents may improve multitrack coordination under matched inference budgets." Reason C04-R3 (narrowed): "Because a
separate critic or verifier that brings information or capability the generator lacks (a stronger model, other agents'
answers, or tool feedback) can expose errors; same-model critics without such information often do not."

## Context and baseline

- Ledger baseline: 3 verified, 1 direct. Unchanged in round 2: Olausson et al. (direct per the matrix: stronger-model
  feedback beats self-repair in code), Du et al. (cross-examination by other agents), Stechly et al. (sound external
  verifier helps; self-critique collapses).
- Round-2 review: note verdict "sound"; no new links; no music critic study found.
- Contrary already recorded: Huang et al. (debate worse than self-consistency at equal responses), Smit et al. (MAD
  fragile), Wang et al. ACL 2024 (strong single-agent prompting matches discussion).
- Unreviewed scout candidates (revision 3): `lit/candidates/scout-hci/C04-R3.json`: LLM Critics Help Catch LLM Bugs
  (CriticGPT), Self-critiquing models for assisting human evaluators, Who Validates the Validators? (EvalGen). The
  scout found no music-domain critic study with measured error detection.

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-001-evidence-round2` (not re-asked): direct = mechanism tested on symbolic music
or LLM music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note
at most 4 sentences; 3 links is a target, not a cap (a fourth only if it adds a direct study or a different method).

Resolved autonomously with documented defaults (no owner questions asked):

- Q: Should verified candidates beyond the third link be merged, given the umbrella's "fourth link" rule? → A: Yes;
  the lead's brief says merge every verified candidate; each entry states the method it adds (trained critic assisting
  humans, evaluator alignment), and the lead's re-review applies the counting rule.
- Q: Is EvalGen (LLM evaluators inherit the unreliability of the models they judge) support or contrary? → A: Support
  for the reason's second clause (critics without independent, aligned criteria often do not expose errors), merged as
  an indirect link; it is not contrary because the narrowed reason already excludes such critics.
- Q: Does a critic that assists a human reviewer (CriticGPT, self-critiquing models) satisfy "a separate critic that
  brings capability the generator lacks"? → A: Yes, indirectly; the entry states the critic's output is read by a
  human, not fed back into a generator loop.
- Q: Should Olausson et al. stay labelled "direct" although it tests code, not music? → A: Unchanged in this feature
  (counted links keep reviewed labels unless flagged); the mismatch with the umbrella definition is reported to the lead.

### Session 2026-12-03 (lead decisions at "proceed")

- Q: Which definition of "direct" applies to C04? → A: Lead decision: the round-2 review labels win; for C04-C06 "direct" means the mechanism tested in LLM agents or applications (not only music). Existing labels are kept, not relabelled. Every merged link also gets `"music_domain": true/false`, and the argument note states the music-domain gap.
- Q: Do the unchecked reviewer checklists block implement? → A: No. Lead decision: they stay open for the independent reviewer and are waived as an implement gate.
- Q: Where is the PDF cache? → A: `docs/pdf/`; `out/paper-cache` is only a legacy fallback.
- Q: What form does `no_direct_search` take? → A: A one-line string; the full query trail goes in `lit/search-log-C04.jsonl`, tagged with the RP id.

### Session 2026-12-03 (checklist review 2026-12-03)

- Q (checklist review 2026-12-03): Must each merged link say which clause it supports? → A: Yes. Each merged entry's
  `entailment` names its clause: a critic with information or capability the generator lacks (first clause) or
  critics without independent, aligned criteria often not exposing errors (second clause, e.g. EvalGen).
- Q (checklist review 2026-12-03): What counts as "information or capability the generator lacks"? → A: Any of: a sound
  external signal (tests, verifiers, deterministic analyzers), a stronger or differently trained model, or training
  specifically for critique; a trained critic whose output a human reads (CriticGPT, self-critiquing models) qualifies
  indirectly, with the human-reader role stated.
- Q (checklist review 2026-12-03): Which "direct" definition do SC-002 and Olausson follow? → A: The lead decision
  above (mechanism tested in LLM agents or applications) replaces the inherited music-only wording for C04, so
  Olausson (code) is direct under it and SC-002 is consistent; the music gap is carried by `music_domain` and stated in
  the note. The earlier report-to-lead clarification is thereby resolved.
- Q (checklist review 2026-12-03): When does the note "stay sound" (US2, SC-004)? → A: When, as first written by this
  feature, it has at most 4 sentences, names only counted or merged links, names the strongest contrary result (the
  budget-matched debate and self-correction results already in `contrary`), and states that no music critic study was
  found.
- Q (checklist review 2026-12-03): What if a merged critic study turns out to use the same model as generator and
  critic? → A: Its bearing is re-judged: if its result shows the same-model critic failing, it moves to `contrary`
  (never both lists); if it succeeds only with an external signal, it stays a link and the entry says so.
- Q (checklist review 2026-12-03): What if a music critic study is found during verification? → A: It is verified like
  any candidate and merged as a direct link with `music_domain: true`; the note then drops the "no music study" gap
  statement.
- Q (checklist review 2026-12-03): What if an arXiv-only work has a later published version with different numbers? →
  A: The published version is preferred if open access; the entry records `version` and uses the numbers of the copy
  actually read and hashed, noting the difference in `limitations`.
- Q (checklist review 2026-12-03): Access rules? → A: As FR-009 plus: the OpenAlex key is sent only as a bearer header,
  never printed or written; on HTTP 429 no keyless or anonymous OpenAlex call is made, Crossref, DataCite, the arXiv
  API or Europe PMC are used instead and the 429 is logged in `lit/search-log-C04.jsonl`.
- Q (checklist review 2026-12-03): Do later review rounds change this feature's targets? → A: No. Review rounds 3-6
  (`lit/review-round3-C04.json`..`review-round6-C04.json`) and the RP-141 red-team merges (`merged_from:
  "redteam-RP-141"`) later added contrary works (ReaLMistake, self-preference, debate) and rewrote the note (EvalGen is
  now named as context); SC-001 is this feature's snapshot. The 4-sentence `argument_note` limit (FR-006, SC-004)
  applies to the note as first written by this feature; later review rounds and red-team merges are governed by their
  review files.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Candidates are verified and sorted by bearing (Priority: P2)

The integration lead needs the three scout candidates verified by the worker and merged as links (critics that bring a
capability the generator lacks), as contrary (critics without independent information are unreliable), or dropped
with a logged reason.

**Why this priority**: The reason already meets 3 links and 1 direct; the work adds method diversity (human-assisting
critics, evaluator alignment) and checks the "same-model critics often do not" half.

**Independent Test**: Every C04-R3 scout candidate appears in `lit/C04.json` as a merged link or contrary entry with
`revision: 3` and `merged_from: scout-hci`, or as a logged drop in `screening-C04.csv`.

**Acceptance Scenarios**:

1. **Given** CriticGPT (a critic trained for error finding), **When** verified, **Then** it is merged as a link only if
   its locator shows errors exposed that the unaided reviewer missed.
2. **Given** EvalGen (LLM evaluators inherit the generator's unreliability), **When** verified, **Then** it is placed
   by its bearing, which the Clarifications fix as support for the second clause (merged as an indirect link), with
   the reasoning stated in the entry.
3. **Given** a candidate failing identity, cached-PDF or locator checks, **When** screened, **Then** it is dropped with
   a logged reason.

### User Story 2 - The argument note stays accurate (Priority: P2)

The integration lead needs the note to remain sound after merging, at most 4 sentences, citing only counted or merged
links, and conceding the budget-matched debate counterevidence.

**Independent Test**: The note names the merged links it relies on and the strongest contrary result; the absence of
a music critic study is stated.

**Acceptance Scenarios**:

1. **Given** no music study is found, **When** the reason closes, **Then** the note says so and the direct link stays
   Olausson (code), with the no-music search logged.

### Edge Cases

- A candidate's critic assists humans rather than a generator loop: kept only if the entry says the critic's role is
  advisory to a human reviewer.
- A candidate is not peer reviewed (arXiv only): recorded as preprint; counts only after re-review.
- Merging exceeds 3 links: every verified candidate is merged with the method it adds stated; counting is the lead's
  re-review decision (see Clarifications).
- An existing link's directness label disagrees with the umbrella definition (Olausson: code, labelled direct): not
  relabelled here; reported to the lead.
- Cached PDF missing or hash mismatch: not merged until a lawful open-access copy is cached.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C04-R3 MUST keep at least 3 verified full-text links and at least 1 direct link.
- **FR-002**: Each of the 3 scout candidates MUST be verified by the worker: identity via OpenAlex or Crossref, cached
  PDF in `docs/pdf` with sha256 recomputed, locator read.
- **FR-003**: Verified candidates MUST be merged into `links` or `contrary` by bearing, keeping all fields, with
  `revision: 3` and `merged_from: "scout-hci"`; works already under C04-R3 MUST be skipped.
- **FR-004**: Every verified candidate MUST be merged; a fourth or later link's entry MUST state the method it adds
  (e.g. human-assisting critic, evaluator alignment) so the lead's re-review can apply the counting rule.
- **FR-005**: Failures MUST be dropped with a logged reason; every query logged in `search-log-C04.jsonl`.
- **FR-006**: The `argument_note` MUST be at most 4 sentences, follow only from counted or merged links and concede the
  strongest counterevidence.
- **FR-007**: Merged links stay unreviewed until the lead's re-review; the feature ends "implemented, awaiting
  re-review".
- **FR-008**: Writes limited to `lit/C04.json`, `lit/search-log-C04.jsonl`, `lit/screening-C04.csv`, new PDFs in
  `docs/pdf/` and this feature directory; no git writes.
- **FR-009**: Quotes under 15 words; open access only; no provider spend.

### Key Entities

- **Reason C04-R3**: text, revised text, status (narrowed), links, contrary, removed links, argument note.
- **Scout candidate**: work key, identity, locator, finding, directness; verification outcome.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 C04-R3 scout candidates end as merged link, merged contrary or logged drop.
- **SC-002**: C04-R3 keeps at least 3 verified links and 1 direct link under the round-2 rule (mechanism tested in LLM agents or applications; Olausson keeps its label), and the note states the music-domain gap.
- **SC-003**: 0 merged entries lack identity, locator, sha256 or source URL.
- **SC-004**: The note has at most 4 sentences and names the strongest contrary result.
- **SC-005**: 0 writes outside the allowed files.

## Assumptions

- Implementation waits for the lead's "proceed".
- The scout's directness for EvalGen is blank; the worker sets it (indirect unless it tests music).
- `tools/integrate.py` is rerun by the lead.
