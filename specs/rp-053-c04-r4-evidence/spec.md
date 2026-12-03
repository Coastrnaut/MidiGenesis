# Feature Specification: Evidence C04-R4 (explicit scheduling exposes conflicts in concurrent work)

**Feature Branch**: none (research ledger task RP-053; no MG ID; the lead commits on `main`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger feature RP-053 "Evidence C04-R4" (kind evidence, priority P1) from
`docs/lab/paper/ledger.json`, under the umbrella work package `specs/rp-001-evidence-round2`. Claim C04: "Specialized
agents may improve multitrack coordination under matched inference budgets." Reason C04-R4 (replaced in revision 3;
original kept in `lit/C04.json`): "Because explicitly scheduling concurrent work (declared scopes, dependencies and
merge order) exposes potential conflicts before or as they arise, whereas conflicts left to integration persist unseen
and surface late; evidence is from software development and parallel LLM coding agents, not music."

## Context and baseline

- Ledger baseline: 0 verified, 0 direct (blocked). Acceptance: search again; reach at least 2 verified links or
  reword or retire the reason with the evidence.
- Progress after round 2: 2 counted links: NP-Bench (Muku 2026, single-author arXiv preprint; direct per the reviewer,
  but weak: scripted tier 9/9 largely by construction; live arm bundles up-front timing with exact contract
  information) and Brun et al. 2013 (TSE; supports only the contrast half: unscheduled conflicts are common and
  persist). Cassandra (ICSE 2013) and TeamWATCH (PLOS ONE 2018) reviewed as partial, not counted.
- Round-2 review fixes pending: the note is "overstated" (Cassandra did not expose conflicts; TeamWATCH tests reactive
  awareness; NP-Bench's live result is a bundle); the note must say the mechanism rests on one single-author preprint
  and that reactive detection tied the planner on sequential dependencies (NP-Bench Sec 6.1). Cassandra should be
  kept as contrary only, not both. Missed contrary to add: NP-Bench Sec 6.1 / Sec 8 sequential-dependency tie (already
  present as a contrary entry; verify).
- The claim-level review: the reason passes the "because" test only weakly; scheduling is a precondition for clean
  integration of parallel role-split agents, not evidence that they beat a single agent.
- Unreviewed scout candidates (revision 3): `lit/candidates/scout-llm/C04-R4.json`: Passes Alone, Fails Together
  (STALE, EXPRESS 2026 workshop, direct per scout), RoCo (ICRA 2024), Scalable Multi-Robot Collaboration with LLMs
  (ICRA 2024, HMAS), CodeCRDT (arXiv 2025, limits the reason).

## Clarifications

### Session 2026-12-03

Definitions inherited from `specs/rp-001-evidence-round2` (not re-asked): direct = mechanism tested on symbolic music
or LLM music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources; argument note
at most 4 sentences; 3 links is a target, not a cap.

Resolved autonomously with documented defaults (no owner questions asked):

- Q: What happens to the two links the round-2 reviewer judged partial (Cassandra, TeamWATCH)? → A: Both leave
  `links` and go to `removed_links` with the reviewer's reason; Cassandra stays in `contrary` (its single entry);
  TeamWATCH is not added to contrary because its effect test is too small (5 vs 7 pairs) to bear either way.
- Q: How is STALE ("Passes Alone, Fails Together") labelled for directness? → A: As NP-Bench was by the round-2
  reviewer for this reason (parallel LLM agents, the reason's stated evidence base), with the mismatch against the
  umbrella's music-only definition reported to the lead; its entailment says it tests declared-change visibility, not
  a schedule.
- Q: Which half of the reason does STALE support? → A: Mainly the contrast half (conflicts left to integration stay
  unseen: patches that pass alone fail together despite clean merges); its informed-agent arm supports exposure only
  through an oracle message, stated in limitations.
- Q: Must the reason be reworded again if NP-Bench stays its only test of scheduling itself? → A: No; the replaced
  wording stands (the reviewer judged it legitimate), and the note states the single-preprint basis. Rewording happens
  only if verification drops NP-Bench.
- Q: Do the robot studies (RoCo, HMAS) count as support? → A: Yes, as indirect analogues: checking an explicit shared
  plan before execution exposes inter-agent conflicts (collisions, infeasible poses); entries say robots, not tracks.

### Session 2026-12-03 (lead decisions at "proceed")

- Q: Which definition of "direct" applies to C04? → A: Lead decision: the round-2 review labels win; for C04-C06 "direct" means the mechanism tested in LLM agents or applications (not only music). Existing labels are kept, not relabelled. Every merged link also gets `"music_domain": true/false`, and the argument note states the music-domain gap.
- Q: Do the unchecked reviewer checklists block implement? → A: No. Lead decision: they stay open for the independent reviewer and are waived as an implement gate.
- Q: Where is the PDF cache? → A: `docs/pdf/`; `out/paper-cache` is only a legacy fallback.
- Q: What form does `no_direct_search` take? → A: A one-line string; the full query trail goes in `lit/search-log-C04.jsonl`, tagged with the RP id.
- Q: Which counting rule closes C04-R4? → A: FR-001 (counted links only). The feature ends "implemented, awaiting re-review" and records counted-now vs merged-pending. Cassandra and TeamWATCH move to `removed_links` with their full entries and review verdicts preserved.

### Session 2026-12-03 (checklist review 2026-12-03)

- Q (checklist review 2026-12-03): What are the five round-2 note fixes, each checkable on the note text (FR-006,
  SC-003)? → A: (1) the note does not say Cassandra exposed conflicts; (2) it does not say TeamWATCH tests scheduling
  (reactive awareness only); (3) it says NP-Bench's live result bundles up-front timing with exact contract
  information; (4) it says the scheduling mechanism rests on one single-author preprint, or names the second study
  that now supports it; (5) it concedes that reactive detection tied the planner on sequential dependencies (NP-Bench
  Sec 6.1). Each is present or absent in the text.
- Q (checklist review 2026-12-03): Must each merged link say which half of the reason it supports? → A: Yes. Its
  `entailment` names the half: exposure of conflicts by declared scopes or a schedule, or the contrast half (conflicts
  left to integration persist unseen); STALE is mainly the contrast half (see above).
- Q (checklist review 2026-12-03): What does "supports the reason as worded" (FR-001) mean for STALE's oracle message?
  → A: A link supports the reason as worded when its controlled contrast makes declared scopes, declared changes or a
  schedule visible before integration and reports fewer or earlier-detected conflicts. STALE's informed arm is an oracle
  message, so it supports declared-change visibility only, as its entailment and limitations state; it is not evidence
  for scheduling itself.
- Q (checklist review 2026-12-03): Which directness rule labels NP-Bench and STALE? → A: The lead decision above
  (mechanism tested in LLM agents or applications): both are direct and `music_domain: false`; this replaces the
  earlier report-the-mismatch default.
- Q (checklist review 2026-12-03): Is "precondition for clean parallel integration, not evidence of a multi-agent
  benefit" required wording? → A: Required meaning, not exact words: the note must present scheduling or declared scopes
  as a precondition for clean integration of parallel work and must not present them as showing that separate agents
  beat one agent.
- Q (checklist review 2026-12-03): Is the NP-Bench exception to the one-list rule consistent with Cassandra and RP-050?
  → A: Yes. The one-list rule (here and in RP-050) forbids the same finding in both lists; NP-Bench is in `links` for
  its scheduled-vs-uncoordinated result and in `contrary` for a different finding and section (the Sec 6.1
  sequential-dependency tie). Cassandra has one finding and so sits in `contrary` only.
- Q (checklist review 2026-12-03): Is HMAS treated consistently with RP-051? → A: Yes: C04-R4 cites HMAS-2 (local
  agents checking the central plan expose collisions before execution), C04-R2 cites HMAS-1 (a central plan priming
  concurrent agents); both are indirect robotics analogues from the same Table I.
- Q (checklist review 2026-12-03): When is the reason reworded or retired, by whom, and what is kept? → A: Only if
  verification drops NP-Bench and no candidate tests explicit scheduling (Edge Cases and the Clarification above
  agree). The worker writes the new `revised_text` ("declared scopes and visible changes") or sets status `retired`;
  the original wording stays in `text`, dropped evidence moves to `removed_links`, and the lead's re-review accepts or
  returns the change. Rewording by later review rounds is governed by their review files.
- Q (checklist review 2026-12-03): Can SC-002 be judged without the lead's re-review? → A: No, and that limit is stated:
  the worker records counted-now vs merged-pending in the reason's `counting` field; whether SC-002 is met is read from
  the lead's re-review and the matrix `tools/integrate.py` writes.
- Q (checklist review 2026-12-03): What if CodeCRDT's semantic-conflict estimate is too weak? → A: It is still merged
  (to `contrary`) for its verified textual-vs-semantic finding, with the unreliable rate (manual inspection of 60 of
  600 runs, inconsistent percentages) stated in its finding and limitations; it is dropped only if the finding itself
  fails verification.
- Q (checklist review 2026-12-03): Is the music no-direct trail required although coding studies are direct? → A: Yes.
  FR-002 asks for direct status under the lead's definition and, separately, a `no_direct_search` trail when no music
  study exists, so the note can state the music-domain gap.
- Q (checklist review 2026-12-03): Access rules? → A: As FR-009 plus: the OpenAlex key is sent only as a bearer header,
  never printed or written; on HTTP 429 no keyless or anonymous OpenAlex call is made, Crossref, DataCite, the arXiv
  API or Europe PMC are used instead and the 429 is logged in `lit/search-log-C04.jsonl`.
- Q (checklist review 2026-12-03): Do later review rounds change this feature's targets? → A: No. Review rounds 3-6
  (`lit/review-round3-C04.json`..`review-round6-C04.json`) and the RP-141 red-team merges (`merged_from:
  "redteam-RP-141"`) later added CooperBench, moved RoCo to `removed_links` and rewrote the note; SC-001 is this
  feature's snapshot. The 4-sentence `argument_note` limit (FR-006) applies to the note as first written by this
  feature; later review rounds and red-team merges are governed by their review files.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The replaced reason rests on more than one weak preprint, or is narrowed honestly (Priority: P1)

The integration lead needs C04-R4 to have at least 2 counted links that test the scheduling or declared-scope
mechanism, with the scout candidates verified and sorted, or else the reason reworded or retired with the evidence
stated.

**Why this priority**: C04-R4 was the only blocked reason in the paper; its current support is one single-author
preprint plus a contrast-half study.

**Independent Test**: In `lit/C04.json`, C04-R4 shows its links and contrary entries with full fields; every scout
candidate appears as merged link, merged contrary or logged drop; if the mechanism still rests on one preprint, the
note and revised text say so.

**Acceptance Scenarios**:

1. **Given** STALE (parallel coding agents fail together unless one agent is told the other's change), **When**
   verified, **Then** it is merged as a link whose entailment states it tests declared-change visibility, not a
   schedule, and that its message is an oracle.
2. **Given** CodeCRDT (shared state prevents textual but not semantic conflicts), **When** verified, **Then** it is
   merged as contrary or as a limiting link, with the choice stated.
3. **Given** the robotics studies (plan checks expose collisions before execution), **When** verified, **Then** their
   entries mark them as analogues (robots, not tracks), indirect.
4. **Given** Cassandra, **When** the reason is updated, **Then** it appears only under contrary.

### User Story 2 - The argument note applies the reviewer fixes (Priority: P1)

The integration lead needs the note rewritten so it claims no more than the counted and merged links show, and
concedes the sequential-dependency tie and the single-preprint basis.

**Independent Test**: The note has at most 4 sentences, does not say Cassandra exposed conflicts or that TeamWATCH
tests scheduling, says the scheduling mechanism rests on one single-author preprint (or names the second study now
supporting it), and concedes the sequential-dependency tie.

**Acceptance Scenarios**:

1. **Given** the merged evidence, **When** the note is rewritten, **Then** it states scheduling as a precondition for
   clean parallel integration, not as evidence of a multi-agent benefit.

### Edge Cases

- A candidate is also under C04-R2 (multi-robot HMAS): may appear under both if each finding bears on that reason;
  duplicates within C04-R4 are skipped.
- A candidate's intervention is information sharing, not scheduling (STALE's message): merged only with that
  distinction in its entailment and limitations.
- A workshop paper whose DOI does not resolve yet: identity via arXiv through OpenAlex; recorded as preprint if the
  published version cannot be confirmed.
- Verification drops NP-Bench and no candidate tests explicit scheduling: the reason is reworded to "declared scopes and
  visible changes" or retired, with the original text kept.
- Cached PDF missing or hash mismatch: not merged until a lawful open-access copy is cached.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C04-R4 MUST end with at least 2 counted links that support the reason as worded, or be reworded or
  retired with the original text and the evidence recorded.
- **FR-002**: C04-R4 MUST keep its direct-link status honest: a direct link tests the mechanism in LLM agents or applications
  (lead decision, round-2 rule); NP-Bench keeps its reviewed label and every merged link records `music_domain`; if no music study
  exists, a `no_direct_search` trail of at least 6 queries over 2 or more sources MUST be recorded.
- **FR-003**: Each of the 4 scout candidates MUST be verified by the worker: identity via OpenAlex or Crossref, cached
  PDF in `docs/pdf` with sha256 recomputed, locator read.
- **FR-004**: Verified candidates MUST be merged into `links` or `contrary` by bearing, keeping all fields, with
  `revision: 3` and `merged_from: "scout-llm"`; works already under C04-R4 MUST be skipped.
- **FR-005**: Cassandra MUST appear only under contrary; Cassandra and TeamWATCH MUST move from `links` to
  `removed_links` with the reviewer's reason; the NP-Bench sequential-dependency tie MUST appear as contrary. A work may sit in both lists only when the
  contrary entry cites a different finding and section (NP-Bench only); otherwise one list.
- **FR-006**: The `argument_note` MUST be at most 4 sentences, apply every round-2 fix listed in Context, follow only
  from counted or merged links and concede the strongest counterevidence.
- **FR-007**: Failures dropped with logged reason; every query logged in `search-log-C04.jsonl`.
- **FR-008**: Merged links stay unreviewed until the lead's re-review; the feature ends "implemented, awaiting
  re-review".
- **FR-009**: Writes limited to `lit/C04.json`, `lit/search-log-C04.jsonl`, `lit/screening-C04.csv`, new PDFs in
  `docs/pdf/` and this feature directory; no git writes; quotes under 15 words; open access only.

### Key Entities

- **Reason C04-R4**: original text, revised text, status (replaced), links, contrary, removed links, argument note,
  optional `no_direct_search`.
- **Scout candidate**: work key, identity, locator, finding, directness; verification outcome.
- **Reviewer fix**: round-2 comment, the change made, where.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 C04-R4 scout candidates end as merged link, merged contrary or logged drop.
- **SC-002**: C04-R4 has at least 2 counted links supporting the reason as finally worded (FR-001 governs closure); newly merged links are recorded separately as merged-pending until the lead re-review.
- **SC-003**: 5 of 5 round-2 note fixes applied (Cassandra, TeamWATCH, NP-Bench bundle, single-preprint basis,
  sequential tie).
- **SC-004**: 0 merged entries lack identity, locator, sha256 or source URL.
- **SC-005**: 0 writes outside the allowed files.

## Assumptions

- Implementation waits for the lead's "proceed".
- No music study of scheduling between generators is expected; the no-direct trail is the expected outcome for music.
- `tools/integrate.py` is rerun by the lead.
