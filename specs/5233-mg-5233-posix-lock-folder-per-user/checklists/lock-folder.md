# Lock folder checklist: Off Windows, two programs of one person always see each other's lock

**Purpose**: Are the requirements complete, clear and measurable? This checks the text, not the program.
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

**Note**: The boxes belong to the outside reader (lead, docs/lab/macos.md, 2026-12-27 17:22). A tick means that the requirement is well written, not that it is built.

## Exclusion

- [ ] CHK001 Is it stated for which programs the exclusion holds (one user, one computer) and for which not? [Clarity, Spec §FR-001, §Out of scope]
- [ ] CHK002 Is "fixed" defined, so that every setting of the surroundings is excluded and not only `TMPDIR`? [Clarity, Spec §FR-002]
- [ ] CHK003 Are the results "taken" and "could not be made" kept apart in every requirement that speaks of a refusal? [Consistency, Spec §FR-004, §FR-005, §FR-009]
- [ ] CHK004 Is the end of a holder covered for release and for a hard end? [Coverage, Spec §FR-008]

## The older program

- [ ] CHK005 Is it stated in both directions who keeps whom out? [Completeness, Spec §FR-005]
- [ ] CHK006 Is the older program that stays unseen named as a limit, with its end? [Completeness, Spec §Out of scope]
- [ ] CHK007 Is an old place that is missing or may not be written to told apart from one that is taken? [Clarity, Spec §FR-006]
- [ ] CHK008 Is it stated what is held after a lock was got in one place only? [Coverage, Spec §FR-007]

## Trust in the folder

- [ ] CHK009 Are all untrusted cases listed: link, no folder, another user's, open to others? [Completeness, Spec §FR-004]
- [ ] CHK010 Is it stated that no other folder is used instead, and why? [Clarity, Spec §FR-004, §Clarifications]
- [ ] CHK011 Are the programs named that go on without a lock when it can't be made? [Gap closed, Spec §Out of scope]

## Limits and measures

- [ ] CHK012 Are the limits named that stay as before: a folder removed while a lock is held, containers, the usage locks? [Coverage, Spec §Edge Cases, §Out of scope]
- [ ] CHK013 Can every success criterion be counted or read off a test result? [Measurability, Spec §SC-001..SC-006]
- [ ] CHK014 Is it stated which parts are not run on the Mac? [Assumption, Spec §Assumptions]
- [ ] CHK015 Do spec, plan and contract name the same two places in the same order? [Consistency, Plan §What each story needs, contracts/named-lock.md]

## Notes

- The author's own reading: every item seems met. CHK011 was not met at first; two programs were found in the code, and the lead named the third (`real_validation`); all three are now in the spec.
