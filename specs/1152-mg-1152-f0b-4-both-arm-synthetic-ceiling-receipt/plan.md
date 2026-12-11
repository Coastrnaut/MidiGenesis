# Implementation Plan: F0b-4 both-arm synthetic ceiling receipt

**Branch**: `round8/specs` (spec folder `specs/1152-mg-1152-f0b-4-both-arm-synthetic-ceiling-receipt`) |
**Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1152-mg-1152-f0b-4-both-arm-synthetic-ceiling-receipt/spec.md`

## Summary

Add `mg_evidence f0b4-receipt --mock`, a Qt-free orchestration command that reads one committed domain file (40
declared synthetic paths per arm, GEN and P+), checks that the domain is committed and unmodified, then runs each path
once on the mock adapter at one ceiling C by starting the study binary's new no-send subcommand
`real_validation f0b4-path --mock yes` (in `mg_real_run`). That subcommand plays one scripted path through the scripted
mock adapter of its arm (MG-1147 GEN mock, MG-1144 P+ mock) with the MG-1127 per-song cap check at C, and prints one
JSON result (end class, reason, booked worst case, spy count). `mg_evidence` collects the 80 results, applies G1 per arm
(ceiling stops at most 4 of 40 in each arm), and writes one canonical-JSON receipt to a new `--out` file. No price is
chosen here, no key file is read, nothing is sent (spy 0 summed over every child), and nothing is committed.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS development platforms), CMake 3.25+

**Primary Dependencies**: `mg_evidence_lib` (canonical JSON, files, `runGit`, `runTimed` through `mg_evidence_poll`,
sha256 from `mg_core`); `mg_real_run` (Qt test-tools executable holding `real_validation`, the scripted mock adapters
and the transport spy, MG-1078); MG-1127 per-song cap check and dated price table; MG-1145 GEN census document;
MG-1147 scripted GEN mock; MG-1144 P+ mock and shared validator

**Storage**: files only: the committed domain file and its committed path scripts (inputs), the dated price table and
census (inputs), one new receipt JSON at `--out` (output); no ledger, spend or journal file is opened

**Testing**: CTest. `evidence.r8_f0b4_receipt` (CMake script driving `mg_evidence` with planted domains in a temporary
git repository) and `qt.real_f0b4_path_mock` (the `mg_real_run` subcommand alone, spy 0); both mock only

**Target Platform**: Windows x64 (record); Linux and macOS build and run the tests (no platform-specific code)

**Project Type**: command-line tooling (research evidence tool plus one test-tools subcommand)

**Performance Goals**: 80 child runs of scripted mock paths; the whole receipt within 10 minutes on the gate machine;
per-path timeout 120 s

**Constraints**: zero outbound connections (spy 0 per child and in total); `mg_evidence` stays Qt-free and
network-free (configure-time `mg_assert_qt_free`, `governance.r7_evidence_no_qt`); exit codes from the canonical table
(MG-1023); refuses while the quiet-window marker file exists and for any input or output under a protected root (marker file,
`protected-roots.txt` or `--protected-root`); never overwrites; byte-
equal receipts apart from `run_utc`

**Scale/Scope**: 2 arms x 40 paths; one receipt per run; about 600-900 lines of C++ plus planted fixtures

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Result |
|---|---|---|
| I. Native toolchains, Windows of record | Plain C++/CMake in existing targets; no new toolchain, no Python, no MinGW; receipt of record only on Windows | PASS |
| II. Local-first, offline, deterministic core | Mock adapter only; spy 0 enforced; no provider built, no key read; deterministic receipt (FR-008); `mg_core` untouched and Qt-free | PASS |
| III. Modular engines, safe optional integrations | The provider route is not used; the per-path runner is a separate no-send subcommand, never a mode of `fullsong` | PASS |
| IV. Verified MIDI correctness | No MIDI output; not affected | N/A |
| V. Test-first, evidence-backed | Planted-domain tests written before the command (tasks order); every refusal and G1 case has a fixture | PASS |
| VI. Honest, measurable quality | Receipt is labelled `mock`; the G1 verdict is a feasibility count, not a quality claim; a mock receipt is never a priced study result | PASS |
| VII. Provenance, privacy, license | Domain path, sha256, blob, commit and time recorded; study binary, census and price-table hashes recorded; no credentials anywhere | PASS |
| Offline default / spend rules | 0 USD; no ledger, spend or journal file is opened; no resend logic involved | PASS |

No violations; Complexity Tracking is empty.

## Project Structure

### Documentation (this feature)

```text
specs/1152-mg-1152-f0b-4-both-arm-synthetic-ceiling-receipt/
├── plan.md              # This file
├── research.md          # Phase 0 decisions
├── data-model.md        # Domain file, path script, path result, receipt
├── quickstart.md        # Validation run guide
├── contracts/
│   ├── f0b4-receipt-cli.md     # mg_evidence f0b4-receipt options, exit codes, diagnostics
│   ├── f0b4-path-cli.md        # real_validation f0b4-path (mg_real_run) options and result line
│   └── receipt-schema.md       # mg.evidence.f0b4-receipt/1 JSON
├── checklists/
└── tasks.md             # /speckit-tasks output
```

### Source Code (repository root)

```text
tools/evidence/
├── f0b4_receipt.h / f0b4_receipt.cpp   # domain load + commit check, per-path child runs, G1, receipt writer (new)
├── commands.cpp                        # registers "f0b4-receipt" (edit)
└── CMakeLists.txt                      # adds f0b4_receipt.cpp to mg_evidence_lib (edit)

tests/tools/
└── real_validation.cpp                 # new no-send subcommand "f0b4-path" (edit)

tests/evidence/
├── f0b4/                               # planted domains, path scripts, price table, census (new)
│   └── f0b4_receipt_test.cmake         # CTest driver (new)
└── CMakeLists.txt                      # registers evidence.r8_f0b4_receipt (edit)

tests/qt/
└── CMakeLists.txt                      # registers qt.real_f0b4_path_mock (edit)
```

**Structure Decision**: the aggregation, commit check, G1 rule and receipt live in Qt-free `mg_evidence` (the research
evidence tool named by the acceptance). Running a path needs the Qt mock adapters, the transport spy and the MG-1127
cap check, which live in `mg_real_run`; so `mg_evidence` starts that binary once per path through its existing
allowlisted timed launcher, exactly as other `mg_evidence` commands start programs. No code is added to `mg_core`.

## Phase 0 and Phase 1 outputs

- [research.md](research.md): decisions R1-R9 (process split, exit codes, commit check, quiet-window signal, protected
  roots, determinism, scale-reference fields, spy accounting, test layout).
- [data-model.md](data-model.md), [contracts/](contracts/), [quickstart.md](quickstart.md).

## Constitution re-check (post-design)

Unchanged: all PASS. The design adds no network path, keeps `mg_evidence` Qt-free (it only starts `mg_real_run` as a
child), and every child is a mock run whose spy count is part of the receipt.

## Dependencies and order

MG-1127 (cap check, dated price table), MG-1133 (study inputs, F16 form), MG-1144 (P+ mock and shared validator),
MG-1145 (census document), MG-1147 (scripted GEN mock) are implemented before this feature's implement step (pipelined Spec
Kit, schedule rule 2: specify..tasks now, implement waits until those predecessors are reported done).

## Complexity Tracking

None.
