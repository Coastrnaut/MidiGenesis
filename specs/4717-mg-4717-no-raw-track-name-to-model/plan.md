# Implementation Plan: No raw track name in text sent to a model

**Branch**: `spec/high-4716-4717` (ledger id MG-4717) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4717-mg-4717-no-raw-track-name-to-model/spec.md`

## Summary

The full-song window route sends the song's own track name to the model in three places: the repair-turn window place
(`src/orchestration/result_ingestion.cpp:332-334`, fallback to `window.track` when the name is not unique), the window request's
`track` field (`src/orchestration/full_song_workflow.cpp:217`) and its `task` field, whose key is built from the lowercased track
name (`full_song_workflow.cpp:143`, `keyName` at :98-104; sent at :216). The privacy layer cannot catch these when the name is
not in the snapshot's alias list, has under 3 characters, or is a later duplicate (`include/midigenesis/ai/privacy.h:80-90`).
The fix: the window carries its track's stable id; one small function turns (song, window) into the window's model-facing track
words (unique sent name, else position counted from 0, else "the window's track"); the formatter and the request builder use only
those words. An audit table (research.md) classifies every other model-bound track or section name.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), as the rest of mg_core

**Primary Dependencies**: none new; `mg::ai::SentTrackNames` (`include/midigenesis/ai/sent_names.h:21-34`), privacy layer
(`include/midigenesis/ai/privacy.h`), private marks (`include/midigenesis/core/private_marks.h`)

**Storage**: none; experiment record field `repair_turn_text_sha256` gets a new value (`tests/tools/real_validation.cpp:5108-5110`)

**Testing**: Qt Test program `fsd_same_call` (`tests/qt/CMakeLists.txt:557-561`, existing `repairTurnLocation` case at
`tests/qt/fs/fsd_same_call.cpp:450` and formatter case at :528) plus a new planted-names case that captures the bytes the
provider receives after `SongScopedProvider` + `PrivacyFilteredProvider`

**Target Platform**: Windows x64 of record; Linux and macOS CI build the same core

**Project Type**: desktop app + Qt-free core library

**Performance Goals**: none (a lookup per repair line)

**Constraints**: Qt-free core (orchestration and ai stay in mg_core); request bytes unchanged for unique plain names (SC-003);
no new network path; no change to MG-4303's route refusal

**Scale/Scope**: 2 source files changed (`result_ingestion.cpp`, `full_song_workflow.cpp`) + 2 headers, 1 test file; audit of
~15 sites

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | No toolchain change | Pass |
| II Offline, deterministic core | Core stays Qt-free and network-free; the formatter stays deterministic (same song, same lines) | Pass |
| III Safe optional integrations | Data minimisation: only sent names leave the machine; no provider switch, no resend | Pass (this feature tightens it) |
| IV Verified MIDI correctness | No MIDI change | Pass |
| V Proportionate verification | Planted tests on outbound bytes; targeted tests only | Pass |
| VI Honest quality claims | Text hash versioned; runs with different hashes never pooled | Pass |
| VII Privacy | Withheld and private names never sent | Pass |

Post-design re-check: unchanged, Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4717-mg-4717-no-raw-track-name-to-model/
├── spec.md
├── plan.md              # this file
├── research.md          # decisions + the audit table
├── data-model.md
├── quickstart.md
├── contracts/
│   └── window-place.md  # the window's model-facing track words, the repair lines, the request fields
├── checklists/
│   ├── requirements.md
│   └── privacy.md
└── tasks.md
```

### Source Code (repository root)

```text
src/ai/consent/privacy.cpp                             # FR-011: shared names redacted before the cut, mapped back
src/ai/consent/sent_names.cpp                          # FR-011: cut on a word boundary
include/midigenesis/core/text.h                        # FR-011: word-boundary cut beside cutBetweenLetters
include/midigenesis/orchestration/result_ingestion.h   # WindowPlace gains trackId; windowTrackWords declared
include/midigenesis/orchestration/full_song_workflow.h # StudyWindow gains trackId
src/orchestration/result_ingestion.cpp                 # formatRepairIssueLines uses windowTrackWords; text hash value
src/orchestration/full_song_workflow.cpp               # studyWindows sets trackId; windowRequestText sends model-facing words
tests/qt/fs/fsd_same_call.cpp                          # planted names, outbound-byte capture, private-marked song
```

**Structure Decision**: change in place in mg_core's orchestration module; no new file in src. The test goes into the existing
`fsd_same_call` program, which already holds the MG-3817 repair-turn cases.

## Design

1. `StudyWindow` gains `StableId trackId` set from `t->id` in `studyWindows` (`full_song_workflow.cpp:129-136`). `WindowPlace`
   (`include/midigenesis/orchestration/result_ingestion.h:176-180`) gains `StableId trackId = 0` (0 = unknown). The caller at
   `full_song_workflow.cpp:834` passes it; `tests/tools/real_validation.cpp:5238` passes it too.
2. New `windowTrackWords(const Composition& base, const WindowPlace& w)` (contract in `contracts/window-place.md`): finds the
   track with `trackId` in `base`; if found and `SentTrackNames::tracksNamed(that track's name)` has exactly one element, the sent
   name; if found but not unique, "track at position N (counted from 0)"; if not found, "the window's track". It never reads
   `w.track` for output; `w.track` stays for local records only.
3. `formatRepairIssueLines` builds `place` from `windowTrackWords` (replacing `result_ingestion.cpp:332-334`). `entryPlace`
   (:304-309) is unchanged (it already omits a non-unique track).
4. `windowRequestText` (`full_song_workflow.cpp:214-235`) gains the base song: `track` = `windowTrackWords`; `task` = the key with
   its track part built from the same words (`keyName(words)@from-to`), so the internal key (`w.key`, used by the plan, records and
   batching) is unchanged and only the sent field changes. For unique plain names `keyName(sent name) == keyName(name)`, so the bytes
   are unchanged (SC-003).
5. `repairIssueTextSha256` (`result_ingestion.cpp`, canonical set at :391 with `WindowPlace{0, "Piano", 1, 4}`) gets a canonical
   case with a duplicate name so the hash moves; the new value is written into the test's expected constant and research is told.
6. Private marks: no route change; the test asserts the existing refusal at `full_song_workflow.cpp:622-624` gives zero sends, and
   the formatter on a marked song (called directly) has no marked name (it never writes a name that is not unique and sent).

7. FR-011 (lead addition): in `sanitizeRequest` (`src/ai/consent/privacy.cpp:374-404`), when `shareTrackNames` is on, build
   for each song track a pair (default sent name, safe sent name), where the safe form is `redactText` of the one-line name with
   the person's policy first, then a cut to `kMaxSentTrackNameBytes` on a word boundary (keeping the `#id` suffix rule of
   `sent_names.cpp:26-30`). Replace the default form by the safe form wherever it differs (same one-pass rule as
   `replaceTrackNames`), and map it back in `PrivacyFilteredProvider::send` (`privacy.cpp:440-452`). A word-boundary cut helper
   goes beside `text::cutBetweenLetters` (`include/midigenesis/core/text.h:143`). `sent_names.cpp` gains the word-boundary cut
   too, so the default form never ends inside a word.

## Complexity Tracking

None.
