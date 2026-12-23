# Implementation Plan: A song that was sent with a stored brief can be filed (MG-4228)

**Branch**: `feat/mg-4228-stored-briefs` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`factory plan` and `factory run` already read stored briefs (MG-3654 amendment 007) and build each request from them. `factory record from-cell`
builds the request again from the pool's brief only. It gets the same reader for the one cell that is filed, checks the hashes against the plan,
and writes the brief's text and its hashes into the song's record.

## Technical Context

**Language/Version**: C++20, Qt-free (`src/orchestration`, `src/cli`)

**Primary Dependencies**: none new; `readCarrier` and `assembleContinuity` of MG-3654 amendments 004 and 007

**Storage**: the song folder of `mg.factory.song/2`: one new file, `brief.txt`, and one new block, `from_cell.brief`

**Testing**: CTest `cli.factory_from_cell` (the real command on made-up run folders) and `core.factory_sent_brief` (the reader)

**Target Platform**: Windows x64; the same code on Linux and macOS

**Performance Goals**: none; one more small file is read

**Constraints**: nothing is sent; a refusal writes nothing; the files of songs with pool briefs keep their bytes

**Scale/Scope**: 2 headers, 3 source files, 2 tests, 1 document

**Since 2026-12-23**: src/orchestration/factory_from_cell.cpp also compares the hash of the pool file with the plan's `pool_sha256` before it looks for the
stored brief (FR-014).

## Constitution Check

- I, II: no new dependency, no connection, Qt-free. Met.
- III: the reader is used in place, not copied. Met.
- IV: no MIDI is written. Not concerned.
- V: tests on the real command and on the reader, with a planted fault. Met.
- VI: no claim about quality. Not concerned.
- VII: the record names the brief that was sent; no song or brief text of a person goes into the tests. Met.

## Design

1. `factory_cells.h`: the reader of the list gets a name of its own, `readStoredBriefs(file, only)`. With `only` it opens the brief file of that
   one number (FR-007). Its message for a changed brief names both hashes. `readArmCells` uses it as before, with every number.
2. `factory_from_cell.cpp`: when the plan's arm has `sent_briefs` (the hash of the list):
   1. find the list: `--sent-briefs`, else `sent-briefs.json` beside the run folder;
   2. compare its hash with the plan's, read the cell's entry, compare the text's hash with the entry;
   3. build the request with `assembleContinuity`, as the plan did, and compare it with the plan's `request_sha256` and the entry's `prompt_sha256`.
   All of this comes before the first write, where the pool's brief is checked today.
3. The header: `brief.sha256` is the stored brief's hash, `brief.seed` stays the pool's seed; `from_cell.brief` as in [data-model.md](data-model.md).
4. `brief.txt` is written before the send event, and the event lists it.
5. `factory_cli.cpp`: the option `--sent-briefs`; the usage text.
6. `docs/cli/README.md`.

A plan without `sent_briefs` takes the old way; no new field and no new file (FR-010).

## Project Structure

```text
include/midigenesis/orchestration/factory_cells.h
include/midigenesis/orchestration/factory_from_cell.h
src/orchestration/factory_cells.cpp
src/orchestration/factory_from_cell.cpp
src/cli/factory_cli.cpp
tests/cli/factory_from_cell.cmake
tests/core_standalone/factory_sent_brief_check.cpp
docs/cli/README.md
```

**Structure Decision**: the existing files of `from-cell`; no new source file and no new test registration.

## Order

The branch stands on fix/mg-4119-record-event (654f8d38ed), because both change `factory_from_cell.cpp`.
