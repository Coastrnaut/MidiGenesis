# Protected Fold and Legal Moves Requirements Checklist: MG-1123

**Purpose**: Requirements-quality review of the protected fold and the three legal moves (reviewer: lead at merge)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are the 205 fold paths given as a reproducible source (count record 1 rows R04, R08, R09) rather than a hand list? [Completeness, Spec §Context]
- [ ] CHK002 Is the set of registration files that never fold here defined by reference to rule R03 and MG-1124? [Completeness, Spec §FR-005]
- [ ] CHK003 Are all known readers of the legal files named (install, sbom, distribution, xsd test, package metadata, macOS CI comment, frozen copy)? [Completeness, Spec §Context]
- [ ] CHK004 Is the behaviour defined when a git object a locator row names is absent from a shallow checkout? [Gap, Exception Flow]

## Requirement Clarity

- [ ] CHK005 Is "complete" for the folded licence texts defined measurably (byte-identical block, sha256 in the marker)? [Clarity, Spec §FR-006]
- [ ] CHK006 Is the target path of `dependencies.json` stated exactly? [Clarity, Spec §FR-008]
- [ ] CHK007 Is the reader search scope (folders and files) stated exactly? [Clarity, Spec §US2]
- [ ] CHK008 Is the form of a per-path owner approval defined (words verbatim, time, session)? [Clarity, Spec §FR-003, data-model]

## Requirement Consistency

- [ ] CHK009 Do the start conditions (X06, research verdict, amendment 11 a) agree between FR-001 and the plan's phase C? [Consistency]
- [ ] CHK010 Is the package metadata string change consistent with the Windows byte-identity rule (recorded as an explicit output change)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 Does each acceptance item map to a named test in the test map? [Measurability, Spec §FR-013]
- [ ] CHK012 Are the success criteria countable (planted rows, readers, bytes, approvals)? [Measurability, Spec §SC-001..006]

## Scenario and Edge Coverage

- [ ] CHK013 Is the path that stays (live-pinned or unresolved reader) covered without blocking the rest of the wave? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Is recovery defined when a wave fails its checks after the commit (revert of the wave commit, count record not written)? [Gap, Recovery]
- [ ] CHK015 Is the holdout rule stated for every listing the fold performs? [Coverage, Spec §FR-012]
- [ ] CHK016 Is the archive tag held behind its own authorization in both spec and plan? [Coverage, Spec §FR-010]

## Notes

- Items are reviewed against spec.md, plan.md and data-model.md before `/speckit-analyze`.
