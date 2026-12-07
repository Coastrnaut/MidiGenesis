# Feature Specification: Evidence C14-R4 (unknown metric values need explicit treatment)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-093)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-093 Evidence C14-R4. Reason C14-R4: 'Because unknown values need explicit treatment.'
Status supported. Priority P1; ledger baseline 2 verified, 0 direct; now 3 counted (Le Digabel and Wild 2023, Sterne et
al. 2009, Gelbart et al. 2014; all indirect). No contrary found. Scout candidates: scout-eval/C14-R4.json (Bussemaker et
al. 2024, Shadbahr et al. 2023, Emmanuel et al. 2021; all indirect). No direct music link: no_direct_search unless
found. Writes only lit/C14.json, search-log-C14.jsonl, screening-C14.csv; merged links end awaiting re-review."

## Context and baseline

Umbrella: `specs/rp-001-evidence-round2` (definitions reused unchanged). Baseline in `docs/lab/paper/evidence/literature/C14.json`
(after 560379dd): C14-R4 status `supported`, revised text "same". Counted links in `claim-evidence-matrix.csv`: Le
Digabel and Wild 2023 (Optimization and Engineering, hidden constraints taxonomy, indirect), Sterne et al. 2009 (BMJ,
complete-case analysis is biased unless data are missing completely at random, indirect), Gelbart et al. 2014 (arXiv
1403.5607, modelling failed evaluations as a constraint beat a large substituted value; the treatment arm also changes
the acquisition function, indirect). No contrary entry. Note: Forrester et al. 2006 identified but not read. The ledger
baseline (2 verified, 0 direct) predates Gelbart; the round-2 review counts 3, 0 direct. In the claim, R4 explains why a
Pareto filter must treat a missing metric value explicitly (a silently imputed or dropped value changes dominance);
no X1-X7 experiment tested missing values. Scout candidates (`lit/candidates/scout-eval/C14-R4.json`): Bussemaker et al.
2024 (AIAA AVIATION, arXiv 2504.08721: reject, replace or predict-viability strategies for failed evaluations changed
multi-objective regret; predicting viability was best), Shadbahr et al. 2023 (Communications Medicine 3:139: imputation
quality changed classifier performance and interpretation), Emmanuel et al. 2021 (Journal of Big Data 8:140: survey;
deletion biases analysis unless MCAR). All three cached PDFs are present in `docs/pdf/`.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked).

- Q: Is Emmanuel et al. (secondary survey) merged? → A: Only if its read locator yields a specific finding beyond
  Sterne et al. (for example, pairwise deletion producing inconsistent correlation matrices); otherwise it is dropped
  as redundant with a logged screening reason. A survey is never the only support for a sentence in the note.
- Q: What does "explicit treatment" mean for counting a link? → A: The work must show that the chosen handling of
  unknown values (reject, impute, model, delete) changes results or validity; a work that only defines missingness
  does not count. Bussemaker et al. and Shadbahr et al. meet this if their locators confirm it.
- Q: Is a contrary search required although no contrary exists? → A: Yes; at least 1 query aimed at "imputation does
  not change rankings or selection" is logged (tag RP-093), so "no contrary evidence found" rests on a logged search.
- Q: Where are PDFs cached and verified? → A: In the gitignored `docs/pdf/` (standing lead decision), sha256
  recomputed; `out/paper-cache` is only a legacy fallback.
- Q: Does any X experiment bear on R4? → A: No; X1-X7 did not test unknown metric values (`experiments.md`); the note
  says so and cites no repository experiment.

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

### User Story 1 - The reason gains a multi-objective failed-evaluation link (Priority: P1)

The integration lead needs C14-R4 to include evidence that the policy for unknown objective values changes which
trade-off solutions a multi-objective search keeps, the setting closest to Pareto selection of music candidates.

**Why this priority**: The counted links come from single-objective optimization and clinical statistics; Bussemaker et
al. is the first multi-objective case.

**Independent Test**: C14-R4 `links` include the verified candidates with revision 3, `merged_from: "scout-eval"` and
`music_domain: false`, or dropped rows with reasons in the screening file.

**Acceptance Scenarios**:

1. **Given** each candidate verifies (identity, sha256, locator read), **When** merged, **Then** all its fields are
   kept and it is marked unreviewed.
2. **Given** Emmanuel et al. is a secondary survey restating classical results, **When** screened, **Then** it is
   merged only if its read locator gives a finding beyond Sterne et al.; otherwise it is dropped as redundant and logged.

### User Story 2 - The missing direct evidence is closed honestly (Priority: P1)

**Independent Test**: C14-R4 has a direct link, or a one-line `no_direct_search` with at least 6 logged queries across
2 or more sources tagged RP-093.

**Acceptance Scenarios**:

1. **Given** no study tests missing metric values in symbolic music or LLM music candidate ranking, **When** closed,
   **Then** `no_direct_search` names the query families and sources.

### User Story 3 - The argument note follows from the links and names its limit (Priority: P2)

**Independent Test**: The note is 4 sentences or fewer, cites only counted or newly merged works, keeps Gelbart's
method-versus-baseline caveat, states that no work ranks music candidates and that no X experiment tested unknown values,
and records that no contrary evidence was found after a logged contrary search.

**Acceptance Scenarios**:

1. **Given** the final link set, **When** the note is rewritten, **Then** it passes the "because" and "why" tests.

### Edge Cases

- Bussemaker et al. read as the arXiv author version of the AIAA paper: recorded as one study with both IDs; the
  published version preferred for identity, the version read stated.
- Shadbahr et al. is a classification setting with no ranking: its entailment is limited to "how unknown values are
  filled changes downstream results".
- A contrary study (imputation is harmless for ranking) appears: recorded in `contrary` with its bearing and conceded.
- A cached PDF hash differs or is missing: re-download from the open-access source into `docs/pdf/`; else drop and log.
- Concurrent edits change the R4 baseline before Phase B: re-read `lit/C14.json` before merging.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C14-R4 MUST keep at least 3 verified full-text counted links (current 3); closure is reported on counted
  links only and merged links end awaiting re-review.
- **FR-002**: Directness MUST follow the umbrella definition; review labels win.
- **FR-003**: Each merged candidate MUST have its identity checked against OpenAlex or Crossref.
- **FR-004**: Each merged candidate MUST have a cached open-access PDF in `docs/pdf/` with recomputed sha256 and a
  locator read by the worker.
- **FR-005**: A merged candidate MUST keep all its fields and gain `"revision": 3`, `"merged_from": "scout-eval"` and
  `"music_domain": false`; no duplicates.
- **FR-006**: A failing or redundant candidate MUST be dropped and the reason logged in `lit/screening-C14.csv`.
- **FR-007**: If no direct link exists, `no_direct_search` MUST be a one-line string, with the full trail (at least 6
  queries across 2 or more sources) in `lit/search-log-C14.jsonl` tagged RP-093; the trail includes at least one
  contrary query, identified by the words "contrary search" in its `notes` field.
- **FR-008**: The `argument_note` MUST be 4 sentences or fewer, cite as support only counted or newly merged works and
  state its limits (no music ranking study; no X experiment on unknown values).
- **FR-009**: Every query and screening decision MUST be logged.
- **FR-010**: Writes MUST be limited to `lit/C14.json`, `lit/search-log-C14.jsonl`, `lit/screening-C14.csv` (plus new
  PDFs in the gitignored `docs/pdf/`); no git writes; `.specify/feature.json` is not written.
- **FR-011**: Quotes under 15 words; open access only; no paywall bypass.

### Key Entities

- **Reason C14-R4**: text, revised text, status, links, contrary, note, argument note, no_direct_search.
- **Link / contrary entry**: identity fields, access, locator, finding, entailment or bearing, directness,
  music_domain, cache sha256, source URL, revision, merged_from.
- **Screening row**: work_key, title, year, stage, decision, reason, claim_reason (columns of
  `lit/screening-C14.csv`); a dropped candidate has decision `exclude` and the failed check in `reason`.
- **Search-log line**: date, source, query, filters, returned, examined, notes (the notes start with the task tag).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C14-R4 keeps 3 or more counted links and gains up to 3 links awaiting re-review, including at least 1
  multi-objective one if Bussemaker et al. verifies.
- **SC-002**: Either 1 or more direct links, or a no-direct closure with at least 6 queries across 2 or more sources.
- **SC-003**: 3 of 3 scout candidates are merged with revision 3, merged_from and music_domain, or logged as dropped.
- **SC-004**: The argument note is 4 sentences or fewer and states its limits.
- **SC-005**: 0 merged items lack a verified sha256, an identity check or a read locator.

## Assumptions

- Definitions from `specs/rp-001-evidence-round2` apply.
- Cached PDFs live in `docs/pdf/` (gitignored); `out/paper-cache` is only a legacy fallback.
- The independent re-review and `tools/integrate.py` rerun are done by the lead.
- Phase B waits for the lead's "proceed" because another agent is editing `lit/C14.json`.
