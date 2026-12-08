# Feature Specification: Second review wave and fact audit of the paper (RP-180)

**Feature Directory**: `specs/rp-180-review-wave-fact-audit`
**Created**: 2026-12-05
**Status**: Draft
**Input**: Owner request (2026-12-05): "continue developing the paper with more counterarguments, also review the facts
again, leverage openalex to build more data". Research feature (doc-only), follow-up to RP-179.

## Context

RP-179 ran six simulated referees (MIR, LLM agents, HCI, statistics, systems, ethics) over the 20 claims, answered 63
objections and regraded the claims (A 3, B 12, C 5, D 0). Three gaps remain. First, nobody has checked the health of
the cited literature as a whole: whether any cited work was retracted, whether preprints the paper calls preprints have
since appeared in a venue, and which cited works have newer citing work a referee would expect us to know. Second, the
manuscript has been edited many times; its numbers, citation-attributed findings and code statements have not been
re-checked against their sources as one pass since the edits. Third, several communities that would review this paper
were not represented: computational creativity and composition practice, programming languages and DSL design,
research software engineering and reproducibility, music copyright and licensing, and DAW and production practice.

## Clarifications

### Session 2026-12-05

Autonomous run: each question was resolved with the recommended default (reversible lead decision).

- Q: Which works count as "counted sources" for the citing-works fetch? → A: Works with at least one counted link
  (integration counting rule) in any claim file; all other register works get only the free single-work lookup.
- Q: What makes a citing work "recent" enough to seed a referee? → A: Published in 2025 or later; the report lists up to
  5 such works per counted source, newest first.
- Q: When is an index "version of record" accepted as the same work as a cited preprint? → A: Only when the first
  author's surname matches and the normalized titles match or one contains the other; otherwise it is listed as a
  candidate needing a manual check and the reference is not changed.
- Q: How are the 20 claims split across the five new referees? → A: Each referee gets 8 claims chosen by lens fit, so
  every claim is read by at least two new referees (40 claim readings in total).
- Q: Where are the round-2 grades recorded? → A: In a new "Round 2 (RP-180)" section of
  docs/lab/paper/archive/review-wave1/claim-strength.md, keeping the round-1 table unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know the health of every cited work (Priority: P1)

The authors want a record, for every work in the source register, of retraction status, work type, publication date,
citation count and, for preprints, whether a version of record now exists, plus the newest works citing each counted
source.

**Why this priority**: a retracted or superseded source is the cheapest way for a referee to discredit a claim, and the
newest citing works are where newer and contrary evidence appears.

**Independent Test**: open the citation-health report; every register work has a row; the summary names retracted
works (or states none), preprints with a found version of record, and the counted sources with recent citing works.

**Acceptance Scenarios**:

1. **Given** the source register, **When** the data build runs, **Then** every work with an identifier has a looked-up
   row, and works without one are listed as not looked up with the reason.
2. **Given** a work marked retracted, **When** the report is read, **Then** the work, the claims and reasons that cite it,
   and the lead's action (remove or justify) are listed.
3. **Given** a preprint with a found version of record, **When** the report is read, **Then** the version of record is
   named and the reference update is recorded in the manuscript or explained.

---

### User Story 2 - Every fact in the manuscript checked against its source (Priority: P1)

The authors want each number, each finding attributed to a cited work, and each statement about the code or its
behaviour checked independently against its source.

**Why this priority**: one wrong number found by a referee undermines trust in all others.

**Independent Test**: the fact-audit reports cover every manuscript section; each audited statement has a verdict
(verified, wrong with the correct value, unverifiable); every wrong statement is fixed in the manuscript or its
retention is justified in the fix log.

**Acceptance Scenarios**:

1. **Given** a number in a results section, **When** audited, **Then** it is compared with the committed result file and
   the verdict names the file and field.
2. **Given** a finding attributed to a cited work, **When** audited, **Then** it is compared with the verified finding in
   the claim files or evidence register (or the full text) and the verdict names the locator.
3. **Given** a statement about code, **When** audited, **Then** it is checked at the pinned revision and the verdict names
   file and line.

---

### User Story 3 - More counterarguments from fields not yet heard (Priority: P1)

The authors want five new referee lenses to read the claims, find newer and contrary work (seeded by the citation-health
data) and write objections with evidence.

**Why this priority**: it is the owner's request; RP-179 covered six fields, and the remaining likely reviewer
communities would raise different objections.

**Independent Test**: five referee reports exist; each covers its assigned claims; every major objection names evidence
read in full text or a precise reasoning gap.

**Acceptance Scenarios**:

1. **Given** a referee lens, **When** its report is written, **Then** it lists objections with target, severity, prior
   status (new, already answered, answer insufficient) and a proposed answer.
2. **Given** a new candidate work, **When** it is proposed, **Then** it counts only after an independent verification
   entry says it supports the target reason.

---

### User Story 4 - Answer, integrate and regrade (Priority: P1)

The authors want every new objection answered with a named type, the evidence integrated, claims regraded on the same
rubric and the manuscript's simulated-panel section updated.

**Independent Test**: every new objection has an answer type; integration and citation checks pass; the strength
register has round-2 grades for all 20 claims; manuscript Section 7.1 covers both waves.

**Acceptance Scenarios**:

1. **Given** a major objection, **When** answered, **Then** the answer type (rebuttal with verified evidence, narrowing,
   concession) is recorded in the claim file and the change is visible in the claim or the manuscript.
2. **Given** the regrade, **When** read, **Then** each claim's round-2 grade, strongest new objection and remaining
   weakness are listed.

### Edge Cases

- A work has no identifier the index can resolve: listed as not looked up; it keeps its existing verification.
- The index reports a version of record whose title or authors differ: not treated as the same work without a check.
- A daily key budget or the pass cap is reached: data collection stops, the report says which works were not covered,
  and the remaining work continues without searches.
- A fact cannot be checked because its source is not in the repository: verdict unverifiable, with the missing source
  named; the lead decides to cite the source, soften or remove the statement.
- A referee objection repeats one answered in RP-179: recorded as already answered with the location.
- Two verifiers disagree on one candidate: the conservative verdict holds (it does not count).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The citation-health data MUST cover every work in the source register that has a DOI, arXiv id or index id,
  recording retraction status, work type, publication date, citation count and, for preprints, any version of record
  found (accepted only on a matching first-author surname and title); works without an identifier MUST be listed with
  the reason.
- **FR-002**: For every counted source (at least one counted link), the newest citing works (one page) MUST be
  recorded, and the report MUST list up to 5 citing works from 2025 or later per counted source, as seeds for the
  referees.
- **FR-003**: Every index call MUST go through the existing metering tool with a separate log for this pass; the pass
  MUST stay at or below 0.80 USD, each referee at or below 0.10 USD, data build plus lead plus verifiers at or below
  0.30 USD, and leave at least 0.03 USD of the daily key budget unspent; the key MUST only be sent as a bearer header and
  MUST never be printed or logged.
- **FR-004**: The fact audit MUST cover every section of the manuscript and give every audited statement a verdict
  (verified, wrong with the correct value, unverifiable) with the source used (file and field, file and line at the pin,
  or claim-file locator).
- **FR-005**: The lead MUST fix every statement found wrong or justify keeping it in a fix log, and MUST not change any
  measured result except to correct it to its committed source; a fix that changes a claim's or reason's wording MUST
  also be recorded in that claim file's wording log.
- **FR-006**: Five referee reports MUST be written, one per new lens, each with summary, strengths, objections (target,
  severity, prior status, evidence, proposed answer), questions and grade proposals.
- **FR-007**: New links MUST be added to the claim files only with an independent round-16 verification entry with
  verdict "supports"; partial or contrary candidates become contrary or context entries.
- **FR-008**: Every new objection MUST receive an answer of a named type (rebuttal, narrowing, concession; already
  answered recorded as such); no claim and no reason is dropped (20 claims x 4 reasons are kept).
- **FR-009**: The integration tool, source rebuild and citation integrity check MUST run without errors after the
  changes, and the claim-strength register MUST record round-2 grades for all 20 claims on the same rubric.
- **FR-010**: Manuscript Section 7.1 MUST describe both simulated review waves and the fact audit, and state that they
  were done by LLM agents, not people.
- **FR-011**: Measured results stay attributed to the pinned build f30c9b8d; no experiment reruns, no paid model calls,
  open-access full text only, no paywall or bot-check bypass, no Semantic Scholar, quotes under 15 words.
- **FR-012**: The ledger entry RP-180, the task list and the status file MUST be updated as work lands.

### Key Entities

- **CitationHealthRow**: one register work: key, identifiers, looked-up type, date, retraction flag, citation count,
  version of record (if found), newest citing works, coverage note.
- **FactCheckEntry**: one manuscript statement: section, line, quoted text (under 15 words) or paraphrase, kind (number,
  attributed finding, code statement), source checked, verdict, correct value, lead fix.
- **ReviewerReport** and **VerificationEntry**: as in RP-179 (data model reused), with round 16 for verifications.
- **StrengthEntry (round 2)**: claim, round-1 grade, round-2 grade, strongest new objection, answer, remaining weakness.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of register works with an identifier have a citation-health row; retracted works are 0 or each is
  listed with the lead's action.
- **SC-002**: 100% of manuscript sections are audited; 100% of statements found wrong are fixed or justified.
- **SC-003**: 5 of 5 referee reports written; each of the 20 claims is covered by at least two new referees.
- **SC-004**: 100% of new counted links have an independent round-16 verification; 100% of new objections have an
  answer type.
- **SC-005**: Pass spend at or below 0.80 USD with 100% of calls logged and 0 calls past a cap.
- **SC-006**: Integration, source rebuild and citation integrity checks pass with 0 errors; all feature checklists have
  0 unticked items.

## Assumptions

- The OpenAlex daily key budget reset at midnight UTC; single-work lookups cost nothing, a citation-filter page 0.0001
  USD and a keyword search 0.001 USD (measured in RP-179).
- The RP-179 briefs, rubric, counting rule and answer types are reused; round-16 verifier files follow the round-15
  format.
- Fact-audit agents may read the pinned code with `git show f30c9b8d:<path>` and the committed experiment data; they do
  not rebuild or rerun anything.
- Referees are LLM agents with assigned lenses, as in RP-179; the manuscript says so.
