# Implementation Plan: Metrics before and after a MIDI file round trip (MG-1871)

**Branch**: `feat/g-docs-mcp` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`studio metrics --smf-roundtrip` writes the addressed song as the Standard MIDI File `studio export --format mid` writes,
reads the bytes back with the reader `studio metrics --input FILE.mid` uses, computes every registered metric for both
songs and returns a round-trip block (`mg.studio.smf_roundtrip_metrics/1`): one row per metric with original, re-read and
changed, the changed count, the file size and sha256, and a plain text table. A CMake-driven test compares the block with
independent runs of `studio export` and `studio metrics` and fails on a planted self-comparison.

## Technical Context

**Language/Version**: C++20; CMake 3.25 script for the test driver
**Primary Dependencies**: mg_core (midi writer/reader, analysis registry), workspace legacy import, studio command registry
**Storage**: none (the round trip runs in memory; no file is written)
**Testing**: CTest `daw.smf_roundtrip_metrics_table`; the studio catalog checks (`governance.r6_studio_catalog*`), the
interface index
**Target Platform**: Windows x64 of record; Linux and macOS unchanged in behaviour
**Project Type**: native CLI/studio
**Performance Goals**: one extra SMF write, read and registry report per call (well under a second for example songs)
**Constraints**: mg_core stays Qt-free; output without the option unchanged; offline
**Scale/Scope**: one option on one command, one reader refactor, one test

## Constitution Check

- I. Native toolchains: C++/CMake. PASS
- II. Offline, deterministic: same bytes and same reader every call; no network. PASS
- III. Modular: the MIDI reader is shared by refactoring, not copied; no Qt in core. PASS
- IV. Verified MIDI correctness: uses the product's own writer and reader unchanged; the readLegacy refactor keeps the
  file path byte-identical (existing import tests). PASS
- V. Proportionate verification: one targeted test with an independent oracle (separate export and metrics runs) and a
  planted negative. PASS
- VI. No unsupported claims: the block says "diagnostic, not quality". PASS
- VII. Provenance: the block names the file's sha256. PASS

Post-design re-check: PASS.

## Project Structure

```text
specs/1871-mg-1871-daw-round-trip-researcher-present/   spec, plan, research, data-model, quickstart, contracts/, tasks
include/midigenesis/workspace/legacy_import.h   # + readLegacyMidiBytes(bytes, fileName, open)
src/workspace/legacy_import.cpp                 # Midi case factored into readLegacyMidiBytes; readLegacy calls it
src/cli/studio/studio_album_export.cpp          # cmdMetrics --smf-roundtrip, catalog param/output/examples
tests/cli/studio/smf_roundtrip_metrics.cmake    # new test driver
tests/cli/CMakeLists.txt                        # registers daw.smf_roundtrip_metrics_table
tests/resources/generated/reference/cli/command-catalog.md, cli-reference.md   # regenerated
tests/resources/generated/reference/interfaces/interface-index.json           # regenerated (new schema literal)
```

## Design

1. `readLegacyMidiBytes(const std::vector<std::uint8_t>& bytes, const std::string& fileName, const midi::OpenOptions&)`
   holds today's Midi branch from `sourceSha256` onward; `readLegacy` reads the file and calls it. `finish` stays the
   shared tail.
2. `cmdMetrics`: when `smf_roundtrip` is true and `seeds` is given, fail `studio.usage.smf_roundtrip` (exit 2) before
   `analysed`. Otherwise compute as today, then: `midi::writeSmf(midi::compositionToSmf(score, V3))` of the snapshot
   score (the export's call without song marks, mark or licence), `readLegacyMidiBytes(bytes, "song.mid")`, and
   `analysis::registryReport` of both scores. Rows follow the original report's registry order; a value is known when
   finite and not unknown (the existing `known`). `changed` = known differs, or both known and values differ.
   Text table: header `metric | original | re-read | changed`, numbers `%.6g`, `unknown` for null.
3. Catalog: params gain `smf_roundtrip` (boolean); output gains optional `smf_roundtrip` object (schema, interpretation,
   smf_bytes, smf_sha256, changed_count, rows, table); examples: the plan with `--smf-roundtrip` (exit 0) and with
   `--seeds 1 --smf-roundtrip` (exit 2). Regenerate the catalog page and reference with their writers.
4. Test driver: runs (a) `studio metrics --input PLAN --smf-roundtrip --json`, (b) `studio metrics --input PLAN --json`,
   (c) `studio export --input PLAN --format mid --out W --json`, (d) `studio metrics --input W/song.mid --json`; parses
   with `string(JSON)`; checks the row count equals the registry size, changed_count >= 1 and equals the marked rows,
   original == (b), reread == (d), changed flags agree with the values; then repeats the same check with the re-read
   column replaced by the original column (planted self-comparison) and requires that check to fail (0 changes found);
   prints `smf_roundtrip_metrics: OK (<n> metrics, <k> changed, planted self-comparison caught)`.

## Complexity Tracking

None.
