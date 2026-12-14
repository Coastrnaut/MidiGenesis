# Implementation Plan: MG-3561 locked bars in the song workspace

**Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

MG-3558 holds the rule "locked bars are heard as before" in `src/orchestration/lock_check.cpp`. This feature makes that rule callable on its own, asks it wherever a new change reaches the song workspace, and leaves it out for undo, redo and restore. A second small part gives sections a place ("Chorus, bar 17") and uses it where a name is taken for a section to lock, unlock or guard.

## Technical Context

**Language**: C++20; the rule is in mg_core (no Qt, no files, no network). **Storage**: unchanged; no new field in versions or in the stored list of locks. **Testing**: CTest programs, written and compiled, not run before the one full run. **Platforms**: Windows, Linux, macOS. **Performance**: the rule walks the tempo, metre and key changes and the controllers once per lock; no lock, no work.

## Constitution Check

- Core without Qt: the rule and the place of a section stay in mg_core. Pass.
- Locks and the person's approval: strengthened; only the person locks and unlocks. Pass.
- Refusals leave nothing behind: checked before a branch, proposal or version is written. Pass.
- No provider call, no new dependency, no new file format. Pass.

After the design: no change.

## Design

### D1 One rule, two ways to ask

`checkHeardAsBefore(before, after, exempt, controllers)` in `lock_check.h` returns ok or the code `locks.refused` with the text of MG-3558 for locked bars that are only heard differently. `checkLocksBeforeSaving` uses the same inner functions (`enteringChanges`, `timingChange`, `lockedBars`, `advice`). `lockViolations` stays as it is: it answers "is locked material changed", and replay, the diff and the old refusals rely on it.

### D2 Where it is asked

Each place asks `lockViolations` first, with its old words, then `checkHeardAsBefore` under its own code.

| Place | File | Code |
|---|---|---|
| every stored change except undo, redo, restore | `src/workspace/service.cpp` | `ws.service.locked` |
| a lock change that also changes how the bars are heard | same | `ws.service.lock_change_content` |
| manual edit of a version (MIDI brought back in) | `src/workspace/envelope.cpp` | `ws.envelope.locked` |
| plain merge (added by another agent, see D8) | `src/workspace/selective_merge.cpp` | item `locked`, then `ws.merge.locked` |
| resolved merge | `src/workspace/merge_conflicts.cpp` | `ws.merge.locked` |
| a role's stored result | `src/workspace/request_journal.cpp` | `ws.journal.invalid` |
| workbench and `mgl.compile_candidate` draft | `src/workspace/workbench_bridge.cpp` | `ws.service.locked` |
| role state (not when it goes back to an earlier state) | `src/orchestration/state.cpp` | `orch.state.lock_violation` |
| role results and staged proposals | `src/orchestration/result_ingestion.cpp` | `ingest.lock` |
| dry run of a specialist | `src/orchestration/specialists/specialist_util.cpp` | failure text |
| song tools of a role | `src/orchestration/song_tools.cpp` | `mgl.tx.locked_track` |
| template preview and alternative | `src/arrange/templates.cpp`, `template_alternative.cpp` | `template.locked` |
| recorded take, repair | `src/midi/recording.cpp`, `src/shell/findings_repair.cpp` | none needed: they change notes only |

### D3 Going back

The service already knows undo, redo and restore (`isRestoreKind`). For these the new question is not asked. The role state does the same when it goes back to an earlier state.

### D4 A lock change

The bars it unlocks are taken from the base version. With the lock marks of the base put on the proposed song, the question is asked again without exemptions. If it fails, the step changed content as well and is refused as today.

### D5 Two sections of one name

- `sectionLockChanges(before, after)` in `state.h` lists the sections that are equal but for the lock: cleared and set. Its keys have the form `sectionat:17:Chorus`. They are compared, never stored; the stored list of locks keeps names only.
- The service and the bridge add them to the question "does this change locks", and the cleared ones to the exemptions of `lockViolations` and of the new rule.
- `withLockMarksOf` takes the lock from the section of the same name, first bar and length; only when there is none, from the one section of that name.

### D6 The place of a section

`findSection(song, text)` in a new core file returns the one section, or the codes `section.none` and `section.several` with a text that lists "Chorus, bar 5; Chorus, bar 17". Order: an exact name that fits one section; then "NAME, bar N". Used by the lock edit in `state.cpp`, by `studio_edit.cpp` and by `evolution_tools.cpp`. The outline of the composer workbench counts plan sections from bar 1 on and matches name and bar.

### D7 What the person reads

`describeLockViolations` and the old texts stay. The new text is the contract of MG-3558 with "unlock it, change and lock again".

### D8 Merges

The merged song is the target's song with the items that were taken, so tempo, metre and key never change. What can change is a track item, which holds the controllers, bends and the instrument. New function in `lock_check.h`:

`bool trackHeardOtherwise(const Composition& current, const Track& incoming);`

It is true when putting the incoming track's settings and controllers (not its notes) on the track of the same id lets locked bars of `current` be heard differently, or changes controllers inside them.

`src/workspace/selective_merge.cpp` was being edited for MG-3559; after its fixes were merged (integ c6ab97a3f) the lead gave the two calls back to this feature, and they are in:

1. In `selectiveMerge`, step 1 "Track headers", the last argument of `decide(MergeItemKind::Track, ...)` becomes
   `(c.track && c.track->locked) || controlsLocked || (c.track && i.track && orch::trackHeardOtherwise(current.score, *i.track))`.
   `conflictRows` then offers "keep current" only, because the reason is "locked".
2. In step 5, directly after the `orch::lockViolations(current.score, out.proposed.score)` check:
   `if (auto st = orch::checkHeardAsBefore(current.score, out.proposed.score); !st.ok()) return Error{"ws.merge.locked", st.error().message};`
   with `#include "midigenesis/orchestration/lock_check.h"`.

Limit: a track's name, instrument, volume setting and controllers are one merge item, so "keep current" keeps them together.

## Project Structure

```text
include/midigenesis/orchestration/lock_check.h   checkHeardAsBefore
src/orchestration/lock_check.cpp                 the rule, shared
include/midigenesis/core/section_place.h         findSection, sectionPlace
src/core/section_place.cpp
src/workspace/*, src/orchestration/*, src/arrange/*   the places of D2
src/cli/studio/studio_edit.cpp, src/mcp/tools/evolution_tools.cpp, src/gui/composer_workbench.cpp
tests/core_standalone/locked_bars_workspace_check.cpp   new
tests/core_standalone/section_place_check.cpp           new
docs/cli, docs/mcp                                one sentence each
```

## Risks

- A test that expects a change under a locked section to pass would fail. Every test with a locked section and a tempo, metre or key change is searched and listed in the spec before the code changes.
- `lockViolations` takes exemptions by name; with two sections of one name the place is needed. The label key stays valid when the name fits one section.
