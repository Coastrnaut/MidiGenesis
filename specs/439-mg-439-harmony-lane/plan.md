# Implementation Plan: MG-439 Harmony lane

**Branch**: worktree branch (spec dir `439-mg-439-harmony-lane`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

The harmony lane is a read model computed from one song version. Harmony edits are pure functions over a copy of the song,
previewed and then committed. Both live in the Qt-free `arrange` module.

Every chord edit names its chord with a `ChordRef` (index, start, duration, symbol and song fingerprint). Preview and
commit refuse a reference whose fingerprint or chord identity no longer matches the song (`harmony.stale_reference`).
Commit also refuses a song that changed since the preview (`harmony.stale_preview`).

Symbol edits reuse the existing MG-111 `edit::setChordSymbol`. That function parses the symbol, refuses locked chords,
clears the Roman numeral and returns the authorized regeneration region. The studio commits through
`StudioDocument::apply` as one undo step (MG-327 seam).

- **Core**: `include/midigenesis/arrange/harmony_lane.h`, `src/arrange/harmony_lane.cpp` (`mg::arrange`)
  - `std::string keyName(const KeySignature&)` returns, for example, "D minor".
  - `KeySignature keyAtBar(const Composition&, int bar)` returns the latest key change at or before the bar, otherwise the
    song key.
  - `struct ChordItem { index, start, end, MusicalPosition pos, int lengthBeats (-1 = not whole beats), symbol, roman, key, keyName, locked, overlaps, zeroLength, description }`
  - `struct KeyItem { int bar; KeySignature key; std::string name; bool initial; }`
  - `struct HarmonyLane { std::string fingerprint; std::vector<ChordItem> chords; std::vector<KeyItem> keys; std::string text() const; }`
  - `HarmonyLane buildHarmonyLane(const Composition&)` lists chords in time order (start, then index) and computes
    positions with `TimeMap::positionAt`.
  - `struct ChordRef { std::size_t index; Tick start; Tick duration; std::string symbol; std::string fingerprint; }`
    and `Result<ChordRef> chordRef(const Composition&, std::size_t index)`.
  - `enum class HarmonyEditKind { SetSymbol, SetSpan, AddChord, DeleteChord, SetLock, SetKeyChange, RemoveKeyChange }`
  - `struct HarmonyEdit { kind; ChordRef ref; std::string symbol; int bar, beat, lengthBeats; bool locked; KeySignature key; }`
    Here `bar` and `beat` are 0-based and the beat is the meter's denominator unit.
  - `struct HarmonyPreview { std::string baseFingerprint, label, summary; Composition result; edit::Region region; }`
  - `Result<HarmonyPreview> previewHarmonyEdit(const Composition&, const HarmonyEdit&)` and
    `Status commitHarmonyEdit(Composition&, const HarmonyEdit&, const std::string& expectedFingerprint)`.
- **GUI**: `src/gui/harmony_lane_panel.{h,cpp}` provides `HarmonyLanePanel(StudioDocument*)`. It is not docked.
  - The list `harmonyLaneList` holds chord rows and key rows, shown as text.
  - The inspector has `harmonyEditKind`, `harmonySymbol`, `harmonyBar`, `harmonyBeat`, `harmonyLength`, `harmonyLock`,
    `harmonyKeyTonic` and `harmonyKeyScale`.
  - Buttons: `harmonyPreview` and `harmonyCommit`.
  - Output: `harmonySummary` and `harmonyStatus`.
  - Selecting a chord row captures a `ChordRef`. Any document change rebuilds the lane, drops the pending preview, and
    keeps the selection only when the same chord identity still exists.

## Technical Context

**Language/Version**: C++20 /W4 /WX; Qt 6 Widgets for the panel only
**Testing**:
- `tests/core_standalone/harmony_lane_check.cpp` (`core.harmony_lane`):
  - lane positions and keys against an independent oracle on a 4/4 to 3/4 fixture with a key change
  - each edit kind: preview equals commit, undo is exact, notes/tracks/sections/tempo are byte-identical
  - stale references for deleted, moved and re-symbolled chords and for unrelated changes
  - locked refusals and allowed lock/unlock
  - invalid symbol, position, length and key; replacing a key change at the same bar
  - an overlap created by an edit is refused
- `tests/gui/test_harmony_lane_panel.cpp`: names, keyboard preview and commit, stale after an outside edit, locked refusal

**Constraints**: no schema change. Chord and key structures already exist.

## Constitution Check

- II: Qt-free core. Pass.
- IV: locks fail closed. Pass.
- V: test-first, Release and core builds. Pass.
- Studio 2.0: single mutation path, stale refusal, no second score (the lane is rebuilt from the song). Pass.

## Project Structure

```text
include/midigenesis/arrange/harmony_lane.h, src/arrange/harmony_lane.cpp (new)
src/gui/harmony_lane_panel.{h,cpp} (new, not docked)
tests/core_standalone/harmony_lane_check.cpp, tests/gui/test_harmony_lane_panel.cpp, tests/arrangement.cmake
docs/round3/research/mg-439-harmony-lane.md; S572 (MusicXML 4.0 harmony element)
docs/round3/ux/capability-map.md
```
