# Feature Specification: Evidence C01-R2 (typed output exposes and removes invalid content)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-039, child of `specs/rp-001-evidence-round2`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Research ledger task RP-039 (`docs/lab/paper/ledger.json`), "Evidence C01-R2", priority P2, baseline
3 verified / 1 direct. Reason C01-R2 (narrowed): "Because direct LLM symbolic output contains malformed or
structurally invalid content that a grammar/parse check detects, and constraining output to a typed language removes
whole classes of such errors."

## Context and baseline

Claim C01: a structured planning and deterministic compilation pipeline can improve constraint adherence over direct
note generation. C01-R2 has 3 counted links (`claim-evidence-matrix.csv`): ChatMusician (acl:2024.findings-acl.373,
direct), Synchromesh (arxiv:2201.11227, indirect) and PICARD (doi:10.18653/v1/2021.emnlp-main.779, indirect). Its
contrary list holds ChatMusician (99.6% parseable after fine-tuning), MuPT and Tam et al. 2024 ("Let Me Speak
Freely?"). The round-2 review judged the note "follows; honest". Scout round 3 offered one candidate for this reason:
Grammar-Aligned Decoding (Park et al., NeurIPS 2024, doi:10.52202/079017-0774, `candidates/scout-contra/C01.json`),
proposed as contrary: grammar-constrained decoding guarantees well-formed output but distorts the model's distribution.

Definitions are inherited from `specs/rp-001-evidence-round2` (direct, no-direct closure, 4-sentence note, 3 as
target not cap).

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief, autonomous mode; no owner questions asked).

- Q: If Grammar-Aligned Decoding passes verification, does the reason's revised text change? → A: No. The reason
  says typed output "removes whole classes of errors", which the paper confirms; the distortion cost goes into the
  contrary list and the note, not into the reason text.
- Q: May the note answer the contrary item with a statement about how MidiGenesis validates output (after
  generation, not by token masking)? → A: Yes, as one clause explicitly labelled a design property of this system,
  not a literature finding; it must also concede that the cost then moves to rejections and retries.
- Q: Which contrary item is "strongest" for this reason? → A: The one that would defeat the reason's prevention half
  if true and is closest to music: ChatMusician's 99.6% parseable output after fine-tuning stays strongest (music,
  direct); Tam et al. and Grammar-Aligned Decoding are cost-side items and are named after it.
- Q: ChatMusician is both a supporting link and a contrary item; is that a duplicate? → A: No; it is kept in both
  lists with different findings (malformed output from general LLMs vs low error after fine-tuning). Duplicates
  are checked within one list only.
- Q: (Checklist review) If 4 sentences cannot hold both the cost-side concession and the design clause, which
  yields? → A: The design clause yields (research.md D4 fallback); the concession of the strongest counterevidence and
  of the cost-side items is never dropped.
- Q: Does this task run new searches? → A: No; C01-R2 already meets 3/1. Only verification queries are logged.
- Q: (Lead decision, Phase B) Where are cached PDFs kept? → A: `docs/pdf/` (gitignored; owner instruction);
  `out/paper-cache` is only the legacy fallback named in the umbrella spec.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The cost of typed constraints is on the record (Priority: P1)

The integration lead needs C01-R2 to state not only that typed constraints remove invalid output, but also what
enforcing them can cost, so a reviewer cannot say the paper hides the trade-off.

**Why this priority**: The reason's "removes whole classes of errors" half rests on non-music decoding work; a
NeurIPS result that the same mechanism distorts output distributions is the strongest direct challenge to it.

**Independent Test**: In `lit/C01.json`, C01-R2's contrary list contains Grammar-Aligned Decoding (if verified) with
locator, finding and bearing, and the argument note answers it (post-hoc validation vs token masking) or concedes it.

**Acceptance Scenarios**:

1. **Given** the Grammar-Aligned Decoding candidate, **When** identity, cached full text and locator are verified,
   **Then** it is merged as contrary with all fields, `revision: 3` and `merged_from: scout-contra`.
2. **Given** a candidate that fails a check, **When** verification runs, **Then** it is dropped and logged.
3. **Given** a work already in C01-R2, **When** merging, **Then** it is skipped.

### User Story 2 - The argument note follows only from counted evidence (Priority: P1)

**Independent Test**: The note has at most 4 sentences; every work it names is a counted link or a merged contrary
item of C01-R2; it names the strongest counterevidence and answers or concedes it.

**Acceptance Scenarios**:

1. **Given** the merged contrary item, **When** the note is updated, **Then** it distinguishes validation after
   generation from constrained decoding and does not claim that typed output improves musical quality.

### User Story 3 - Searches and decisions are logged (Priority: P2)

**Independent Test**: The search log and screening file hold one entry per query and per candidate decision of this
task.

### Edge Cases

- Cached PDF hash mismatch or unreadable locator: candidate dropped and logged.
- The work appears as both supporting and contrary elsewhere (as ChatMusician does here): allowed, but not duplicated
  within the same list.
- Concurrent edits of `lit/C01.json` by another agent: implement only after "proceed", re-reading the file first.
- A contrary item never raises the counted total.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: C01-R2 MUST keep at least 3 verified full-text counted links and at least 1 direct link (baseline 3/1).
- **FR-002**: Each candidate MUST be verified before merging: identity via OpenAlex or Crossref, cached PDF in
  `docs/pdf/` with matching sha256, locator read by the implementer.
- **FR-003**: A verified candidate MUST be merged into `links` or `contrary` by its proposed role, keeping all fields,
  with `revision: 3` and `merged_from: "scout-<name>"`.
- **FR-004**: Works already present under C01-R2 (same list) MUST be skipped.
- **FR-005**: A failing candidate MUST be dropped with the reason logged in `lit/screening-C01.csv`.
- **FR-006**: The `argument_note` MUST be at most 4 sentences, name only counted or newly merged items, state the joint
  entailment and answer or concede the strongest counterevidence.
- **FR-007**: Every verification query MUST be logged in `lit/search-log-C01.jsonl`.
- **FR-008**: Writes MUST be limited to `lit/C01.json`, `lit/search-log-C01.jsonl`, `lit/screening-C01.csv`; no git
  writes; `.specify/feature.json` untouched.
- **FR-009**: Merged items MUST stay unreviewed until the lead's independent re-review; the task ends "implemented,
  awaiting re-review".
- **FR-010**: Quotes under 15 words; open-access full text only; no paywall bypass; the OpenAlex key is sent only as
  a bearer header and never printed or logged.
- **FR-011**: Any statement in the note about this system's design MUST be labelled as a design property and MUST
  NOT be presented as literature support. A "design property of this system" is a statement about how MidiGenesis
  itself behaves (here: output is validated after generation, not constrained by token masking) whose source is the
  product's own code or docs, not a cited work; in the note it is introduced as this system's design (for example
  "in this system, ...") and carries no citation.
- **FR-012**: The `argument_note` MUST NOT claim that typed output or grammar checks improve musical quality; the
  reason and its links concern validity only.

### Key Entities

- **Reason C01-R2**: id, text, revised text, status (narrowed), links, contrary, argument note.
- **Candidate**: scout source, work key, identity, locator, finding, bearing, cache sha256, proposed verdict, rebuttal
  hint.
- **Verification record**: identity result, hash match, locator read, decision with reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 scout candidate for C01-R2 has a logged decision.
- **SC-002**: C01-R2 ends with 3 or more counted full-text links and 1 or more direct links.
- **SC-003**: The note has 4 or fewer sentences; 100% of the works it names are counted or merged items of C01-R2.
- **SC-004**: 0 files written outside the three permitted lit files.

## Assumptions

- Ledger baseline (3/1) matches the matrix for C01-R2.
- The candidate's proposed role (contrary, target C01-R2) is kept unless verification shows otherwise.
- Existing counted links keep their verdicts; only merged items await re-review.
- Phase B starts only after the lead's "proceed".
