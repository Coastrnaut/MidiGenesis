# Amendment 001 Requirements Quality Checklist: note-count floor

**Purpose**: Unit tests for the requirements of MG-3716 amendment 001
**Created**: 2026-12-19
**Feature**: [001.md](001.md)

Ownership: `[x]` means the reviewer judged the item satisfied (autonomous run at the lead's request). Kept beside the
amendment so the gated checklists/ folder stays as recorded.

## Requirement Completeness

- [x] CHK001 - Is the allowance formula stated with every term (share, slack, floor, parent count)? [Completeness, 001 §Change]
- [x] CHK002 - Are the floor's three sources and their precedence (option, rules file, default 1) specified? [Completeness, 001 §Change, §Plan]
- [x] CHK003 - Is the report field that names the allowance used specified? [Completeness, 001 §Change]

## Requirement Clarity

- [x] CHK004 - Is "lane-section" tied to the parent's section map? [Clarity, 001 §Change]
- [x] CHK005 - Is floor 0 defined as the literal band of the gated spec? [Clarity, 001 §Change]

## Requirement Consistency

- [x] CHK006 - Is the amendment consistent with the gated spec's AC-2 when 15 percent is at least one note? [Consistency, 001 §Acceptance AC-A2]
- [x] CHK007 - Is the fallback rule consistent with owner decision 302 (rerun once at floor 0 if C6 or C7 fails)? [Consistency, 001 §Acceptance AC-A3]

## Edge Cases

- [x] CHK008 - Is an empty parent lane-section addressed? [Edge Case, 001 §Clarifications]
- [x] CHK009 - Are invalid floors (fractional, negative, non-digit option) addressed? [Edge Case, 001 §Clarifications, §Plan]

## Acceptance Criteria Quality

- [x] CHK010 - Can AC-A1..AC-A3 each be checked objectively with a named test or report? [Measurability, 001 §Acceptance, §Plan]
