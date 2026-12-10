# Implementation Plan: Independent locked-material and edit-cost oracle (MG-1102)

**Branch**: `round8/mg-1047-1050-oracles` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1102-mg-1102-lock-edit-cost-oracle-fixtures/spec.md`

## Summary

A new standard-C++ oracle `mg_oracle_lock` in `tests/oracles/lock/` scores one case (base SMF, output SMF or none,
lock and scope) by S-6's rules: it reads both files through MG-1037's independent SMF reader and note-tuple layer
(compiled into the target as sources, not edited), builds L and O as sorted tuple lists, counts the multiset
intersection and differences by one sorted merge, and computes P, D_lock, the scope checks, R_scope, E, E_max and
acceptable. The cases are hand-typed hex listings (SMF files derived with `mg_oracle_smf --hex2mid`, as MG-1037 does)
plus one `expected.json` with every case's inputs, expected values, derivation reference and planted wrong value,
pinned by `manifest.sha256`. A CMake driver (CTest `oracle.lock_contract`) checks the pins and the S-6 digest, runs
every case, every planted value and five defect switches, sends G21's scope notes to `mg_oracle_theory` for the key
label, and reports the product leg as not run until MG-1045 supplies a product command.

## Technical Context

**Language/Version**: C++20, standard library only; CMake 3.25 script mode
**Primary Dependencies**: MG-1037's `tests/oracles/fileformat/smf.cpp` and `tuples.cpp` (SMF reader, tuple layer);
`tests/oracles/metric_family/json.cpp` (oracle-side JSON reader); `mg_oracle_smf --hex2mid` (fixture bytes);
`mg_oracle_theory` (G21 key label, MG-1049)
**Storage**: `tests/oracles/lock/` sources, `PROTOCOL.md`, `Register.cmake`, `LockContract.cmake`, `contract/`
**Testing**: CTest `oracle.lock_contract` (new, TIMEOUT 300, judged by exit code and the final line);
`governance.oracle_independence` (real list gains `mg_oracle_lock`, planted count unchanged); targeted
`^(governance|docs)\.`, `^oracle\.`
**Target Platform**: Windows x64 of record; Linux/macOS build the same code
**Project Type**: test oracle (tests/ tree)
**Performance Goals**: about 60 oracle runs plus 30 planted comparisons and 5 x cases defect runs, well under 300 s
**Constraints**: no product code read or linked (the product SMF reader and writer, lock and export code, MG-1045);
MG-1037's files read, not edited; goldens and planted values before code; exact integer arithmetic only
**Scale/Scope**: about 500 lines of C++, about 25 hex fixtures, about 40 case entries

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: portable C++20 and CMake, no Python. |
| II Offline, deterministic | Pass: no randomness, clock or network; same input gives byte-identical output. |
| IV Verified correctness | Pass: research's hand goldens (S-6, checked twice), planted values, defect switches. |
| V Test-first with evidence | Pass: fixtures, expectations and planted values before code; logs in evidence/. |
| VI Honest quality | Pass: P undefined for an empty lock set, invalid outputs scored worst, product leg "not run", never passed. |
| VII Provenance | Pass: S-6 digest pinned, derivation reference per case, PROTOCOL records reads. |
| Product untouched | Pass: no `src/`, `include/`, `scripts/experiments/`, `tests/oracles/fileformat/` change. |

Post-design re-check: unchanged, Pass.

## Project Structure

### Documentation (this feature)

```text
specs/1102-mg-1102-lock-edit-cost-oracle-fixtures/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/oracle-lock-cli.md, contracts/expected-json.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/oracles/lock/
├── main.cpp           # CLI: score (--base, --output, --case, --id, --theory-notes, test-only --plant), exit codes
├── lock.h/.cpp        # case parsing and validation, L and O selection, sorted-merge counts, scope checks, O3, result JSON
├── PROTOCOL.md        # author, date, read / not read, R1-R7, divergence rule, open items
├── Register.cmake     # mg_add_oracle_target(mg_oracle_lock ...), oracle.lock_contract
├── LockContract.cmake # pins, S-6 digest, G17 digests, cases, planted values, defect switches, G21 via theory oracle
└── contract/
    ├── README.md
    ├── hex/*.hex      # hand-typed fixtures (B0 and the S-6 outputs not in MG-1037)
    ├── mid/*.mid      # derived once with mg_oracle_smf --hex2mid; re-derived and compared by the test
    ├── expected.json  # cases: inputs, lock, scope, expected fields, derivation, planted wrong value
    └── manifest.sha256
tests/oracles/CMakeLists.txt  # include lock/Register.cmake
tests/fixtures/pins-manifest.json  # class input for contract/manifest.sha256 and expected.json digests
```

**Structure Decision**: one oracle folder `lock/`, mirroring MG-1037's contract layout so a reviewer reads both the
same way; MG-1037's SMF-level fixtures are referenced in place.

## Complexity Tracking

None.
