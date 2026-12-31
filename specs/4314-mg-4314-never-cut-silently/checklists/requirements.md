# Specification Quality Checklist: MG-4314 A text for an AI is never cut silently

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

A reader who did not write the spec judges these items. The author leaves every box open.

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [x] Focused on user value and business needs (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] Written for non-technical stakeholders (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] All mandatory sections completed (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] Requirements are testable and unambiguous (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: the repair is in, US2 scenarios 1 and 2 and SC-001's 8,192-byte exception. Earlier note:) (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: US2 sc. 1 and FR-002 ask for the code `privacy.text_too_long` on "any route of the list". Three listed routes refuse with another code: R3 `cli.request_too_large` and R12 `studio.critique.plan_too_long` (contract "Other) -> second look, reader GG F5 at fdb27e3879, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: the four codes right now; US2 sc. 2 still wrong for Claude Code's message (for a438) -> wrong, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): US1 sc. 1 and SC-001 wanted 20,001 bytes on every route, but FR-002 and contracts/refusal.md refuse a Composer role's first request above 8,192 bytes, and US2 sc. 1 wanted "the route's code" where the contract says none; the exception now stands in all three; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 311): repaired with its sentence; open until a reader has seen the repair
- [x] Success criteria are measurable (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] Success criteria are technology-agnostic (no implementation details) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md
- [x] All acceptance scenarios are defined (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] Edge cases are identified (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] Scope is clearly bounded (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] Dependencies and assumptions identified (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] User scenarios cover primary flows (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [ ] Feature meets measurable outcomes defined in Success Criteria (right as a text, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md; open until the joint run shows its SC tests) -> undecidable, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): SC-001, SC-002 shown for the large routes (#4861-4866, backlog.mg_4314.* #2061-2071); SC-003 (plant, T030) and SC-004 (stored plans compared with main, T032) have no log
- [x] No implementation details leak into specification (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Notes

- Items marked incomplete require spec updates before `/speckit-clarify` or `/speckit-plan`
