# Feature Specification: Evidence C06-R1, specific feedback reveals repairable omissions (RP-058)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-058, kind evidence, priority P2)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-058 Evidence C06-R1. Reason (narrowed): Because specific feedback, especially from
checkable criteria, reveals omissions that a revision step can repair. Merge and verify the scout candidates for
C06-R1, update the argument note, keep >=3 verified full-text links with >=1 direct link. Writes only in
lit/C06.json, lit/search-log-C06.jsonl, lit/screening-C06.csv. Umbrella definitions from
specs/rp-001-evidence-round2. Merged links stay unreviewed until the lead's re-review."

## Context and baseline

Claim C06 (revised): bounded revision driven by specific, preferably external feedback can raise checkable
constraint satisfaction with diminishing returns over a few rounds; the aesthetics half is untested.

Reason C06-R1 (status narrowed) today has 3 counted full-text links, 2 direct (matrix, 2026-12-03):

| Work | Directness | Locator |
|---|---|---|
| Self-Refine (Madaan et al. 2023, arxiv:2303.17651) | direct | Sec 3.3; Sec 4, Table 2, Fig. 4 |
| CRITIC (Gou et al. 2024, arxiv:2305.11738) | direct | Sec 4.4, Table 1 |
| Self-Debug (Chen et al. 2024, arxiv:2304.05128) | indirect | Sec 3, Sec 5.1-5.2, Table 2 |

Contrary items already recorded: Huang et al. (arxiv:2310.01798), Tyen et al. (findings-acl.826), Stechly et al.
(arxiv:2402.08115). Round-2 review verdict on the R1 argument note: sound.

Note on directness: the matrix marks Self-Refine and CRITIC "direct" under the round-1 reading (LLM revision
mechanism tested). Under the umbrella definition (mechanism tested on symbolic music or LLM music generation) neither
is music; reconciling this label is part of the clarification step, not silently changed here.

Open candidates for this reason:

- `lit/candidates/scout-hci/C06-R1.json`: Saunders et al. 2022, "Self-critiquing models for assisting human
  evaluators" (arxiv:2206.05802), marked direct by the scout, revision 3, unreviewed.
- `lit/candidates/scout-contra/C06.json`, item targeting C06-R1: Valmeekam et al. 2023, "Can Large Language Models
  Really Improve by Self-critiquing Their Own Plans?" (arxiv:2310.08118), a contrary finding.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Which definition of "direct" applies to this reason's acceptance? → A: The umbrella definition (mechanism tested
  on symbolic music or LLM music generation). Existing counted links keep their recorded labels (the umbrella rule:
  counted links keep verdicts unless flagged); the mismatch for Self-Refine and CRITIC is flagged to the lead in the
  feature report, not edited. Because no link is music, C06-R1 gets a `no_direct_search` trail.
- Q: How is a scout's directness label kept when it does not meet the umbrella definition? → A: The merged item's
  `directness` is set to the verified value and the scout's label is kept in `scout_directness`, so no scout
  information is lost.
- Q: May Saunders et al. be merged as a fourth link? → A: Yes, if verified: it adds a different method (a controlled
  comparison of critique-conditioned refinement against direct refinement), which the umbrella allows beyond 3.
- Q: Where must candidate PDFs be cached? → A: `docs/pdf/` (gitignored), per the lead's brief; the sha256 is recomputed
  from that file and compared with the scout's `cache_sha256`.
- Q: Where does Valmeekam et al. go? → A: Into C06-R1 `contrary` (finding: binary verifier feedback gave most of the
  gain), answered or conceded in the argument note alongside Stechly et al.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and merged (Priority: P1)

The paper's integration lead needs the scout candidates for C06-R1 checked by a second person and merged into the
reason's links or contrary list, so that the reason rests on verified, representative evidence including the
strongest contrary result.

**Why this priority**: Candidates are unreviewed; a hostile reviewer would first ask whether new citations were read.

**Independent Test**: Open `lit/C06.json`: each scout candidate for C06-R1 is either present in the reason's `links`
or `contrary` list with `revision: 3` and `merged_from: "scout-<name>"`, or is absent with a logged drop reason in
the screening file.

**Acceptance Scenarios**:

1. **Given** a candidate whose identity, cached PDF hash and locator all check out, **When** merged, **Then** it keeps
   all scout fields and gains `revision: 3` and `merged_from`.
2. **Given** a candidate whose identity, PDF or locator fails the check, **When** screened, **Then** it is not merged
   and the screening file records why.
3. **Given** a candidate already present under C06-R1 (same work key, or preprint and published version of one study),
   **When** merging, **Then** it is skipped.

### User Story 2 - Argument note follows only from counted or newly merged links (Priority: P1)

The lead needs the C06-R1 `argument_note` to explain how the counted and newly merged links jointly entail the reason
and to concede or answer the strongest counterevidence (now including Valmeekam et al., if merged).

**Why this priority**: The owner's assertion-outline rules require argumentation, not a list.

**Independent Test**: The note has at most 4 sentences, cites only works in the reason's links (counted or merged)
for support, and names the strongest contrary work with a rebuttal or concession.

**Acceptance Scenarios**:

1. **Given** the merged links, **When** the note is rewritten, **Then** every supporting statement traces to a link in
   the reason and the strongest counterevidence is named.

### User Story 3 - Directness recorded honestly (Priority: P2)

The lead needs to know whether C06-R1 has a direct (music) link or, failing that, a logged search trail.

**Independent Test**: Either a link meets the umbrella direct definition, or the reason carries `no_direct_search`
with at least 6 logged queries across at least 2 sources.

### Edge Cases

- A candidate's DOI or arXiv ID resolves to a different title or author list: dropped and logged.
- The cached PDF is missing in `docs/pdf` or its sha256 differs from the recorded one: re-fetch lawfully once; if it
  still fails, drop and log.
- The locator does not contain the paraphrased finding: drop or correct the locator and finding from own reading,
  logged as a correction.
- A candidate supports a different reason better: not moved; noted for the lead.
- A candidate is a contrary item: merged into `contrary`, not `links`, and answered in the note.
- Another agent is editing `lit/C06.json`: implementation waits for the lead's "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C06-R1 MUST end with at least 3 verified full-text links (target 3, not a cap).
- **FR-002**: Each candidate MUST be verified before merging: identity against OpenAlex or Crossref (or arXiv ID),
  cached PDF in `docs/pdf` with matching sha256, and the locator read by the implementer.
- **FR-003**: Each merged item MUST keep all scout fields and add `"revision": 3` and `"merged_from": "scout-<name>"`.
- **FR-004**: Candidates already present under C06-R1 MUST be skipped; preprint and published versions count once.
- **FR-005**: Each failed candidate MUST be logged in `lit/screening-C06.csv` with stage and reason; each query in
  `lit/search-log-C06.jsonl`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, follow only from counted or newly merged links, and
  concede or answer the strongest counterevidence.
- **FR-007**: If no link meets the direct definition, the reason MUST carry `no_direct_search` with at least 6 logged
  queries across 2 or more sources.
- **FR-008**: Writes MUST be limited to `lit/C06.json`, `lit/search-log-C06.jsonl`, `lit/screening-C06.csv` and this
  feature directory; no git writes, no `.specify/feature.json` edits.
- **FR-009**: Quotes MUST stay under 15 words; only open-access full text; no paywall bypass.
- **FR-011**: A merged item whose scout directness label fails the umbrella definition MUST carry the verified
  `directness` and the scout label in `scout_directness`.
- **FR-010**: Merged links MUST remain unreviewed; the feature ends "implemented, awaiting re-review" until the lead's
  independent re-review records identity ok, locator checked, finding accurate and verdict "supports".

### Key Entities

- **Reason C06-R1**: id, text, revised text, status, links, contrary, argument_note, optional no_direct_search.
- **Candidate**: scout name, work key, identity fields, locator, finding, directness, cache sha256.
- **Screening record**: work key, title, year, stage, decision, reason, claim_reason.
- **Search-log record**: date, source, query, filters, returned, examined, notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 scout candidates for C06-R1 are decided (merged or dropped with a logged reason).
- **SC-002**: C06-R1 has at least 3 verified full-text links after implementation (baseline 3).
- **SC-003**: The argument note has at most 4 sentences and names at least 1 contrary work.
- **SC-004**: 0 merged items lack identity check, cache hash or own-read locator.
- **SC-005**: Either at least 1 direct link or at least 6 logged no-direct queries across at least 2 sources.

## Assumptions

- The umbrella definitions in `specs/rp-001-evidence-round2` apply unchanged.
- Implementation (Phase B) starts only after the lead's "proceed"; another agent is editing `lit/C06.json` now.
- The lead commits, reruns integration and organises the independent re-review.
- OpenAlex access uses the owner key only as a bearer header; arXiv PDFs are fetched directly with at least 3 s spacing.
