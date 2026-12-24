# Removal Safety Checklist: Build output of finished or idle work folders goes with one command

**Purpose**: Are the requirements on what is never removed complete, clear and testable?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written, not that it is built. Boxes stay open for a reader
who did not write the spec.

## Requirement Completeness

- [x] CHK001 Is each kind of work that must keep a tree (changed files, unknown files, unfinished merge) named? [Completeness, Spec §FR-006] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-006 (spec.md:127) names all three
- [x] CHK002 Are all protected names listed in one place, with upper and lower case settled? [Completeness, Spec "Words used here"] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): case was settled only for "holdout" (the script ignores case for all, idle_builds.cmake:55-72), and an entry called "gate" inside a tree was undecided; the definition now says upper or lower case for all, the work folder names only at the top level, inside a tree only "holdout" names (lead 2026-12-23), and FR-010 says the same; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): "Words used here" (spec.md:19-21) lists all names, says upper or lower case for all and that inside a tree only "holdout" counts; FR-010 (:136) says the same; the list equals the script's (gate 2, cmake/idle_builds.cmake:45, compared in small letters :62-76).
- [x] CHK003 Is it said what happens to a tree while nobody knows who holds a build token? [Completeness, Spec §FR-008] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-008 (spec.md:130): every tree is kept while a held token has no record
- [x] CHK004 Is it said what stays when a folder cannot be judged at all? [Completeness, Spec §FR-014] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-014 (spec.md:142)
- [x] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-015] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-015 (spec.md:144); docs/guides/build.md:417-428 says it

## Requirement Clarity

- [x] CHK006 Is "used" defined by named events, and are both times given as numbers? [Clarity, Spec §FR-004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:123) names five events and 2 hours / 3 days
- [x] CHK007 Is "merged" defined so that a branch made a moment ago does not count? [Clarity, Spec §FR-004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:123) 'has moved since it was made', US1/AC4 (spec.md:63)
- [x] CHK008 Is it clear which folders under `build/` are build trees and which are not? [Clarity, Spec §FR-012] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-012 (spec.md:138)
- [x] CHK009 Is it clear that a protected entry is neither opened nor counted below its top? [Clarity, Spec §FR-010] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-010 (spec.md:135)

## Requirement Consistency

- [x] CHK010 Do FR-010 (the rest goes) and User Story 3, scenario 6 say the same about a tree with a protected entry? [Consistency] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-010 (spec.md:135) and US3 scenario 6: entry stays, rest goes, the line counts it
- [x] CHK011 Do the refusals during a gate and a quiet stretch agree between FR-013 and the edge cases? [Consistency] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-013 (spec.md:140) and the edge on a quiet stretch agree

## Acceptance Criteria Quality

- [x] CHK012 Can each "never" rule be tested with one planted case that fails without the rule? [Measurability, Spec §SC-002] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): SC-002 (spec.md:158) demands one planted case per rule
- [x] CHK013 Is "the list and the removal agree" measurable? [Measurability, Spec §SC-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): SC-003 (spec.md:160)

## Scenario Coverage

- [x] CHK014 Is the recovery after a removal that was broken off specified? [Coverage, Spec User Story 2] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US2: a removal broken off is finished by the next run
- [x] CHK015 Is it specified what the person sees when something could not be removed? [Coverage, Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edge 'A file that cannot be removed': rest goes, number left, error at the end
- [x] CHK016 Is a host that cannot see running programs covered? [Coverage, Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edge 'A host on which running programs cannot be recognised': list yes, deletion refused

## Dependencies & Assumptions

- [x] CHK017 Is the assumption that nobody keeps songs or scripts inside a build tree stated, so that a reader can object? [Assumption, Spec Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): first assumption
- [x] CHK018 Is the boundary to removing work folders and branches stated? [Boundary, Spec Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-012 (spec.md:138) and the assumption on `git worktree remove`
