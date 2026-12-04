# Feature Specification: Evidence C06-R4, independent checks catch regressions (RP-061)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-061, kind evidence, priority P2)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-061 Evidence C06-R4. Reason: Because checks independent of the reviser (tests,
oracles, external tools or a stronger model) catch the regressions that intrinsic self-review misses. Merge and verify
the scout candidates, update the argument note, keep >=3 verified full-text links with >=1 direct link. Writes only
in lit/C06.json, lit/search-log-C06.jsonl, lit/screening-C06.csv. Same rules as RP-058."

## Context and baseline

Reason C06-R4 (status supported) has 3 counted full-text links, 1 direct under the round-1 label (matrix,
2026-12-03); none is music.

| Work | Label | Locator |
|---|---|---|
| Huang et al. 2024, Cannot Self-Correct Reasoning Yet (arxiv:2310.01798) | direct | Sec 3.2, Tables 2-3 |
| Kamoi et al. 2024, When Can LLMs Correct Their Own Mistakes? (doi:10.1162/tacl_a_00713) | indirect | Abstract; Sec 4-5.1 |
| Stechly et al. 2024, Self-verification limitations (arxiv:2402.08115) | indirect | Sec 5, Table 2, Fig. 2 |

Contrary already recorded: Kamoi et al. (oracle information is often unrealistic) and Self-Debug (self-generated
feedback without execution still helped in most settings). Round-2 review: sound.

Open candidates in `lit/candidates/scout-hci/C06-R4.json` (revision 3, unreviewed):

| Work | Scout directness | Role |
|---|---|---|
| McAleese et al. 2024, LLM Critics Help Catch LLM Bugs (arxiv:2407.00215) | indirect | link |
| Ferdowsi et al. CHI 2024, Validating AI-Generated Code with Live Programming (doi:10.1145/3613904.3642495) | indirect | link |
| Shankar et al. UIST 2024, Who Validates the Validators? (doi:10.1145/3654777.3676450) | n/a | contrary |

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Is any C06-R4 link direct under the umbrella definition? → A: No candidate or counted link tests independent
  checks on symbolic music or LLM music generation. Merged candidates are indirect; Huang et al.'s round-1 "direct"
  label stays as recorded and is flagged to the lead; C06-R4 gets a `no_direct_search` trail.
- Q: Does a trained critic model count as a check "independent of the reviser"? → A: Yes, when it is a separate model
  from the one that wrote the output, matching the reason's "stronger model" case; the entailment says so and notes it
  is not a deterministic check.
- Q: Does a human-factors study count when the check is shown to a person? → A: Yes for the "check independent of the
  reviser" part (execution values are produced outside the AI); the entailment states that the judge was human.
- Q: Which contrary item is the strongest for C06-R4 after merging? → A: Kamoi et al.'s point that many reported checks
  used unrealistic oracle information stays strongest (it would defeat the most links); Shankar et al. is merged as a
  scoped contrary (LLM graders need validation and criteria drift) and answered by noting MidiGenesis checks are
  deterministic, while conceding they still need validity evidence (C13).
- Q: May the two supporting candidates both be merged, giving 5 links? → A: Yes, if verified: each adds a method not
  present (independent trained critic vs human review; execution-backed validation in a user study).

### Checklist review 2026-12-03

Recorded while closing the feature. These resolve wording gaps found by the requirements-quality checklist and align
the spec with what this feature and later review rounds did; they do not change what was delivered.

- Q (checklist review 2026-12-03): What does "independent of the reviser" cover, case by case? → A: A check is
  independent when its verdict is produced outside the model that wrote or revises the output: execution results and
  tests, deterministic oracles and external tools are independent; a separately trained critic model was independent
  under the second Clarification (not deterministic); a human judging executed values (Ferdowsi et al.) is independent
  with the judge stated. After the RP-143 red team and review round 4 the reason was narrowed: "or a stronger model" was
  removed, LLM judges are not sound checks, and only sound checks the reviser cannot see or edit support the reason
  (`revised_text`); McAleese et al. and Ferdowsi et al. are partial, qualifier only.
- Q (checklist review 2026-12-03): What is a "regression"? → A: Previously correct or satisfied content (an answer, a
  plan step, passing behaviour, a satisfied constraint) made wrong by a revision, the same "damage" sense as C06-R2's
  correct-to-incorrect changes; a new error elsewhere counts only when it breaks a property that held before.
- Q (checklist review 2026-12-03): Which directness rule governs after review round 3? → A: The C04-C06 convention of
  `lit/review-round3-C06.json` `method`: direct = the mechanism tested in LLM agents or applications, `music_domain`
  judged separately; Huang et al.'s label is handled by the same rule as in RP-058..RP-060 (direct, not music).
- Q (checklist review 2026-12-03): Was the `no_direct_search` trail needed? → A: No. The first Clarification's trail
  applied while no music link was known; Ding 2026 (doi:10.31224/7995, found by the RP-058 search) and the twelve-tone
  harness (arXiv 2607.11334) were merged as direct music links, so the trail was skipped (decision line "C06-R4
  no-direct trail" in `lit/search-log-C06.jsonl`), which review round 3 accepted.
- Q (checklist review 2026-12-03): How is the strongest counterevidence chosen, and how does it relate to RP-123? → A:
  Per reason, the verified contrary work that would defeat the most of this reason's links if true (direct above
  indirect, broader samples above single tasks); RP-123 applies the same rule at claim level (the objection that would
  defeat the most reasons). Kamoi et al. was strongest at this feature's write-up; after RP-143 the red-team findings
  for C06-R4 (EvalPlus, Stroebl et al., Patchwork, ImpossibleBench with test access, Pan et al.) are strongest and are
  conceded by narrowing in the note and `redteam_response`.
- Q (checklist review 2026-12-03): Why is Kamoi et al. both a link and a contrary item? → A: For two findings, both kept
  with distinct bearings: as a link, self-correction succeeds with reliable external feedback (it generalises the need
  for independent checks); as contrary, many reported checks used unrealistic oracle information, so the benefit
  depends on a realistic checker.
- Q (checklist review 2026-12-03): How are SC-003 and the "check and judge" entailment checked? → A: SC-003 is read
  together with FR-006: the named contrary works must include the strongest one. Each merged link's `entailment` names
  the kind of check (critic model, executed values, tests, oracle) and who judged (model, human, oracle); the
  reviewer reads it per link.
- Q (checklist review 2026-12-03): What if an ACM paper has no open-access copy, or both supporting candidates fail? →
  A: Only the ACM open-access version or an author-posted copy is used; without one the candidate is dropped with a
  screening row "no OA full text". If both supporting candidates fail, the reason keeps its 3 counted links (FR-001 met
  by the baseline) and every failure is logged.
- Q (checklist review 2026-12-03): How is the 4-sentence limit counted, and what governs later rounds? → A: A sentence
  ends in '.', '?' or '!' followed by a space or the end of the field; abbreviations and decimal points do not end
  sentences. The limit binds the note as this feature first wrote it; later re-reviews (`lit/review-round3-C06.json` ..
  `lit/review-round6-C06.json`) and the RP-143 red-team reconciliation are governed by their review files.
- Q (checklist review 2026-12-03): Which access rules apply? → A: Lawful open access only; PDFs in `docs/pdf/`; the
  OpenAlex key only as a bearer header, never printed, logged, written or put in a URL; on OpenAlex HTTP 429 no keyless
  call (Crossref, DataCite, arXiv API or Europe PMC instead, logged); no git writes; no `.specify/feature.json` edits.
## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and merged (Priority: P1)

The integration lead needs the three candidates checked independently and merged, so that the reason has support from
a second method (independent critic models; execution-backed human validation) and its strongest limit (validators
themselves need validation) is recorded.

**Independent Test**: Each candidate is in `links` or `contrary` with `revision: 3` and `merged_from`, or dropped with a
logged reason.

**Acceptance Scenarios**:

1. **Given** a verified candidate, **When** merged, **Then** it keeps all scout fields plus `revision: 3` and
   `merged_from`.
2. **Given** a candidate failing identity, PDF or locator checks, **When** screened, **Then** it is dropped and logged.
3. **Given** McAleese et al., whose critic is a trained model rather than a deterministic check, **When** merged,
   **Then** its entailment states that "independent" here means a separate trained critic, matching the reason's
   "stronger model" case.

### User Story 2 - Argument note rewritten (Priority: P1)

The lead needs the C06-R4 note to show joint support from counted and merged links and to answer the strongest
counterevidence (Shankar et al.: LLM graders drift and need alignment; Kamoi et al.: oracle checks are often
unrealistic).

**Independent Test**: At most 4 sentences; support traces only to the reason's links; strongest contrary named with
rebuttal or concession.

### User Story 3 - Directness settled (Priority: P2)

**Independent Test**: At least 1 link meets the umbrella direct definition, or `no_direct_search` lists at least 6
queries across at least 2 sources.

### Edge Cases

- A candidate is a human-factors study (Ferdowsi et al.): the reviser is the AI and the check is execution shown to a
  person; its entailment states that the check is independent of the reviser, while the judging party is human.
- Shankar et al. is contrary to "independent checks catch regressions" only when the check is an LLM grader;
  the bearing states this scope.
- A candidate year is missing in the scout file: resolved from the registry.
- Another agent is editing `lit/C06.json`: implementation waits for the lead's "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C06-R4 MUST end with at least 3 verified full-text links (target 3, not a cap; extras only if they add a
  direct study or a different method).
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref (or arXiv ID), cached
  PDF in `docs/pdf` with matching sha256, locator read by the implementer.
- **FR-003**: Merged items MUST keep all scout fields and add `"revision": 3` and `"merged_from": "scout-<name>"`.
- **FR-004**: Works already present under C06-R4 MUST be skipped.
- **FR-005**: Drops MUST be logged in `lit/screening-C06.csv`; queries in `lit/search-log-C06.jsonl`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, follow only from counted or merged links, and answer or
  concede the strongest counterevidence.
- **FR-007**: If no link is direct by the umbrella definition, `no_direct_search` MUST record at least 6 queries across
  at least 2 sources.
- **FR-008**: Writes limited to the three C06 lit files and this feature directory; no git writes; no
  `.specify/feature.json` edits; quotes under 15 words; open access only.
- **FR-009**: Merged links MUST stay unreviewed; the feature ends "implemented, awaiting re-review".

### Key Entities

- **Reason C06-R4**, **Candidate**, **Screening record**, **Search-log record**: as in RP-058.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 candidates decided (merged or dropped with a logged reason).
- **SC-002**: C06-R4 has at least 3 verified full-text links (baseline 3).
- **SC-003**: The argument note has at most 4 sentences and names at least 1 contrary work.
- **SC-004**: 0 merged items lack identity check, cache hash or own-read locator.
- **SC-005**: Either at least 1 direct (music) link or a no-direct trail of at least 6 queries across 2 sources.

## Assumptions

- Umbrella definitions of `specs/rp-001-evidence-round2` apply unchanged.
- Implementation starts only after the lead's "proceed".
- The lead commits, reruns integration and organises the independent re-review.
