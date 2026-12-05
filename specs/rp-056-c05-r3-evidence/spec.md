# Feature Specification: Evidence C05-R3 (validation rejects invalid proposals)

**Feature Branch**: `research/paper` (no MG ID; research ledger feature RP-056, umbrella `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-056 Evidence C05-R3 (P2). Reason C05-R3 'Because validation rejects invalid
proposals.' Baseline 3 verified links (SWE-agent guardrail direct per matrix, Self-Debug direct per matrix, Kamoi et
al. survey indirect). Merge and verify scout candidates: scout-hci links Ferdowsi CHI 2024 (indirect) and Cococo CHI
2020 (optional, human approval); scout-hci contrary EvalGen UIST 2024 (criteria drift); scout-contra tau-bench
(contrary). Research only."

## Context and baseline

- Ledger: RP-056, kind evidence, priority P2, baseline verified 3, direct 2, status in_progress.
- Counted links (claim-evidence-matrix.csv rows 62-64): SWE-agent linter guardrail, Self-Debug (both labelled direct),
  Kamoi et al. TACL 2024 (indirect). Existing contrary: Kamoi et al. Sec 5.1 (unfair comparisons).
- Candidates: `lit/candidates/scout-hci/C05-R3.json` (2 links, 1 contrary) and the tau-bench entry of
  `lit/candidates/scout-contra/C05.json` targeting C05-R3.
- Reason text is short ("same" as the original); no narrowing so far.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Does human, execution-backed validation (Ferdowsi et al.) count for "validation rejects invalid proposals"? → A:
  Yes, as an indirect link with the human-validation limitation stated; as a fourth link it is allowed because it adds
  a different method (lab study with objective correctness coding).
- Q: Does Cococo (users audition and keep or discard AI alternatives) count for C05-R3? → A: No; it shows preference-based
  approval, not rejection of invalid proposals. Excluded for C05-R3 with that reason; screened separately for C05-R4.
- Q: Which contrary entry is the strongest for C05-R3? → A: EvalGen (validators reject only what their criteria capture,
  and criteria drift), because it limits the reason as stated; tau-bench is conceded as scope (validation bounds
  damage, not task success or repeatability).
- Q: Is a direct (music) link expected? → A: No candidate is musical; the worker runs the no-direct search (at least 6
  queries over OpenAlex and Crossref: validity checks for LLM-generated ABC/MIDI/notation, constrained decoding of music
  notation, symbolic music syntax errors) and records `no_direct_search` unless a verified direct study turns up, which
  is then logged as a lead candidate, not merged.
- Q: How are counted links labelled "direct" in the matrix (SWE-agent, Self-Debug) treated? → A: Labels unchanged;
  discrepancy with the umbrella definition reported to the lead.
- Q (checklist review 2026-12-03): Which directness convention governs after implement? → A: The C05 convention the lead
  set on 2026-12-03 (the round-2 review convention, recorded in `lit/review-round3-C05.json` `method`): direct means the
  mechanism is tested in LLM agents or applications, and `music_domain` is judged separately. FR-005 and SC-002 are read
  in that sense. Because counted links of C05-R3 are direct under it, `no_direct_search` is not required; the
  music-domain gap is logged instead as a music-domain trail in `lit/search-log-C05.jsonl` (worker note or queries,
  reviewed in `review-round3-C05.json` `no_direct_search_review`). This supersedes earlier answers above that required
  `no_direct_search` or relabelled a candidate by the music-only definition; counted links keep their labels.
- Q (checklist review 2026-12-03): Do later review rounds change this feature's targets? → A: No. Review rounds 3-6
  (`lit/review-round3-C05.json`..`review-round6-C05.json`) and the RP-142 red-team reconciliation (`merged_from:
  "redteam-RP-142"`, answers in `redteam_response`) later relabelled, moved or added C05-R3 entries and narrowed its
  `revised_text`; the dispositions in this spec are the implement snapshot (commit 10ccd6ad), and SC-001/SC-002 are
  judged on the reviewed state that the lead's `tools/integrate.py` produces (round 5, confirmed in round 6: R1 3/1, R2
  4/2, R3 5/4, R4 4/4 counted/direct).
- Q (checklist review 2026-12-03): How is the 4-sentence argument-note limit counted, and when does it apply? → A: A
  sentence ends at ".", "?" or "!" followed by a space or the end of the note; periods in abbreviations ("et al.") and
  numbers do not end one. The limit applies to the `argument_note` as first written by this feature (commit 10ccd6ad, 4
  sentences); later rewrites by review rounds and red-team merges are governed by their review files (`argument_notes`
  checks in `review-round3-C05.json`..`review-round6-C05.json`), not by this feature's note-length requirement.
- Q (checklist review 2026-12-03): What are "counted or newly merged links" and "strongest counterevidence"? → A:
  Counted = the C05-R3 rows of `claim-evidence-matrix.csv` produced by `tools/integrate.py`; newly merged = entries with
  `revision: 3` and `merged_from` added by this feature, marked "(pending re-review)" until a review round counts them;
  an entry a review labels partial or context-only may appear only as context or concession. The strongest
  counterevidence is the verified contrary entry that would defeat the reason's wording most directly if true (ties:
  direct before indirect, then music domain); after RP-142 the red-team contrary entries compete under the same rule.
- Q (checklist review 2026-12-03): What does a screening or drop record contain? → A: One row per candidate per reason
  in `lit/screening-C05.csv` (`work_key,title,year,stage,decision,reason,claim_reason`); the reason starts with "RP-056"
  and names the failed check (identity, missing cached PDF, sha256 mismatch, unreadable locator) or the failed "why"
  test, and the identity lookup is a line in `lit/search-log-C05.jsonl`. A missing cached PDF is handled like a hash
  mismatch: dropped and logged, never fetched from a paywall.
- Q (checklist review 2026-12-03): Which access rules apply, including when OpenAlex is unavailable? → A: Open access
  only, quotes under 15 words, OpenAlex key only as a bearer header and never printed or logged, at most 60 OpenAlex
  calls shared across RP-054..RP-057 (plan). On HTTP 429 no keyless or anonymous OpenAlex call is made: identity is
  checked on Crossref, DataCite, arXiv or Europe PMC and the 429 and the fallback are logged in
  `lit/search-log-C05.jsonl` (as in the round-6 verification line).
- Q (checklist review 2026-12-03): What does "invalid" mean for this reason? → A: A proposal that fails an explicit,
  checkable rule (syntax, schema, lock, test or stated constraint), as opposed to one that is unwanted or musically
  weak; preference-based approval (Cococo) is therefore not validation.
- Q (checklist review 2026-12-03): How can the note concede tau-bench's scope while the reason text is unchanged? → A:
  The note states the concession; `revised_text` stays unchanged until the lead's re-review (as RP-054 FR-011). After
  RP-142 the reconciliation narrowed `revised_text` to explicit, checkable rules in both error directions, so text and
  note now agree.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Candidates screened against the reason's mechanism (Priority: P1)

The integration lead needs every candidate screened for whether it shows that a check rejects invalid proposals, and
only those that pass the "because" and "why" tests merged.

**Why this priority**: Two candidates are human-validation studies; merging them without that distinction would
overstate automated validation.

**Independent Test**: Screening log has one decision per candidate with a reason; merged entries carry
`revision: 3`, `merged_from` and verified hash and locator.

**Acceptance Scenarios**:

1. **Given** Ferdowsi et al. (execution evidence lets people reject wrong AI code), **When** screened, **Then** it is
   merged as indirect if the locator confirms the finding, with its human-validation limitation kept.
2. **Given** Cococo (user approval of auditioned alternatives), **When** screened, **Then** it is excluded for C05-R3
   (preference-based approval, not rejection of invalid proposals) with the reason logged.
3. **Given** any merge, **When** done, **Then** the reason may exceed 3 links only if the added link is a music study or
   a different method (umbrella rule).

### User Story 2 - Counterevidence answered (Priority: P1)

The lead needs the strongest contrary evidence (tau-bench: tool agents with rules still fail most tasks and vary
between runs; EvalGen: validators reject only what their criteria capture) recorded and answered or conceded.

**Independent Test**: Both contrary candidates are merged or dropped with reasons; the argument note concedes that
validation bounds damage but does not guarantee success.

**Acceptance Scenarios**:

1. **Given** tau-bench and EvalGen verified, **When** merged into `contrary`, **Then** the note (at most 4 sentences)
   names the strongest one and answers or concedes it.

### User Story 3 - Directness recorded honestly (Priority: P2)

**Independent Test**: A link that tests validation on symbolic music or LLM music generation, or `no_direct_search`
with at least 6 queries across at least 2 sources.

### Edge Cases

- Cococo is also proposed for C05-R4: a work may serve two reasons but is screened separately for each.
- Ferdowsi is also proposed for C05-R1: screened per reason; the R1 decision does not decide R3.
- A cached hash mismatch or unreadable locator: dropped and logged.
- Counted links labelled "direct" though they are code studies: discrepancy reported, not relabelled.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the 4 C05-R3 candidates MUST receive a screening decision with a reason.
- **FR-002**: A merged candidate MUST pass identity, cached-PDF sha256 and locator checks done by the worker.
- **FR-003**: Merged entries MUST keep all candidate fields and add `revision: 3` and `merged_from`.
- **FR-004**: Works already present under C05-R3 MUST NOT be merged again.
- **FR-005**: Directness MUST follow the C05 convention (see the checklist-review Clarification: direct = mechanism
  tested in LLM agents or applications; `music_domain` judged separately). Counted links keep their labels; a
  candidate's conflicting proposed label is corrected with the correction logged.
- **FR-011**: The argument note MUST name EvalGen as the strongest contrary (or a stronger one found) and concede the
  tau-bench scope limit.
- **FR-012**: New works found during the no-direct search MUST be logged in screening as lead candidates, not merged.
- **FR-006**: The argument note MUST be at most 4 sentences, follow only from counted or newly merged links, and concede
  or answer the strongest counterevidence.
- **FR-007**: If no link of C05-R3 is direct under that convention, C05-R3 MUST carry `no_direct_search` backed by at
  least 6 logged queries across at least 2 sources; otherwise the music-domain gap is logged as a music-domain trail in
  `lit/search-log-C05.jsonl`.
- **FR-008**: Implement writes only `lit/C05.json`, `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`.
- **FR-009**: Merged links remain unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-010**: Research only: no product code, no MG IDs, no provider spend, no git writes by the worker.

### Key Entities

- As in `specs/rp-001-evidence-round2/data-model.md`: reason entry, link, contrary entry, screening record, search-log
  line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C05-R3 keeps at least 3 verified full-text links.
- **SC-002**: C05-R3 has at least 1 direct link under the C05 convention, or a `no_direct_search` trail of at least 6
  queries across at least 2 sources; in either case the music-domain gap is logged.
- **SC-003**: 4 of 4 candidates have a screening decision with a reason.
- **SC-004**: The note has at most 4 sentences and names the strongest contrary.
- **SC-005**: 0 sha256 mismatches among merged entries.

## Assumptions

- Candidate files are read-only inputs; `docs/pdf/` holds the reading copies.
- Re-review and integration are the lead's steps; implement waits for "proceed".
