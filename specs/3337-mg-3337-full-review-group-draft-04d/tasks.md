# Tasks: MG-3337 Pre-export warning of events at risk, by bar and voice

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/export-preview.md, quickstart.md

**Feature regex**: `^(backlog\.mg3337\.|cli\.studio_export_preview$)`.

**Touched-area regexes** (cycle-time rule 2):
- `^(cli\.score_check|cli\.r7_smf|cli\.studio_export|cli\.studio\.|test_smf_located|core\.musicxml_|export\.musicxml_xsd)`;
- `ctest --preset agent-ninja-product`, because tests/ and CMake files change.

**Planted faults** (each must make its check fail):
- `voice-off-by-one`: scoreVoices starts at 0;
- `unison-merged`: both notes of a unison pair get voice 1;
- `drop-skipped`: the drops of the score writer are not added to the preview;
- `spurious-clean`: a clean fixture reports an item from a no-op drop;
- `file-written`: the command writes a file into the work folder.

**Generated files**: command-catalog.md and interface-index.json, regenerated in T010.

## Phase 1: Setup

- [ ] T001 Add `int voice = 0;` as the last member of ScoreFinding in include/midigenesis/export/musicxml_import.h.
  - In src/export/musicxml_import.cpp, set it for overfull_bar (line 586: the `<voice>` text as a number, 1 when empty) and for
    broken_tie (line 810: Open.voice, or the written note's voice).
  - Leave toJson() and text() unchanged, and keep the aggregate initialiser at src/export/package.cpp:1339 compiling.

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/export/score_voices.h and src/export/score_voices.cpp with
  `std::map<std::tuple<int, Tick, int, Tick>, int> scoreVoices(const Composition&)`, keyed by (track, start, pitch, length),
  values from 1. The length is part of the key, because the two notes of a unison pair share track, start and pitch.
  Apply the rule of package.cpp:486-488:
  - group onsets on the 1/32 grid (q = max(1, div/8));
  - order lengths longest first;
  - the n-th copy of a pitch within one length goes to layer n;
  - voice = layer + 1.

  Notes equal in all four keep the voice of the first of them (they are one sound to both targets).
- [ ] T003 In tests/core_standalone/export_preview_check.cpp, add case `voices_match_writer`. For three fixtures (a unison pair
  with different lengths, a chord with mixed lengths, a single line), write the score with toMusicXml, collect each `<note>`'s
  `<voice>` by (part, start, pitch), and require scoreVoices to give the same numbers. The planted faults `voice-off-by-one`
  and `unison-merged` must fail this case.

## Phase 3: User Story 1 - bars and voices at risk (P1)

- [ ] T004 [US1] Create include/midigenesis/export/export_preview.h and src/export/export_preview.cpp, with PreviewItem and
  Preview exactly as data-model.md defines them:
  - `scope: note|bar|track|score`;
  - `voice: from 1, or 0 when the item belongs to no voice`;
  - `outcome: clean or at_risk`;
  - `items: ordered by bar, beat, part, voice, kind, pitch`.

  Also add `Json previewJson(const Preview&)` and the text line of contracts/export-preview.md.
- [ ] T005 [US1] Implement `previewMidi(const Composition&)` in src/export/export_preview.cpp. Make one item per
  `midi::exportRisks` risk:
  - part is track+1;
  - voice comes from scoreVoices at (track, tick, pitch, length), where the length before the writer is from - tick for
    smf.overlap_shortened (smf_located.h:46) and the song note's own length for smf.overlap_moved; it is 0 when the pitch is -1;
  - scope is `track` for smf.tuning_gap and `note` otherwise.
- [ ] T006 [US1] Implement `previewScore(const Composition&, const MusicXmlReport&)` in src/export/export_preview.cpp, using
  the drops, scoreNotation(report.xml) and musicXmlLosses(song, report.xml):
  - scope by the rule of plan Design 3;
  - bar and beat from song.timeMap.tickToBar when there is a tick, otherwise the finding's bar.
- [ ] T007 [US1] In export_preview_check.cpp, add one case per source ask and draft row:
  - `ac1_unison_midi` (CX014-0183): the MIDI item at bar 3 names the voice that scoreVoices gives the note the risk changes
    (1 for the longer note, 2 for the shorter one), and the MusicXML preview names the same note with the same voice;
  - `ac2_tempo_after_end` (CX014-0216): tempo_change, scope score, voice 0;
  - `row_overrun_bar`: a planted score with voice 2 overfull in bar 12 gives overfull_bar, bar 12, voice 2;
  - `row_dangling_tie`: a planted score with an open tie at bar 20, voice 1 gives broken_tie, bar 20, voice 1.

## Phase 4: User Story 2 - per-field counts and a clean result (P1)

- [ ] T008 [US2] In export_preview_check.cpp, add these cases:
  - `ac3_counts` (CX016-0252): a song with controllers, velocities and a tempo change gives counts that add up to the number of
    items;
  - `ac2_drums`: a drum track's items name their part and bar on both targets;
  - `row_clean`: the shipped clean fixture gives 0 items and outcome clean on both targets.

  Add the planted faults `drop-skipped` and `spurious-clean`. Register the program in tests/core/CMakeLists.txt as
  core.musicxml_voices is registered (lines 564-568): `mg_test_program(mg_core_tests export_preview_check
  core_standalone/export_preview_check.cpp)`, linking mg_core. Add one CTest test per case, `backlog.mg3337.<case>`, passing the
  case name as an argument, with PASS_REGULAR_EXPRESSION "export_preview_check: OK" and TIMEOUT 120.

## Phase 5: User Story 3 - destination-specific, writes nothing (P2)

- [ ] T009 [US3] Create src/cli/studio/studio_export_preview.cpp with `addExportPreviewCommand`. Declare it in
  src/cli/studio/studio_core.h and register it in src/cli/studio/studio_commands.cpp after addSmfRisksCommand.
  - The branch head is read as cmdSmfRisks reads it.
  - `--format` mid or musicxml; anything else is exit 2, studio.usage.format.
  - For musicxml, call toMusicXml in memory; a writer error is exit 6.
  - Side effect `read`; exit codes {0,1,2,3,4,5,6,7}.
- [ ] T010 [US3] Create tests/cli/studio/export/export_preview_cli.cmake and register it in tests/cli/CMakeLists.txt next to
  cli.studio_export_production, as `cli.studio_export_preview` with PASS_REGULAR_EXPRESSION "studio_export_preview: OK" and
  TIMEOUT 300. Its cases:
  - `ac4_destination` (CX016-0259): velocities appear for musicxml and not for mid;
  - `--format ogg`: exit 2;
  - the work folder holds the same files before and after (planted fault `file-written`);
  - the bytes of `studio export --format mid` and `--format musicxml` are equal with and without a preceding preview (SC-003);
  - the `midigenesis score-check --json` and `studio smf risks --json` replies on reference songs are byte-equal to their
    pre-change capture (FR-006).

  Then regenerate command-catalog.md and interface-index.json with their generator, and name both in the commit.

## Phase 6: Polish

- [ ] T011 Through the test pool, run the feature regex, the touched-area regexes and agent-ninja-product, and report the
  result. No provider calls; mg_core stays Qt-free.

## Dependencies

- T001 and T002 can run in parallel.
- T003 follows T002.
- T004 to T007 follow T001 and T002.
- T008 follows T006.
- T009 follows T006.
- T010 follows T009.
- T011 comes last.

## Parallel example

T001 (the reader's voice) and T002 (scoreVoices) touch different files and can run together.

## Implementation strategy

MVP is US1 in the core: previewMidi and previewScore with their cases. The CLI row comes next. About 3 h, so it is one feature.
MG-3337b, the studio export dialog in the studio window slot, is a separate split.
