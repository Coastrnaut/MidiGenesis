# Feature Specification: Regression suite of the week's failures as product guards (MG-3681)

**Feature Branch**: `feat/mg-3681-regressions`
**Created**: 2026-12-17
**Status**: Draft
**Input**: the MG-3681 ledger acceptance (Codex R9-20 and R9-45; eng-r8 §6 item 13, H21; drop 2). The lead brief of
17 Dec, with adjustments approved the same day.

## Background

This week's failures were found by people, by research or by Python review scripts. Too few of them are held by a
test that the product gate runs. Test-product runs every ctest without the `full` (or `history`) label. A failure
that only Python or a person catches can come back unnoticed.

## Clarifications

### Session 2026-12-17

- Q: Must every case get a new test? → A: No. Every case needs a named, unlabeled ctest that guards it. When such a
  ctest already exists, the case table names it. New tests are added only for the gaps. (Lead decision, reversible.)
- Q: What about cases whose guard is Python only? → A: Three groups:
  - silent_140, 141 and the silent and unknown keys move to C++ in MG-3678 (slot-2). They are listed as covered by
    MG-3678. Named cases are added once its guard lands, not before.
  - R8-5, 006, 147 and 511-513/4096-4097 stay Python-only for now. They are listed with their windows_only Python
    ctests as a recorded gap.
  - Lead ruling, 17 Dec.
- Q: What about guards that are not built? → A: The warm-cache overwrite and the overwritten cold receipt are
  blocked on MG-3650, alias migration on its owning feature, and CRLF lineage on a C++ hash-lineage check. They are
  recorded as blocked, never faked. (Lead ruling.)
- Q: The join bug? → A: The survey found it: a reply the runner joined from several turns was posted as a first pass,
  because post never read `joined` or `turns`. It is fixed in this group with a planted ctest, and recorded as
  MG-3657 amendment 001. (Lead ruling.)
- Q: Fixtures? → A: Only the dev fixture tests/fixtures/chart/funk-002.mgchart and planted synthetic files. No private
  or historical replay. Historical and private replays stay separate, outside this suite.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every case has a gate guard (Priority: P1)

A reviewer reads the case table and finds, for every acceptance case, one of three things:

- the ctest that guards it in test-product;
- the feature it is covered by;
- the feature that blocks it.

**Independent test**: Every ctest named in the table exists, and none has the `full`, `tier_extended` or `history`
label.

### User Story 2 - New guards for the gaps (Priority: P1)

The suite adds these cases:

- `regress.join_first_pass`: a joined reply is never a first pass, while a single-turn reply still is;
- `regress.credit_only`: two MIDIs of the same chart that differ only in the credit text are refused as a binding
  mismatch, and the credit hash differs;
- `regress.short_evidence`: a truncated coverage receipt is refused;
- `regress.term_set`: transposed and emptied BASS witnesses keep the full term set and lead (`terms_equal_O` pass, nothing missing), and a silent lead lane is refused (`chart.analysis.lead`), never measured with a lost term;
- `regress.labels`: a check that every regression ctest has no gate-excluded label.

**Independent test**: `ctest -R "^regress\."` passes on a Release build.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every acceptance case MUST appear in the case table (contracts/cases.md) with exactly one status:
  guarded (with ctest names), covered by a named feature, or blocked by a named feature.
- **FR-002**: New regression ctests MUST be named `regress.<case>`. They MUST carry no `full`, `tier_extended` or
  `history` label, and MUST NOT be windows_only.
- **FR-003**: `factory post` MUST set `first_pass` false, and add `joined_reply: true`, when the reply file sits
  beside a runner attempt record (`mg.factory.attempt/1`) that has a `joined` object or `turns` > 1.
- **FR-004**: The new cases MUST use only dev fixtures and planted files, written under the test's binary folder.
- **FR-005**: Running a case MUST change no source file.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of the acceptance cases have a status in the case table.
- **SC-002**: All `regress.*` tests pass, and all of them run in test-product.
- **SC-003**: With the FR-003 fix reverted, `regress.join_first_pass` fails.

## Assumptions

- MG-3678 lands the C++ silent and length guards separately. The named cases for them follow in a later change.
