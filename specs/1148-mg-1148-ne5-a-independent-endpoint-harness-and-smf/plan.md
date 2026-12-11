# Implementation Plan: NE5' a, independent endpoint harness and SMF multiset

**Branch**: `round8/specs-w1148` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1148-mg-1148-ne5-a-independent-endpoint-harness-and-smf/spec.md`

## Summary

MG-1148 delivers slices E1 and E2 of steer §6 NE5'. E1: a new independent oracle program `mg_oracle_ne5`, built with
`mg_add_oracle_target` from standard C++20 sources under `tests/oracles/ne5/` plus the independent SMF reader and
reporting pairing of MG-1037 (`tests/oracles/fileformat/smf.cpp`, `tuples.cpp`, `sha256.cpp`) and the oracle family's
own JSON reader (`tests/oracles/metric_family/json.cpp`). It links no product library, has no product include
directory and includes no product header. Independence is enforced three ways: a configure-time check in
`tests/oracles/ne5/Register.cmake` that stops configuration when the endpoint's link closure or include directories
reach a product library (`mg_*`, Qt) or a product include path; the existing `governance.oracle_independence` test,
which now also requires `target=mg_oracle_ne5` in the real list and detects one more planted variant
(`mg_oracle_planted_ne5`); and a new `ne5.link_check` test that configures two tiny planted CMake projects (no compiler,
`LANGUAGES NONE`) whose NE5'-like target links a stand-in `mg_core` or names the product include folder, and expects
configuration to fail naming it. Every report carries an endpoint identity hash: sha256 over the binary's sha256 and
the sha256 of a sorted source manifest (`mg_oracle_ne5.sources`, written beside the binary by a POST_BUILD step).

E2: `mg_oracle_ne5 --song <song.json> --out <dir>` parses the exported SMF with the oracle reader, pairs notes in
reporting mode (velocity 0 is note-off, first in first out per channel and key), maps each track by its name through
the song's role map, and writes the multiset of canonical events (role, channel, track, on tick, off tick, pitch,
velocity) with multiplicity in raw source ticks to `<song_id>.multiset.tsv`, plus `<song_id>.ne5.json` (endpoint
hash, input sha256 values, failures, verdict). It fails the song with named codes for a missing window, a missing
record, an empty role-mapped track, unclosed or unmatched notes, an unmapped role, an ambiguous track name and an
oracle refusal (with byte offset). The CTest `ne5.independent_multiset` runs hand-typed fixtures against hand-written
expected outputs and the planted failure cases. No product code, provider, network or study data is involved.

## Technical Context

**Language/Version**: C++20 (standard library only), CMake 3.25+ script mode for tests

**Primary Dependencies**: the independent oracle sources of MG-1037 (`smf.cpp`, `tuples.cpp`, `sha256.cpp`) and
`metric_family/json.cpp`; `mg_oracle_smf --hex2mid` to turn hand-typed hex listings into fixture `.mid` files once

**Storage**: files only: hand-typed fixtures under `tests/oracles/ne5/contract/`, reports in a CTest work folder

**Testing**: CTest `ne5.independent_multiset`, `ne5.link_check`; updated `governance.oracle_independence`
(8/8 planted cases); unchanged `oracle.smf_contract` and `governance.r6_oracle_smf_parity` (SC-005)

**Target Platform**: Windows x64 MSVC (record), Linux and macOS development builds (standard C++ only, no seams)

**Project Type**: independent test oracle (command-line program inside the test tree)

**Performance Goals**: each fixture song under 1 s; whole test under the 300 s timeout used by the oracle tests

**Constraints**: never links mg_core or any `mg_*`/Qt library; no product include path or header; no network, no
provider; reads only the paths named on its command line; writes only into `--out`; never overwrites a report;
refuses input or output paths with a `MidiGenesis-out` or `r6-holdout` path component; fixture-only in this feature
(no study cell is ever an input before its last end record, design v6.9 §11)

**Scale/Scope**: 3 hand fixtures, 9 planted cases, about 600 lines of C++ and 250 lines of CMake

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | C++20 + CMake target in the normal test tree; builds on the Windows record preset and the Linux/macOS presets with no `_WIN32` code | PASS |
| II Offline, deterministic core | mg_core untouched; the endpoint is offline and deterministic (no time or random values in reports; SC-004) | PASS |
| III Modular, safe integrations | no provider, network or download; endpoint is a separate test program | PASS |
| IV Verified MIDI correctness | strengthens independent parsing: malformed files are refused with the oracle's byte offset (US2 AS4) | PASS |
| V Test-first evidence | hand-written expected outputs and planted cases are written before the code (tasks order); tests fail without the endpoint | PASS |
| VI No unsupported claims | fixture results only; no Q10 verdict on study songs is claimed by this feature | PASS |
| VII Provenance, privacy | no third-party code, no personal data; fixtures hand-typed | PASS |
| Scope rules (CLAUDE.md) | no Python; tooling is C++/CMake; core stays Qt-free; frozen bin-root, freeze worktree, reserve binaries and MidiGenesis-out folders untouched | PASS |

Post-design re-check (after Phase 1): PASS, no violations; Complexity Tracking left empty.

## Project Structure

### Documentation (this feature)

```text
specs/1148-mg-1148-ne5-a-independent-endpoint-harness-and-smf/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── ne5-cli.md          # command line, exit codes, path rules
│   └── ne5-reports.md      # song input file, multiset TSV, JSON report, failure codes
├── checklists/
└── tasks.md                # /speckit-tasks
```

### Source Code (repository root)

```text
tests/oracles/
├── CMakeLists.txt                     # include ne5/Register.cmake; PASS pattern 7/7 -> 8/8; planted ne5 target
├── OracleIndependenceTest.cmake       # require target=mg_oracle_ne5; detect mg_oracle_planted_ne5
├── planted/ne5_link/planted_ne5.cpp   # planted endpoint variant (links mg_core, product include), never built
└── ne5/
    ├── PROTOCOL.md                    # author, date, sources read / not read, independence statement
    ├── Register.cmake                 # target, POST_BUILD source manifest, configure-time check, tests
    ├── IndependenceCheck.cmake        # mg_ne5_assert_independent(<target>) (configure time)
    ├── HashSources.cmake              # writes mg_oracle_ne5.sources (sorted "sha256  relpath")
    ├── LinkCheck.cmake                # ne5.link_check driver (configures planted projects)
    ├── link_planted/{clean,link_core,include_product}/CMakeLists.txt
    ├── Ne5Multiset.cmake              # ne5.independent_multiset driver
    ├── main.cpp                       # command line, path rules, no-overwrite
    ├── ne5.h / ne5.cpp                # song input, multiset, failure checks, report writers, identity hash
    └── contract/
        ├── README.md
        ├── cases.txt
        ├── hex/*.hex                  # hand-typed SMF listings
        ├── mid/*.mid + manifest.sha256
        ├── songs/*.json               # song input files (window list, role map, division)
        └── expected/*.multiset.tsv, *.verdict.txt
```

**Structure Decision**: the endpoint follows the existing oracle layout (`tests/oracles/lock` of MG-1102 is the
closest pattern: own folder, `Register.cmake`, contract folder, driver script judged by exit code). MG-1149 extends the
same target and folder with the rebuild, lineage, receipts and frozen version hash.

## Complexity Tracking

No constitution violations.
