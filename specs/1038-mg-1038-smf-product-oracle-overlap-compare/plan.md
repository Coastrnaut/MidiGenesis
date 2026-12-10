# Implementation Plan: SMF product/oracle overlap compare and program-change rule

**Branch**: `round8/mg-1037-1041-smf` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1038-mg-1038-smf-product-oracle-overlap-compare/spec.md`

## Summary

Test the product SMF writer and reader against the independent oracle of MG-1037, and append byte offsets to the
product reader's refusal messages. A product test program `smf_contract_tool` (runner `mg_core_tests`, links
`mg_core` only) builds the overlap and channel/control compositions in code, exports them with the current export
version, imports files, and reads malformed files. A CMake driver runs it and the separate `mg_oracle_smf` on the same
files and compares both with hand-written expectations. CTest `export.smf_contract`. The only product change is the
message text of `readSmf`/`readVlq` refusals (codes unchanged, no SMF byte change).

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free), CMake 3.25 script driver
**Primary Dependencies**: mg_core (compositionToSmf, writeSmf, readSmf, smfToComposition); mg_oracle_smf as a program
**Storage**: `tests/export/smf_contract/expected/*.txt` (hand-written), `planted/*.txt`
**Testing**: CTest `export.smf_contract` (new); `oracle.smf_contract`, `core.*` SMF tests and goldens unchanged
**Target Platform**: Windows x64 of record; portable
**Project Type**: product test plus a small core message change
**Constraints**: no exported byte changes (FR-009); product test and oracle never share code; implement after MG-1025
(S12) and MG-1037
**Scale/Scope**: 5 export cases, 8 import cases, about 12 refusal rows

## Constitution Check

| Principle | Status |
|-----------|--------|
| IV Verified MIDI correctness | Pass: product output read by an independent oracle with hand expectations. |
| V Test-first | Pass: expectations and planted values before code. |
| Qt-free core | Pass: only message text in src/midi; test program in mg_core_tests. |
| Determinism / goldens | Pass: no byte change; golden suites rerun as targeted tests. |
| Oracle independence | Pass: the oracle stays a separate program. |

Post-design re-check: unchanged (Pass).

## Project Structure

```text
specs/1038-mg-1038-smf-product-oracle-overlap-compare/ plan.md research.md data-model.md quickstart.md contracts/ tasks.md
src/midi/smf.cpp                      # refusal messages gain " at offset N" (codes unchanged)
tests/export/smf_contract/
├── CMakeLists.txt                    # mg_test_program(mg_core_tests smf_contract_tool ...), add_test export.smf_contract
├── smf_contract_tool.cpp             # export / import / read modes (product side)
├── SmfExportContract.cmake           # driver: runs tool + oracle, compares with expected/, planted/
├── cases.txt                         # case table
├── expected/*.txt                    # hand-written expectations
└── planted/*.txt                     # wrong expectations that must be rejected
tests/CMakeLists.txt                  # one include line for tests/export/smf_contract
```

## Design

1. **Export cases** (built in code, PPQ 480, export version 3): `overlap_basic` (60@0 len 480, 60@240 len 480),
   `overlap_unison` (60@0 len 480, 60@0 len 240), `overlap_none` (60@0 len 240, 60@240 len 240), `overlap_chain`
   (60@0 len 960, 60@240 len 960, 60@480 len 480), `overlap_cross_track` (Lead and Pad each 60@0 len 480 and 60@0 len 480 on different tracks... one note per track: Lead 60@0 len 480, Pad 60@240 len 480), `channels` (Drums ch 9 program 0: 36@0, 38@480; Bass ch 1 program
   33: 40@0 len 960 with CC64 127@0 and 0@1920; Keys ch 0 program 0: 60@0 len 1920 with bends +8191@0, -8192@480,
   0@960 and a stored program change 5 at 1920). `export` writes `<case>.mid` and prints the report lines
   (`SmfExportReport::describe`) or `no rewrites`.
2. **Oracle side**: the driver runs `mg_oracle_smf --tuples` on each exported file (notes) and `--dump` for `channels`
   (events); expected files are hand-written from the rule text.
3. **Import compare**: `import FILE` prints the product notes as `track <name> pitch P onset O duration D velocity V`
   at 480 PPQ (exact conversion; non-whole values print `ppq_not_integral`) sorted, plus `warning <code> tick T`. The
   driver also runs the oracle `--tuples` and a small CMake transform of the oracle JSON into the same line form, then
   compares product lines with oracle lines (multiset by sort) and warnings with flags (mapping of FR-003).
4. **Round trip**: `roundtrip <case>` exports then imports with the product and prints per track name: notes,
   program, controls; compared with the hand-written expectation.
5. **Refusals**: `read FILE` prints `refused: <code>: <message>`; the driver compares with expected lines whose
   offsets equal the oracle offsets (allowed differences listed in `expected/offsets.txt` with reasons).
6. **Reader messages**: each `R::fail(code, msg)` in `readSmf`/`readVlq` gets ` at offset N` by the clarified rule.

## Complexity Tracking

None.
