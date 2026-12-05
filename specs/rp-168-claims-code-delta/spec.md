# Feature Specification: Claims-versus-code delta audit (RP-168)

**Feature Branch**: research/paper (no feature branch; research doc-only)
**Created**: 2026-12-03
**Status**: Draft
**Input**: RP-168 claims-versus-code delta audit on current origin/main: re-check the open paper-code mismatch items and find new mismatches between product claims and code.

## Clarifications

### Session 2026-12-03

- Q: Should a local build binary count as evidence for origin/main behaviour? → A: No; only source read with `git show` on the audited commit counts; binaries may be named only as context, marked as not origin/main.
- Q: Which mismatch items are re-checked in Part 1? → A: Every item without a full "fixed" status note plus every item whose status note names remaining work (1, 2, 3, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 19, 23); fully fixed items 4, 7, 18, 20, 21, 22 are not re-checked.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Re-check open mismatch items (Priority: P1)

The research lead needs to know which items of `docs/lab/round6/paper-code-mismatches.md` are still open on the current
main, so the paper and the Round 6 plan cite the right state.

**Why this priority**: the paper and Round 6 features depend on these items; a stale state means a wrong sentence.

**Independent Test**: open the audit report; every open or partly fixed item of the list appears with a state and
path:line evidence on the named commit.

**Acceptance Scenarios**:

1. **Given** the mismatch list on the audited commit, **When** the report is read, **Then** every item not marked
   fully fixed (including 10, 11, 12, 13, 15 and 23) has a row with state fixed, partly fixed or open and at least one
   path:line reference.
2. **Given** a row, **When** a reader runs `git show <commit>:<path>` at the cited line, **Then** the cited code is there.

---

### User Story 2 - New claims-versus-code findings (Priority: P1)

Engineering and the research lead need new mismatches between what the product says (README, docs outside docs/lab,
Round 5 contracts, CLI help, MCP tool descriptions, role profiles, counts) and what the code does, ranked by how much
the paper relies on them.

**Why this priority**: claims on determinism, locks, privacy, no silent fallback, offline default and counts carry the
paper's argument.

**Independent Test**: each finding in the report has the claim with path:line, the code with path:line, a severity,
a proposed fix and an acceptance test.

**Acceptance Scenarios**:

1. **Given** the report, **When** a finding is read, **Then** it has all five fields filled.
2. **Given** the findings, **When** sorted by severity, **Then** paper-relevant findings come first and at most 10 are
   listed as the top findings.

### Edge Cases

- origin/main moves during the audit: the report names one commit and every line refers to it.
- A claim is qualified as "pinned build" in the paper: it is a mismatch only if the qualifier is missing.
- A local build differs from origin/main (uncommitted merge in the main checkout): binaries are not used as evidence
  for origin/main; only source read with `git show`.
- An item is fixed in code but a spec still states the old behaviour: state "partly fixed" and name the spec.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST name the audited origin/main commit id in full and its retrieval method (`git fetch`, `git show`).
- **FR-002**: The report MUST list every item of the mismatch list that was not recorded as fully fixed, with state
  (fixed, partly fixed, open) and path:line evidence on the audited commit.
- **FR-003**: The report MUST give new findings with: claim and its path:line, code behaviour and its path:line,
  severity (paper-relevant, user-visible or cosmetic), proposed fix, acceptance test.
- **FR-004**: The report MUST rank findings paper-relevant first and highlight the top 10.
- **FR-005**: The work MUST write only `docs/lab/eng-support/claims-code-delta.md` and files under
  `specs/rp-168-claims-code-delta/`; it MUST NOT edit product code, scripts, tests or the mismatch list.
- **FR-006**: The work MUST make no provider calls and no network access beyond the requested `git fetch`.
- **FR-007**: The report MUST cover the search areas named in the input (docs outside docs/lab, Round 5 contracts
  MG-612..643, CLI help, MCP tool descriptions, role profiles, metric and strategy counts, README) and say for each
  area whether a finding was made.

### Key Entities

- **Mismatch item**: number, claim node, state, evidence path:line, remaining work.
- **Finding**: id, claim (path:line), code (path:line), severity, fix, acceptance test.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of not-fully-fixed mismatch items have a state and evidence.
- **SC-002**: 100% of new findings have all five fields.
- **SC-003**: Every one of the 7 search areas is reported as covered.
- **SC-004**: 0 files changed outside the two allowed paths.

## Assumptions

- Audited commit: origin/main 1e7fa69446d241f07b2dabace0690ef746113fcc (fetched 2026-12-03).
- "Open or partly fixed" means the 17 items listed in Clarifications.
- Severity scale: paper-relevant (a paper sentence or Round 6 experiment depends on it), user-visible (a user would
  observe the difference), cosmetic (text only).
- State scale: fixed (every part of the item's claim now matches the code), partly fixed (at least one part fixed,
  at least one part, or a spec or doc stating the old behaviour, remains), open (no part fixed).
- The lead merges findings into the mismatch list; this feature does not.
