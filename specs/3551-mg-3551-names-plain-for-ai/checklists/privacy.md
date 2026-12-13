# Privacy checklist: requirements quality

**Purpose**: Check that the cleaning of names is stated so that it can be judged
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Are all places named where a name enters the text for the AI? [Completeness, Spec FR-001]
- [X] CHK002 Is the longest name a number? [Clarity, Spec FR-001]
- [X] CHK003 Is the order of replacing secrets and cutting stated? [Clarity, Spec FR-003]
- [X] CHK004 Is stated that notes and the song's own names stay? [Completeness, Spec FR-004]
- [X] CHK005 Is the case of an empty result covered? [Edge Case, Spec Edge Cases]
- [X] CHK006 Is the person's choice to withhold names kept? [Consistency, Spec FR-005]
- [X] CHK007 Can "plain names change nothing" be measured? [Measurability, Spec SC-002]

## Review 2026-12-13

Each item was read against spec.md and plan.md.

- CHK001: Met: overview, chosen part, critic's summary; the tools' JSON is excluded with a reason. CHK002: Met: 200 bytes. CHK003: Met
- CHK004: Met. CHK005: Met: role and number. CHK006: Met. CHK007: Met: letter for letter

## Second review 2026-12-13

All items were unticked and read again, against every place in src/ai and src/orchestration where a name of a song enters a request.

- [X] CHK008 Is stated why names in a request for a region are left as they are? [Completeness, Spec Assumptions]

Found: CHK001 was not met. The request for a region (src/orchestration/region_instructions.cpp) was not named in the spec; it is an assumption
now. The other items are met.

## Part 2: the requests that are really sent (2026-12-13)

- [X] CHK009 Are the requests named that the program really sends? [Completeness, Spec FR-007]
- [X] CHK010 Is stated what the default instruction may hold? [Clarity, Spec FR-006]
- [X] CHK011 Is there a longest length for each kind of text? [Clarity, Spec FR-007]
- [X] CHK012 Is stated what happens when two cleaned names are equal or empty? [Edge Case, Spec FR-008]
- [X] CHK013 Is stated how an answer finds its track, and what happens to a name nobody has? [Completeness, Spec FR-008]
- [X] CHK014 Is stated that requests for plain names do not change? [Measurability, Spec FR-009]
- [X] CHK015 Is a withheld name covered in its cleaned form? [Coverage, Spec FR-010]
- [X] CHK016 Are the exceptions named (the plan text, the person's own words)? [Scope, Spec Assumptions]
- [X] CHK017 Is an answer that comes in after a track was renamed covered? [Edge Case, Spec Edge Cases]

Review 2026-12-13, each item read against the spec: CHK009 to CHK011 and CHK014 to CHK016 met as written. CHK012 was met only after the edge case of a
track without a name was told apart from the overview's rule. CHK013 met: an unknown name is refused as before (contracts/sent-names.md). CHK017 was
not met; the edge case of a renamed track was added.
