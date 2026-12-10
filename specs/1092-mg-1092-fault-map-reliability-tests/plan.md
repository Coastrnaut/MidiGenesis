# Implementation Plan: Fault map and reliability tests

**Branch**: `round8/mg-1062-1093-faults` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

A fault map (`tests/reliability/fault-map.tsv`) ties every expected fault to its acceptance id and covering CTest
tests, and one Qt-free test program adds the missing reliability cases (crash save, concurrent accepts, write failure,
malformed SMF/MGL/JSON, process cleanup) plus the map check. All cases are one `mg_param_tests` family, so each has its
own temporary folder under `<build>/test-temp/`. No product source changes.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang presets build it too)
**Primary Dependencies**: `mg_core` (Qt-free), `mg_test_harness` (`tests/harness/subprocess.h`: `mgh::Session`, `mgh::run`)
**Storage**: files only in the case's own TEMP folder (`<build>/test-temp/core.r8_reliability_<case>`)
**Testing**: CTest, registered through `mg_param_tests` (MG-1034)
**Target Platform**: Windows x64 of record; Linux/macOS compile and run the same cases
**Project Type**: test-only feature in a native desktop product
**Performance Goals**: every case under 120 s on the development machine; malformed parses under 2 s each
**Constraints**: no Qt, no network, no provider, no registry or machine-wide setting; kill only own children
**Scale/Scope**: 13 cases, about 1,000+ malformed inputs, 20+1 kill rounds, 2 x 200 race rounds

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: C++/CMake only, no Python, no new tool. |
| II Local-first, deterministic core | Pass: no network; seeded randomness (kill delays, bit flips) with the seed printed. |
| IV Verified MIDI correctness | Pass: malformed SMF inputs are refused or read; nothing is written as MIDI output. |
| V Test-first, evidence | Pass: the feature is tests; outputs (counts, hashes) are the evidence. |
| VI Honest quality | Pass: process kill only, no power-cut claim; map rows ship `pending` review; skipped never reported as pass. |
| VII Privacy | Pass: no personal data; files only in the build tree. |

Post-design re-check: Pass.

## Project Structure

```text
tests/reliability/CMakeLists.txt         # program + family registration (new; included from tests/CMakeLists.txt)
tests/reliability/reliability_check.cpp  # dispatcher: case modes and child modes (new)
tests/reliability/rel_support.h          # expect(), file helpers, timing, leftovers() (new)
tests/reliability/rel_crash.cpp          # crash_loop, crash_paused, crash_child (new)
tests/reliability/rel_race.cpp           # race_service, race_queue (new)
tests/reliability/rel_write.cpp          # write_faults, write_real (new)
tests/reliability/rel_malformed.cpp      # malformed_smf, malformed_mgl, malformed_json (new)
tests/reliability/rel_process.cpp        # process_tree, process_temp, hold_lock, spawn_tree (new)
tests/reliability/rel_fault_map.cpp      # fault_map, fault_map_planted (new)
tests/reliability/fault-map.tsv          # the map (new)
tests/reliability/planted/*.tsv          # planted bad maps (new)
tests/CMakeLists.txt                     # one include line
```

## Design

1. **Program**: `mg_test_program(mg_core_tests reliability_check ...)` linking `mg_core` and `mg_test_harness`, so
   children are started as `<launcher> reliability_check <child mode> ...` (the MG-1025 kill-test pattern).
2. **Family**: `mg_param_tests(FAMILY reliability NAME core.r8_reliability_@CASE@ CASES ... COMMAND mg_core_tests
   reliability_check @CASE@ <args> PASS_REGULAR_EXPRESSION "reliability_check @CASE@: OK" TIMEOUT 600)`. The work
   folder is the TEMP the family sets; each case works under `TEMP/work` and removes it on success.
3. **crash_loop**: child `crash_child <dir> loop` saves revision k (k = 1, 2, ...) of a 1-track song whose note
   velocity/pitch encodes k with `mg::saveProject`, and after each successful return prints `ACK <k> <sha256 of
   projectText>`. Parent reads lines until the first ACK, sleeps a seeded delay in [20, 400] ms, kills via
   `Session::wait(0.05)`, reads the file: its hash must be in {hash(k) : k >= last ACK} for the projectText of every k
   up to last ACK + 1 (parent recomputes hashes with `projectText`), `loadProject` must succeed; temp files
   (`.<name>.*.tmp`) are not the target. 20 rounds; rounds with no file are counted.
4. **crash_paused**: revision 1 saved by the parent; child `crash_child <dir> paused` calls `saveAtomic(target,
   projectText(rev2), {pauseBeforeReplace=true})` after writing a marker; parent waits for the temp file, kills; file
   hash == hash(rev1), one leftover temp, `loadProject` == rev1, a parent save of rev2 then loads as rev2.
5. **race_service**: `MemoryWorkspaceStore` + `WorkspaceService::create`; per round take the head snapshot token, build
   two `ManualEdit` `ChangeRequest`s on the main branch with different note content, committed from two threads
   (odd rounds: `Actor::user()` against `Actor::system()`, so a person's edit races a non-person writer); a `std::latch` releases both `commit` calls; exactly one ok, the other
   `ws.service.stale` (a `ws.store.busy` is retried with the same token); history grows by exactly one per round and
   the head content equals the winner's.
6. **race_queue**: the same with `WriterQueue::start` over a factory returning the shared memory store; two submitter
   threads `submit<CommitResult>` with the same token; check results as above.
7. **write_faults**: for each `SaveStep` (Create, Write, Flush, Backup with keepBackup, Replace): old file, failing
   save, code as documented, message contains the target path, old bytes equal, no leftover temp, record file absent;
   then a good save writes the record.
8. **write_real**: real system failures through product callers: `saveProject` and `midi::writeFileAtomic` to
   `<file>/x` (parent is a regular file) and to an existing folder; typed code, path in message, file/folder unchanged,
   no record.
9. **malformed_smf**: valid sample = `writeSmf(compositionToSmf(small song))`; inputs: every truncation length, 256
   seeded single-bit flips, hand cases (bad magic, header length 0/huge, ntrks 0/65535, track length 0xFFFFFFFF, VLQ of
   5 bytes, running status without status, meta length beyond end, sysex huge length); each `readSmf` then (if ok)
   `smfToComposition`; outcome typed error or ok; per-input time.
10. **malformed_mgl**: sample = a small valid MGL song text (from `mgl::examples` if available, else literal); every
    truncation, 256 bit flips, hand cases (unterminated string, 10,000 nested brackets, huge numbers, invalid UTF-8
    bytes, NUL bytes, CR-only lines); `mgl::parseText`.
11. **malformed_json**: sample = `projectText(song)` body and a small JSON object; truncations, bit flips, hand cases
    (depth 100,000, 20-digit numbers, invalid UTF-8, lone surrogate escapes, duplicate keys, BOM); `Json::parse` with
    `projectJsonLimits()` and `loadProject` on files written in TEMP for the project-text derived set (sampled every
    16th truncation to bound file I/O).
12. **process_tree**: child `spawn_tree <name>` starts a grandchild `hold_lock <name>` with `platform::runCommand`
    (blocks while the grandchild runs); grandchild acquires `NamedProcessLock(name)`, writes a marker, sleeps 300 s.
    Parent waits for the marker, kills the child via `Session::wait(0.1)` (job object / process group); then
    `NamedProcessLock(name).acquire(false)` must turn true within 10 s. Name = `mg-r8-rel-<pid>-<seed>`. If the lock
    cannot be created, the case prints `SKIPPED: <reason>` and fails the pass pattern (never pass).
13. **process_temp**: list TEMP, run `runCommand(launcher, {reliability_check, exit_with, <code>})` 20 times with
    `stdinText` and `captureStderr=false`, codes 0/1/7 mixed; list TEMP again: identical set.
14. **fault_map**: `fault_map <tsv> <ctest> <build dir>` runs `<ctest> -N` in the build dir (via `runCommand`), parses
    `Test #N: <name>` lines, validates the TSV (header, 8 columns, unique ids, status/review vocab, reason rule), each
    named test present, required ids {R8F40-AC01, R8F40-AC02, R8F40-AC03, R8F40-MAL, R8F40-PROC} covered; prints
    counts. **fault_map_planted** runs the same check on 5 planted maps and expects each refused with its row id named.

## Complexity Tracking

None.
