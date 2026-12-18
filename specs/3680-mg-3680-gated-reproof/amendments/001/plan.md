# Implementation Plan: MG-3680 amendment 001 · V2 re-export and census dispositions

**Branch**: `feat/mg-3611-3680a` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: specs/3680-mg-3680-gated-reproof/amendments/001/spec.md. The parent spec, plan and tasks of MG-3680 stay
unchanged.

## Summary

This amendment extends the gated re-proof (`midigenesis factory reprove`) with two new plan item kinds and with census
labels.

- **`reexport`**: rebuilds a credited V2 chart sheet into MIDI on the running build, using the item's V1 credit text.
  It compares the result with the archived V2 MIDI: the hashes, the conductor track, the track counts, the ordered
  events and the control events. The re-exported file is kept as `reexport/<id>.mid` in the report folder.
- **`record`**: gives a disposition to a census row that has no inputs that can be re-proved.

Any item may carry census labels and the historical maker and scorer text. The report gains per-label counts, and a
`census.tsv` is written beside `reprove.json`.

**Lead addition (2026-12-18, US4, FR-A14..A19)**: a third item kind, `harness`, re-proves a harness song folder (the
chart source, the delivered MIDI and the prompt, with no song record or post.json). It checks the files and their
hashes, then calls the post-step computation in memory twice, once under the archived rule set and once under the
current one. It compares the archived-rules MIDI and judgement with the archive and discloses any rule change. A plan field,
`harness_lists`, turns the rows of tab-separated folder lists into items before validation, so the 400 songs, the 200 V2
re-exports and the census rows share one path. Reexport items gain an optional `folder` and `midi_sha256`.

Everything is added in the Qt-free re-proof module. The CLI is unchanged, because it passes the plan through.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang and Apple Clang in CI).

**Primary Dependencies**: mg_core only:

- `chart::compileChart` with `ExpandOptions::credit` (include/midigenesis/mgl/chart.h);
- the core JSON and sha256 helpers;
- `platform::placeNewFile`.

**Storage**: files only:

- the plan, read only;
- the new report folder: `reprove.json`, `census.tsv` and `reexport/*.mid`.

**Testing**:

- `core.factory_reprove` (tests/core_standalone/factory_reprove_check.cpp) for the planted cases;
- `cli.factory_reprove` (tests/cli/factory_reprove.cmake) for the end-to-end run on the funk-002 dev fixture.

**Target Platform**: Windows x64 (record), Linux and macOS (CI).

**Project Type**: a library (mg_core orchestration) plus the existing CLI command.

**Performance Goals**: re-exporting 200 sheets in one run within a few minutes. Each sheet is one chart compile plus a
linear event listing.

**Constraints**:

- no model call, network connection or child process;
- Qt-free;
- writes only inside the new report folder;
- synthetic fixtures only.

**Scale/Scope**: at most 10000 items per plan (the existing limit). For the real run this means 200 V2 sheets plus the
census rows.

## Constitution Check

| Principle | How the plan meets it |
|-----------|-----------------------|
| I. Native toolchains | No new toolchain or dependency. |
| II. Offline, deterministic core | The new code is in mg_core and makes no network or model call. Re-export bytes are deterministic for the same chart, credit and build. |
| III. Modular engines | Uses the chart compiler through its public header. No new dependency direction. |
| IV. Verified MIDI correctness | The event lister is bounded: it reads only inside the declared track lengths, stops on a malformed file and reports "unparsed". Archived MIDI is never overwritten. The re-export is written to a new folder through a temporary name. |
| V. Proportionate verification | Focused planted tests in core and CLI. The real 200-sheet run belongs to Music and the census gate, not to this branch. |
| VI. No unsupported claims | The tool reports differences only. It claims no score or quality. |
| II (harness) | The harness re-judge calls the same in-memory post-step computation as factory records. It writes nothing into harness folders; files are only read and hashed. |
| VII. Provenance | Historical maker and scorer text is copied verbatim and never invented. No Music file is committed. |

Gate result: PASS before design and after design. Nothing needs justifying.

## Project Structure

### Documentation (this amendment)

```text
specs/3680-mg-3680-gated-reproof/amendments/001/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/reprove-amendment-001.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_reprove.h   # census label set, census file name, new totals documented
src/orchestration/factory_reprove.cpp                 # readPlan (reexport, record, census, historical); reproveReexport;
                                                      # reproveRecord; raw SMF event lister; census.tsv; reexport files
tests/core_standalone/factory_reprove_check.cpp       # planted re-export, record, census and refusal cases
tests/cli/factory_reprove.cmake                       # end-to-end: re-export of the funk-002 dev chart, census.tsv rows
docs/cli/README.md                                    # "Factory re-proof (MG-3680)": the new kinds and outputs
```

**Structure Decision**: one module. All new logic sits beside the existing song and step re-proofs in
factory_reprove.cpp. Placing a new file and writing the report keep their existing order: the re-export files and
census.tsv are written into the new folder first, and reprove.json is placed last. A stopped run therefore never leaves
a report without its companion files.

## Complexity Tracking

No constitution violations to justify.
