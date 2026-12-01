# Implementation Plan: MG-510 Candidate export

**Branch**: `worktree-agent-ac3a196cae6b5c601` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

New module `orch/candidate_export.h` (mg_core; uses std::filesystem like the existing exporters, no Qt, no network):

- `exportCandidate(service, request, at)`: validates the request, resolves the version with MG-383
  `resolveVersionRef` (id, branch or named version) and checks the expected content hash; checks every target name in the
  folder BEFORE writing; builds MIDI bytes (`midi::writeSmf(compositionToSmf(score))`), WAV bytes (`audio::render` +
  `encodeWav16`, instrument set `midigenesis-osc-v1`) and the bundle (MG-353 `writeContainer` to a temporary file, read
  back); builds the manifest (schema mg.candidate-export/1: workspace, revision, sequence, token, branch name/id,
  content_hash, score_hash, author, provider, candidate + candidate_record (MG-507 resolveSelection), origin_candidate
  (MG-507 alternativeOrigin), main_token, exported_at, instrument_set, generator, files[name, kind, bytes, sha256],
  bundle_entries); publishes each file with `publishNew` (temporary file in the same folder, `create_hard_link` to the
  final name which fails when it exists, checked rename fallback), manifest last; on failure removes only files it
  published. Never writes to the store.
- `exportFileNames`, `suggestFreeExportName` (`<base>`, `<base>-2`, ...), `verifyExport(manifestPath)` (recomputes sizes
  and SHA-256; refuses unsafe names in the manifest).

Studio: the decisions panel gains Export (Alt+X) with MIDI/WAV/bundle check boxes, folder and base name fields (folder
chooser button), using the suggested free name; the written file names (no paths) are shown.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel
**Primary Dependencies**: midi/smf, export/audio, export/package (`safeFileName`), workspace/archive_container,
workspace/version_diff (`resolveVersionRef`), core/project (`sha256Hex`, `sha256File`), MG-507 module
**Storage**: none in the workspace (read only); files in a person-chosen folder
**Testing**: `core.candidate_export_standalone` (temporary folder under the build tree; workspace oracle; manifest oracle;
MIDI re-parse; WAV parse; ZIP directory read; collision, failure-injection and tamper cases), panel test extension
**Constraints**: no overwrite path; manifests contain file names only; core Qt/network-free

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first core | Pass: offline renderer, no network |
| IV MIDI correctness / atomic exports | Pass: re-parse in test; files complete before publication; originals never overwritten |
| V Test-first | Pass: red build first |
| VI Honest | Pass: WAV labelled as built-in oscillator preview; no listening claims |
| VII Privacy | Pass: no paths, credentials, prompts in manifests |
| Studio 2.0 | Pass: exports are derivatives; the workspace is unchanged |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/candidate_export.h, src/orchestration/candidate_export.cpp
tests/core_standalone/candidate_export_check.cpp, tests/candidate_decisions.cmake
src/gui/candidate_decisions_panel.{h,cpp}, tests/gui/test_candidate_decisions_panel.cpp
docs/round3/research/mg-510-candidate-export.md (S904, S905), docs/round3/ux/*
```

## Thread and transaction boundaries

Reads use read snapshots only; file writes happen outside any store transaction on the caller's thread (the studio calls
it on the UI thread for short songs; long renders are bounded by the renderer's `maxSeconds`).

## Fixture and oracle

Candidate stored with MG-363 and kept as an alternative (MG-507); export the candidate (MIDI+WAV+bundle), the alternative
(MIDI) and main (MIDI). Oracle: workspace counters before/after; manifest fields against the snapshot, record and origin;
SHA-256 recomputed independently with `sha256File`; MIDI re-parsed to the same notes; WAV parsed (rate, channels);
bundle directory lists exactly three entries whose CRCs verify. Collisions: a pre-existing `<base>.wav` (bytes recorded)
-> refused, nothing new written, original bytes equal. Failure injection after the first file -> that file removed,
pre-existing unrelated file untouched. Tamper: flip a byte -> verify reports the file.

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Hard-link publication | No-replace guarantee without Win32 calls in core | exists()+write (race), MoveFileEx (Win32 in core) |
