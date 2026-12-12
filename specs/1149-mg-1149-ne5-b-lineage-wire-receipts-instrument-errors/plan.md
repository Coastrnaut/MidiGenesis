# Implementation Plan: NE5' b, lineage, wire receipts, instrument-error classes, frozen version

**Branch**: `round8/specs` (spec folder `specs/1149-mg-1149-ne5-b-lineage-wire-receipts-instrument-errors`) |
**Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1149-mg-1149-ne5-b-lineage-wire-receipts-instrument-errors/spec.md`

## Summary

MG-1149 adds the Q10 decision to the independent NE5' endpoint that MG-1148 builds (harness, endpoint identity hash,
canonical SMF multiset). From raw run records only, NE5' rebuilds each song (own reader for the accepted answers,
delivered tool-result receipts, declared whitelisted transforms and export rules), gives every exported note one of the
five origins or the status `unattributed`, checks the wire `result` records and run label/binary identity, checks the
MG-1134 lineage sidecar against the rebuild (never the reverse), and assigns each failed song one cause class
(model, instrument, ambiguous) with flags, in the order and precedence of q10-rule-v2 §6-§7. A set report gives per-arm
class and flag counts, the pilot no-go verdict and the instrument-excluded sensitivity membership (§8). A separate
freeze step writes a never-overwritten frozen version record (endpoint identity hash plus the sha256 of the rule and
case files); every run checks it first and refuses a changed binary, rule file or case file by name.

The CTest `ne5.lineage_receipts` runs every song row (45), pilot dry run (5) and sensitivity dry run (4) of
q10-cases-v2.md as hand-built fixtures against one expectation file that pins the case file's sha256, checks the
swapped-class planted expectation (Q10-X02: 2 mismatches, fail) and the three planted version refusals. The work is
test-side C++ (tests/oracles), standard library only, no product link, no network, no provider.

## Technical Context

**Language/Version**: C++20 (standard library only), CMake 3.25+ scripts for the test driver.

**Primary Dependencies**: the MG-1148 NE5' endpoint target and its sources (identity hash, SMF multiset); the existing
independent oracle sources `tests/oracles/fileformat/smf.cpp` (SMF parser, MG-1037), `sha256.cpp` and
`tests/oracles/metric_family/json.cpp` (minimal JSON reader). No mg_core, no product header, no Qt.

**Storage**: files only. Inputs: one case directory per song (records + SMF); outputs: one new output folder per run
(per-song JSON report, multiset TSV from MG-1148, set report JSON). Frozen version record: one JSON file, created once.

**Testing**: CTest `ne5.lineage_receipts` (CMake `-P` driver, pattern of `oracle.smf_contract`); the existing
`governance.oracle_independence` covers the endpoint through the oracle target list (MG-1148 FR-002).

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 dev CI.

**Project Type**: independent checker (oracle endpoint) plus fixtures; no product code changes.

**Performance Goals**: the full fixture suite (54 rows plus 4 planted refusals) under 60 s in the Release test preset.

**Constraints**: Qt-free and product-free (configure-time link check from MG-1148); offline (no socket API used);
never overwrite an existing output or frozen record; fail closed (anything unreadable or undeclared is `unattributed`
or a record failure, never a pass); per-arm counts only in report files, never on the console (Q sealing); no run on
study core or extension cells; quiet-window and frozen-folder rules (FR-010, research.md R9).

**Scale/Scope**: 45 song fixtures, 5 pilot and 4 sensitivity set files, 1 planted expectation file, 3 planted version
cases; songs of up to 16 windows in fixtures (bounds: 64 windows, 100 000 notes, 32 transform depth per song, typed
refusal above).

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | C++20 + CMake, built by the existing presets on Windows, Linux, macOS; no Python, no MinGW | PASS |
| II Offline deterministic core | Nothing added to mg_core; NE5' is offline and deterministic (byte-equal reports for byte-equal inputs) | PASS |
| III Modular, safe integrations | Independent endpoint under tests/oracles; no provider, no download, no network | PASS |
| IV Verified MIDI correctness | Reuses the independent SMF parser (MG-1037) via MG-1148; malformed input is a typed refusal; bounded sizes | PASS |
| V Test-first evidence | Expectation file transcribed from q10-cases-v2.md before code; planted wrong expectation (X02) and planted version changes must fail; mock-only fixtures never claim a real run | PASS |
| VI Honest claims | The checker reports only fixture verdicts; the RT reviewer, not the writer, recomputes the expected values before any F0 row 10 PASS (spec Assumptions) | PASS |
| VII Provenance | Research input files are byte copies pinned by sha256 with their research/paper source commit; MIT preserved | PASS |
| CLAUDE.md: mg_core Qt-free; no Python tooling | No Python added; no product library touched | PASS |
| CLAUDE.md: holdout and run folders | Fixtures are in-tree; NE5' refuses paths under `MidiGenesis-out` and `r6-holdout` (R9) | PASS |

No violations; Complexity Tracking is empty.

**Post-design re-check (after Phase 1)**: unchanged, PASS. The design adds only test-side sources, fixtures and one
CMake test driver; contracts keep the product-free and no-overwrite rules.

## Project Structure

### Documentation (this feature)

```text
specs/1149-mg-1149-ne5-b-lineage-wire-receipts-instrument-errors/
├── plan.md              # This file
├── research.md          # Phase 0: decisions R1-R11
├── data-model.md        # Phase 1: entities, fields, validation, classifier order
├── quickstart.md        # Phase 1: how to run and what to expect
├── contracts/
│   ├── ne5-q10-cli.md          # endpoint subcommands, exit codes, refusal codes, console rule
│   ├── q10-input-records.md    # case directory layout and record fields NE5' reads
│   ├── q10-expectation-file.md # expected.tsv format and planted swap file
│   └── q10-reports.md          # per-song report, set report, frozen version record
├── checklists/
└── tasks.md             # /speckit-tasks output
```

### Source Code (repository root)

```text
tests/oracles/ne5/                       # MG-1148 endpoint folder (MG-1148 owns main, multiset, identity hash)
├── q10_records.cpp / .h                 # MG-1149: case-directory reader (answers, receipts, wire, sidecar, run, snapshot, transforms, export rules)
├── q10_answer_reader.cpp / .h           # MG-1149: NE5' own reader of accepted answer bytes (declared note subset)
├── q10_rebuild.cpp / .h                 # MG-1149: rebuild, whitelisted transforms, origin assignment, multiplicity
├── q10_sidecar.cpp / .h                 # MG-1149: sidecar check (cause, chain, cycles, parents, current, identity)
├── q10_classify.cpp / .h                # MG-1149: record check, cause class, precedence, flags
├── q10_set.cpp / .h                     # MG-1149: set report, per-arm counts, pilot no-go, sensitivity
├── q10_version.cpp / .h                 # MG-1149: freeze step and version check
├── Q10LineageReceipts.cmake             # MG-1149: CTest driver of ne5.lineage_receipts
└── q10/
    ├── inputs/q10-rule-v2.md            # byte copy, sha256 01ad3410...09cdf3 (research/paper 430ab711d)
    ├── inputs/q10-cases-v2.md           # byte copy, sha256 fdf8cb3a...107263
    ├── inputs/SOURCE.md                 # source path, commit, sha256 of both copies
    ├── cases/<Q10-ID>/                  # one directory per song row (45): records + hex/<song>.hex + song.mid
    ├── sets/<Q10-Pxx|Q10-Sxx>.set       # pilot (5) and sensitivity (4) set files
    ├── expected.tsv                     # expectation file (pins q10-cases-v2.md sha256)
    ├── planted/expected-x02-swap.tsv    # Q10-X02: classes of R7-6d and R7-3a swapped
    └── manifest.sha256                  # pins every fixture file
tests/oracles/CMakeLists.txt             # adds the MG-1149 sources to the MG-1148 endpoint target and registers the test
```

**Structure Decision**: MG-1149 extends the MG-1148 endpoint target (same program, same identity hash, so every Q10
report names the hash that covers its own code) with new subcommands; it never creates a second checker. The target's
final name and main dispatcher are MG-1148's; this plan uses the working name `mg_oracle_ne5` and adapts to MG-1148's
plan if it differs (tasks T001). Fixtures follow the hand-typed hex pattern of `tests/oracles/fileformat/contract`.

T001 (implement, 2026-12-10): MG-1148 as implemented on this group branch keeps the name `mg_oracle_ne5`; its main
dispatcher is `tests/oracles/ne5/main.cpp` (`--identity`, `--song/--out`), its identity function is
`ne5::readIdentity(argv0)` in `tests/oracles/ne5/ne5.cpp` (binary sha256, sha256 of `mg_oracle_ne5.sources` beside the
binary, `endpoint_hash`), and its target is registered in `tests/oracles/ne5/Register.cmake`, where MG-1149 adds its
sources and the test `ne5.lineage_receipts` (instead of `tests/oracles/CMakeLists.txt`). Divergence note: the MG-1149
declarations share one header `tests/oracles/ne5/q10.h` instead of one header per source file.

## Dependencies and sequencing

- **MG-1148** (predecessor): endpoint target, main dispatcher, identity hash, multiset builder and its missing-window /
  empty-track checks. MG-1149 implement starts after MG-1148 is reported done (pipelined Spec Kit rule).
- **MG-1134** (predecessor): the sidecar, tool-result log and window-outcome record fields. NE5' reads its own input
  contract (contracts/q10-input-records.md), which names the b98 §2.2 fields; when MG-1134 fixes its field list, a
  field map is added to that contract (task T003). Implement does not start before that list is fixed (spec
  Assumptions); fixtures are hand-written to the NE5' contract and need no product run.
- Research inputs q10-rule-v2.md and q10-cases-v2.md are input files, not ledger edges; their copies are pinned.

## Complexity Tracking

None.
