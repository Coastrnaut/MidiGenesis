# Limits checklist: requirements quality

**Purpose**: Check that each limit has a value, a unit and a message
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Are all limits listed with their values? [Completeness, Spec Background, FR-001]
- [X] CHK002 Is it defined what is shown when the true value is unknown? [Clarity, Spec Edge Cases]
- [X] CHK003 Is the time bound a number with its conditions? [Measurability, Spec FR-005]
- [X] CHK004 Is it stated that no limit is weakened? [Consistency, Spec FR-004]
- [X] CHK005 Are the places where the message appears named? [Coverage, Spec FR-003]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: size, tracks, events, messages, time; units in the data model
- CHK002: Met: "more than" for events
- CHK003: Met: 200,000 notes in 16 tracks, 60 seconds, release build
- CHK004: Met
- CHK005: Met: Studio, command line, import into a song folder
