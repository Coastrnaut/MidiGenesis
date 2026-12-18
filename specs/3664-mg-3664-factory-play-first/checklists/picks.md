# Picks Requirements Checklist: Song factory listen-first picks (MG-3664)

**Purpose**: Requirements-quality review of eligibility, rule determinism, no deletion, the out-repo guard, the honest READ ME and the CLI
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all eligibility conditions (record present, clean check, delivered state, matching MIDI) stated? [Completeness, Spec FR-001, FR-004]
- [x] CHK002 Is every skip reason named, with a fixed vocabulary? [Completeness, Spec FR-001, FR-004, data-model]
- [x] CHK003 Are all outputs of the pick (copies, READ ME, playlist, picks.json) specified with names and formats? [Completeness, Spec FR-005]
- [x] CHK004 Is the content of picks.json (rule, weights, candidates, skipped, picks) defined? [Completeness, data-model]

## Requirement Clarity

- [x] CHK005 Is the distance defined numerically (tempo span 40, unit per differing category, bounded)? [Clarity, Spec FR-003]
- [x] CHK006 Are the start song and the tie-break defined so that one answer exists? [Clarity, Spec FR-003]
- [x] CHK007 Is the source of each fact (which step, which header field, fallback) explicit? [Clarity, Spec FR-002]
- [x] CHK008 Is the file-name rule for TITLE defined, including unsafe characters and length? [Clarity, Spec FR-005]
- [x] CHK009 Is "unknown" defined as its own category value for missing facts? [Clarity, Spec FR-002]

## Requirement Consistency

- [x] CHK010 Are the refusal codes the same in the spec, the contract and the CLI requirement? [Consistency, Spec FR-009, contracts/pick.md]
- [x] CHK011 Does "most different, not best" agree between the clarifications, FR-007 and the READ ME wording? [Consistency, Spec Clarifications, FR-007]
- [x] CHK012 Is the default N (20) and the range (1..200) the same everywhere? [Consistency, Spec FR-009, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK013 Is determinism measurable (same pinned cells, twice; equal bytes)? [Measurability, Spec SC-001, FR-008]
- [x] CHK014 Is "nothing is deleted" measurable (the run's file count only grows)? [Measurability, Spec SC-002]
- [x] CHK015 Are the three READ ME statements given as exact sentences that a test can match? [Measurability, Spec Clarifications, SC-004]

## Scenario and Edge Case Coverage

- [x] CHK016 Are zero eligible songs and N larger than the eligible count both covered? [Coverage, Spec Edge Cases]
- [x] CHK017 Is a repeated pick (earlier picks present, numbered folders) covered? [Coverage, Spec FR-006]
- [x] CHK018 Is a tampered or missing MIDI file covered? [Coverage, Spec FR-004, SC-003]

## Non-Functional and Safety

- [x] CHK019 Is the write boundary stated (run folder only, MidiGenesis-out refused, decision 208)? [Security, Spec Clarifications, Edge Cases]
- [x] CHK020 Are "no clock, no network, no quality claim" stated as requirements? [Non-Functional, Spec FR-007, FR-008]

## Notes

- CHK008 and CHK010 were fixed in the spec during review (TITLE rule; full refusal list in FR-009).
