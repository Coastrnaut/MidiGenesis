# Feature Specification: Evidence C12-R3, at-most-once dispatch after uncertain failure (RP-084)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-084, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-084 Evidence C12-R3. Reason (narrowed): Because after an uncertain failure the caller
cannot know whether a remote call executed, so recording the request before dispatch and refusing automatic resend
prevents silent duplicate (billable) execution. Merge and verify scout candidates for C12-R3 (scout-sys C12-R3.json),
update the argument note, keep >=3 counted links and seek >=1 direct link (LLM-application definition; currently 0).
Writes only in the C12 lit files. Merged links stay unreviewed."

## Context and baseline

Claim C12 (revised): budget reservation, per-role shares, at-most-once dispatch and explicit stop reasons can make
spending and incompleteness of LLM calls predictable and visible. C12-R3 is the rationale for MidiGenesis's rule "no
automatic resend of uncertain requests".

Reason C12-R3 (status narrowed) has 4 counted full-text links, 0 direct (matrix and round-2 review, 2026-12-03):

| Work | Directness (review) | Counted | Locator |
|---|---|---|---|
| Implementing RPCs (Birrell and Nelson 1984, doi:10.1145/2080.357392) | indirect | yes | Sec 3.1; Sec 3.2 |
| Rollback-recovery survey (Elnozahy et al. 2002, doi:10.1145/568522.568525) | indirect | yes | Sec 2.3 |
| Fault tolerance via idempotence (Ramalingam and Vaswani 2013, doi:10.1145/2429069.2429100) | indirect | yes | Sec 1, fn. 1 |
| Checking Retry Transparency in Agent Tools (Li 2026, arxiv:2611.23307) | indirect (no LLM in the loop) | yes | Abstract; Sec 1; Sec 5.6, Table 5 |

Contrary items recorded: Ramalingam and Vaswani (idempotent retry is a valid alternative), Li 2026 (waiting costs
progress, Table 5; waiting often appropriate, Sec 4.3).

Open candidates (`lit/candidates/scout-sys/C12-R3.json`, revision 3, unreviewed):

| Candidate | Scout label | Expected role |
|---|---|---|
| Where Does Exactly-Once Live? (arxiv:2609.29095, preprint) | direct | support (LLM agents duplicate in-flight writes; agents report success after duplicating) and contrary (idempotency keys cut duplicates) |
| RetryBench (arxiv:2610.15884, preprint) | direct | support (retry justified only by idempotency or proof of non-execution) |
| Verified Tool Calls Under Non-Atomic Failures (arxiv:2608.02645, preprint) | direct | support (duplicates after timeouts) and contrary (verify-before-retry) |
| Metastable Failures in the Wild (OSDI 2022) | indirect | support (retry policies sustain outages) |
| Outages in public LLM services (ICPE 2025, doi:10.1145/3676151.3719372) | direct | context: uncertain failures are recurrent for LLM providers |
| Production incidents in generative-AI cloud services (arxiv:2504.08865) | direct | contrary: back-off retry aided self-recovery |

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Which definition of "direct" applies? → A: Lead's standing decision for C10-C12: mechanism tested in LLM agents
  or applications. Review labels win (Li 2026 stays indirect). A study of LLM provider outages without a duplicate or
  resend mechanism is not direct for C12-R3's mechanism; its label is set from own reading and the scout label kept
  in `scout_directness`. Every merged link gets `music_domain`.
- Q: What counts toward closure? → A: Counted links only (4, 0 direct). Direct candidates verified and merged are
  reported as "direct pending re-review"; the feature ends "implemented, awaiting re-review".
- Q: `no_direct_search`? → A: Added (one line, trail in `lit/search-log-C12.jsonl` tagged `RP-084`) only if no
  candidate verifies as direct; otherwise not added.
- Q: A candidate that supports the alternative (idempotency keys, verify-before-retry, back-off retry)? → A: Recorded
  in `contrary` with its bearing; where the same work also supports the reason, it goes in `links` with the contrary
  finding in `counterevidence` and a `contrary` entry.
- Q: A candidate whose finding does not pass the why test (outage frequency alone does not show duplicates)? → A:
  Screened out or kept only as context-level support with the limitation stated; decision logged.
- Q: PDF cache? → A: `docs/pdf/`; `out/paper-cache` legacy fallback only.
- Q: Audit trace tables? → A: Inside this feature directory.
- Q: `checklists/evidence.md` and `.specify/feature.json`? → A: Checklist stays open for the reviewer; feature.json
  not written.
- Q (clarify pass): How is the OSDI 2022 paper (no DOI in the scout record) identified? → A: Through OpenAlex by title, plus the USENIX open-access proceedings page; the work key stays the scout's URL key unless OpenAlex gives a DOI, in which case both are recorded.
- Q (clarify pass): In what order do the C12 evidence features edit `lit/C12.json`? → A: Serially R1 → R2 → R3 → R4; RP-084 re-reads the file after RP-083's edit.
- Q (checklist review 2026-12-03): Do the verification checks in FR-002 apply to contrary candidates? → A: Yes. Every candidate, scout-contra items and contrary-only placements included, passes identity, cached-PDF sha256 and own-read locator before it is written to `links` or `contrary`.
- Q (checklist review 2026-12-03): Which item is the "strongest counterevidence" the note must answer or concede? → A: The `contrary` entry (or `counterevidence` field of a link) whose finding, if true, most directly denies the reason's because-clause rather than only narrowing its scope; ties go first to a counted or reviewed item, then to the larger measured effect on LLM calls. The implementer names the pick in `verification.md`.
- Q (checklist review 2026-12-03): May contrary items be cited for support? → A: No. "Follows only from counted or newly merged links" means supporting statements cite `links` entries only; `contrary` entries appear only in the concession or answer. A work present in both lists may be cited for its supporting finding.
- Q (checklist review 2026-12-03): Which version's text and numbers are recorded for a preprint/published pair? → A: The published DOI is the `work_key` and the preprint ID goes in `arxiv`; `finding`, `locator` and numbers come from the text actually read (the cached file), and `version`/`limitations` say which text that was. Differences from the published version are logged in `verification.md`.
- Q (checklist review 2026-12-03): How are the 4 sentences counted? → A: A sentence ends at ".", "?" or "!" followed by whitespace or the end of the note; abbreviations ("et al.", "Sec.", "Fig.", "e.g."), decimals and identifiers do not end a sentence, and semicolons do not split one.
- Q (checklist review 2026-12-03): What field records "implemented, awaiting re-review"? → A: Each merged item's `review_status: "awaiting re-review"` (data-model.md) plus the feature report; the lead's re-review replaces it with the review verdict (for example `reviewed: supports, counted (independent-review-round3-C12, ...)`).
- Q (checklist review 2026-12-03): Does the 4-sentence limit bind the note after later rounds? → A: It binds the note as this task wrote it (revision recorded in `verification.md`). Later independent review rounds (`lit/review-round3..6-C12.json`) and the RP-149 red-team response rewrite the note under their own decisions and the RP-129 word budget; that conflict with the umbrella 4-sentence rule is reported to the lead, not resolved here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and merged (Priority: P1)

The integration lead needs the six C12-R3 candidates verified and merged so the at-most-once rationale gains
LLM-agent evidence, not only classic distributed-systems evidence.

**Why this priority**: A reviewer will ask whether duplicate execution is a real LLM-agent problem; 0 direct links
today.

**Independent Test**: Each of the 6 candidates is in C12-R3 `links` or `contrary` with `revision: 3`,
`merged_from: "scout-sys"` and `music_domain`, or is absent with a logged drop reason.

**Acceptance Scenarios**:

1. **Given** a verified candidate, **When** merged, **Then** it keeps all scout fields and gains the three new fields.
2. **Given** a failed candidate, **When** screened, **Then** it is not merged and the reason is logged.
3. **Given** a duplicate, **When** merging, **Then** it is skipped.

### User Story 2 - Argument note answers the idempotent-retry alternative (Priority: P1)

The lead needs the C12-R3 note to show how the links entail recording before dispatch and refusing automatic resend,
and to answer or concede that idempotency keys and verify-before-retry reduce duplicates while keeping progress.

**Independent Test**: At most 4 sentences; support traces to C12-R3 links; the idempotent-retry alternative is named
and conceded or answered (for example: billable LLM calls have no provider idempotency guarantee in the cited works).

**Acceptance Scenarios**:

1. **Given** the merged links, **When** the note is rewritten, **Then** it passes the because and why tests.

### User Story 3 - Directness stated honestly (Priority: P2)

**Independent Test**: The report lists counted direct (0) and merged direct links separately; the reason carries a
verified direct link or a `no_direct_search` string.

### Edge Cases

- A preprint with very large episode counts but no peer review: merged with `version: preprint` and limitation stated.
- An incident study whose retry finding favours retry: contrary, not support.
- A tool-call duplicate study on non-billable writes: support for the mechanism, with the billing transfer limit stated.
- Identity, cache or locator failure: drop and log.
- Another agent is editing `lit/C12.json`: wait for "proceed", re-read first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C12-R3 MUST keep at least 3 counted full-text links (baseline 4) and report counted direct (0) and merged
  direct links separately.
- **FR-002**: Each candidate MUST be verified: identity via OpenAlex or Crossref (or the USENIX proceedings page for
  the OSDI paper), cached PDF in `docs/pdf` with matching sha256, locator read by the implementer.
- **FR-003**: Merged items MUST keep all scout fields (a scout `directness` changed under FR-007 moves to `scout_directness`) and add `"revision": 3`, `"merged_from": "scout-sys"`,
  `"music_domain"`.
- **FR-004**: Duplicates MUST be skipped; preprint and published versions count once.
- **FR-005**: Queries logged in `lit/search-log-C12.jsonl` tagged `RP-084`; decisions in `lit/screening-C12.csv`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, follow only from counted or merged links, and answer
  or concede the idempotent-retry alternative.
- **FR-007**: Directness MUST follow the review label, else the LLM-application definition, mechanism-specific;
  changed scout labels go to `scout_directness`.
- **FR-008**: If no direct link verifies, a one-line `no_direct_search` MUST be added with at least 6 logged queries
  across 2 or more sources.
- **FR-009**: Writes limited to the three C12 lit files and this feature directory; no git writes; no
  `.specify/feature.json`; quotes under 15 words; open access only.
- **FR-010**: Merged links MUST remain unreviewed; the feature ends "implemented, awaiting re-review".

### Key Entities

- **Reason C12-R3**, **Candidate**, **Screening record**, **Search-log record** (as in RP-082).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 candidates decided (merged or dropped with a logged reason).
- **SC-002**: C12-R3 keeps at least 3 counted full-text links.
- **SC-003**: The note has at most 4 sentences and names the idempotent-retry alternative.
- **SC-004**: 0 merged items lack identity check, cache hash or own-read locator.
- **SC-005**: Either at least 1 verified direct link (pending re-review) or a `no_direct_search` with at least 6
  queries over 2 or more sources.

## Assumptions

- Umbrella definitions from `specs/rp-001-evidence-round2`, overridden by the lead's standing decisions.
- Phase B waits for "proceed"; `lit/C12.json` is re-read first and edited by one C12 feature at a time.
- The lead commits, reruns integration and runs the independent re-review.
