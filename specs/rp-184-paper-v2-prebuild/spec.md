# Feature Specification: Paper v2 pre-build before the Round 6 evidence pack (RP-184)

**Feature Directory**: `specs/rp-184-paper-v2-prebuild`
**Created**: 2026-12-05
**Status**: Draft
**Input**: Research lead request (2026-12-05): pre-build Paper v2 before the Round 6 evidence pack (R6-090) exists, so
that once results land the paper update is short and mechanical, and so that the decision rules are fixed before any
result is seen. No Round 6 result exists yet; none may be invented.

## Context

The paper (`docs/lab/paper/manuscript.md`, pinned to build f30c9b8d) argues 20 claims (C01-C20), each with four
reasons (R1-R4), 80 reasons in all (`docs/lab/paper/assertionoutline.md`). Each claim carries a grade A-D under the
mechanical rubric of RP-179 as tightened by RP-180 (`docs/lab/paper/archive/review-wave1/claim-strength.md`, round 2 table).
Round 6 will run 42 frozen experiment entries (`docs/lab/round6/experiments-r6.md`, E01..E65). Each entry has an
evidence weight (contrast, census, check, by_construction, reanalysis), a claim family for Holm (a single claim reason
or none), the claim reasons it may move, a support predicate, methods, a fallback method and frozen "back to the paper"
texts for support, null and contrary. The evidence pack R6-090 assembles the release manifest, the family table and
the claim table (R6-242), and a reproduce command (R6-243) from the runner's result files (R6-002) on the frozen
evidence build (R6-230), with methods validated by R6-127.

The frozen entries and the R6-002 claim-table rules decide claim-table statuses (newly backed, measured: contrary,
measured: null, unchanged). They do not decide the paper's A-D grades or the wording of Paper v2. This feature writes
that missing step now, before any result exists.

## Clarifications

### Session 2026-12-05

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: What is a reason-level grade, given that claim-strength.md grades only claims? → A: A reason grade is derived
  from the same rubric applied to one reason: A (at least 2 direct counted links, not conceded, not a design
  property), B (at least 1 counted link but fewer than 2 direct, or conceded), C (stated as design rationale or a
  design property, or no direct link while the claim rests on design), D (no counted link, or a major objection
  unanswered). The claim grade is the lowest reason grade, capped by claim-level flags (claim-level concession or
  self-declared few/unreplicated evidence caps at B; claim declared design rationale or proposal caps at C). The rule
  must reproduce all 20 current claim grades from the round 2 table; any mismatch is fixed in the rule, not the data.
- Q: What does a Round 6 support add? → A: One counted direct link (the entry itself, own measurement) to the family
  reason, only when the R6-002/R6-242 status is `newly backed` for that reason. It never removes a concession or a
  claim-level flag (claim text is changed only by the research lead, with a logged deviation if outside the frozen
  back-to-the-paper text).
- Q: Does a failed check, census or by_construction entry change a grade, given the convention that such weights
  never move a claim reason? → A: It never adds support and never changes the claim-table status. When its frozen
  contrary text requires narrowing a reason, the narrowing is applied to the wording and the reason is flagged
  conceded under the rubric (conservative: it cannot strengthen). Listed in the README as a conservative ruling.
- Q: Fallback-method results? → A: A result reached through a fallback method (logged deviation) can weaken or fell a
  reason but never strengthens one; a `descriptive` fallback has no p and enters Holm with p = 1.
- Q: Where do the deliverables live and what may be edited? → A: New files under `docs/lab/paper/v2/` only, plus
  this spec directory. The manuscript, the paper ledger, `docs/lab/round6/**` and `docs/lab/engineering/**` are
  read-only. Helper scripts, if any, live in the gitignored `out/rp184/` and run with `python -I`.
- Q: How are the rules frozen? → A: By the sha256 of `decision-rules.md` as committed, recorded with the date in
  `specs/rp-184-paper-v2-prebuild/status.md`. decision-rules.md is never edited after freezing; any departure
  from it when applied is a logged deviation in `docs/lab/paper/v2/deviation-log.md` (date, rule, reason, grade the
  rule gives, grade used).
- Q: What does a `null` family outcome do to a reason? → A: Weakens: no link is added, the frozen "if null" wording
  is applied and the reason is flagged conceded (narrowed), so it is graded at most B.
- Q: What does a `contrary` family outcome do? → A: Falls: the frozen "if contrary" narrowing is applied, the entry is
  recorded as a direct contrary link, and the reason is graded C (the tested statement keeps no empirical backing from
  this round); if the narrowing is not applied the reason is D (an unanswered major objection).
- Q: How do the E39 robustness labels and the E26 rerun modify a support? → A: Only a support labelled `robust` by E39
  and reproduced by E26 adds a direct link; `mixed` adds an indirect counted link (cannot lift a reason to A);
  `fragile` adds none and flags the reason conceded; a missing E39 label (E39 not run or primary not covered) counts as
  `mixed`; an E26 difference for the entry turns any support into "holds" (no link).
- Q: What about reasons a contrast entry lists in "Claims and reasons" but not in its family/moves? → A: Treated like a
  non-contrast listing: never strengthened; the entry's frozen contrary narrowing, if triggered, flags the reason
  conceded.
- Q: Which outcome dominates when one reason has several mapped entries? → A: Every entry's effect is applied to one
  reason state (links added, conceded flag, fallen flag), then the grade is computed once from that state: any fall
  gives the fall grade; otherwise concessions apply on top of the links that supports added; an unaffected entry
  changes nothing (it never cancels a support).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The research lead regrades every reason mechanically after R6-090 (Priority: P1)

When the evidence pack lands, the research lead fills the result columns of the worksheet from the claim table and
the release manifest and reads off each reason's new grade and each claim's new grade without making a judgement.

**Why this priority**: preregistered decision rules are the point of the feature; without them grades could be tuned
after seeing results.

**Independent Test**: take any reason and any combination of outcomes of its mapped entries; the rules give exactly
one resulting reason grade and one claim grade.

**Acceptance Scenarios**:

1. **Given** a contrast entry whose family is C04-R3 ends `support` with the Holm-adjusted predicate holding and no
   contrary in the family, **When** the rules are applied, **Then** C04-R3 gains one direct counted link and the claim
   grade is recomputed by the aggregation rule.
2. **Given** a family member ends `not_run` or `not_estimable`, **When** the rules are applied, **Then** it enters
   Holm with p = 1, the reason is unaffected in grade, and the paper text says the test was not run or not estimable
   (never "null").
3. **Given** a census, check, by_construction or reanalysis entry lists a reason, **When** it passes, **Then** the
   reason's grade is unchanged and the result is reported as a description or check.
4. **Given** two family members of one reason disagree (one support, one contrary), **When** the rules are applied,
   **Then** the reason falls (contrary dominates).

---

### User Story 2 - Paper v2 sections 5-7 are filled by substitution (Priority: P1)

The research lead substitutes placeholders such as `{{E47.result.primary.estimate}}` from the pack and keeps, for each
entry, the one conditional text block matching its outcome.

**Why this priority**: makes the post-R6-090 update short.

**Independent Test**: every placeholder in the draft appears in `placeholders.md` with a schema source field and a
producing entry or feature; every contrast entry has a text block for support, null, contrary, not_estimable and
not_run.

**Acceptance Scenarios**:

1. **Given** the draft, **When** a checker lists `{{...}}` tokens, **Then** every token is in `placeholders.md` and
   vice versa.
2. **Given** the draft, **When** it is read before results exist, **Then** it contains no Round 6 number.

---

### User Story 3 - Blind red team and fact check are ready to launch (Priority: P2)

After the paper is filled, the lead launches a blind red team and a fact check from ready briefs without writing new
instructions.

**Independent Test**: each brief names its inputs, outputs, blinding, pass criteria and the files it may not read.

**Acceptance Scenarios**:

1. **Given** the fact-check brief, **When** run, **Then** every number in the filled sections is traced to a pack
   field and reproduce outcome.
2. **Given** the red-team brief, **When** run, **Then** the red team sees results and text but not the decision-rule
   rationale or the expected outcomes, and reports objections in the existing answer-code format.

### Edge Cases

- A reason is listed by entries but is the family of none: it can only be unaffected or weakened.
- A reason is mapped by no entry at all: marked "unmoved by Round 6", current grade carried forward.
- The evidence pack is incomplete (an entry `not_run`): rules still give a grade; the README names the not_run as a
  blocker for the round-level statement, not for regrading.
- E39 labels a supporting primary fragile or mixed, or E26 reruns differ from the result of record: support is
  downgraded per the rules (no strengthening from a fragile or non-reproduced result).
- An optional (paid or live-local) arm was not run: it never affects any grade.
- The paper needs a wording change beyond a frozen back-to-the-paper text: logged deviation, grade by rule unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `docs/lab/paper/v2/decision-rules.md` MUST state, dated 2026-12-05, for each outcome class (Holm-adjusted
  support, support with predicate failing after Holm, null, contrary, not_estimable, not_run, fallback-method result,
  non-contrast weights, optional arms not run, conflicting entries, E39 robustness labels, E26 rerun mismatch) what it
  does to a reason: holds or strengthens, weakens, falls or unaffected, and the resulting reason grade.
- **FR-002**: The rules MUST define reason grades and the aggregation of reason grades to a claim grade, and MUST
  reproduce all 20 round 2 claim grades from current data.
- **FR-003**: The rules MUST be mechanical: the only exception is a deviation logged with date, reason, rule
  overridden and the grade the rule would have given.
- **FR-004**: The sha256 of decision-rules.md MUST be recorded in `status.md` with the date and a statement that no
  R6-090 output exists at that time. The binding hash is that of the committed blob (LF line endings as stored); the
  working-copy hash is recorded beside it for information.
- **FR-005**: `regrade-worksheet.md` and `regrade-worksheet.csv` MUST list all 80 reasons with: current grade (reason
  and claim), direct/counted links, conceded flag, mapped entries (family entries and listing-only entries
  separately), family, support predicate, applicable rule ids, empty result columns, and the grade by rule per outcome
  branch; reasons no entry maps MUST be marked "unmoved by Round 6".
- **FR-006**: `sections-5-7-draft.md` MUST draft Paper v2 results (section 5), the claim regrade (section 6) and the
  discussion (section 7) using only placeholders for numbers, each tied to a named schema field, with a conditional
  block per outcome branch for each contrast entry and a pass/fail block for each check-type entry.
- **FR-007**: `placeholders.md` MUST list every placeholder with its schema source (file and field) and the entry or
  feature that produces it.
- **FR-008**: `redteam-brief.md` and `factcheck-brief.md` MUST be ready to run: inputs, outputs, blinding, method, pass
  criteria and forbidden actions.
- **FR-009**: `README.md` MUST list the contents, the order of use after R6-090, the expected tail effort and every
  conservative ruling taken for an ambiguous frozen field.
- **FR-010**: No file outside `docs/lab/paper/v2/` and this spec directory is created or edited (in particular not
  the concurrent RP-183 files `specs/rp-183-theory-definitions-input/` and `docs/lab/eng-support/theory-definitions/`);
  no Round 6 number is written; quotations from sources are at most 15 words; commits carry no co-author or AI
  attribution.

### Key Entities

- **Reason**: one of C01-R1..C20-R4, with current direct/counted links, conceded flag, design flag and reason grade.
- **Entry**: one frozen experiment entry with weight, family, moves, listed reasons, support predicate, methods and
  fallback.
- **Outcome**: support, null, contrary, not_estimable or not_run, plus adjusted p, deviation and robustness label.
- **Rule**: an identified mapping from (entry weight, family relation, outcome, modifiers) to an effect on a reason.
- **Placeholder**: a `{{...}}` token naming one schema field of the evidence pack.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 80 of 80 reasons appear in the worksheet, each with a current grade and either a rule or "unmoved by
  Round 6".
- **SC-002**: Applying the aggregation rule to current data reproduces 20 of 20 round 2 claim grades.
- **SC-003**: 100% of placeholders in the draft are defined in placeholders.md, and 0 Round 6 numbers appear anywhere.
- **SC-004**: Every one of the 17 contrast entries has text for each of its five outcome classes plus the case of a
  raw support that does not hold after Holm (six branches); every non-contrast entry has pass, fail and not_run text.
- **SC-005**: After R6-090, the paper update needs only substitution, branch selection and the two briefs (expected
  tail stated in the README in hours).

## Assumptions

- Reason concession flags come from `assertionoutline.md` headings and the round 2 notes of claim-strength.md.
- The schema field names come from the R6-002, R6-090, R6-242 and R6-243 texts in `docs/lab/round6/prompts.md`;
  where those texts name a file but not a field, the placeholder names the field descriptively and the README lists it
  for confirmation against the implemented schema.
- The round 2 table of claim-strength.md is the current grade source.
