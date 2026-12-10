# Protected Fold and Legal Moves Requirements Checklist: MG-1123

**Purpose**: Requirements-quality review of the protected fold and the three legal moves (reviewer: lead at merge)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are the 205 fold paths given as a reproducible source (count record 1 rows R04, R08, R09) rather than a hand list? [Completeness, Spec §Context]
- [x] CHK002 Is the set of registration files that never fold here defined by reference to rule R03 and MG-1124? [Completeness, Spec §FR-005]
- [x] CHK003 Are all known readers of the legal files named (install, sbom, distribution, xsd test, package metadata, macOS CI comment, frozen copy)? [Completeness, Spec §Context]
- [x] CHK004 Is the behaviour defined when a git object a locator row names is absent from a shallow checkout? [Gap, Exception Flow]

## Requirement Clarity

- [x] CHK005 Is "complete" for the folded licence texts defined measurably (byte-identical block, sha256 in the marker)? [Clarity, Spec §FR-006]
- [x] CHK006 Is the target path of `dependencies.json` stated exactly? [Clarity, Spec §FR-008]
- [x] CHK007 Is the reader search scope (folders and files) stated exactly? [Clarity, Spec §US2]
- [x] CHK008 Is the form of a per-path owner approval defined (words verbatim, time, session)? [Clarity, Spec §FR-003, data-model]

## Requirement Consistency

- [x] CHK009 Do the start conditions (X06, research verdict, amendment 11 a) agree between FR-001 and the plan's phase C? [Consistency]
- [x] CHK010 Is the package metadata string change consistent with the Windows byte-identity rule (recorded as an explicit output change)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 Does each acceptance item map to a named test in the test map? [Measurability, Spec §FR-013]
- [x] CHK012 Are the success criteria countable (planted rows, readers, bytes, approvals)? [Measurability, Spec §SC-001..006]

## Scenario and Edge Coverage

- [x] CHK013 Is the path that stays (live-pinned or unresolved reader) covered without blocking the rest of the wave? [Coverage, Spec §Edge Cases]
- [x] CHK014 Is recovery defined when a wave fails its checks after the commit (revert of the wave commit, count record not written)? [Gap, Recovery]
- [x] CHK015 Is the holdout rule stated for every listing the fold performs? [Coverage, Spec §FR-012]
- [x] CHK016 Is the archive tag held behind its own authorization in both spec and plan? [Coverage, Spec §FR-010]

## Notes

- Reviewed 2026-12-10: 16/16 ticked after spec fixes (FR-004 reader scope stated; FR-014 missing objects fail, full-history CI; FR-015 revert-based wave recovery; two edge cases added).
