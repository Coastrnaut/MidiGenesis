# Terminology Wave Review Checklist: RP-195

**Purpose**: Requirements-quality review of the RP-195 spec and plan (scope exclusions, record completeness, no frozen
diff, line preservation)
**Created**: 2026-12-10

Ownership: `[x]` means the reviewer found the requirement well written, not that the work is done. Reviewed by the
feature agent under the project rule "review checklists before implement" (CLAUDE.md, lesson 2026-12-03); each tick
names where it is met.

## Requirement Completeness

- [x] CHK001 Are all exclusion sources named (RP-189 class and owner, allow-list, registration list, owner/, engineering/, rulings file, wave-1 list)? [Completeness, Spec Terms "Editable file"] Met: conditions 1-4.
- [x] CHK002 Is the content of the wave record fully specified (changed files, unchanged files, out-of-scope b103 files)? [Completeness, Spec FR-006] Met.
- [x] CHK003 Are the kept-use reasons listed as a closed set? [Completeness, Spec Terms "Kept use"] Met: seven reasons.
- [x] CHK004 Is what replaces a planning use defined, including when no feature id exists? [Completeness, Spec FR-002, Clarifications] Met.

## Requirement Clarity

- [x] CHK005 Is "planning use" defined with examples that separate it from record names? [Clarity, Spec Terms] Met.
- [x] CHK006 Is `fixed-record` given a test a reader can apply without judgement about content? [Clarity, Spec Clarifications] Met: title or first five lines.
- [x] CHK007 Is "round word" defined without pattern syntax? [Clarity, Spec Terms, FR-008] Met: word list, whole word, any case.

## Requirement Consistency

- [x] CHK008 Do FR-003 (keep dates, ids, hashes, paths) and the RP-233 classes agree that ids such as R6-230 are never changed? [Consistency, Spec FR-003, Terms `id`] Met.
- [x] CHK009 Is the out-of-scope treatment of b103 section B files consistent with the editable-file test? [Consistency, research.md D4] Met.
- [x] CHK010 Does the plan's statement "nothing is committed" match the spec assumption that the research lead commits? [Consistency, Plan Summary, Spec Assumptions] Met.

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..SC-005 each checkable by a named command or a line-by-line read? [Measurability, Spec SC, quickstart.md] Met.
- [x] CHK012 Is line preservation stated as an equality of line counts? [Measurability, Spec SC-003] Met.

## Scenario and Edge Case Coverage

- [x] CHK013 Is a concurrent edit by another agent (RP-224, RP-223) addressed? [Coverage, Plan Constraints, Spec Edge Cases] Met: re-read before each edit, exact replacement, wave-1 re-read.
- [x] CHK014 Are mixed lines (planning use and record name together) and table cells covered? [Edge Case, Spec Edge Cases] Met.
- [x] CHK015 Is the case "file changed since the walk commit" covered? [Edge Case, Spec Edge Cases, Assumptions] Met.

## Dependencies and Assumptions

- [x] CHK016 Is the dependency on RP-233's inventory and its walk commit stated and checked? [Assumption, Spec Assumptions, research.md D1] Met.
- [x] CHK017 Are the later waves (engineering-owned docs, research Python, files with code readers) handed to named owners? [Dependency, Spec Assumptions] Met: RP-235 later waves, B27, B29.

## Notes

- 17 of 17 items met after review; no spec change was needed in this pass.
