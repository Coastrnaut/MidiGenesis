# Feature Specification: Evidence C02-R4 (external validation of LLM-written plans)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-045, P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-045 Evidence C02-R4. C02-R4: 'Because LLM-written plans frequently contain errors that
the LLM does not catch itself, while an external validator detects them and its feedback improves the plans.' Baseline 3
counted (Valmeekam 2023, Huang 2024, Kamoi 2024; 0 direct; Dai 2026 twelve-tone harness partial, direct). Merge scout-llm
candidates (self-critiquing arXiv 2310.08118; LLM-Modulo travel planning arXiv 2405.20625; Guan et al. NeurIPS 2023 PDDL
world models doi:10.52202/075280-3459) after own verification; all non-music so record no_direct_search (>=6 queries,
>=2 sources) unless a direct music study survives. Argument note <=4 sentences; concede Self-Refine and verifiable-task
self-correction and same-group dependence. Writes only lit/C02.json, search log, screening. Ends implemented, awaiting
re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2`. Claim C02: "Hierarchical musical plans can improve explicit
long-form structural control." C02-R4 status: replaced. The original reason was "Because plan lint detects omissions".

Counted links (all indirect, non-music):

- Valmeekam et al. 2023, planning abilities of LLMs (arXiv 2305.15771).
- Huang et al. 2024, LLMs cannot self-correct reasoning yet (arXiv 2310.01798).
- Kamoi et al. 2024, TACL survey on self-correction (doi:10.1162/tacl_a_00713).

Partial, not counted: Dai et al. 2026, a twelve-tone generate-verify-repair harness (arXiv 2607.11334). It is direct,
but the mechanism is not isolated (638 calls vs 5), and in its no-repair ablation the independent check did not drop.

Contrary:

- Self-Refine (arXiv 2303.17651): intrinsic feedback helps on constrained generation.
- Kamoi Sec 5.1: self-correction works on verifiable tasks.
- Dai 2026 App. G: repair raised acceptance but not independently checked validity.

Scout candidates (`lit/candidates/scout-llm/C02-R4.json`, revision 3, unreviewed):

- Stechly, Valmeekam, Kambhampati 2023, self-critiquing plans, arXiv 2310.08118. The scout proposes "direct", but the
  study is Blocksworld planning, so it is indirect under the shared definition.
- Gundawar et al. 2024, LLM-Modulo travel planning, arXiv 2405.20625.
- Guan et al. 2023, LLM-built PDDL world models with validator feedback, NeurIPS 2023 (doi:10.52202/075280-3459, arXiv
  2305.14909).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` reused).

- Q: The scout marked the self-critiquing study (arXiv 2310.08118) 'direct'; what directness is recorded? → A: 'indirect': the shared rule counts only symbolic music or LLM music generation as direct, and Blocksworld planning is neither; the override is logged in the screening reason.
- Q: Do queries from earlier rounds count toward the 6 needed for a no-direct closure? → A: Only those whose logged purpose was a direct music study for this reason (for example the Dai 2026 search); at least 3 new queries are run in this round so the trail is current, across at least 2 sources (OpenAlex plus Crossref or WebSearch); each query in `no_direct_search` must also appear in the search log.
- Q: Does a validator that is partly an LLM count as 'external'? → A: Only the sound, non-LLM critics count as the external validator; for LLM-Modulo the entailment must name which critics were rule-based and say that model-based critics weaken the inference.
- Q: All three candidates come from the group that wrote a counted link (Kambhampati and colleagues); is that a reason to drop any? → A: No; separate studies with different tasks are kept, but the argument note concedes the shared-group dependence, and the screening records the authors' affiliation overlap.
- Q: Does Dai et al. 2026 (partial) change status here? → A: No; it stays partial and uncounted (reviewer verdict), is named as the closest music work in `no_direct_search`, and its no-repair ablation stays a contrary entry.

### Checklist review 2026-12-03

Recorded while closing the feature. These resolve wording gaps found by the requirements-quality checklist and align
the spec with what later review rounds did; they do not change what this feature delivered.

- Q: What does a merged entry carry? → A: All scout fields, plus `revision: 3`, `merged_from` (the scout source, or
  `search-RP-045` for a work found by this feature's own targeted search), and a `verification` block {identity_source,
  identity_ok, sha256_ok, locator_read, notes} (data-model.md). The cached copy is recorded as `cache_file` under
  `docs/pdf/` (the gitignored PDF cache this round's brief names; `out/paper-cache` is the round-1 cache with identical
  copies but is not the location of record), `cache_sha256` equal to that file's sha256, and `source_url` of the lawful
  copy.
- Q: What does a screening row hold? → A: The columns of `lit/screening-C02.csv`: work_key, title, year, stage
  (`full_text` for candidates read in full, `identity` for identity failures), decision (include or exclude), reason
  (prefixed with "RP-045:", naming the failed check, the placement or the because-test result) and claim_reason.
- Q: Which links may the argument note cite as support? → A: Admissible support is a link counted in
  `claim-evidence-matrix.csv` after review, or a link newly merged by this feature with `access: full_text` and a
  locator read by the worker. Links with verdict partial, abstract-only access or a dropped status may appear only as
  conceded limits, never as support.
- Q: What if a candidate's finding turns out contrary on reading? → A: It goes to `contrary` with a `bearing` that
  says which part of the reason it limits; if it neither supports nor limits the reason (fails the because test), it
  is dropped with a screening row.
- Q: How is the 4-sentence limit counted, and what governs later rounds? → A: A sentence is a text unit ending in '.',
  '?' or '!' followed by a space or the end of the field; abbreviations (et al., Sec., e.g.) and decimal points do not
  end sentences. The limit binds the note as this feature wrote it (end state "implemented, awaiting re-review").
  Later independent re-reviews (`lit/review-round3-C02.json`, `lit/review-round4-C02.json`,
  `lit/review-round5-C02.json`) and the red-team reconciliation (RP-139, `lit/redteam-C02.json`) lengthened the note
  with the concessions they required; those edits are governed by the review files and the RP-119 node budget, not
  by this feature's success criteria.
- Q: Which success criteria need files beyond the three lit files? → A: "Counted" status is read from
  `claim-evidence-matrix.csv` (built by `tools/integrate.py` from the review files) and the hash check needs the cached
  file in `docs/pdf/`; every other criterion is checked from `lit/C02.json`, `lit/search-log-C02.jsonl` and
  `lit/screening-C02.csv`.
- Q: Which access and privacy rules apply? → A: Lawful open access only (no paywall bypass); the OpenAlex key is read
  from file at call time and sent only as a bearer header, never printed, logged or written; arXiv fetches at least 3 s
  apart with a 60 s wait on HTTP 429; quotes under 15 words; no git writes and no `.specify/feature.json` edits (the
  lead commits). Reviewer labels from later rounds win over this feature's baseline labels.
- Q: What did later rounds change for C02-R4? → A: The round-4 review applied a C02-R4-specific directness rule
  (recorded as "directness per C02-R4 rule (round-4 review)" in each link's `lead_fix`), which relabelled the merged
  scout-llm links and two counted links direct for this reason; it supersedes FR-004's "indirect" label, and the
  RP-045 screening override stays as history. The trail found StruSpec (doi:10.31224/7995, `merged_from:
  search-RP-045`), a verified direct music study, so User Story 2 scenario 2 applied; `no_direct_search` was kept,
  narrowed to the comparison still missing (external validator versus self-critique or budget-matched resampling).
- Q: Is `no_direct_search` removed when a direct study is found? → A: It is not required then, but may be kept to
  record which comparison no music study makes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The "feedback improves the plans" half gains direct planning evidence (Priority: P1)

The integration lead needs evidence for the second half of the reason, that an external validator's feedback improves
LLM plans. The current links mostly show the first half (self-critique fails).

**Why this priority**: The reviewer noted that no countable evidence supports the feedback half. All three candidates
measure plan quality with and without external-validator feedback.

**Independent Test**: In `lit/C02.json`, each verified candidate is merged into C02-R4 `links` with "revision": 3,
"merged_from": "scout-llm" and directness "indirect" (non-music). The entailment says which half of the reason it
supports.

**Acceptance Scenarios**:

1. **Given** a candidate passes identity, cache-hash and locator checks, **When** merged, **Then** its directness is
   "indirect" (whatever the scout proposed), and the change is noted in the screening reason.
2. **Given** a candidate fails a check, **When** screened, **Then** it is dropped and the reason logged.
3. **Given** a candidate's own counter-results (binary feedback nearly as good as detailed critique; most plans still
   fail; a weaker model fails to repair), **When** merged, **Then** they appear in its `counterevidence`.

### User Story 2 - The absence of a direct music study is shown, not assumed (Priority: P1)

A reviewer asking "is there any music study of LLM-written plans checked by a validator?" finds a logged search trail
showing that none was found, apart from the partial Dai 2026 harness.

**Why this priority**: The shared rule says a no-direct closure needs at least 6 logged queries across at least 2
sources.

**Independent Test**: C02-R4 carries a `no_direct_search` entry listing at least 6 queries across at least 2 sources,
each also present in `lit/search-log-C02.jsonl`, with the outcome.

**Acceptance Scenarios**:

1. **Given** no direct music study survives verification, **When** the feature closes, **Then** `no_direct_search` is
   present and names the closest music work (Dai 2026) and why it is partial.
2. **Given** a direct study is found and verified, **When** the feature closes, **Then** it is merged and
   `no_direct_search` is not needed.

### User Story 3 - The argument note concedes self-correction successes and lab dependence (Priority: P1)

**Independent Test**: The note has at most 4 sentences, cites only counted or newly merged links, and concedes three
things: Self-Refine and verifiable-task self-correction, the fact that several links come from one research group
(Kambhampati and colleagues), and the lack of countable music evidence.

**Acceptance Scenarios**:

1. **Given** the merged links, **When** the note is rewritten, **Then** the two halves of the reason are each supported
   by named links, and the concessions are explicit.

### Edge Cases

- A candidate and a counted link come from the same group (Valmeekam, Stechly, Kambhampati): both are kept as separate
  studies, but the note concedes the dependence.
- The NeurIPS DOI (52202 prefix) may resolve with metadata that differs from the arXiv listing: the resolved published
  values are recorded, with both IDs.
- A candidate's validator is partly an LLM (LLM-Modulo critics can be model-based): the entailment states which
  critics were sound and external.
- Another agent edits `lit/C02.json` concurrently: implementation waits for "proceed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each candidate MUST have its identity confirmed against OpenAlex and Crossref (or arXiv via OpenAlex).
- **FR-002**: Each merged candidate MUST have a lawful open-access copy in `docs/pdf` with a matching sha256.
- **FR-003**: Each merged candidate's locator MUST be read by this feature's worker and its paraphrase checked (at
  most 2 sentences, quotes under 15 words).
- **FR-004**: Merged links MUST keep all scout fields, add "revision": 3 and "merged_from": "scout-llm", and carry
  directness "indirect" when the study is not on symbolic music or LLM music generation.
- **FR-005**: Works already under C02-R4 MUST be skipped.
- **FR-006**: Unless a direct music link survives, C02-R4 MUST gain `no_direct_search` with at least 6 queries across
  at least 2 sources, each logged in `lit/search-log-C02.jsonl`.
- **FR-007**: The C02-R4 `argument_note` MUST be at most 4 sentences, cite only counted or newly merged links, support
  both halves of the reason, and concede Self-Refine and verifiable-task self-correction, same-group dependence and
  the missing music evidence.
- **FR-008**: All decisions MUST be logged in `lit/screening-C02.csv`.
- **FR-009**: Writes MUST be limited to the C02-R4 entry of `lit/C02.json`, the search log and the screening file; no
  git writes.
- **FR-010**: The feature MUST end "implemented, awaiting re-review".
- **FR-011**: For each merged link, the entailment MUST state which half of the reason it supports and whether its
  validator was sound and rule-based (only those count as "external validator").

### Key Entities

- **Reason C02-R4**: two halves (LLM misses its errors; an external validator's feedback improves plans), links,
  contrary, argument note, no_direct_search.
- **No-direct search**: queries (source, query, date, returned, outcome), conclusion, closest work.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: C02-R4 keeps 3 counted links and gains up to 3 merged links awaiting re-review, at least 1 of them
  supporting the feedback half.
- **SC-002**: Either at least 1 direct link, or a `no_direct_search` with at least 6 queries across at least 2 sources.
- **SC-003**: 3 of 3 candidates are screened with a decision; 100% of merged links carry identity, sha256 and locator.
- **SC-004**: The argument note has at most 4 sentences and names at least 2 limiting findings.

## Assumptions

- "Direct" follows the shared definition: the mechanism tested on symbolic music or LLM music generation. Blocksworld,
  travel or PDDL planning is indirect. (Superseded for this reason by the round-4 review's C02-R4 rule; see the
  checklist-review Clarification.)
- 3 links is a target, not a cap; extra links are allowed here because they add the missing feedback-half evidence
  (a different method).
- `no_direct_search` combines earlier targeted queries with at least 3 new ones (see Clarifications).
- Phase B starts only after the lead's "proceed"; no git writes.
- Merged links count only after the lead's independent re-review and integration.
