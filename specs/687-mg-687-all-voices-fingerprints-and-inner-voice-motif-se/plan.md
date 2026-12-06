# Implementation Plan: All-voices fingerprints and inner-voice motif search

**Branch**: `feat/mg-683-729-journeys-fingerprints` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/687-mg-687-all-voices-fingerprints-and-inner-voice-motif-se/spec.md` (MG-687, R6-019)

## Summary

One Qt-free voice-split rule (pitch rank per onset, `top1..top8`, `bottom1..bottom8`, identical lines listed once) in
a new `src/analysis/motif_search.cpp` with header `include/midigenesis/analysis/motif_search.h`. The motif search runs
the unchanged MG-680 detector (`detectDevelopments`) on a one-track view of every voice line of every pitched track,
merges and de-duplicates the occurrences and writes the report `midigenesis.r6.motif_search_report.v1`
([contracts/motif-search-report.md](contracts/motif-search-report.md)). The MG-270 fingerprint
(`src/analysis/diversity.cpp`) gains a voice mode (`top` default, unchanged; `all` uses the same voice-split rule), and
batch diversity takes the same mode, so near-duplicate similarity is computed from exactly those fingerprints. Two
Qt-free CTest checks: `core.r6_inner_voice_motif` and `core.r6_all_voices_fingerprint`. No CLI, MCP or Qt change. Default (R6-019 Q2 "all voices on; top-only selectable"): the search always covers all voices and new consumers pass `all`; existing pinned fingerprint consumers keep `top`, the signature default (spec Clarifications).

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core only (score, json, result; analysis development detector and transform suite; mgl compiler in the checks)

**Storage**: none (the checks read the committed golden planted set `tests/r6/transforms/labels/main-NN.json` and the frozen fixture songs)

**Testing**: CTest `core.r6_inner_voice_motif`, `core.r6_all_voices_fingerprint` (mg_core_tests runner; every preset incl. core-only); existing `core.r6_development_detector`, `test_diversity` and variant ranking tests guard the unchanged top-voice behaviour

**Target Platform**: Windows x64 (windows-msvc-release; the gate also builds windows-msvc-core-release)

**Project Type**: library (mg_core analysis) plus two test programs

**Performance Goals**: each check under 120 s in Release (about 670 plantings; the search runs the detector once per voice line); FR-011 budget: all-voices analysis of a song (all-voices fingerprint + search) at most 2x its full metric registry run, summed over the 24 golden songs, measured and asserted in `core.r6_inner_voice_motif`

**Constraints**: Qt-free, offline, deterministic (integer tick arithmetic for matching and locations; the fingerprint keeps its existing log2 rhythm class)

**Scale/Scope**: 24 golden songs; voice cap 8 + 8 per track

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets only. PASS.
- II Offline deterministic core: mg_core analysis, no Qt, no network, no file access in the library; byte-identical reruns tested. PASS.
- III Modular engines: analysis only; reads a Composition, mutates nothing; reuses the one detector (no second matcher). PASS.
- IV MIDI correctness and locks: read-only. PASS.
- V Test-first: both checks are registered and fail before the library exists. PASS.
- VI Honest claims: recall on planted inner voices only; error rates stay with E04; no listening claim; similarity stays a measurement with the MG-270 disclaimer. PASS.
- VII Provenance: oracle = MG-675 labels from construction and hand-built songs, never this search. MIT preserved. PASS.
- Privacy: reports hold musical data and track names only. PASS.

Post-design re-check: unchanged, PASS.

## Design

### Public surface (`include/midigenesis/analysis/motif_search.h`, namespace `mg::analysis`)

- `kMotifSearchReportSchema = "midigenesis.r6.motif_search_report.v1"`, `kMaxVoiceRanks = 8`.
- `struct VoiceLine { std::string label; int order; std::vector<Note> notes; }`.
- `std::vector<VoiceLine> voiceLines(const Track&)` (FR-001; `top1` equals the skyline).
- `struct MotifSearchVoice { int trackIndex; std::string track; std::int64_t trackId; std::string voice; int notes; }`.
- `struct MotifSearchHit { int trackIndex; std::string voice; int voiceOrder; DevelopmentOccurrence occurrence; }`.
- `struct MotifSearchReport { int motifNotes; Tick motifStart, motifEnd; int onsetToleranceTicks; int topTrackIndex; std::vector<MotifSearchVoice> voices; std::vector<MotifSearchHit> hits; }`.
- `Result<MotifSearchReport> searchMotifAllVoices(const Composition&, const std::vector<Note>& motif, const DevelopmentOptions& = {})`.
- `Json motifSearchReportJson(const MotifSearchReport&, const DevelopmentOptions& = {})`.

### Fingerprint surface (`diversity.h`)

- `enum class FingerprintVoices { Top, All }`; `const char* fingerprintVoicesName(FingerprintVoices)`.
- `invariantFingerprint(const Composition&, int unitSteps = 4, FingerprintVoices = Top)`; `UnitOccurrence::voice` (`"top1"` in top mode).
- `DiversityOptions::voices = Top`; batch diversity fingerprints batch items and references with that mode.

### Algorithm (search)

1. Motif and pitched-track validation reuse `detectDevelopments` (it refuses `development.bad_motif`; with no pitched track the search refuses `development.no_top_voice` itself).
2. For each pitched track (MG-680 rule: role not Drums/Percussion, channel != 9, has notes) in index order, for each voice line in voice order: build a view Composition (time map, key, sections, chords of the song; one Lead track with the line's notes, the track's id, name and channel) and call `detectDevelopments`.
3. Map each occurrence back (track index, voice label, voice order); drop one whose (track, start, end, type, semitones) is already held by an earlier voice of the same track.
4. Sort by start tick, track index, voice order, type order (stable).
5. `topTrackIndex` = the track MG-680 chooses on the whole song (first pitched Lead, else highest mean pitch); FR-004 is checked by the test, not enforced by code.

### Tests

- `tests/core_standalone/r6_inner_voice_motif_check.cpp` (args: fixtures dir, labels dir): hand-built inner (top2) and bottom (bottom1) plantings, MG-680 misses both; every `inner_voice` golden planting found (type transposed or exact in labelled track and window); negative control; on every golden planting `top1` occurrences of the MG-680 track equal the MG-680 report; determinism; refusals; JSON schema.
- `tests/core_standalone/r6_all_voices_fingerprint_check.cpp` (args: fixtures dir, labels dir): voice split rules (dup pitch, varying counts, cap, monophonic single line); default fingerprint equal to a frozen in-test copy of the pre-feature rule on the 24 golden input songs; all mode superset of top mode; monophonic equality; shared-pad similarity top < all; batch similarity equals pairwise comparison in both modes; determinism.

## Project Structure

```text
include/midigenesis/analysis/motif_search.h     (new)
include/midigenesis/analysis/diversity.h        (voice mode)
src/analysis/motif_search.cpp                   (new)
src/analysis/diversity.cpp                      (voice mode)
tests/core_standalone/r6_inner_voice_motif_check.cpp       (new)
tests/core_standalone/r6_all_voices_fingerprint_check.cpp  (new)
tests/core/CMakeLists.txt                       (two tests)
```

## Complexity Tracking

None.
