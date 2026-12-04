# Feature Specification: Evidence C05-R1 (tool observations ground reasoning)

**Feature Branch**: `research/paper` (no MG ID; research ledger feature RP-054, umbrella `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-054 Evidence C05-R1. Strengthen reason C05-R1 'Because tool observations ground a
model's reasoning in retrieved or computed facts, reducing hallucinated claims (shown for search, calculators and
interpreters, not yet for note inspection)' of claim C05 'Executable musical tools can reduce unsupported revision
diagnoses'. Baseline 3 verified links, 1 direct (CRITIC, per matrix). Merge and verify scout candidates (scout-hci
CSyMR SIGIR 2026; Ferdowsi CHI 2024; scout-contra ToolBeHonest contrary); argument note follows only from counted or
newly merged links and concedes the strongest counterevidence. Writes only lit/C05.json, lit/search-log-C05.jsonl,
lit/screening-C05.csv during implement. Research only."

## Context and baseline

- Ledger: RP-054, kind evidence, priority P2, baseline verified 3, direct 1, status in_progress.
- Counted links (claim-evidence-matrix.csv rows 57-59): ReAct (indirect), CRITIC (labelled direct), Toolformer
  (indirect). Round-2 review (`lit/review-round2-C04-C05-C06-C13.json`): 3 countable, 1 direct, argument note "sound".
- Existing contrary: ReAct search-error failure mode.
- Candidates: `lit/candidates/scout-hci/C05-R1.json` (CSyMR, proposed direct music link; Ferdowsi et al., proposed
  indirect) and `lit/candidates/scout-contra/C05.json` entry targeting C05-R1 (ToolBeHonest, proposed contrary).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Which directness label applies when the matrix and the umbrella definition disagree (CRITIC is labelled direct but
  is not a music study)? → A: New links use the umbrella definition (symbolic music or LLM music generation); counted
  links keep their labels and the discrepancy is reported to the lead, not relabelled by the worker.
- Q: If CSyMR is merged as a direct music link, is the reason's clause "not yet for note inspection" rewritten? → A: No
  rewrite of `revised_text` before re-review; a `wording_log` entry proposes the change and the argument note says one
  unreviewed direct study now tests note-level grounding.
- Q: Does Ferdowsi et al. (people validating AI code with live runtime values) support C05-R1? → A: No for C05-R1 (it
  grounds a human's judgement, not the model's reasoning); it is excluded here with that reason and screened under
  C05-R3.
- Q: Where does ToolBeHonest go? → A: Into C05-R1 `contrary` (tools do not by themselves prevent hallucinated tool use or
  solvability claims), if verified.
- Q: Which full text counts as read when the candidate is published but the cached copy is the arXiv version? → A: The
  cached arXiv copy counts if it is the same study; the version read is recorded in `limitations` and the published
  identity is checked via OpenAlex or Crossref.
- Q (checklist review 2026-12-03): Which directness convention governs after implement? → A: The C05 convention the lead
  set on 2026-12-03 (the round-2 review convention, recorded in `lit/review-round3-C05.json` `method`): direct means the
  mechanism is tested in LLM agents or applications, and `music_domain` is judged separately. FR-005 and SC-002 are read
  in that sense. Because counted links of C05-R1 are direct under it, `no_direct_search` is not required; the
  music-domain gap is logged instead as a music-domain trail in `lit/search-log-C05.jsonl` (worker note or queries,
  reviewed in `review-round3-C05.json` `no_direct_search_review`). This supersedes earlier answers above that required
  `no_direct_search` or relabelled a candidate by the music-only definition; counted links keep their labels.
- Q (checklist review 2026-12-03): Do later review rounds change this feature's targets? → A: No. Review rounds 3-6
  (`lit/review-round3-C05.json`..`review-round6-C05.json`) and the RP-142 red-team reconciliation (`merged_from:
  "redteam-RP-142"`, answers in `redteam_response`) later relabelled, moved or added C05-R1 entries and narrowed its
  `revised_text`; the dispositions in this spec are the implement snapshot (commit 04f2b022), and SC-001/SC-002 are
  judged on the reviewed state that the lead's `tools/integrate.py` produces (round 5, confirmed in round 6: R1 3/1, R2
  4/2, R3 5/4, R4 4/4 counted/direct).
- Q (checklist review 2026-12-03): How is the 4-sentence argument-note limit counted, and when does it apply? → A: A
  sentence ends at ".", "?" or "!" followed by a space or the end of the note; periods in abbreviations ("et al.") and
  numbers do not end one. The limit applies to the `argument_note` as first written by this feature (commit 04f2b022, 4
  sentences); later rewrites by review rounds and red-team merges are governed by their review files (`argument_notes`
  checks in `review-round3-C05.json`..`review-round6-C05.json`), not by this feature's note-length requirement.
- Q (checklist review 2026-12-03): What are "counted or newly merged links" and "strongest counterevidence"? → A:
  Counted = the C05-R1 rows of `claim-evidence-matrix.csv` produced by `tools/integrate.py`; newly merged = entries with
  `revision: 3` and `merged_from` added by this feature, marked "(pending re-review)" until a review round counts them;
  an entry a review labels partial or context-only may appear only as context or concession. The strongest
  counterevidence is the verified contrary entry that would defeat the reason's wording most directly if true (ties:
  direct before indirect, then music domain); after RP-142 the red-team contrary entries compete under the same rule.
- Q (checklist review 2026-12-03): What does a screening or drop record contain? → A: One row per candidate per reason
  in `lit/screening-C05.csv` (`work_key,title,year,stage,decision,reason,claim_reason`); the reason starts with "RP-054"
  and names the failed check (identity, missing cached PDF, sha256 mismatch, unreadable locator) or the failed "why"
  test, and the identity lookup is a line in `lit/search-log-C05.jsonl`. A missing cached PDF is handled like a hash
  mismatch: dropped and logged, never fetched from a paywall.
- Q (checklist review 2026-12-03): Which access rules apply, including when OpenAlex is unavailable? → A: Open access
  only, quotes under 15 words, OpenAlex key only as a bearer header and never printed or logged, at most 60 OpenAlex
  calls shared across RP-054..RP-057 (plan). On HTTP 429 no keyless or anonymous OpenAlex call is made: identity is
  checked on Crossref, DataCite, arXiv or Europe PMC and the 429 and the fallback are logged in
  `lit/search-log-C05.jsonl` (as in the round-6 verification line).
- Q (checklist review 2026-12-03): Is the fourth link (CSyMR) consistent with the umbrella fourth-link rule? → A: Yes at
  implement: it was merged as the one music-domain study (a different domain and method, QA over scores). Round 3
  relabelled it partial and context only, so C05-R1 is counted at 3 links (ReAct, CRITIC, Toolformer), and the
  `wording_log` proposal on "not yet for note inspection" lapsed; the round-3 review notes the R1 music trail is thin
  and the paper must not claim a searched absence.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Reason gains a verified music-domain link (Priority: P1)

The paper's integration lead needs C05-R1 to keep at least 3 verified full-text links and, where one exists, a link
that tests tool grounding on symbolic music, so that a reviewer asking "why do you say tool observations reduce
hallucinated claims for musical diagnoses?" gets representative, checkable evidence.

**Why this priority**: The reason's own wording concedes that note inspection is untested; a direct study would
change what the paper may say.

**Independent Test**: Read the C05-R1 entry in `lit/C05.json`: each merged link carries identity, cached-PDF sha256,
a locator the worker read, `revision: 3` and `merged_from`; the screening and search logs record the decision.

**Acceptance Scenarios**:

1. **Given** the CSyMR candidate, **When** its identity, cached PDF hash and locator are verified, **Then** it is
   merged into C05-R1 links with `merged_from: "scout-hci"` and `revision: 3`, otherwise it is dropped and the reason
   is logged.
2. **Given** a candidate whose finding supports a different reason better (e.g. human validation of code fits C05-R3),
   **When** screened for C05-R1, **Then** it is excluded for C05-R1 with the reason logged.
3. **Given** a candidate already present in C05-R1, **When** merging, **Then** it is skipped.

### User Story 2 - Counterevidence recorded and answered (Priority: P1)

The lead needs the strongest contrary evidence (tool hallucination benchmarks) recorded under C05-R1 and answered or
conceded in the argument note.

**Why this priority**: The owner's outline rules require counterarguments to be answered, not ignored.

**Independent Test**: The C05-R1 contrary list contains the verified ToolBeHonest entry (or a logged drop), and the
argument note names it.

**Acceptance Scenarios**:

1. **Given** the ToolBeHonest candidate, **When** verified, **Then** it is merged into C05-R1 `contrary` with
   `merged_from: "scout-contra"`.
2. **Given** the updated links, **When** the argument note is rewritten, **Then** it has at most 4 sentences, cites only
   counted or newly merged links, and concedes or answers the strongest counterevidence.

### User Story 3 - No-direct trail when no direct link survives (Priority: P2)

If no direct link survives verification, the lead needs a `no_direct_search` record showing the search was adequate.

**Independent Test**: `no_direct_search` lists at least 6 logged queries across at least 2 sources.

**Acceptance Scenarios**:

1. **Given** every direct candidate fails verification, **When** implement ends, **Then** C05-R1 carries
   `no_direct_search` with the query trail and the search log has the matching lines.

### Edge Cases

- A candidate is the preprint of a work already counted: counted once, published version preferred.
- The cached PDF is missing or its sha256 differs from the candidate record: the link is dropped and logged.
- The locator cannot be found in the text: dropped and logged; never guessed.
- A verified direct link contradicts the reason's clause "not yet for note inspection": the conflict is recorded for the
  lead as a `wording_log` proposal; the merged link stays unreviewed until the lead's independent re-review.
- The cached copy is the arXiv version of a published work: accepted if the same study; version recorded.
- Another agent edits `lit/C05.json` concurrently: implement waits for the lead's "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each scout candidate targeting C05-R1 MUST be screened and either merged or dropped, with the decision and
  reason recorded in the screening log.
- **FR-002**: A merged candidate MUST pass three checks done by the worker: identity resolved via OpenAlex or Crossref,
  cached PDF in `docs/pdf` with matching sha256, and the locator read in the full text.
- **FR-003**: A merged entry MUST keep all candidate fields and add `revision: 3` and `merged_from: "scout-<name>"`.
- **FR-004**: Works already present under C05-R1 (by work key or preprint/published identity) MUST NOT be merged again.
- **FR-005**: Directness MUST follow the C05 convention (see the checklist-review Clarification: direct = mechanism
  tested in LLM agents or applications; `music_domain` judged separately). Counted links keep their labels; a
  candidate's conflicting proposed label is corrected with the correction logged.
- **FR-011**: A wording change implied by a newly merged link MUST be proposed in `wording_log` only; `revised_text`
  stays unchanged until the lead's re-review.
- **FR-006**: The argument note MUST be at most 4 sentences, follow only from counted or newly merged links, and concede
  or answer the strongest counterevidence.
- **FR-007**: If no link of C05-R1 is direct under that convention, C05-R1 MUST carry `no_direct_search` backed by at
  least 6 logged queries across at least 2 sources; otherwise the music-domain gap is logged as a music-domain trail in
  `lit/search-log-C05.jsonl`.
- **FR-008**: During implement, writes MUST be limited to `lit/C05.json`, `lit/search-log-C05.jsonl` and
  `lit/screening-C05.csv`; quotes stay under 15 words; open access only.
- **FR-009**: Merged links MUST remain unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-010**: Research only: no product code, no MG IDs, no provider spend, no git writes by the worker.

### Key Entities

- **Reason entry (C05-R1)**: id, text, revised_text, status, links, contrary, argument_note, optional
  no_direct_search.
- **Link**: work key, bibliographic identity, locator, finding, entailment, context, limitations, directness,
  counterevidence, cache file and sha256, revision, merged_from.
- **Screening record**: work key, title, year, stage, decision, reason, claim_reason.
- **Search-log line**: date, source, query, filters, returned, examined, notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C05-R1 has at least 3 verified full-text links after implement (baseline 3).
- **SC-002**: C05-R1 has at least 1 direct link under the C05 convention, or a `no_direct_search` trail of at least 6
  queries across at least 2 sources; in either case the music-domain gap is logged.
- **SC-003**: 100% of the 3 C05-R1 candidates have a screening decision with a reason.
- **SC-004**: The argument note has at most 4 sentences and names at least one counterevidence item.
- **SC-005**: Every merged entry's sha256 matches its cached PDF (0 mismatches).

## Assumptions

- The scout candidate files are inputs only; they are not edited.
- The cached PDFs in `docs/pdf/` are the reading copies; the hash recorded is that file's sha256.
- The independent re-review and `tools/integrate.py` rerun are done by the lead, outside this feature.
- Phase B (implement, converge) starts only after the lead's "proceed" message.
