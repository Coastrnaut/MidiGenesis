# Feature Specification: Evidence round 2 (research work package RP-WP1)

**Feature Branch**: `research/paper` (no MG ID; research ledger tasks RP-038..RP-117)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research work package RP-WP1 "Evidence round 2" for the MidiGenesis computational-systems paper
(`docs/lab/paper`). One ledger task per reason C01-R1..C20-R4 (51 P1: fewer than 3 verified or 0 direct links; 29 P2).

## Context and baseline

The assertion outline (owner definition) is 20 claims x 4 reasons x 2-3 verified sources per reason. A reason answers
"why do you say that?" and joins the claim with "because". Evidence must be representative and name its source and
method. Argumentation answers counterarguments.

Baseline (validation-report.md, 2026-12-03): 80 reasons; 201 counted links (target 240) from 151 works; 126 indirect;
29 reasons with no direct link per argument-map.md (35 per ledger baselines; to be reconciled); 37 reasons with
only 2 links (36 per ledger baselines); C04-R4 blocked with 0 links.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: What makes a link "direct"? → A: The study tests the reason's mechanism on symbolic music or on LLM-driven music
  generation; analogues from other domains (databases, code agents, privacy) are indirect.
- Q: When may a reason close without a direct link? → A: After at least 6 logged queries across 2 or more sources
  (synonyms, older and 2023-2026 work, one chaining step) found none.
- Q: Where does the argument note live? → A: As an `argument_note` field on the reason in the worker's per-claim file,
  rendered into the assertion outline by the integration step.
- Q: Are already counted links re-reviewed? → A: Only new links and any link a reviewer flags; existing counted links
  keep their verdicts unless flagged.
- Q: Is 3 a cap? → A: No; 3 is the target per reason and the owner's "2-3" is the floor range. A fourth link is
  allowed only if it adds a direct study or a different method.
- Q (2026-12-03, owner-delegated lead decision): Does the 4-sentence `argument_note` limit bind every later edit of a
  note? → A: No. The limit (User Story 2, FR-006) applies to the note as first written in each evidence round. Later
  review rounds and red-team merges are governed by their own review files (`lit/review-*.json`,
  `lit/redteam-*.json` responses) and may lengthen a note; the review file records each such change. A note longer
  than 4 sentences after a review round or red-team merge is therefore not a violation of this spec.

### Checklist review 2026-12-03

Second-reviewer evaluation of `checklists/evidence.md` (T047) by a research agent who did not write this spec. These
answers fill the gaps the checklist found; where they differ from text above, they supersede it.

- Q: What separates a narrowed reason from a replaced one (CHK008)? → A: Narrowed keeps the reason's mechanism and
  premise and reduces its scope or strength (fewer settings, domains or effects; "can" for "does"); replaced states a
  different premise or mechanism. Both keep the original text in `text` and the new one in `revised_text`, with the
  change and its cause in `note`.
- Q: What happens when a re-review lowers a reason below 2 counted links (CHK014)? → A: The reason reopens: its task
  seeks new links under FR-001..FR-008 or narrows, replaces or blocks the reason. It never closes as supported with
  fewer than 2 counted links, and validation-report.md shows it under "Reasons with >=2 verified links" as missing.
- Q: How are duplicates across different reasons handled (CHK015)? → A: One work may support several reasons and
  counts once in each (validation-report.md lists such reused works); within one reason a preprint and its published
  version count once; totals of unique works count each work once.
- Q: Where do workers run and what is the hand-over point (CHK021)? → A: Since 2026-12-03 (owner) all research work
  runs in the research worktree `.claude/worktrees/research-paper`, not the shared checkout (this supersedes the first
  Assumption). Workers hand over by writing only their per-claim files plus a report of at most 200 words; the lead
  reviews, merges, reruns tools/integrate.py and commits.
- Q: What are the external access rules (CHK022)? → A: OpenAlex only with the bearer key header and at most 60
  searches per worker; after a 429 no keyless or anonymous OpenAlex call: use Crossref, DataCite, the arXiv API or
  Europe PMC and log the 429. Semantic Scholar is blocked; arXiv calls are at least 3 s apart (lit/WORKER-BRIEF.md
  "Round 2 addendum").

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Thin and indirect reasons are strengthened (Priority: P1)

The paper's author (integration lead) needs every P1 reason (fewer than 3 verified links, or no direct link) raised to
3 verified full-text links with at least 1 direct link where one exists, so that a reviewer asking "why do you say
that?" gets representative, checkable evidence.

**Why this priority**: These 51 reasons are where a hostile reviewer would attack first (see adversarial-review.md).

**Independent Test**: Rerun the integration and read validation-report.md: each P1 reason shows 3 counted links, or a
recorded search trail showing why no further or no direct link exists.

**Acceptance Scenarios**:

1. **Given** a reason with 2 verified links and 0 direct, **When** its task is done, **Then** it has 3 counted links,
   at least 1 marked direct, or a search log that shows no direct study exists.
2. **Given** a candidate link read only as an abstract, **When** integrated, **Then** it is not counted.
3. **Given** C04-R4 (blocked), **When** searches still find no study, **Then** it stays blocked or is narrowed or
   replaced with the original kept, never padded.

### User Story 2 - Every reason carries an argument note (Priority: P1)

The author needs, for every reason, a short argument note: how the links jointly entail the reason (the "because"
step) and the strongest counterevidence, answered or conceded.

**Why this priority**: The owner's definition requires argumentation, not a list of citations; WP2 (argument nodes)
builds on these notes.

**Independent Test**: For each of the 80 reasons the integrated outline shows a non-empty argument note that names at
least one counterevidence item or states that none was found after search.

**Acceptance Scenarios**:

1. **Given** a reason with 3 links, **When** its task is done, **Then** its note explains the joint entailment in at most
   4 sentences and cites the counterevidence.

### User Story 3 - P2 reasons reach the same standard (Priority: P2)

The 29 P2 reasons already have 3 links and a direct link; they get the argument note, a counterevidence check and,
where the re-review finds a weak link, a replacement.

**Independent Test**: Same integration check as Story 1 and Story 2, restricted to P2 reasons.

### Edge Cases

- A new link duplicates a study already counted under the same reason (preprint and published): counted once.
- An open-access copy cannot be obtained lawfully: the link stays uncounted; no paywall bypass.
- The independent re-review rejects a previously counted link: the count may fall; the task records it.
- A reason cannot be supported honestly: it is narrowed or replaced (original text kept) or marked blocked.
- A source contradicts the reason: recorded as contrary and answered in the note, not dropped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each reason MUST end with at least 3 verified full-text links, or a recorded search trail that explains a
  lower count.
- **FR-002**: Each reason MUST have at least 1 direct link (tests the mechanism on symbolic music or LLM music
  generation) where one exists; otherwise at least 6 logged queries across 2 or more sources MUST show none.
- **FR-003**: Each new link MUST have its identity checked against a registry (Crossref, DataCite or arXiv), with
  title, authors, year and venue as resolved.
- **FR-004**: Each new link MUST be read in lawful open-access full text, cached locally (outside version control)
  with its sha256 and source URL.
- **FR-005**: Each new link MUST record a locator, an own paraphrase (at most 2 sentences, quotes under 15 words),
  directness, study context and method, transfer limits and counterevidence.
- **FR-006**: Each reason MUST carry an `argument_note` (in the per-claim file, rendered by integration): joint
  entailment and the strongest counterevidence answered or conceded.
- **FR-007**: Every query and screening decision MUST be logged in the per-claim search log and screening file.
- **FR-008**: A new or flagged link MUST count only after an independent re-review records identity ok, locator checked, finding
  accurate and verdict "supports".
- **FR-009**: The master artifacts (assertion outline, matrix, register, bibliography, counterarguments, validation
  report) MUST be regenerated by the integration step, never hand-edited.
- **FR-010**: Workers MUST write only their own per-claim files; only the integration lead edits master artifacts.
- **FR-011**: No product code, specs of engineering features, provider spend, personal data or paywall bypass.
- **FR-012**: Repository experiments MUST NOT count as literature.
- **FR-014**: Evidence per reason MUST be representative: the search log shows that contrary and null results were
  sought, and the argument note reports them rather than only positive findings.
- **FR-013**: Each ledger task RP-038..RP-117 MUST be closed with its evidence paths and the final counts.

### Key Entities

- **Reason**: C##-R#, text, revised text, status (supported, narrowed, replaced, blocked), links, contrary items,
  argument note.
- **Link**: work key, identity fields, access, locator, finding, entailment, method/context, limitations, directness,
  counterevidence, cache hash.
- **Review verdict**: reviewer, identity ok, locator checked, finding accurate, verdict.
- **Ledger task**: RP ID, reason, priority, baseline counts, acceptance, status, evidence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At least 75 of 80 reasons have 3 or more counted links (baseline 43); counted links rise from 201 to at
  least 240.
- **SC-002**: Reasons with no direct link (reconciled baseline 29-35) fall to at most 15, each remaining one with a logged search trail.
- **SC-003**: 80 of 80 reasons carry an argument note naming counterevidence or "none found after search".
- **SC-004**: 0 counted links lack an independent review, a locator or a cache hash.
- **SC-005**: 80 of 80 ledger tasks RP-038..RP-117 closed as done or blocked with a stated reason.

## Assumptions

- Literature workers run in the shared checkout's `docs/lab/paper/evidence/literature/` under `lit/WORKER-BRIEF.md`; this package
  specifies and tracks the work, it does not re-run the searches.
- Access limits in the worker brief apply (OpenAlex bearer key, Semantic Scholar blocked, arXiv rate limit).
- Targets in SC-001/SC-002 are aims; honest shortfalls are reported, never padded.
- The argument-note field is added to the per-reason schema and rendered by the integration step.
- 3 links per reason is the target, not a cap; a fourth needs a direct study or a different method.
