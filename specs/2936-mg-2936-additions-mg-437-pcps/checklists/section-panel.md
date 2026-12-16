# Section panel requirements

**Purpose**: Check that refusal, preview and reach are fully specified
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Is it stated what may not change after a refusal? [Completeness, Spec FR-001, SC-001]
- [X] CHK002 Is the person told which track is locked? [Completeness, Spec US1 scenario 1]
- [X] CHK003 Is the allowed case beside the lock defined? [Coverage, Spec US1 scenario 2]
- [X] CHK004 Is "reachable" defined? [Clarity, Spec Assumptions]
- [X] CHK005 Is "collapsed" defined? [Clarity, Spec Assumptions]
- [X] CHK006 Is it stated what folding does to a preview? [Coverage, Spec Edge Cases, FR-004]
- [X] CHK007 Are the display scales named? [Coverage, Spec Edge Cases]
- [X] CHK008 Do the names Apply and Commit agree through the spec? [Consistency, Spec Input, Clarifications]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: the song and the number of history steps.
- CHK002: Met: the text names the drum track.
- CHK003: Met: notes stay in place.
- CHK004: Met: one command to open, scrolling inside the panel, seen in full.
- CHK005: Met: folded with the right panel area.
- CHK006: Met: nothing.
- CHK007: Met: those of the layout test.
- CHK008: Met: Commit is the Apply of the record.

## Second review 2026-12-13

All items were unticked and read again, with both new test slots and src/gui/section_edit_panel.h at hand. All eight are met: the refusal, the named
track, the allowed case, "reachable", "collapsed", folding, the scales (those of the layout test) and Apply = Commit are in the spec, and the slots check them.
