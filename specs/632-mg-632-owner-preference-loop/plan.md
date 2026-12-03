# Implementation Plan: MG-632 Owner preference loop

**Branch**: `feat/mg-632-preference-loop` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/632-mg-632-owner-preference-loop/spec.md`

## Summary

Turn the research lead's ad-hoc listening script into a product loop (EP-11): build a blind listening package whose
pairs are side-balanced (Euler orientation), shuffled from a seed and extended with swapped repeated pairs; write the
clips and a blank CSV sheet into the listening folder and the answer key to a separate path outside it; parse a filled
sheet, fit the existing MG-283 Bradley-Terry model and report per-variant ranking weights (the MG-506 "preferred over
an average" scale plus a normalised weight), the consistency rate on repeated pairs and the share of side-A choices,
always labelled with the provenance (`synthetic-test` never counts as owner listening). An `owner-run` sheet over
stored candidates is imported as the person's MG-504 choices, which the MG-506 ranking already weights. Offline CLI
`midigenesis listen package|rank`.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX)
**Primary Dependencies**: mg_core only (analysis/preference MG-283, orchestration preference_feedback MG-504,
candidate_store MG-363, workspace service). No Qt, no network.
**Storage**: package files (clips, `sheet.csv`, key JSON) on the local file system; imported choices as MG-504
`candidate.preference` events in the song workspace (existing schema, no migration).
**Testing**: Qt-free `mg_core_tests` program `preference_loop_check` (every preset including core-only) and CLI CTest
cases on committed synthetic fixtures (`tests/fixtures/listening_loop/`).
**Target Platform**: Windows x64 native.
**Project Type**: library module + CLI subcommand.
**Performance Goals**: package plan of 32 variants (496 pairs capped at 200 trials) under 100 ms; rank under 100 ms.
**Constraints**: offline, deterministic, bounded inputs (16 MiB text files, 512 MiB clips, 32 variants, 200 trials).
**Scale/Scope**: one listener per sheet.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchain | C++20/MSVC/CMake presets only | pass |
| II Local-first core | all logic in mg_core, no Qt/network; seeded `RandomStream` | pass |
| III Optional integrations | no provider, no download, no automatic contact | pass |
| IV MIDI correctness | no MIDI change; clips copied verbatim, originals never modified | pass |
| V Test-first | red-phase log before implementation; tests map to FR/SC | pass (planned) |
| VI Honest claims | synthetic fixtures labelled; "owner listening: no" unless `owner-run`; no listening performed | pass |
| VII Privacy | preference data local; key stays outside the listening folder; no upload | pass |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/632-mg-632-owner-preference-loop/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/listening-loop.md
├── checklists/requirements.md, checklists/preference-loop.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/analysis/preference_loop.h     # package plan, sheet, key, rank (mg::pref)
src/analysis/preference_loop.cpp
include/midigenesis/orchestration/listening_import.h  # owner-run sheet -> MG-504 choices (mg::orch)
src/orchestration/listening_import.cpp
src/cli/listen_cli.cpp                              # midigenesis listen package|rank
src/cli/main.cpp, src/CMakeLists.txt                # one-line dispatch + source registration (shared, minimal)
tests/core_standalone/preference_loop_check.cpp
tests/round5_listening.cmake, tests/CMakeLists.txt  # one include line (shared, minimal)
tests/fixtures/listening_loop/                      # synthetic variants, clips, key, blank + filled synthetic sheets
docs/guides/listening-loop.md
```

**Structure Decision**: analysis layer for the pure package/sheet/rank logic (beside MG-283 preference.h, which it
reuses unchanged); orchestration layer for the workspace import (beside MG-504, which it calls); CLI file like MG-631.

## Design

### Package planning (pure)

1. Validate: 2..32 variants, ids 1..128 bytes of `[A-Za-z0-9._:@-]`, unique; clip path non-empty. Pairs: explicit list
   (each distinct, known, no self pair, no duplicate unordered pair) or all unordered pairs in variant order.
   `pairs + repeats` at most 200; `repeats <= pairs`.
2. Repeats first: the first `repeats` pairs of a seeded permutation are repeated with sides swapped. An original and
   its swapped repeat add one A and one B to each of its two variants, so they are balance-neutral (implementation
   finding: swapping a repeat after orienting every pair broke balance for K4 with 2 repeats).
3. Orientation: Euler orientation of the remaining (non-repeated) pairs (add a virtual vertex joined to each odd-degree vertex, walk
   an Euler circuit per component with Hierholzer, orient edges along the walk, drop virtual edges) gives
   |A - B| <= 1 for every variant. Starting vertex and adjacency order follow the seeded stream so the orientation is
   reproducible.
4. Order: seeded Fisher-Yates over all trials, then up to 2000 re-draws until (a) no two adjacent trials share a pair
   and (b) every repeat comes at least 2 positions after its original; if none satisfies, a deterministic constructive
   fallback places originals first (shuffled, no adjacent equal pair) and repeats after; if constraints still fail,
   `pref.loop.repeats`.
5. Package id `lp-` + 16 hex digits of FNV-1a 64 over the canonical key content (seed, variant ids, trials).

### Files

- Listening folder: `trialNNN_A<ext>`, `trialNNN_B<ext>` (NNN 3 digits), `sheet.csv`. No other file.
- Key (`mg.listening.key/1` JSON, canonical dump): package id, seed, variants (id, clip as given), trials
  (trial, a, b, repeatOf), side counts, note "answer key: keep outside the listening folder".
- Write order: validate all (key path outside folder: both absolute and `weakly_canonical`, compared element by element case-insensitively since Windows paths are (analysis U1); no existing
  `sheet.csv` or key, every clip a regular file 1..512 MiB) → create folder → copy clips (size verified) → key
  (atomic) → sheet (atomic, last; its presence marks a complete package).

### Sheet

```text
# midigenesis listening sheet v1
package,lp-0123456789abcdef
provenance,
# Write A, B or = (or same) in the choice column for each trial; leave blank to skip.
# Set provenance to owner-run if you filled this sheet yourself (synthetic-test is for generated fixtures).
trial,clip_a,clip_b,choice
1,trial001_A.mid,trial001_B.mid,
```

Parser: UTF-8 BOM, CRLF, surrounding spaces and double quotes tolerated; `#` lines and blank lines ignored; extra
trailing columns ignored (a `note` column is allowed); trial rows must cover 1..N exactly once.

### Ranking

Comparisons: A → outcome 1 (a preferred), B → -1, `=` → 0; provenance `owner-run` → `Provenance::User`,
`synthetic-test` → `Provenance::Synthetic`. `fitBradleyTerry` with caller options (default MG-283 options).
Per variant: compared variants get strength, SE, comparisons, `preferredOverAverage = 1/(1+e^-s)`,
`weight = e^s / Σ e^s` over compared variants; uncompared → unknown, listed after compared in package order.
Consistency: repeats with both presentations rated; consistent when same winner variant or both `=`.
Side-A share: decisive choices naming side A / decisive choices. Labels: `ownerListening` true only for `owner-run`
with at least one rating; text always prints `consistency: <rate>|unknown (k of m repeated pairs)`.

### Workspace import (transaction boundary)

`importListeningSheet` validates everything first (person actor, provenance `owner-run`, every variant a stored
candidate of one task) and writes nothing on refusal; then calls `recordPreference` per rated trial not already
active (reason `blind listening <id> trial <n>`), oldest trial first. Each choice is one append-only event (the MG-504
transaction); a failure mid-way returns the error after earlier choices are stored; a re-run completes idempotently.
No new event kind, no schema migration. MG-506 `rankVariants` with `preferenceWeight > 0` then reflects them.

### CLI

`midigenesis listen package --variants VARIANTS.json --out DIR --key KEY.json [--repeats N] [--seed N]` and
`midigenesis listen rank --key KEY.json --sheet SHEET.csv [--text]`. VARIANTS.json: `{"variants":[{"id","clip"}],
"pairs":[["a","b"]]?}`; relative clip paths resolve against the VARIANTS.json folder. Exit codes 0/2 usage/3 I/O/4
parse/5 validation. Never contacts a model.

## Tests (fixture/oracle)

- Planner: side balance |A-B| <= 1 for n = 2..32 (all pairs, capped) and explicit pairs; no adjacent same pair;
  repeat gap >= 2; determinism; error table.
- Files: key-inside refusal (same dir, nested subdir, dir itself) writes nothing; existing sheet refusal; missing
  clip; folder content is exactly clips + sheet; no variant id appears in any folder file name or in the sheet.
- Sheet: round-trip blank; every refusal (package id, choice, duplicate, missing, unknown trial, provenance);
  CRLF/BOM/quotes/`same`.
- Rank oracle: independent `fitBradleyTerry` on hand-built comparisons equals the loop's strengths; weights sum to 1;
  consistency on hand-counted fixture (e.g. 1 of 2); synthetic labels; blank sheet → no data, all unknown.
- Import: synthetic refusal writes nothing; agent actor refusal; in-memory owner-run code-path sheet (never on disk)
  records choices, MG-506 ranking order follows them; second import records 0, skipped = rated.
- CLI: rank on fixture blank vs filled sheets (text regex), package into the build tree, key-inside refusal, usage.
- Regressions: `core.preference*`, `core.variant_ranking`, `core.pairwise_judge`, `cli.*`, `album`, `workspace`,
  `governance.`/`docs.`/`research` suites.

## Complexity Tracking

None.
