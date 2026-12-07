# Feature Specification: Evidence C14-R2 (nondominated selection keeps a trade-off set; a weighted sum does not)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-091)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-091 Evidence C14-R2. Reason C14-R2: 'Because nondominated selection returns a set of
tradeoff alternatives, whereas a weighted-sum score returns one point per weighting and cannot reach non-convex parts
of the Pareto front (other scalarizations can).' Priority P2; baseline 3 verified, 1 direct. Scout candidates:
scout-eval/C14-X7-context.json (Chen and Li 2023, Emmerich and Deutz 2018; lead decision: they fit C14-R2) and
scout-contra/C14.json (Xin et al. 2022, Golovin and Zhang 2020; contrary, target C14-R2). Argument note must state X7
honestly. Writes only lit/C14.json, search-log-C14.jsonl, screening-C14.csv; merged links end awaiting re-review;
closure counts only counted links."

## Context and baseline

Umbrella: `specs/rp-001-evidence-round2` (definitions reused unchanged). Baseline in `docs/lab/paper/evidence/literature/C14.json`
(after 560379dd): C14-R2 status `narrowed`. Counted links in `claim-evidence-matrix.csv`: Akhter et al. 2024 (arXiv
2405.01480, weighted sum cannot reach non-convex Pareto points; labelled direct in the matrix), Freitas and Guimaraes
2011 (multiobjective harmonizer returns a set of trade-off harmonies, indirect), Kapoor et al. 2025 (AI Agents That
Matter, single-metric ranking hides cheaper agents; supports only the first conjunct, indirect). Contrary entries:
Akhter Sec 2.4 (Chebyshev, epsilon-constraint and reference-point scalarizations reach non-convex points) and
Allmendinger et al. 2022 (with many objectives nearly every candidate is nondominated). The paper's own X7
(`docs/lab/paper/experiments.md`): a median 8 of 10 candidates per brief were nondominated, and 0.68 of nondominated
candidates fell outside the composite's top three against 0.70 for a random ranking (permutation P = 0.15); the composite kept one fixed genre weight profile, never varied; X7 does not
show that the scalar discards trade-offs or that Pareto search finds better music. Scout candidates: Chen and Li 2023
(TOSEM 32(1), arXiv 2202.03728: Pareto search beat its best weighted counterpart in up to 77% of 604 comparisons given
enough budget; weighted search was more efficient early and normalization-sensitive), Emmerich and Deutz 2018 (Natural
Computing 17(3): linear scalarization cannot reach non-convex points; Chebyshev can), Xin et al. 2022 (NeurIPS, arXiv
2209.11379: swept weighted-sum scalarization matched or beat specialized multi-task optimizers; contrary), Golovin and
Zhang 2020 (ICML, PMLR 119, arXiv 2006.04655: random hypervolume scalarizations provably recover the whole front;
contrary). All four cached PDFs are present in `docs/pdf/`.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Do the X7-context candidates belong to C14-R2 or to the X7 results discussion? → A: C14-R2 `links` (lead
  decision); Chen and Li supports the first conjunct empirically (Pareto search kept trade-offs a weighted search lost)
  and Emmerich and Deutz corroborates Akhter's non-convexity result; each entailment says how it bears on the X7 null
  without claiming to overturn it.
- Q: Akhter et al. is not a music study; does it stay "direct"? → A: Yes for counting, because the round-2 review
  (1 direct for R2) and the matrix label win over the strict definition; the report flags the mismatch for the lead's
  re-review and no new link is labelled direct unless it tests symbolic music or LLM music generation.
- Q: How are the two scout-contra entries answered? → A: Merged to `contrary` with `bearing`; the note answers them by
  scope (the reason compares one fixed weighting; a sweep or a randomized family of scalarizations is many scores) and
  concedes that a weight sweep or Chebyshev scalarization can recover trade-offs, which is already in the revised
  reason ("other scalarizations can").
- Q: Where are PDFs cached and verified? → A: In the gitignored `docs/pdf/` (standing lead decision), sha256
  recomputed; `out/paper-cache` is only a legacy fallback.
- Q: Must R2 gain new searches? → A: No new supporting search is required (3 counted, 1 direct); only the 4 scout
  candidates are verified, and any query run during verification is logged with tag RP-091.

- Q: How are this task's counts, directness labels and note limit read after later review rounds? (checklist
  review 2026-12-03) → A: They are this task's snapshot. Later rounds changed them: `lit/review-round3-C14.json`
  adopted the C14 directness rule (direct when the reason's own mechanism is tested in music generation or on outputs
  or configurations of an LLM or other learned generative model; recorded in `gaps` as adopted post hoc, with the
  music-only count beside it), which relabelled Jaques et al. (R1), Freitas and Guimaraes (R2), Kapoor et al. (R2) and
  QDAIF (R3) direct and Akhter et al. (R2) indirect; RP-151 red-team merges (`merged_from: "redteam-RP-151"`) and
  review rounds 4-6 added links and rewrote the argument notes past 4 sentences under the RP-131 word budget. Review
  files are read last-wins per reason and work_key and govern the paper's state as `tools/integrate.py` builds it;
  this task's FR/SC are judged on its own merge. A merged link counts as unreviewed while no review-round file holds a
  verdict for its reason and work_key; `revision: 3` plus `merged_from` mark it as merged by this task. For the
  4-sentence limit a sentence is text ending in '.', '?' or '!' followed by a space or the end of the note;
  abbreviations (et al., e.g.) and decimals do not end a sentence.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The set-versus-point reason gains independent support (Priority: P2)

The integration lead needs C14-R2 to rest on verified full-text evidence that a fixed weighted sum misses trade-offs a
nondominated set keeps, with an empirical comparison (Chen and Li) beside the formal result (Akhter, Emmerich), so a
reviewer asking "why believe a single weighted score loses alternatives?" is answered by checkable studies.

**Why this priority**: R2 already meets its target (3 counted, 1 direct by the matrix label); new support adds
robustness and an empirical Pareto-versus-weighted comparison but does not unblock the reason.

**Independent Test**: `lit/C14.json` C14-R2 links include the verified Chen and Li and Emmerich and Deutz entries with
revision 3, `merged_from: "scout-eval"` and `music_domain: false`, or the screening file records why they were dropped.

**Acceptance Scenarios**:

1. **Given** each supporting candidate verifies (identity, sha256, locator read), **When** merged, **Then** all its
   fields are kept and it is marked unreviewed.
2. **Given** Emmerich and Deutz repeats Akhter's non-convexity result, **When** merged, **Then** its entailment says
   it corroborates the same mechanism rather than adding an independent finding.

### User Story 2 - Scalarization counterevidence is merged and answered (Priority: P1)

The lead needs the two scout-contra findings (swept weighted sums reach the same trade-offs; random hypervolume
scalarizations recover the whole front) recorded as contrary evidence for C14-R2 and answered in the argument note:
the reason concerns one fixed weighting, while a sweep or a randomized family of scalarizations is many scores.

**Why this priority**: The owner's outline rules require counterarguments to be answered; these are the strongest
literature objections to "Pareto beats a single score".

**Independent Test**: C14-R2 `contrary` contains the Xin et al. and Golovin and Zhang entries with revision 3 and
`merged_from: "scout-contra"`, or dropped rows in the screening file; the note answers or concedes them.

**Acceptance Scenarios**:

1. **Given** the contrary candidates verify, **When** merged, **Then** each has a `bearing` and the note narrows the
   comparison to a fixed single weighting.

### User Story 3 - X7 is stated honestly (Priority: P1)

The lead needs the note to say that in X7 nearly every candidate was nondominated and the composite kept nondominated
candidates in its top three at the random-ranking rate, so the paper does not claim that Pareto retention helped.

**Independent Test**: The note is 4 sentences or fewer, cites X7 only as the paper's own counterevidence (never as a
link) with the numbers 8 of 10 and 0.68 vs 0.70.

**Acceptance Scenarios**:

1. **Given** the final link set, **When** the note is rewritten, **Then** it passes the "because" and "why" tests,
   keeps Kapoor's first-conjunct-only caveat, and concedes X7 and the scalarization objections.

### Edge Cases

- Chen and Li is a search (generation) setting while X7 ranks a fixed pool: the limitation is stated; the link supports
  the reason (weighted search loses trade-offs) and only explains, not overturns, the X7 null.
- The arXiv and published versions of a candidate are the same study: recorded once with both IDs; published preferred,
  the version read stated.
- Golovin and Zhang has a URL work key (no DOI): identity is checked via OpenAlex or the PMLR page and arXiv 2006.04655.
- Xin et al.'s result concerns training-time loss weighting, not selection over a finite candidate set: its bearing is
  limited to "a weight sweep can stand in for Pareto selection in the convex case".
- A cached PDF hash differs or is missing: re-download from the open-access source into `docs/pdf/`; else drop and log.
- Concurrent edits change the R2 baseline before Phase B: re-read `lit/C14.json` and re-derive it before merging.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C14-R2 MUST keep at least 3 verified full-text counted links (current 3); closure is reported on counted
  links only and merged links end awaiting re-review.
- **FR-002**: Directness MUST follow the umbrella definition (mechanism tested on symbolic music or LLM music
  generation); round-2 review labels win over worker fields; the direct count is reported as found, not raised.
- **FR-003**: Each merged candidate MUST have its identity checked against OpenAlex or Crossref.
- **FR-004**: Each merged candidate MUST have a cached open-access PDF in `docs/pdf/` with recomputed sha256, and its
  locator MUST be read by the worker.
- **FR-005**: A merged candidate MUST keep all its fields and gain `"revision": 3`, `"merged_from": "scout-<name>"`
  and `"music_domain"`; supporting candidates go to `links`, contrary candidates to `contrary`; no duplicates.
- **FR-006**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C14.csv`.
- **FR-007**: The `argument_note` MUST be 4 sentences or fewer, cite as support only counted or newly merged works,
  answer or concede the scalarization objections and state X7 (8 of 10 nondominated; 0.68 vs 0.70) as the paper's own
  counterevidence, never as a link.
- **FR-008**: Every query MUST be logged in `lit/search-log-C14.jsonl` (tagged RP-091) and every screening decision in
  `lit/screening-C14.csv`.
- **FR-009**: Writes MUST be limited to `lit/C14.json`, `lit/search-log-C14.jsonl`, `lit/screening-C14.csv` (plus new
  PDFs in the gitignored `docs/pdf/`); no git writes; `.specify/feature.json` is not written.
- **FR-010**: Quotes MUST be under 15 words; only open-access sources; no paywall bypass.

### Key Entities

- **Reason C14-R2**: text, revised text, status, links, contrary, note, argument note.
- **Link / contrary entry**: work key, identity fields, access, locator, finding, entailment or bearing, directness,
  music_domain, cache sha256, source URL, revision, merged_from.
- **Screening row**: work_key, title, year, stage, decision, reason, claim_reason (columns of
  `lit/screening-C14.csv`); a dropped candidate has decision `exclude` and the failed check in `reason`.
- **Search-log line**: date, source, query, filters, returned, examined, notes (the notes start with the task tag).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C14-R2 keeps 3 or more counted links and gains up to 2 supporting links awaiting re-review.
- **SC-002**: 4 of 4 scout candidates (2 supporting, 2 contrary) are merged with revision 3, merged_from and
  music_domain, or logged as dropped with a reason.
- **SC-003**: The argument note is 4 sentences or fewer, answers the scalarization objections and states X7's numbers.
- **SC-004**: 0 merged items lack a verified sha256, an identity check or a read locator.

## Assumptions

- Definitions from `specs/rp-001-evidence-round2` apply.
- Cached PDFs live in `docs/pdf/` (gitignored); `out/paper-cache` is only a legacy fallback.
- The X7-context candidates are assigned to C14-R2 by lead decision (their scout note offered R2 or the X7 discussion).
- The independent re-review and `tools/integrate.py` rerun are done by the lead.
- Phase B waits for the lead's "proceed" because another agent is editing `lit/C14.json`.
