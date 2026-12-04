# Feature Specification: Evidence C12-R2, per-consumer shares insulate consumers (RP-083)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-083, kind evidence, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-083 Evidence C12-R2. Reason (narrowed): Because per-consumer resource shares insulate
consumers from one another's overuse. Merge and verify the scout candidates for C12-R2 (scout-sys C12-R2.json), update
the argument note, raise counted links from 2 toward >=3 verified full-text links with >=1 direct link
(LLM-application definition). Writes only in lit/C12.json, lit/search-log-C12.jsonl, lit/screening-C12.csv. Merged
links stay unreviewed until the lead's re-review."

## Context and baseline

Claim C12 (revised): budget reservation, per-role shares, at-most-once dispatch and explicit stop reasons can make
spending and incompleteness of LLM calls predictable and visible; not a measured predictability gain for LLM music
tools. In MidiGenesis, C12-R2 is the rationale for per-role budget shares.

Reason C12-R2 (status narrowed) has 2 counted full-text links, 0 counted direct (matrix and round-2 review,
2026-12-03), below the acceptance of 3:

| Work | Directness (review) | Counted | Locator |
|---|---|---|---|
| Fairness in Serving LLMs (Sheng et al., arxiv:2401.00588) | indirect | yes | Sec 1; Sec 3; Sec 5.2, Fig. 9 |
| Lottery scheduling (Waldspurger and Weihl, openalex:W2111087562) | indirect | yes | Sec 3; Sec 5.5, Fig. 9 |
| FairServe (arxiv:2411.15997, preprint) | direct | no (finding to be reworded: simulator replaying traces, flooding premise motivational) | Sec 1; Sec 3.4, Takeaway 4; Sec 5.1, Fig. 8 |

Contrary items recorded: Sheng et al. Sec 2.2 and FairServe (fixed per-user RPM limits throttle benign users and waste
tokens mid-interaction). The review-fix pass (commit f274dff4) rewrote the note (argument_note_revision 3) with the
"simulator replaying production traces" wording.

Open candidates (`lit/candidates/scout-sys/C12-R2.json`, all scout-labelled direct, revision 3, unreviewed):

- Token Latency Fairness (arxiv:2609.18112, preprint): one heavy client raised another's time-to-first-token over 60x;
  throughput-fair schedulers still 28-32x; per-token deadlines bounded well-behaved clients.
- Towards Fair Resource Sharing in Agentic LLM Serving (arxiv:2611.23558, preprint): slowdown-aware admission cut p99
  normalized slowdown by a geometric mean of 44.4%.
- Token Management in Multi-Tenant AI Inference Platforms (arxiv:2603.00356, preprint): per-tenant entitlements kept
  guaranteed workloads under 1.2 s p99 TTFT in overload versus over 19 s without admission control; request-count
  limits ignore cost differences.

No scout-contra candidate targets C12-R2.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Which definition of "direct" applies? → A: Lead's standing decision for C10-C12: the mechanism tested in LLM
  agents or applications (multi-tenant LLM serving qualifies). Review labels win over scout labels. Every merged link
  gets `"music_domain": false|true`.
- Q: What counts toward closure? → A: Only reviewed (counted) links. Merging candidates cannot by itself raise the
  counted total from 2 to 3; the feature ends "implemented, awaiting re-review" and reports counted 2 / merged N.
- Q: Is `no_direct_search` needed? → A: Only if no counted or verified merged link meets the direct definition. A
  verified merged direct link removes the need, but the report states that the direct requirement is met only once
  the re-review counts it. If added, it is a one-line string, with the trail in `lit/search-log-C12.jsonl` tagged
  `RP-083`.
- Q: Does a scout's own wording of a "production" or "isolation" claim pass unchanged? → A: No. The round-2 lesson
  from FairServe applies: findings must state the setting (simulator, trace replay, testbed) and separate measured
  results from motivation; corrections are logged.
- Q: PDF cache? → A: `docs/pdf/` (gitignored); `out/paper-cache` only as legacy fallback. sha256 recomputed.
- Q: Audit trace tables? → A: Inside this feature directory, not scratch.
- Q: `checklists/evidence.md`? → A: Stays open for the independent reviewer.
- Q: `.specify/feature.json`? → A: Not written (engineering owns it).
- Q (clarify pass): Does a latency-isolation result support "per-consumer shares insulate consumers"? → A: Yes when the mechanism is a per-consumer allocation (entitlements, per-client deadlines, slowdown-aware admission) and the measured outcome is one consumer's service under another's overload; the limitation that latency, not spend, was measured is recorded in `limitations`.
- Q (clarify pass): In what order do the C12 evidence features edit `lit/C12.json`? → A: Serially R1 → R2 → R3 → R4; RP-083 re-reads the file after RP-082's edit.
- Q (checklist review 2026-12-03): Do the verification checks in FR-002 apply to contrary candidates? → A: Yes. Every candidate, scout-contra items and contrary-only placements included, passes identity, cached-PDF sha256 and own-read locator before it is written to `links` or `contrary`.
- Q (checklist review 2026-12-03): Which item is the "strongest counterevidence" the note must answer or concede? → A: The `contrary` entry (or `counterevidence` field of a link) whose finding, if true, most directly denies the reason's because-clause rather than only narrowing its scope; ties go first to a counted or reviewed item, then to the larger measured effect on LLM calls. The implementer names the pick in `verification.md`.
- Q (checklist review 2026-12-03): May contrary items be cited for support? → A: No. "Follows only from counted or newly merged links" means supporting statements cite `links` entries only; `contrary` entries appear only in the concession or answer. A work present in both lists may be cited for its supporting finding.
- Q (checklist review 2026-12-03): Which version's text and numbers are recorded for a preprint/published pair? → A: The published DOI is the `work_key` and the preprint ID goes in `arxiv`; `finding`, `locator` and numbers come from the text actually read (the cached file), and `version`/`limitations` say which text that was. Differences from the published version are logged in `verification.md`.
- Q (checklist review 2026-12-03): How are the 4 sentences counted? → A: A sentence ends at ".", "?" or "!" followed by whitespace or the end of the note; abbreviations ("et al.", "Sec.", "Fig.", "e.g."), decimals and identifiers do not end a sentence, and semicolons do not split one.
- Q (checklist review 2026-12-03): What field records "implemented, awaiting re-review"? → A: Each merged item's `review_status: "awaiting re-review"` (data-model.md) plus the feature report; the lead's re-review replaces it with the review verdict (for example `reviewed: supports, counted (independent-review-round3-C12, ...)`).
- Q (checklist review 2026-12-03): Does the 4-sentence limit bind the note after later rounds? → A: It binds the note as this task wrote it (revision recorded in `verification.md`). Later independent review rounds (`lit/review-round3..6-C12.json`) and the RP-149 red-team response rewrite the note under their own decisions and the RP-129 word budget; that conflict with the umbrella 4-sentence rule is reported to the lead, not resolved here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scout candidates verified and merged (Priority: P1)

The integration lead needs the three C12-R2 candidates checked and merged so the reason can reach 3 links, with LLM
serving evidence for insulation, after re-review.

**Why this priority**: C12-R2 is the only C12 reason below the 3-link acceptance.

**Independent Test**: Each of the 3 candidates is in C12-R2 `links` or `contrary` with `revision: 3`,
`merged_from: "scout-sys"` and `music_domain`, or is absent with a logged drop reason.

**Acceptance Scenarios**:

1. **Given** a candidate whose identity, cached PDF hash and locator check out, **When** merged, **Then** it keeps all
   scout fields and gains `revision`, `merged_from` and `music_domain`.
2. **Given** a candidate that fails any check, **When** screened, **Then** it is not merged and the reason is logged.
3. **Given** a candidate already under C12-R2, **When** merging, **Then** it is skipped.

### User Story 2 - Argument note follows only from counted or merged links (Priority: P1)

The lead needs the C12-R2 note to show how the links jointly entail insulation by per-consumer shares and to concede
that fixed per-user caps can throttle benign users (FairServe) and that count-based limits ignore cost differences.

**Independent Test**: At most 4 sentences; support traces to C12-R2 links; strongest contrary named and conceded or
answered.

**Acceptance Scenarios**:

1. **Given** the merged links, **When** the note is rewritten, **Then** it passes the because and why tests.

### User Story 3 - Directness and closure stated honestly (Priority: P2)

The lead needs to see counted versus merged counts and whether a direct link exists, so the ledger is not overstated.

**Independent Test**: The feature report lists counted links (2) and merged links separately, and the reason carries
either a verified direct link or a `no_direct_search` string.

### Edge Cases

- A preprint's measured result is only in the abstract or motivation: the finding is reworded or the item dropped.
- A candidate measures latency fairness rather than spend shares: merged only if the why test holds for insulation;
  the limitation (latency, not budget) is stated.
- Identity, cache or locator failure: drop and log.
- Another agent is editing `lit/C12.json`: wait for "proceed", re-read first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C12-R2 MUST end with at least 3 verified full-text links counting merged ones (target 3), and the report
  MUST state that only 2 are counted until re-review.
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref, cached PDF in
  `docs/pdf` with matching sha256, locator read by the implementer.
- **FR-003**: Merged items MUST keep all scout fields (a scout `directness` changed under FR-007 moves to `scout_directness`) and add `"revision": 3`, `"merged_from": "scout-sys"`,
  `"music_domain"`.
- **FR-004**: Duplicates under C12-R2 MUST be skipped; preprint and published versions count once.
- **FR-005**: Queries MUST be logged in `lit/search-log-C12.jsonl` tagged `RP-083`; decisions in
  `lit/screening-C12.csv`.
- **FR-006**: The `argument_note` MUST have at most 4 sentences, follow only from counted or merged links and concede
  or answer the strongest counterevidence.
- **FR-007**: Directness MUST follow the review label, else the LLM-application definition; changed scout labels go
  to `scout_directness`.
- **FR-008**: If no counted or verified merged link is direct, the reason MUST carry a one-line `no_direct_search`
  with at least 6 logged queries across 2 or more sources.
- **FR-009**: Writes MUST be limited to the three C12 lit files and this feature directory; no git writes; no
  `.specify/feature.json`; quotes under 15 words; open access only.
- **FR-010**: Merged links MUST remain unreviewed; the feature ends "implemented, awaiting re-review".
- **FR-011**: Each merged finding MUST name its study setting (real system, simulator, trace replay or testbed) and
  report measured results only, not motivation; corrections are logged in the audit trace.

### Key Entities

- **Reason C12-R2**, **Candidate**, **Screening record**, **Search-log record** (as in RP-082).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 candidates are decided (merged or dropped with a logged reason).
- **SC-002**: C12-R2 has at least 3 verified full-text links (counted plus merged), reported as 2 counted + N merged.
- **SC-003**: The note has at most 4 sentences and names at least 1 contrary work.
- **SC-004**: 0 merged items lack identity check, cache hash or own-read locator.
- **SC-005**: Either a verified direct link or a `no_direct_search` with at least 6 queries over 2 or more sources.

## Assumptions

- Umbrella definitions from `specs/rp-001-evidence-round2`, overridden by the lead's standing decisions.
- Phase B waits for "proceed"; `lit/C12.json` re-read first (RP-082, RP-084, RP-085 edit the same file, one at a
  time).
- The lead commits, reruns integration and runs the independent re-review.
