# Implementation Plan: Joining a continued song never drops a section (MG-4199)

**Branch**: `feat/mg-4182-one-reading` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4199-mg-4199-join-never-drops-a-section/spec.md`

## Summary

The code was written before this plan, because the damage test of MG-4182 needed the fix; the plan describes it. One part is missing: in a
run without `allow_continuation` the song is right, but its record does not say that an earlier reply was set aside. The step that looks for
lines written twice holds the cell as soon as a `SECTION` line is among them. Before that step, both join functions ask whether the last
reply writes the whole answer again. If it does, that reply is taken alone under the rule `restart`.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: mg_core only; no Qt, no network

**Storage**: run folders with an unchanged layout; the record names a restart (see [data-model.md](data-model.md))

**Testing**: core.factory_run (tests/core_standalone/factory_run_check.cpp), core.factory_seam_damage
(tests/core_standalone/factory_seam_damage_check.cpp)

**Target Platform**: Windows x64 is of record; Linux and macOS build the same core

**Project Type**: core library and CLI

**Performance Goals**: no extra chart reads; one more comparison of first words for each repeated line

**Constraints**: nothing is sent again; stored replies and old records do not change; invented charts in the tests

**Scale/Scope**: two source files, two test files, the command reference, one amendment

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I, native toolchains and Qt-free core: only mg_core changes, and it links no Qt. PASS
- II, offline and deterministic: joining reads stored text only and gives the same result each time. PASS
- V, proportionate and honest verification: a test fails with the earlier rule (task T004), and the damage test counts the outcome. PASS once
  both have run
- VI, no unsupported claims: the rule says what it cannot know, namely whether a section was meant twice. PASS
- VII, provenance: replies set aside are named in the record; no text of a real song is in the tests. PASS
- Durable composition and human control: a held song stays stored, and a person can accept it. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4199-mg-4199-join-never-drops-a-section/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/join-outcomes.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/ai/factory/factory_join.cpp                       findRepeat: the hold; restartsReply: the restart; joinTurns and joinContinued ask it
src/ai/factory/factory_run.cpp                        the record of a restart in a run without `allow_continuation` (not written yet)
docs/cli/README.md                                    the rules `restart` and the hold in plain words
specs/3912-mg-3912-factory-reply-truncated/amendments/002.md   FR-028 without "section lines"
tests/core_standalone/factory_run_check.cpp           the cases of Stories 1 to 3
tests/core_standalone/factory_seam_damage_check.cpp   undamaged cuts stay whole (shared with MG-4182)
```

**Structure Decision**: one place decides about repeated lines for both join functions, so FR-003 needs no second rule.

## Complexity Tracking

None.
