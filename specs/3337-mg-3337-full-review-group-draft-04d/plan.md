# Implementation Plan: MG-3337 Pre-export warning of events at risk, by bar and voice

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new read-only command, `studio export preview --format mid|musicxml`. It collects what each target will lose or change, using
checks that already exist:
- MIDI: MG-3334 `exportRisks`;
- MusicXML: the writer's drops, the in-memory score's notation findings and the MG-2117 read-back losses.

Each item gets a bar, a beat and a voice. The voice follows the score writer's layer rule. About 3 h. The GUI is split off as
MG-3337b.

## Technical Context

**Language/Version**: C++20. The core part goes in mg_core (src/export), which is Qt-free. The command goes in src/cli/studio.
**Files read**:
- src/cli/studio/studio_smf_risks.cpp: the pattern for the command row, and cmdSmfRisks, which reads the branch head snapshot.
- include/midigenesis/midi/smf_located.h: ExportRisk, with track, pitch, bar, beat and tick.
- src/cli/main.cpp:1260: cmdScoreCheck. It writes the score in memory (toMusicXml), then runs scoreNotation (package.cpp:1335)
  and musicXmlLosses.
- include/midigenesis/export/musicxml_import.h: ScoreFinding {kind, part, partName, bar, detail}, with no voice.
- src/export/musicxml_import.cpp:
  - line 586: overfull_bar knows the `<voice>` text, but puts it only in the detail;
  - line 810: broken_tie has the open note's voice (Open.voice), but does not report it.
- src/export/package.cpp:486-488: the writer's voice rule (layer k at an onset is voice k+1). The drops (ExportDrop) carry
  track, tick and pitch, but no voice.

**Testing**:
- a Qt-free check program, tests/core_standalone/export_preview_check.cpp;
- CLI cases in a new tests/cli/studio/export/export_preview_cli.cmake.

**Generated files that change**: command-catalog.md and interface-index.json, with the new row.

## Constitution Check

- Qt-free core: PASS.
- Offline, no spend: PASS.
- Byte identity: PASS. ScoreFinding gains a field that toJson() and text() do not write, so the score-check and export-report
  bytes are unchanged (FR-006, T009).
- No metric row: none is needed.
- GUI to the studio window slot: MG-3337b, as a split.

## Design

1. **Voice of each note** (new, src/export/score_voices.cpp, declared in include/midigenesis/export/score_voices.h):
   `std::map<std::tuple<int,Tick,int,Tick>, int> scoreVoices(const Composition&)`, keyed by (track, start tick, pitch, length),
   with values from 1. The length is in the key, because a unison pair shares the other three. It applies the same rule as package.cpp:486-488:
   - group the onsets on the 1/32 grid;
   - inside a group, order by quantised length, longest first;
   - the n-th copy of a pitch within one length goes to layer n;
   - the voice is the layer plus 1.

   The score writer is not changed. T003 checks that the rule agrees with the writer on fixtures: every `<voice>` the writer
   emits, read back, equals scoreVoices. Notes equal in all four keys get the voice of the first.

2. **Voice in findings**: ScoreFinding gains `int voice = 0` as its last member. The aggregate initialisers keep working,
   package.cpp:1339 included. readMusicXml sets it:
   - overfull_bar: the `<voice>` text, read as a number, with 1 when it is empty;
   - broken_tie: Open.voice, or the written note's voice.

   toJson() and text() stay unchanged.

3. **Preview** (new, include/midigenesis/export/export_preview.h and src/export/export_preview.cpp):
   - `PreviewItem` and `Preview` as data-model.md defines them.
   - `Preview previewMidi(const Composition&)`: one item per `midi::exportRisks` risk.
     - kind is the risk id;
     - scope `note`, or `track` for smf.tuning_gap;
     - part is track+1, or 0 for the conductor;
     - voice comes from scoreVoices, keyed by (track, tick, pitch), and is 0 when there is no pitch.
   - `Preview previewScore(const Composition&, const MusicXmlReport&)`. Its items are:
     - every drop: scope `note` when it has a tick and a pitch, `bar` when it has a tick, `track` when it has a track, and
       `score` otherwise;
     - every scoreNotation finding: scope `bar`, with its voice;
     - every musicXmlLosses loss.

     Bar and beat come from `song.timeMap` (tickToBar) when there is a tick, and from the finding's bar otherwise.
   - Sorting follows FR-005. The counts are taken per kind, and the outcome is `clean` when there are no items, otherwise
     `at_risk`.
   - `previewScore` takes the score as an argument. The overrun-measure and dangling-tie rows can then be tested with a planted
     score, because the writer itself never writes an overfull bar or an open tie (research R2).

4. **Command** (new, src/cli/studio/studio_export_preview.cpp, `addExportPreviewCommand`, registered in
   studio_commands.cpp next to addSmfRisksCommand):
   - read the branch head as cmdSmfRisks does;
   - format `mid`: previewMidi;
   - format `musicxml`: toMusicXml in memory, then previewScore;
   - any other format: exit 2, `studio.usage.format`;
   - the reply has the schema `mg.export.preview/1`, target, outcome, counts, items and text;
   - side effect `read`, exit codes {0,1,2,3,4,5,6,7}; a writer error is exit 6, as for score-check.

## Project Structure

```text
include/midigenesis/export/score_voices.h, src/export/score_voices.cpp (new)
include/midigenesis/export/export_preview.h, src/export/export_preview.cpp (new)
include/midigenesis/export/musicxml_import.h, src/export/musicxml_import.cpp (ScoreFinding.voice)
src/cli/studio/studio_export_preview.cpp (new), studio_core.h, studio_commands.cpp
tests/core_standalone/export_preview_check.cpp (new), tests/core/CMakeLists.txt
tests/cli/studio/export/export_preview_cli.cmake (new) and its registration
```
