# Feature Specification: Evidence C01-R1 (explicit attributes as checkable targets)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-038, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-038 (`docs/lab/paper/ledger.json`), "Evidence C01-R1", priority P2, baseline
3 verified / 1 direct. Reason C01-R1 (narrowed): "Because explicit intermediate musical attributes give the generator
checkable targets; one preprint (MuseCoco, 21 prompts) reports higher attribute adherence for an attribute-conditioned
system than for direct LLM note generation."

## Context and baseline

Claim C01: a structured planning and deterministic compilation pipeline can improve constraint adherence over direct
note generation. The reason C01-R1 currently has 3 counted links in `claim-evidence-matrix.csv`: MuseCoco
(arxiv:2306.00110, direct), FIGARO (arxiv:2201.10936, indirect) and Dai et al. 2021 (doi:10.5281/zenodo.5574609,
indirect), plus one contrary item (Text2midi). The round-2 review (`lit/review-round2-C01-C02-C03-C17.json`) judged
the argument note "follows; honest" and asked for no new links. Scout round 3 offered one candidate for this reason:
NotaGen (doi:10.24963/ijcai.2025/1134, `candidates/scout-contra/C01.json`), proposed as contrary. No
`scout-music/C01-R1.json` exists.

Definitions are inherited from the umbrella spec `specs/rp-001-evidence-round2`: direct = mechanism tested on
symbolic music or LLM music generation; a no-direct closure needs at least 6 logged queries across 2 or more sources;
argument note at most 4 sentences; 3 links is a target, not a cap.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: If NotaGen passes verification, does it go into the reason's links or its contrary list? → A: Contrary, as the
  scout proposed: it shows high attribute adherence without an explicit attribute layer, which limits the reason
  rather than supporting it.
- Q: How is "unreviewed" shown on a merged item? → A: The item carries `revision: 3` and `merged_from:
  "scout-contra"` and no reviewer fields; the lead's re-review adds the verdict. Counted totals are unchanged by
  this task.
- Q: May the argument note name an uncounted contrary item? → A: Yes; the note may name counted links and merged
  contrary items, never unmerged candidates.
- Q: NotaGen's candidate record has no OpenAlex ID; how is identity checked? → A: Resolve DOI
  10.24963/ijcai.2025/1134 via Crossref, and arXiv 2502.18008 via OpenAlex; record the OpenAlex ID if found. Title,
  authors, year and venue must match the candidate, else correct them or drop.
- Q: Does this task run new searches for further support? → A: No: C01-R1 already meets 3 counted / 1 direct; only
  verification queries are logged. A new search is out of scope unless verification drops a counted link.
- Q: (Checklist review) What happens if verification drops an existing counted link so C01-R1 falls below 3 counted
  or 1 direct? → A: FR-001 then fails for this task: the implementer logs the drop in `lit/screening-C01.csv`, runs a
  targeted search (at least 6 logged queries across 2 or more sources, umbrella rule) for a replacement, and if none
  verifies, reports the reason to the lead as below target instead of closing; the reason status is not upgraded.
- Q: (Lead decision, Phase B) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored; owner instruction);
  `out/paper-cache` is only the legacy fallback named in the umbrella spec.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason's counterevidence is complete and answered (Priority: P1)

The paper's integration lead needs C01-R1 to show its strongest contrary finding, so that a reviewer asking "why
should I believe explicit attributes help?" sees both the supporting comparison and the end-to-end models that reach
high attribute adherence without an explicit layer.

**Why this priority**: The reason already meets its count; its weak point is that the only direct comparison is one
small preprint, so a stronger contrary result (NotaGen) must be weighed, not omitted.

**Independent Test**: Open the C01-R1 entry in `lit/C01.json`: NotaGen appears in the contrary list (if it passed
verification) with locator, finding and bearing, and the argument note concedes or answers it.

**Acceptance Scenarios**:

1. **Given** the NotaGen candidate, **When** its identity, cached full text and locator are verified, **Then** it is
   merged into the contrary list with all its fields, `revision: 3` and `merged_from: scout-contra`.
2. **Given** a candidate that fails any check, **When** verification runs, **Then** it is not merged and the reason
   is logged in the screening file.
3. **Given** a work already present under C01-R1, **When** merging, **Then** it is skipped (no duplicate).

### User Story 2 - The argument note follows only from counted evidence (Priority: P1)

The lead needs the argument note to entail the reason only from counted or newly merged links, in at most 4
sentences, conceding the strongest counterevidence.

**Independent Test**: Every work named in the note is a counted link or a merged contrary item of C01-R1; the note has
at most 4 sentences and names the strongest counterevidence.

**Acceptance Scenarios**:

1. **Given** NotaGen merged as contrary, **When** the note is updated, **Then** it states that a fine-tuned end-to-end
   model reached near-corpus coarse attribute accuracy and limits the reason to general-purpose LLMs and fine-grained
   checkable attributes.

### User Story 3 - Searches and decisions are logged (Priority: P2)

The lead can audit what was checked: every verification query and screening decision for this reason is in the search
log and screening file.

**Independent Test**: `lit/search-log-C01.jsonl` and `lit/screening-C01.csv` contain one entry per query and per
candidate decision made in this task.

### Edge Cases

- The candidate's cached PDF hash differs from the recorded sha256: the candidate is dropped and logged.
- The locator does not support the finding as paraphrased: the finding is corrected from the text read, or the
  candidate is dropped.
- Another agent edits `lit/C01.json` concurrently: implementation waits for the lead's "proceed" and re-reads the
  file before writing.
- The candidate is contrary only: it never raises the counted link total.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C01-R1 MUST keep at least 3 verified full-text counted links and at least 1 direct link (baseline 3/1).
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref, the cached PDF in
  `docs/pdf/` with its sha256, and the locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged into the reason's `links` or `contrary` list according to its
  proposed role, keeping all its fields, with `revision: 3` and `merged_from: "scout-<name>"`.
- **FR-004**: Works already present under C01-R1 MUST be skipped.
- **FR-005**: A failing candidate MUST be dropped and the reason logged in `lit/screening-C01.csv`.
- **FR-006**: The `argument_note` MUST be at most 4 sentences, cite only counted or newly merged items, explain the
  joint entailment and concede or answer the strongest counterevidence.
- **FR-007**: Every verification query MUST be logged in `lit/search-log-C01.jsonl`.
- **FR-008**: Writes MUST be limited to `lit/C01.json`, `lit/search-log-C01.jsonl` and `lit/screening-C01.csv`; no
  git writes; `.specify/feature.json` untouched.
- **FR-009**: Merged items MUST stay unreviewed (not counted as reviewed) until the lead's independent re-review; the
  task ends "implemented, awaiting re-review".
- **FR-010**: Quotes MUST be under 15 words; only open-access full text; no paywall bypass.
- **FR-011**: Identity MUST be resolved via Crossref for the DOI and OpenAlex for the arXiv ID; mismatching title,
  authors, year or venue MUST be corrected from the registry record or the candidate dropped.

### Key Entities

- **Reason C01-R1**: id, text, revised text, status (narrowed), links, contrary, argument note.
- **Candidate**: scout source, work key, identity fields, locator, finding, bearing, cache sha256, proposed verdict.
- **Verification record**: identity result, hash match, locator read, decision (merge or drop) with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 scout candidate for C01-R1 has a logged decision (merged or dropped with reason).
- **SC-002**: C01-R1 ends with 3 or more counted full-text links and 1 or more direct links.
- **SC-003**: The argument note has 4 or fewer sentences and 100% of the works it names are counted or merged items
  of C01-R1.
- **SC-004**: 0 files written outside the three permitted lit files.

## Assumptions

- The ledger baseline (3/1) and the matrix agree for C01-R1; no recount is needed.
- NotaGen's proposed role is contrary; it is merged as contrary, not as a supporting link.
- The existing three counted links keep their review verdicts (umbrella clarification: only new or flagged links are
  re-reviewed).
- Implementation (Phase B) starts only after the lead's "proceed", because another agent is editing `lit/C01.json`.
