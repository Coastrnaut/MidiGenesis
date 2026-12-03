# Feature Specification: Evidence C06-R3, most revision benefit comes in the first rounds (RP-060)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-060, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-060 Evidence C06-R3. Reason (narrowed): Because most revision benefit arrives in the
first one to three rounds, so a small fixed round limit captures most gains and limits cost. Merge and verify the
scout candidates, update the argument note, keep >=3 verified full-text links with >=1 direct link if one exists.
Writes only in lit/C06.json, lit/search-log-C06.jsonl, lit/screening-C06.csv. Same rules as RP-058."

## Context and baseline

Reason C06-R3 (status narrowed) has 3 counted full-text links (matrix, 2026-12-03), all labelled direct under the
round-1 reading (an LLM revision loop measured per round); none is music. Ledger priority P1 (ledger baseline 2
verified; Self-Debug was added in round 2).

| Work | Label | Locator |
|---|---|---|
| CRITIC (Gou et al. 2024, arxiv:2305.11738) | direct | Sec 4.4, Fig. 3-5 |
| Self-Refine (Madaan et al. 2023, arxiv:2303.17651) | direct | Sec 3.1; Sec 4, Fig. 4 |
| Self-Debug (Chen et al. 2024, arxiv:2304.05128) | direct | Sec 5 setup; Sec 5.2.1, Fig. 6a; App. C.1, Fig. 8a |

Contrary already recorded: multi-agent debate (arxiv:2305.14325), Olausson et al. self-repair (arxiv:2306.09896),
Reflexion (arxiv:2303.11366). Round-2 review: sound.

Open candidates in `lit/candidates/scout-llm/C06-R3.json` (revision 3, unreviewed):

| Work | Scout directness | Bearing |
|---|---|---|
| Another Turn, Better Output? Turn-wise analysis (doi:10.18653/2026.emnlp-main.2337) | direct (code/text) | supports: best turns early, later turns degrade |
| What Makes LLMs Reason in Multi-Turn Code Generation? (arxiv:2410.08105) | indirect | supports: compute optimality lost after 3 turns |
| ProCo, Self-correct with key condition verification (doi:10.18653/v1/2024.emnlp-main.714) | indirect | supports: fewer than 3 iterations, cap at 3 |
| Snell et al., Scaling test-time compute (arxiv:2408.03314) | indirect | contrary-leaning: gains continue to 64 revisions |
| MINT (arxiv:2309.10691) | indirect | mixed: some models plateau at turn 2, others rise to turn 5 |

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Are any C06-R3 links direct under the umbrella definition? → A: No candidate or counted link tests revision rounds
  on symbolic music or LLM music generation. Merged candidates get `directness: "indirect"` (scout label kept in
  `scout_directness`); the round-1 "direct" labels on CRITIC, Self-Refine and Self-Debug stay as recorded and are
  flagged to the lead; C06-R3 gets a `no_direct_search` trail.
- Q: Where do MINT and Snell et al. go? → A: Both into `contrary`: Snell et al. (gains continued over long revision
  chains) and MINT (some models kept gaining through turn 5) show the bound is task- and model-dependent. Snell et al.
  is a C06-R2 link for a different finding; placement is per reason.
- Q: Which supporting candidates are merged into `links` beyond the target of 3? → A: Each verified one that adds a
  method not present: turn-wise degradation under repeated refinement (Another Turn), compute-optimal turn count at a
  fixed sample budget (multi-turn code generation), and iteration counts under key-condition verification (ProCo).
  Otherwise "excluded: redundant".
- Q: How is a study that used uninformative feedback ("improve it") used? → A: As support for the cost and harm side
  of extra rounds (best turns came early, later turns degraded), with the transfer limit to specific feedback stated in
  its `limitations` and entailment.
- Q: Does the note have to name a concrete round bound? → A: No; it states that most gain came within 1-3 rounds in
  the linked studies and concedes the optimum is task-dependent, so the bound is a cost-quality setting to measure.

### Checklist review 2026-12-03

Recorded while closing the feature. These resolve wording gaps found by the requirements-quality checklist and align
the spec with what this feature and later review rounds did; they do not change what was delivered.

- Q (checklist review 2026-12-03): What does "most revision benefit" mean? → A: No common threshold is imposed; each
  link's `finding` reports the study's own measure (round of the best result, share of total gain by round 3, or the
  turn after which gains fall or reverse), and the note says "in the linked studies". After the RP-143 red team and
  review round 4 the claim reads "often within a few rounds depending on constraint family", because exact-length
  constraints kept improving to round 8 (Exact Feedback 2026, contrary).
- Q (checklist review 2026-12-03): How is a mixed result such as MINT placed? → A: If any tested model or task keeps
  gaining past round 3 under the study's own measure, the work goes to `contrary` with a `bearing` naming the models or
  tasks that kept gaining; it goes to `links` only when its finding supports early saturation for the setting stated in
  its entailment. MINT and Snell et al. are therefore contrary.
- Q (checklist review 2026-12-03): Which directness rule governs after review round 3? → A: The C04-C06 convention of
  `lit/review-round3-C06.json` `method`: direct = the mechanism tested in LLM agents or applications, `music_domain`
  judged separately. Under it the merged Another Turn, multi-turn code and ProCo links are direct, not music; the first
  Clarification's "indirect" is this feature's baseline. The music gap is carried by `no_direct_search`, which stays.
- Q (checklist review 2026-12-03): How is SC-003 checked? → A: At least one `contrary` entry whose `finding` reports a
  gain after round 3 (Snell et al. over 64 revision steps; MINT models rising to turn 5; after RP-143 Exact Feedback
  2026 to round 8) is named in the note with an answer or concession.
- Q (checklist review 2026-12-03): What if all three supporting candidates fail verification? → A: The reason keeps its
  3 counted links (FR-001 is met by the baseline), each failure gets a screening row, and the note is rewritten from the
  counted links only; the round bound is then stated as untested beyond those studies.
- Q (checklist review 2026-12-03): How is a study whose saturation appears only under a fixed sample budget used? → A:
  As cost evidence, not quality evidence: its entailment says the optimum turn count holds at that budget, and the note
  cites it for the cost clause only (research.md D4).
- Q (checklist review 2026-12-03): How is the 4-sentence limit counted, and what governs later rounds? → A: A sentence
  ends in '.', '?' or '!' followed by a space or the end of the field; abbreviations and decimal points do not end
  sentences. The limit binds the note as this feature first wrote it; later re-reviews (`lit/review-round3-C06.json` ..
  `lit/review-round6-C06.json`) and the RP-143 red-team reconciliation are governed by their review files.
- Q (checklist review 2026-12-03): Which access rules apply? → A: Lawful open access only; PDFs in `docs/pdf/`; the
  OpenAlex key only as a bearer header, never printed, logged, written or put in a URL; on OpenAlex HTTP 429 no keyless
  call (Crossref, DataCite, arXiv API or Europe PMC instead, logged); no git writes; no `.specify/feature.json` edits.
## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and placed correctly (Priority: P1)

The integration lead needs the five candidates checked independently and placed in `links` or `contrary` according to
what their findings show, so that the diminishing-returns reason is supported and its limits are visible.

**Why this priority**: The reason sets a design parameter (round bound); mixed or contrary findings must not be filed as
support.

**Independent Test**: Each candidate is in `links` or `contrary` with `revision: 3` and `merged_from`, or dropped with a
logged reason; Snell et al. sits in `contrary` (or is dropped), not in `links`, unless its locator shows support.

**Acceptance Scenarios**:

1. **Given** a verified candidate whose finding shows early-round saturation, **When** merged, **Then** it goes to
   `links`.
2. **Given** a verified candidate whose finding shows continued gains, **When** merged, **Then** it goes to `contrary`
   with a bearing statement.
3. **Given** a candidate with mixed results (MINT), **When** merged, **Then** it goes to `contrary` and its bearing
   states both sides (some models plateau after turn 2, others keep rising).
4. **Given** a candidate that fails a check, **When** screened, **Then** it is dropped and logged.

### User Story 2 - Argument note rewritten (Priority: P1)

The lead needs the C06-R3 note to show joint support for early saturation from counted and merged links, and to
concede that the optimal bound is task-dependent (Reflexion, debate, Snell et al.).

**Independent Test**: At most 4 sentences; support traces only to the reason's links; the strongest contrary work is
named with a concession or rebuttal.

### User Story 3 - Directness settled (Priority: P2)

**Independent Test**: At least 1 link meets the umbrella direct definition, or `no_direct_search` lists at least 6
queries across at least 2 sources.

### Edge Cases

- Snell et al. is also a candidate for C06-R2 (scout-llm and scout-contra): placement per reason is decided separately;
  one study appears once per reason.
- A turn-wise study uses uninformative feedback ("improve it"): its bearing on bounded revision with specific feedback
  is stated as a transfer limit.
- Round-1 "direct" labels on counted links that are not music: relabelling is a clarification decision, recorded, not
  silently applied.
- Another agent is editing `lit/C06.json`: implementation waits for the lead's "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C06-R3 MUST end with at least 3 verified full-text links (target 3, not a cap; extras only if they add a
  direct study or a different method).
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref (or arXiv ID), cached
  PDF in `docs/pdf` with matching sha256, locator read by the implementer.
- **FR-003**: Merged items MUST keep all scout fields and add `"revision": 3` and `"merged_from": "scout-<name>"`.
- **FR-004**: Placement (links vs contrary) MUST follow the finding as read, not the scout's file placement.
- **FR-005**: Drops MUST be logged in `lit/screening-C06.csv`; queries in `lit/search-log-C06.jsonl`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, follow only from counted or merged links, and concede
  or answer the strongest counterevidence.
- **FR-007**: If no link is direct by the umbrella definition, `no_direct_search` MUST record at least 6 queries across
  at least 2 sources.
- **FR-008**: Writes limited to the three C06 lit files and this feature directory; no git writes; no
  `.specify/feature.json` edits; quotes under 15 words; open access only.
- **FR-009**: Merged links MUST stay unreviewed; the feature ends "implemented, awaiting re-review".

### Key Entities

- **Reason C06-R3**, **Candidate**, **Screening record**, **Search-log record**: as in RP-058.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 candidates decided (merged into links, merged into contrary, or dropped with a logged reason).
- **SC-002**: C06-R3 has at least 3 verified full-text links (baseline 3).
- **SC-003**: At least 1 contrary item records continued gains beyond 3 rounds, answered in the note.
- **SC-004**: The argument note has at most 4 sentences.
- **SC-005**: Either at least 1 direct (music) link or a no-direct trail of at least 6 queries across 2 sources.

## Assumptions

- Umbrella definitions of `specs/rp-001-evidence-round2` apply unchanged.
- Implementation starts only after the lead's "proceed".
- The lead commits, reruns integration and organises the independent re-review.
