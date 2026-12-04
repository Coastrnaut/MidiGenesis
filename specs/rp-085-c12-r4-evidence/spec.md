# Feature Specification: Evidence C12-R4, partial results and explicit stop reasons (RP-085)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-085, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-085 Evidence C12-R4. Reason (narrowed): Because interrupted or bounded computations
return partial results whose quality must be reported, and unrecognised termination is a common failure in LLM agent
systems. Merge and verify scout candidates for C12-R4 (scout-sys C12-R4.json), update the argument note, keep >=3
counted links with >=1 direct. Writes only in the C12 lit files. Merged links stay unreviewed."

## Context and baseline

Claim C12 (revised): budget reservation, per-role shares, at-most-once dispatch and explicit stop reasons can make
spending and incompleteness of LLM calls predictable and visible. C12-R4 is the rationale for MidiGenesis reporting
an explicit stop reason and partial-result status for bounded runs.

Reason C12-R4 (status narrowed) has 4 counted full-text links, 2 direct (matrix and round-2 review, 2026-12-03):

| Work | Directness (review) | Counted | Locator |
|---|---|---|---|
| Using anytime algorithms (Zilberstein 1996, doi:10.1609/aimag.v17i3.1232) | indirect | yes | "Desired Properties", p. 2 |
| Time-dependent planning (Dean and Boddy 1988, aaai:AAAI88-009) | indirect | no (partial) | Abstract |
| Why Do Multi-Agent LLM Systems Fail? (Cemri et al., doi:10.52202/085713-4082) | indirect | yes | Sec 4, FC1 and FC3, Fig. 1 |
| AnytimeReasoner (Qi et al., doi:10.52202/085713-0793) | direct | yes | Sec 1; Sec 2; App. D.1 |
| AgentBench (Liu et al., arxiv:2308.03688) | direct | yes | Sec 2 finish reasons; Sec 4.3, Table 4 |

Contrary item recorded: Zilberstein (contract algorithms with a fixed budget as an alternative). Round-2 note verdict:
follows. Acceptance is already met by counted links; merging adds representativeness.

Open candidates (`lit/candidates/scout-sys/C12-R4.json`, all scout-labelled direct, revision 3, unreviewed):

- From Confident Closing to Silent Failure (arxiv:2606.09863, preprint): agents claimed completion against
  environment state in 44-52% (tau2-bench) and 75.8% (AppWorld) of failures; LLM judges detected it poorly.
- The Illusion of Success (doi:10.1007/978-3-032-37682-4_29; arXiv v1 under another title): 27-78% of reported
  tau-bench successes were corrupt.
- Truncated Reasoning Under a Budget (arxiv:2610.25768, preprint): forced answers at 1,500 tokens lost 2.6-10.2
  accuracy points at 16-35% of full cost.
- Budget Boundary Effects (arxiv:2609.38699, preprint; also proposed for C12-R1): budget curves must state the cap,
  realized cost, stopping rule and selector.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Which definition of "direct" applies? → A: Lead's standing decision for C10-C12: mechanism tested in LLM agents
  or applications. Review labels win. Every merged link gets `music_domain`.
- Q: What counts toward closure? → A: Counted links only (4, 2 direct); already meets the acceptance. Merged links
  are reported as awaiting re-review; the feature ends "implemented, awaiting re-review".
- Q: Do "false success" studies support this reason? → A: Yes, if verified: they show termination status is
  misreported (unrecognised termination), which is the second half of the reason; the limitation that they measure
  agent self-reports, not caller-side stop reasons, is recorded.
- Q: Published version versus arXiv v1 under a different title (Illusion of Success)? → A: One study; record both
  identifiers, prefer the published record for identity, and state which text was read (open-access arXiv) in
  `limitations`. If the published and arXiv numbers differ, use the read text and log the difference.
- Q: Budget Boundary Effects shared with C12-R1? → A: Verified once (shared verification row), merged into each reason
  whose why test it passes.
- Q: `no_direct_search`? → A: Not needed (2 counted direct links).
- Q: PDF cache? → A: `docs/pdf/`; `out/paper-cache` legacy fallback only.
- Q: Audit trace tables? → A: Inside this feature directory.
- Q: `checklists/evidence.md`, `.specify/feature.json`? → A: Checklist stays open for the reviewer; feature.json not
  written.
- Q (clarify pass): In what order do the C12 evidence features edit `lit/C12.json`? → A: Serially R1 → R2 → R3 → R4; RP-085 re-reads the file last and reuses RP-082's verification row for Budget Boundary Effects (arxiv:2609.38699).
- Q (clarify pass): Does Dean and Boddy (partial, uncounted) stay in the note? → A: It may be named only as background; the note's support rests on counted or merged links (Zilberstein, AnytimeReasoner, AgentBench, Cemri et al., plus merged items).
- Q (checklist review 2026-12-03): Do the verification checks in FR-002 apply to contrary candidates? → A: Yes. Every candidate, scout-contra items and contrary-only placements included, passes identity, cached-PDF sha256 and own-read locator before it is written to `links` or `contrary`.
- Q (checklist review 2026-12-03): Which item is the "strongest counterevidence" the note must answer or concede? → A: The `contrary` entry (or `counterevidence` field of a link) whose finding, if true, most directly denies the reason's because-clause rather than only narrowing its scope; ties go first to a counted or reviewed item, then to the larger measured effect on LLM calls. The implementer names the pick in `verification.md`.
- Q (checklist review 2026-12-03): May contrary items be cited for support? → A: No. "Follows only from counted or newly merged links" means supporting statements cite `links` entries only; `contrary` entries appear only in the concession or answer. A work present in both lists may be cited for its supporting finding.
- Q (checklist review 2026-12-03): Which version's text and numbers are recorded for a preprint/published pair? → A: The published DOI is the `work_key` and the preprint ID goes in `arxiv`; `finding`, `locator` and numbers come from the text actually read (the cached file), and `version`/`limitations` say which text that was. Differences from the published version are logged in `verification.md`.
- Q (checklist review 2026-12-03): How are the 4 sentences counted? → A: A sentence ends at ".", "?" or "!" followed by whitespace or the end of the note; abbreviations ("et al.", "Sec.", "Fig.", "e.g."), decimals and identifiers do not end a sentence, and semicolons do not split one.
- Q (checklist review 2026-12-03): What field records "implemented, awaiting re-review"? → A: Each merged item's `review_status: "awaiting re-review"` (data-model.md) plus the feature report; the lead's re-review replaces it with the review verdict (for example `reviewed: supports, counted (independent-review-round3-C12, ...)`).
- Q (checklist review 2026-12-03): Does the 4-sentence limit bind the note after later rounds? → A: It binds the note as this task wrote it (revision recorded in `verification.md`). Later independent review rounds (`lit/review-round3..6-C12.json`) and the RP-149 red-team response rewrite the note under their own decisions and the RP-129 word budget; that conflict with the umbrella 4-sentence rule is reported to the lead, not resolved here.
- Q (checklist review 2026-12-03): How far does the reuse of RP-082's Budget Boundary Effects verification go? → A: Identity and sha256 are reused from RP-082's row; the C12-R4 locator (abstract and Sec 1 recommendations) is read again for this reason's why test and recorded in this feature's `verification.md` (research.md D1).
- Q (checklist review 2026-12-03): Where is the false-success transfer limit recorded? → A: In each such item's `limitations` field: the study measures agent self-reports or benchmark grading, not a caller-side stop-reason field.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and merged (Priority: P1)

The integration lead needs the four C12-R4 candidates verified and merged so the stop-reason rationale rests on
current LLM-agent evidence about misreported termination and budget-cut quality.

**Why this priority**: Unreviewed candidates cannot be cited.

**Independent Test**: Each of the 4 candidates is in C12-R4 `links` or `contrary` with `revision: 3`,
`merged_from: "scout-sys"` and `music_domain`, or is absent with a logged drop reason.

**Acceptance Scenarios**:

1. **Given** a verified candidate, **When** merged, **Then** it keeps all scout fields and gains the three new fields.
2. **Given** a failed candidate, **When** screened, **Then** it is not merged and the reason is logged.
3. **Given** a duplicate, **When** merging, **Then** it is skipped.

### User Story 2 - Argument note follows only from counted or merged links (Priority: P1)

The lead needs the note to say how the links jointly entail reporting partial-result quality and stop reasons, and to
concede that stop reasons expose but do not diagnose incompleteness and that contract (fixed-budget) designs are an
alternative.

**Independent Test**: At most 4 sentences; support traces to C12-R4 links; strongest contrary named.

**Acceptance Scenarios**:

1. **Given** the merged links, **When** the note is rewritten, **Then** it passes the because and why tests.

### User Story 3 - Directness recorded honestly (Priority: P2)

**Independent Test**: Each merged link has `directness` and `music_domain`; changed scout labels kept in
`scout_directness`.

### Edge Cases

- A candidate's finding concerns benchmark evaluation (corrupt success) rather than run-time stop reporting: merged
  only with the transfer limit stated.
- Identity, cache or locator failure: drop and log.
- Another agent is editing `lit/C12.json`: wait for "proceed", re-read first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C12-R4 MUST keep at least 3 counted full-text links and at least 1 counted direct link (baseline 4 and 2).
- **FR-002**: Each candidate MUST be verified: identity via OpenAlex or Crossref, cached PDF in `docs/pdf` with matching
  sha256, locator read by the implementer.
- **FR-003**: Merged items MUST keep all scout fields (a scout `directness` changed under FR-007 moves to `scout_directness`) and add `"revision": 3`, `"merged_from": "scout-sys"`,
  `"music_domain"`.
- **FR-004**: Duplicates MUST be skipped; preprint and published versions count once.
- **FR-005**: Queries logged in `lit/search-log-C12.jsonl` tagged `RP-085`; decisions in `lit/screening-C12.csv`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, follow only from counted or merged links, and concede
  or answer the strongest counterevidence.
- **FR-007**: Directness MUST follow the review label, else the LLM-application definition; changed scout labels go
  to `scout_directness`.
- **FR-008**: Writes limited to the three C12 lit files and this feature directory; no git writes; no
  `.specify/feature.json`; quotes under 15 words; open access only.
- **FR-009**: Merged links MUST remain unreviewed; the feature ends "implemented, awaiting re-review".

### Key Entities

- **Reason C12-R4**, **Candidate**, **Screening record**, **Search-log record** (as in RP-082).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 candidates decided (merged or dropped with a logged reason).
- **SC-002**: C12-R4 keeps at least 3 counted full-text links and at least 1 counted direct link.
- **SC-003**: The note has at most 4 sentences and names at least 1 contrary work.
- **SC-004**: 0 merged items lack identity check, cache hash or own-read locator.
- **SC-005**: 100% of merged items carry `revision`, `merged_from`, `music_domain` and directness.

## Assumptions

- Umbrella definitions from `specs/rp-001-evidence-round2`, overridden by the lead's standing decisions.
- Phase B waits for "proceed"; `lit/C12.json` re-read first; one C12 feature edits it at a time.
- The lead commits, reruns integration and runs the independent re-review.
