# Join checks checklist: Lost lines at a join are noticed (MG-4251)

**Purpose**: Are the requirements for the five signs, the hold, the acceptance and the claims complete and clear?
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: the boxes stay open for a reader who did not write the specification. `[x]` means that the reader finds the requirement well written, not that
the code is done.

## Requirement completeness

- [x] CHK001 Are all five signs of AC-1 defined with their own requirement? [Completeness, Spec §FR-001 to FR-006] (reader tick00, 2026-12-24: right)
- [x] CHK002 Is it stated which text a held song keeps and which text a person accepts? [Completeness, Spec §FR-010, FR-011] (reader tick00, 2026-12-24: right)
- [x] CHK003 Is it stated what a record says when nothing was found, and when nothing could be looked for? [Completeness, Spec §FR-007, FR-017] (reader tick00, 2026-12-24: right)
- [x] CHK004 Are the rules for refusing a plan with a wrong setting listed? [Completeness, Spec §FR-016] (reader tick00, 2026-12-24: right)

## Requirement clarity

- [x] CHK005 Is "the part at the cut" defined for a cut inside a line, between two parts, in the header and in a section? [Clarity, Spec §Edge Cases] (reader tick00, 2026-12-24: right)
- [x] CHK006 Is "unusual length" given as a list of numbers? [Clarity, Spec §FR-002] (reader tick00, 2026-12-24: right)
- [x] CHK007 Is "fits none of its places" clear about places with `once`, `loop`, `from=` and `skip=`? [Clarity, Spec §FR-002, Edge Cases] (reader tick00, 2026-12-24: right)
- [x] CHK008 Is it clear which lines "a line stands twice" leaves out, and why? [Clarity, Spec §FR-006, Assumptions] (reader tick00, 2026-12-24: right)

## Requirement consistency

- [x] CHK009 Does "is held" of AC-1 agree with "research repeats its test first" of AC-5? [Conflict, Spec §FR-009, FR-015] (reader tick00, 2026-12-24: right)
- [x] CHK010 Do `empty_bar` and `line_twice` agree with the bar rule of MG-4250 about the same `BAR` line twice? [Consistency, Spec §FR-005, FR-006] (reader tick00, 2026-12-24: right)
- [x] CHK011 Is the rule for a drum row that stops in the middle of a bar kept at a join? [Consistency, Spec §Edge Cases] (reader tick00, 2026-12-24: right)

## Acceptance criteria quality

- [x] CHK012 (opened again 2026-12-31: SC-006 names MG-5384 now; independent reader: yes, SC-006 can be counted and is carried by MG-5384, C:/GIT/MidiGenesis-tmp/closeout/reads-low-2-fixed-1231.md, section MG-4251, sha256 77b62974d6, and reads-low-3-fixed-1231.md, part 2, sha256 70e3f89516) Can each success criterion be counted? [Measurability, Spec §SC-001 to SC-006] (reader tick00, 2026-12-24: right)
- [x] CHK013 Does each check have a planted fault of its own? [Measurability, Spec §SC-002] (reader tick00, 2026-12-24: right)

## Public pages

- [x] CHK017 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-013] (reader tick00, 2026-12-24: right)

## Claims

- [x] CHK014 Do the requirements forbid every text that calls a joined song complete? [Coverage, Spec §FR-013] (reader tick00, 2026-12-24: right)
- [x] CHK015 Are examples of losses that the checks can't see asked for? [Completeness, Spec §FR-013] (reader tick00, 2026-12-24: right)
- [x] CHK016 Are research's figures quoted with their limits (chosen after the first results, tested on fresh songs)? [Assumption, Spec §Input] (reader tick00, 2026-12-24: right)
