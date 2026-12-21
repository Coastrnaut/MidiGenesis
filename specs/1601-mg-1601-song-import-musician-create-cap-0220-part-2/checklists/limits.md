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
- CHK002: Met: "at least" one over the limit for events
- CHK003: Met: 200,000 notes in 16 tracks, 60 seconds, release build
- CHK004: Met
- CHK005: Met: Studio, command line, import into a song folder

## Second review 2026-12-13

All items unticked in thought and read again against the spec, then the code and the test.

- CHK001, CHK002, CHK004: Met; the test meets each of the six limits from just above, and none of the values in the reader changed.
- CHK003: Met as a requirement; the number itself is unproven until it is measured (T004; measured on 2026-12-21, see quickstart.md).
- CHK005: Met; the lane commands show the same message since amendment 002 of MG-2234. The Studio's own words are read in the code, not tested.
