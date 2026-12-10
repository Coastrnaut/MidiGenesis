# Implementation Plan: SMF oracle contract byte fixtures, error offsets and note tuples

**Branch**: `round8/mg-1037-1041-smf` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1037-mg-1037-smf-oracle-contract-byte-fixtures/spec.md`

## Summary

Extend the independent SMF oracle (`tests/oracles/fileformat`, target `mg_oracle_smf`, MG-861) with: refusal
details (byte offset, track, status) kept in the error object so the pinned reason texts stay; a reporting pairing
mode; the S-1 note-tuple layer at 480 PPQ with flags; and four command modes (`--check`, `--tuples`, `--hex2mid`,
`--mutate`). Add hand-typed hex fixtures (AC01, AC02, AC05, H10 T1-T8, S-6 G09/G10a/b/c/G14), their committed `.mid`
bytes, a sha256 manifest and hand-written expected outputs, plus planted wrong expectations. A CMake driver
(`SmfContract.cmake`) runs them as CTest `oracle.smf_contract`. No product file changes.

## Technical Context

**Language/Version**: C++20 (standard library only, oracle independence rule); CMake 3.25 script driver
**Primary Dependencies**: none beyond the existing oracle sources (smf.cpp, sha256.cpp)
**Storage**: committed files under `tests/oracles/fileformat/contract/` (hex, mid, expected, planted, manifest)
**Testing**: CTest `oracle.smf_contract` (new); `governance.r6_oracle_smf_parity` (must stay 23/23) and
`governance.oracle_independence` (must stay clean)
**Target Platform**: Windows x64 of record; Linux/macOS build the same portable code (CMake script, no shell)
**Project Type**: test oracle (tests/ tree)
**Performance Goals**: whole contract run under 30 s; fixtures are a few hundred bytes each
**Constraints**: `--dump` output, the self-test line and every existing reason text byte-identical; no product
include; fixtures never written by product code; S6/H10 sources never edited
**Scale/Scope**: about 30 fixtures, 4 new command modes, one new source pair (tuples.h/.cpp)

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: portable C++20 and a CMake script; no shell, no Python. |
| II Offline, deterministic | Pass: fixed seed 1037, no network, no clock. |
| IV Verified MIDI correctness | Pass: this is the independent reader contract with hand goldens and negatives. |
| V Test-first with evidence | Pass: expected outputs and planted wrong values are written before the code (tasks order). |
| VI Honest quality | Pass: flags reported, never rounded or hidden. |
| Qt-free core / product untouched | Pass: no src/ or include/ change. |
| Oracle independence | Pass: standard library only, target registered with `mg_add_oracle_target`. |
| Holdout and spend rules | Pass: no provider, no out/ read. |

Post-design re-check: unchanged (Pass).

## Project Structure

### Documentation (this feature)

```text
specs/1037-mg-1037-smf-oracle-contract-byte-fixtures/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/oracle-smf-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/oracles/fileformat/
├── smf.h, smf.cpp            # SmfError gains offset/track/status (what() unchanged); every throw sets them
├── tuples.h, tuples.cpp      # NEW: reporting pairing, note tuples at 480 PPQ, flags, region helper, canonical JSON
├── smf_main.cpp              # NEW modes --check, --tuples, --hex2mid, --mutate (existing modes unchanged)
├── SmfContract.cmake         # NEW: CTest driver for oracle.smf_contract
└── contract/                 # NEW
    ├── README.md             # one paragraph: provenance (hand-typed, S6/H10 citations), how to add a case
    ├── cases.txt             # case table: name, mode (check|tuples|dump), fixture, expected file
    ├── hex/*.hex             # hand-typed byte listings with comments
    ├── mid/*.mid             # committed bytes produced once by --hex2mid from hex/
    ├── manifest.sha256       # sha256 of every mid/*.mid and of the nine planted/corrupt_*.mid (S6 values)
    ├── expected/*.txt        # hand-written expected outputs
    └── planted/*.txt         # planted wrong expectations (one field changed), each must be rejected
tests/oracles/CMakeLists.txt  # tuples.cpp added to mg_oracle_smf; oracle.smf_contract registered
```

**Structure Decision**: everything stays in the oracle family folder; the oracle target list is unchanged apart from
one added source, so `governance.oracle_independence` keeps checking it.

## Design

1. **Refusal details.** `SmfError(reason, offset = -1, track = -1, status = -1)`; `what()` returns the reason only.
   `parseSmf` and `parseTrack` pass the absolute offset (the parser already indexes the whole file), the chunk's track
   index and the running/current status. Offset rule: spec Clarifications. `--dump` keeps printing `what()` only.
2. **Reporting pairing.** `pairNotes(events, trackIndex, eotTick)` returns spans plus `unmatched_off` and
   `unclosed_note` entries; FIFO per (channel, key); an open note ends at `eotTick`. `noteSpans` stays as is.
3. **Tuples.** `readTuples(const SmfFile&)` → `TupleReport { tuples, flags, tempo480, meter480 }`. Track id = first
   FF 03 text; program = first program change (else `none`); ticks scaled by `t*480/division` with remainder check
   on onset and off separately; a remainder adds `ppq_not_integral` and drops that note. Name ambiguity checked over
   note-bearing tracks only.
4. **Canonical JSON.** One object; fixed key order; one tuple or flag per line, so a line diff names the field.
   No division in the body (T1/T2 identity); `"ppq": 480` constant.
5. **Driver.** For each case row: hex2mid → compare sha256 with manifest and with the committed mid; run the mode;
   compare exact text with `expected/`; for each `planted/` file assert the output differs and print the first
   differing line. Then `--mutate` per fixture. Final line: `smf contract: N/N cases, P/P planted rejected,
   M mutations (R read, F refused, 0 out-of-file offsets)`.

## Complexity Tracking

None.
