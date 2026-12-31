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
those words, and the sent `task` is always `track<i>@<from>-<to>` (revision J4717: a key made from a name joins its words with `_`,
which the privacy layer never matches). An audit table (research.md) classifies every other model-bound track or section name.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), as the rest of mg_core

**Primary Dependencies**: none new; `mg::ai::SentTrackNames` (`include/midigenesis/ai/sent_names.h:21-34`), privacy layer
(`include/midigenesis/ai/privacy.h`), private marks (`include/midigenesis/core/private_marks.h`)

**Storage**: none; experiment record field `repair_turn_text_sha256` gets a new value (`tests/tools/real_validation.cpp:5108-5110`)

**Testing** (revised after J4717): the route composes its own reference (`full_song_workflow.cpp:627`, base a copy of it at
`:80-84`, `:658`), so the planted cases drive the route's own builders and provider chain on planted base snapshots (spec
Clarifications, J4717 revision); every plant is chosen to fail with the fix removed (Velvet and the control-character name
discriminate in chains b and c, as duplicates; a unique multi-word "Song for Greta" withheld and shared with the term "Greta";
a unique private-marked "Secret Choir" with an entry naming it), and the checks split words at `_` and search name-derived
fields as substrings. Qt Test program `fsd_same_call` (`tests/qt/CMakeLists.txt:557-561`, existing `repairTurnLocation` case at
`tests/qt/fs/fsd_same_call.cpp:450` and formatter case at :528) plus a new planted-names case that captures the bytes the
provider receives. Outbound-byte coverage (reviewer, 2026-12-25), one capture per chain: (a) `SongScopedProvider` +
`PrivacyFilteredProvider`, names withheld; (b) the same with `shareTrackNames` on; (c) no privacy layer. Each chain is driven
as T006 drives it: the route's own builders (`windowRequestText`, `formatRepairIssueLines`, `checkWindowDraft` lines into
`planFeedbackTurn`) on planted base snapshots, for every attempt: the first request, a repair after an unparsable draft, a
repair after a draft with issues, the plan-feedback turn. The tool-use arm's tool results (`critiqueClientTools`,
`full_song_workflow.cpp:786-790`) are not driven and are outside AS3 and SC-001 (research.md R5 rows 17c, 17e, proposed
follow-up). In (a) no planted name is in any byte; in (b) and (c) the `track`,
`task` and `issue_lines` fields hold only the contract words. FR-011 is covered by a privacy-area core test (T020) through
`SongScopedProvider` + `PrivacyFilteredProvider` with sharing on.

**Evidence logs**: `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4717/` (outside the repository, never committed):
`build.log` (targeted build), `ctest-feature.log` (`fsd_same_call` and the T020 privacy test), `ctest-area.log`
(orchestration, fullsong and privacy area tests), `ctest-product.log` (`agent-ninja-product`), `outbound/` (the captured request
bytes per plant and chain, with SHA256SUMS), `repair-hash.txt` (old and new values of the three texts of FR-008) and `audit-search.txt` (the
T013 search commands and hits).

**Target Platform**: Windows x64 of record; Linux and macOS CI build the same core

**Project Type**: desktop app + Qt-free core library

**Performance Goals**: none (a lookup per repair line)

**Constraints**: Qt-free core (orchestration and ai stay in mg_core); repair lines and the `track` field unchanged for unique plain names (SC-003; the `task` field changes for every window);
no new network path; no change to MG-4303's route refusal

**Scale/Scope**: 3 source files changed (`result_ingestion.cpp`, `full_song_workflow.cpp`, `privacy.cpp`) + 3 headers, 4 test files, two
test mocks and the paid-run tool; audit of ~30 sites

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
include/midigenesis/orchestration/result_ingestion.h   # WindowPlace gains trackId; windowTrackWords declared
include/midigenesis/orchestration/full_song_workflow.h # StudyWindow gains trackId
src/orchestration/result_ingestion.cpp                 # formatRepairIssueLines uses windowTrackWords; text hash value
src/orchestration/full_song_workflow.cpp               # studyWindows sets trackId; windowRequestText sends model-facing words
tests/qt/fs/fsd_same_call.cpp                          # planted names, outbound-byte capture, private-marked song
tests/qt/fs/fsc_records.cpp                            # FR-008: each accepted note leads to the request of its window
tests/ai/privacy/mg4717_shared_name_cut_check.cpp      # FR-011
tests/ai/privacy/mg4717_own_names_check.cpp            # FR-012, ruling 505
tests/qt/fs/fsa_route.cpp                              # FR-008: old request hash with the old task names put back
tests/tools/real_validation.cpp                        # FR-008: the plan's key in every record of a run
tests/core_standalone/full_song_mocks.h                # FR-008: the mock finds the window by the sent task
tests/orchestration/song_outcome/song_outcome_mocks.h  # the same
```

**Structure Decision**: change in place in mg_core's orchestration module; no new file in src. The test goes into the existing
`fsd_same_call` program, which already holds the MG-3817 repair-turn cases.

## Design

1. `StudyWindow` gains `StableId trackId` set from `t->id` in `studyWindows` (`full_song_workflow.cpp:129-136`). `WindowPlace`
   (`include/midigenesis/orchestration/result_ingestion.h:176-180`) gains `StableId trackId = 0` (0 = unknown). Every caller
   of `windowRequestText` passes it (the list in Design 4 and T004).
2. New `windowTrackWords(const Composition& base, const WindowPlace& w)` (contract in `contracts/window-place.md`): finds the
   track with `trackId` in `base`; if found, `SentTrackNames::tracksNamed(that track's name)` has exactly one element, the sent
   name has at least 3 characters and `trackHasPrivatePart(privateMarksOf(base), id)` is false (unreadable marks count as
   private), the sent name; if found otherwise, "track at position N (counted from 0)"; if not found, "the window's track". It
   never reads `w.track` for output; `w.track` stays for local records only.
3. `formatRepairIssueLines` builds `place` from `windowTrackWords` (replacing `result_ingestion.cpp:332-334`). `entryPlace`
   (:304-309) keeps omitting a non-unique track and also omits a track with a private part (FR-005) or a sent name under 3
   characters (as FR-002); the line then carries the window place. Songs with plain names of 3+ characters and no marks give
   the same bytes.
4. `windowRequestText` (`full_song_workflow.cpp:214-235`) gains the base song: `track` = `windowTrackWords`; `task` =
   `track<i>@<from>-<to>` with `i` the position of the track with the window's id in the base snapshot, or `track@<from>-<to>` when
   it is not there, never built from a name (J4717 B1: `keyName` turns "Song for Greta" into `song_for_greta`, which neither the
   alias pass nor, before FR-012, a personal term matches, because both count `_` as part of a word). The plan's key (`w.key`) is
   unchanged and never sent; how the records use it is Design 10. The `track` field and the lines keep their bytes for unique plain names
   (SC-003); the `task` field changes for every window. All callers pass the base song and the window's id:
   `full_song_workflow.cpp:762, 843`, `tests/tools/real_validation.cpp:4485-4487, 5183, 5238, 5239`, and the MG-3817 privacy case
   of `fsd_same_call.cpp:515-533`, which no longer reuses `late->key` as the sent task.
5. `repairIssueTextSha256` (`result_ingestion.cpp`, canonical set at :391 with `WindowPlace{0, "Piano", 1, 4}`): the canonical
   song's track gets the nonzero id 1 and the window carries it (id 0 means "unknown" and would print "the window's track", so the
   canonical text would stop pinning the common case); the set adds a duplicate-name window (named by position) and a window whose
   track is not in the song ("the window's track"), and the hash moves for those two cases only; the new value is written into the test's expected constant and research is told
   the old and new values before the part joins. Experiment runs with the old and the new value are separate arms, never pooled
   (FR-008); `repair_turn_text_sha256` in each record says which arm a run belongs to.
6. Private marks: no route change; the test asserts the existing refusal at `full_song_workflow.cpp:622-624` gives zero sends, and
   the formatter on a marked song (called directly) has no marked name (it never writes a name that is not unique and sent).

7. FR-011 (lead addition): in `sanitizeRequest` (`src/ai/consent/privacy.cpp:374-404`), when `shareTrackNames` is on, build
   for each song track a pair (default sent name, safe sent name), where the safe form is `redactText` of the one-line name with
   the person's policy first, then the same cut as today (`text::cutBetweenLetters` to `kMaxNameBytes`, then to
   `kMaxSentTrackNameBytes` less the ending, keeping the ` #id` ending of the default form, `sent_names.cpp:26-30`). Only tracks
   whose default form was cut get a safe form, and only where it differs. "Cut" means the default form is the numbered form of
   MG-3551 whose cleaned name is longer than 64 bytes less the ` #<id>` ending, so a 59-64-byte name that is not plain is covered
   (J4717 S4). The pairs come from `req.songTracks`: the default form
   and the song's own name share one alias in `songTrackAliases` (`privacy.cpp:304-316`). A safe form that equals another
   track's sent or safe form gets the next ` #n` ending (never the default form). Replace the default form by the safe form
   first, before the redaction pass (same one-pass rule as `replaceTrackNames`, JSON-escaped forms included), and map it back
   in `PrivacyFilteredProvider::send` (`privacy.cpp:440-452`). `sent_names.cpp` and `text.h` are unchanged (reviewer,
   2026-12-25, reversible: the word-boundary cut was dropped, because it changed every long name's bytes without listed terms,
   against FR-011 and SC-003, and policy-first redaction already removes every protected term before the cut). A route that
   sends sent names without `SongScopedProvider` gets no safe form; T013 lists each such route as a proposed follow-up.
   Consent preview: the payload preview is built with the same `sanitizeRequest` (`src/qt/payload.cpp:59, 79, 94`), so it shows
   the safe form whenever its request carries the song tracks, exactly as it shows aliases today; implement checks each caller of
   the preview and lists any that passes a request without song tracks in the audit (or fixes it here when it is on this route).
   Decision 201: changed bytes make sends under an older plan approval refuse (the safe direction), stated in the spec.
8. FR-012 (J4717b N1): in `src/ai/consent/privacy.cpp`, `replaceTerm` (personal terms, :45-60) uses its own boundary test, a
   letter or digit only, so `_` ends a word; `wordChar` (:43), used by the alias pass (:216, :243-245), is unchanged. Test: case
   (h) of `core.mg4717_shared_name_cut` ("Song_for_Greta", names shared, term "Greta"), whose plant restores `_` as a word
   character.
9. FR-012, ruling 505 (F2 of `converge-4717-g14.md`): `replaceTerm` leaves a match alone when `ownName` finds one of the program's
   own names around it (a JSON key, or a longer word of small letters joined with `_`). Names go another way: `nameForProvider`
   replaces every match, and `safeSharedNames` gives a pair also to a shared track name that is not cut but would be left by the text
   pass: it asks what that pass makes of the name as a JSON key, the place where it leaves the most ("song_for_max", and "max",
   which `context_compression.cpp` uses as a key). Any other shared name with a personal word gets the same safe form from the
   text pass itself. The preview counts these replacements as personal words. Tool descriptions are redacted without the personal words; secrets and paths are still
   removed. The rule looks only at the text, so the preview, the audit copy and the sent bytes stay equal. Rejected: a list of
   all field names (it would have to be kept complete by hand) and passing the names along with each request (tool results of
   other routes would not have them). Test: `core.mg4717_own_names`, on the real tools of every role.
   MGL's own words (case (c) of FR-012; found red in the first run on f2100f8179: `MAX_LEAP` became `[personal]_LEAP` in the answer
   of `mgl_grammar`): `mglWord` leaves a match alone when the whole word around it is in `mglWords` (the words with a `_` from
   `mgl::grammarProductions`) or a scale's name (`mglScales`, from `theory::builtinScales`) at a place where the grammar takes one,
   and only in a text that names MGL (`carriesMgl`). `mglScalePlaces` reads those places from the grammar table: the words before a
   value that can raise `mgl.sem.unknown_scale` (today `KEY` and `MODULATE` with a tonic, `SCALE` without). `safeSharedNames` asks about the name in such a text. A word of MGL without a `_` that equals the personal word
   (user name "Harmony") is replaced, as before this feature. The same run showed that the path rule damages an answer that holds a
   doubled backslash (the answer of `mgl_grammar`), with or without a personal word: that is MG-5320, and the test compares the
   words of such an answer as text.
10. FR-008 (F1 of the same report): one form of a window's name in every record, the plan's key. `windowOfSentTask` (beside
   `windowSentTask` in `full_song_workflow.cpp`) finds the window a sent task belongs to. The paid-run tool asks it once per run,
   before anything is sent, and uses the plan's key in the raw request log, the checkpoint, the tool log and the mock; the
   records writer then needs no change. The two other mocks ask it for each request. Rejected: the new form in the records
   (an answer or an open request of an older checkpoint would no longer be recognised and would be sent, and paid, again).
   Tests: `fullsong.fsc_window_names`, and the tests of gate 13 that read the records.
11. FR-008 (N1 of the second reading in that report): `windowRequestTextSha256` (beside `windowRequestText`) is the hash of the
   first and the repair request for a small fixed song, so a change of the text changes it without anybody having to remember a
   number. `fullsongSettings` writes it into every checkpoint's settings line, which is compared before the authorization, the
   budget and any file of the run. Test: `fullsong.fsc_window_names`, an old checkpoint with one window not started.
12. FR-008: `fullsong.fsa_resume_identity` compares the request bytes of a default run with a hash captured before this feature. The
   expected value stays; the test puts the plan's key back in the place of the sent task first, so it still shows that nothing
   else in the requests changed.

## Complexity Tracking

None.
