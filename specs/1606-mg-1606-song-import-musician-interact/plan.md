# Implementation Plan: A one-track MIDI file opens as separate parts, or says what it could not separate

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The split by channel and the role guess exist (src/midi/smf.cpp pass 2). Add one import warning, `import.channel_instrument_change`, for a channel
that changes to a different instrument at a later tick than its first note; print it one line each in `midigenesis_ws import`; add the acceptance test
`backlog.cap_0221.ac01_separate_format_0_midi_import_track`. The song is unchanged; only the report gains warnings.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (Qt-free): src/midi, src/workspace | **Storage**: none changed
**Testing**: CTest; new slot `format0_split` in tests/core_standalone/song_open_check.cpp, registered in tests/workspace_import.cmake
**Target Platform**: Windows x64, Linux, macOS CI | **Project Type**: desktop app plus CLI
**Performance Goals**: one extra pass over each part's program changes (linear) | **Constraints**: offline; score bytes unchanged
**Scale/Scope**: 3 source files, 1 test file, 1 test registration, 1 doc table row

## Code read

- src/midi/smf.cpp:869-967 pass 2: per file track, `byChannel[ch]` collects notes and controls; a tick-0 first program sets `tr.program`
  (line 927-928), every other program change is a `ControlType::ProgramChange` control; roles come from `markedRole(...).value_or(inferRole(ch,
  tr.program))` (line 961); names are `name + " ch" + (ch+1)` when a file track gives more than one part (line 962).
- src/midi/smf.cpp:666-679 `inferRole`: channel 10 drums; instrument ranges otherwise (0-7 piano, 32-39 bass ...).
- src/midi/smf.cpp:1013-1016 `isPlausibilityWarning`; 1018 `describeImportWarning` gives `<code> at track <N> tick <T>: value <V>; <message>`.
- include/midigenesis/midi/smf.h:152-158 `ImportWarning{code, message, track, tick, value}`.
- src/workspace/legacy_import.cpp:157-166: plausibility warnings one line each via `describeImportWarning`; open notes as `code: message`; every
  other code summed as `code xN`.
- src/midi/song_open.cpp:69-73 `isOpenNote` list (not touched).
- src/gui/mainwindow.cpp:2222-2224: the studio status message shows only open notes; showing the new warning there is a src/gui change.
- docs/cli/README.md:2795-2806: table of placed import warnings.

## Design

1. smf.h: `inline constexpr const char* kChannelInstrumentChange = "import.channel_instrument_change";` and
   `bool isPlacedImportWarning(const std::string& code);` (plausibility codes plus the new one).
2. smf.cpp, in the `for (auto& [ch, tr] : byChannel)` loop before `sortEvents`: `first` = earliest note start of the part (skip parts with no
   notes); `current` = `tr.program`; walk the ProgramChange controls by tick; for each with `tick > first` and `value != current` push
   `{kChannelInstrumentChange, "channel <ch+1> changes instrument; its notes stay in one part", ti, tick, "instrument <current+1> -> <value+1>"}`;
   set `current = value` for every change (a change before `first` updates `current` silently).
3. legacy_import.cpp:159-162: use `isPlacedImportWarning` where `isPlausibilityWarning` is used, so the new code is printed one line each and not
   summed.
4. docs/cli/README.md: one row for the new code in the placed-warnings table.

The score is not touched, so stored projects, hashes and replays stay the same (FR-005).

## Constitution Check

- Qt-free core: changes in src/midi and src/workspace only. PASS. Stored projects replay unchanged; no stored field. PASS.
- Offline, no provider, no spend; no metric registry rows. PASS. Single workspace service untouched. PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/midi/smf.h                 # kChannelInstrumentChange, isPlacedImportWarning
src/midi/smf.cpp                               # the warning in pass 2; isPlacedImportWarning
src/workspace/legacy_import.cpp                # one line each
tests/core_standalone/song_open_check.cpp      # slot format0_split
tests/workspace_import.cmake                   # backlog.cap_0221.ac01_separate_format_0_midi_import_track
docs/cli/README.md                             # table row
```

## Splits

- Studio display (src/gui/mainwindow.cpp:2223, show the warning in the import status message): split to the studio window slot; not in this
  feature's core part. Core part estimate about 2 h; no further split.

## Complexity Tracking

None.
