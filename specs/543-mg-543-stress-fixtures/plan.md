# Implementation Plan: MG-543 Stress fixtures

**Branch**: `worktree-agent-a2e7e24cc65b3bdef` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free stress-case catalogue in mg_core (`include/midigenesis/pianoroll/stress.h`, `src/pianoroll/stress.cpp`)
wraps the MG-430 generator (`stressSong`, unchanged) with three named cases, bounds checks before allocation, exact
expected per-track counts and a canonical fingerprint. A core check verifies counts, recorded fingerprints, bounds,
determinism, exact reservation and SMF export/re-import counts; a Qt-free tool `stress_fixture_tool` measures creation
time and peak memory per case and writes a case as a Standard MIDI File to a new path.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX)
**Primary Dependencies**: mg_core only (`roll::stressSong`, `midi::compositionToSmf`, `midi::writeSmf`,
`midi::readSmf`, `midi::smfToComposition`, `ws::contentHash`); psapi in the tool for peak memory
**Storage**: none (generated on demand); optional `.mid` written by the tool to a user-chosen new path
**Testing**: CTest `core.stress_fixtures` (check), `perf.stress_fixture_tool_*` (tool smoke, refusal cases)
**Target Platform**: Windows x64; Release and the Qt-free core preset (Debug)
**Project Type**: library (core) + measurement tool
**Performance Goals**: notes1m creation <= 10 s in optimized builds (asserted only when `NDEBUG`)
**Constraints**: caps 2,000,000 notes / 1,000 bars refused before allocation; no external data; no Qt/network
**Scale/Scope**: 7,000 / 100,000 / 1,000,000 notes, 7 tracks, 160 bars

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Local-first, deterministic core | Pass: Qt-free, seeded, fingerprints recorded |
| IV Verified MIDI correctness | Pass: SMF export/re-import count checks |
| V Test-first | Pass: check written and red before the catalogue exists |
| VI Honest measurement | Pass: creation time/memory measured and labelled with host/load |
| VII Provenance | Pass: generated content only; provenance recorded; sources S752, S753 |

## Design (interfaces)

```cpp
namespace mg::roll {
inline constexpr std::size_t kStressMaxNotes = 2'000'000;
inline constexpr int kStressMaxBars = 1000;
inline constexpr int kStressTracks = 7;
struct StressCase { std::string_view name; std::uint64_t seed; std::size_t notes; int bars; };
std::span<const StressCase> stressCatalog();            // song160, notes100k, notes1m
std::optional<StressCase> findStressCase(std::string_view name);
// Per-track note counts stressSong produces for `notes` (weights 30/8/20/10/5/12/15, remainder to the last track).
std::array<std::size_t, kStressTracks> stressTrackCounts(std::size_t notes);
// Errors: stress.notes (0, < 7 or > cap), stress.bars (< 1 or > cap). Checked before any allocation.
Status checkStressBounds(std::size_t notes, int bars);
Result<Composition> makeStressSong(std::uint64_t seed, std::size_t notes, int bars);
Result<Composition> makeStressCase(std::string_view name);  // stress.unknown_case
// SHA-256 content hash of "mg.stress.v1\n" + per track "T role channel program count\n" + per note
// "start duration pitch velocity\n" (IDs excluded).
std::string stressFingerprint(const Composition& c);
}
```

Seeds: song160 = 543001, notes100k = 543100, notes1m = 543999. Fingerprints recorded as constants in the check
(oracle) after the first green run, with the creation log kept as evidence.

Tool `stress_fixture_tool` (tests/tools, Qt-free, links mg_core + psapi):

```text
stress_fixture_tool list                      one line per case: name seed notes bars per-track counts
stress_fixture_tool measure [--reps N]        per case: creation p50/max ms, peak working set, fingerprint, host
stress_fixture_tool write CASE FILE [--overwrite]   SMF of the case; refuses an existing FILE (exit 3)
exit 0 ok, 1 failure, 2 usage / unknown case
```

## Project Structure

```text
include/midigenesis/pianoroll/stress.h       (catalogue API added; stressSong unchanged)
src/pianoroll/stress.cpp
tests/core_standalone/stress_fixtures_check.cpp
tests/tools/stress_fixture_tool.cpp
tests/performance.cmake                      (registration)
docs/round3/research/stress-fixtures.md
.autonomy/evidence/MG-543/
```

## Complexity Tracking

None.
