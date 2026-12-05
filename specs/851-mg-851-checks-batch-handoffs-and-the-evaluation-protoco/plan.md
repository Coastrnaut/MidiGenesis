# Implementation Plan: Checks batch: handoffs and the evaluation protocol

**Branch**: `feat/mg-851-checks-handoffs-eval` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/851-mg-851-checks-batch-handoffs-and-the-evaluation-protoco/spec.md`

## Summary

Port `scripts/handoff_check.py`, `scripts/round5_handoff_check.py` and `scripts/evaluation_protocol_check.py` to three
`mg_repo_check` subcommands (`handoff`, `round5-handoff`, `evaluation-protocol`), fold the harness
`tests/scripts/test_evaluation_protocol_check.py` into the evaluation protocol's planted self-test, register the six
CTests under their old names in a new batch list `tests/repo_check/batches/r6-275.cmake`, prove parity with a
Python evidence runner while the old files exist, then delete the four files in the switch commit. Three Python tests
outside the batch that used the handoff checks call the subcommands instead (through an `MG_REPO_CHECK_EXE`
environment variable set on their CTest registrations).

## Technical Context

**Language/Version**: C++20 (MSVC, portable standard library only), CMake 3.x script mode and CTest.

**Primary Dependencies**: `mg_repo_check` framework (MG-836: `repo_check.h`, `MG_REPO_CHECK`, `mg_add_repo_check`,
`Cases`, `TempTree`, `runCaptured`); header helpers of earlier batches: `helpers/py_json.h` (`py::Value`, `py::loads`,
`py::dumps`, `py::readText`/`writeText`, `py::copyTree`), `checks/gov_text.h` (`gov::Plant`, `gov::writePlants`,
`gov::runPlants`, `gov::plantDir`, `gov::copyFile`, `gov::globExt`). `std::regex` (ECMAScript) for the Python
regular expressions that it can express; hand-written scanners where Python semantics differ (word boundaries are the
same for ASCII; `re.M` line anchors are emulated by matching per line).

**Storage**: files in the repository (read-only; self-tests write only below the system temp folder, `--plant DIR`
writes only DIR).

**Testing**: CTest (`mg_add_repo_check`, `PASS_REGULAR_EXPRESSION`); parity runner in Python (evidence only, run once
while the scripts exist).

**Target Platform**: Windows x64 build; the new code is portable (no Windows-only API).

**Project Type**: repository tooling (no product code; no src/ change).

**Performance Goals**: each check under the existing CTest timeouts (`governance.handoff_negative` 300 s,
`docs.round5_handoff*` 120 s); the C++ ports are expected to take well under 10 s.

**Constraints**: same verdicts and lines as the Python checks; Qt-free; offline; no process start; no `cmd`,
`powershell`, `windows.h`.

**Scale/Scope**: 3 checks (~1,175 Python lines) plus one 200-line harness; 7 CTest registrations (6 named plus
`governance.evaluation_protocol_negative`).

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native Windows toolchain | MSVC + CMake presets; no WSL/MinGW | pass (portable C++20 builds with MSVC) |
| II Offline, deterministic core | no network, no mg_core change | pass (tooling only; mg_core untouched) |
| III Modular engines / safe integrations | no provider contact | pass (0 outbound connections, 0 USD) |
| V Test-first, evidence-backed | planted cases fail before the port, parity evidence recorded | pass (tasks put every test first) |
| VI No unsupported claims | checks keep their wording rules | pass |
| VII Privacy, license | no user paths/e-mails in evidence; MIT kept | pass (evidence redacted, scanned) |
| Qt-free core (CLAUDE.md) | mg_repo_check links mg_core only | pass |

Re-check after design: unchanged, pass.

## Design

### Subcommands (one file each in tools/repo_check/checks/)

1. `handoff.cpp` (`handoff`): port of `check()` and `check_round4()` with rules H0..H12 and the exact `ERROR H<n> ...`
   and `info: ...` lines; summary `handoff: OK (open work and owner actions complete against the ledger, limitations
   cite evidence, checkpoint current; N item(s) passed since)`; `handoff: N violation(s)`; `handoff: missing input X`
   (exit 2). Options `--ledger PATH`, `--plant DIR`; `--self-test` runs the 28 planted cases (17 Round 3, 9 Round 4,
   the info-only case and the missing-handoff case) on copies of the live handoffs, ledger, checkpoints and cited
   evidence, printing `handoff selftest: all N defects detected`.
2. `round5_handoff.cpp` (`round5-handoff`): port of R5H1..R5H8 with the same lines; summary `round5 handoff: OK (IDs: n;
   <status>: n ...)` in first-seen order, `round5 handoff: OK (not checked: the ledger does not declare Round 5)`;
   `round5 handoff: missing input X` (exit 2). Options `--ledger PATH`, `--plant DIR`; `--self-test` builds the
   synthetic 32-ID fixture and runs the 18 defect cases plus the clean, stale-info and no-round5 cases, printing
   `round5 handoff selftest: all 18 defects detected`.
3. `evaluation_protocol.cpp` (`evaluation-protocol`): port of the protocol and record rules with the same `ERROR
   <file>: ...` lines and `FAIL: N defect(s)`; summary `evaluation protocol: OK (W walkthroughs, R records, A
   accessibility checks)`; `ERROR cannot read inputs: ...` (exit 2). `--plant DIR` writes the 27 planted roots of the
   former harness (clean, goodrecord, 25 cases); `--self-test` runs them and prints `evaluation protocol selftest: all
   25 defects detected`.

The research register is read with the loader that `provider_privacy.cpp` already has (port of
`source_register.load_register`); it moves unchanged into a header `checks/source_register.h` (`gov::loadSources`) so
both checks share it; `provider_privacy.cpp` loses its private copy (no behaviour change).

Constants imported by the old scripts from other scripts get verbatim copies with a comment naming the source:
`REAL_GATES` keys (scripts/ledger.py; also in tools/ledger/commands.cpp), `ATTRIBUTION` patterns
(scripts/quality_gate.py: `\bco-authored-by` and `\bgenerated\s+with\s+claude\s+code`, case-insensitive),
`ROUND4_OWNER_CHECKS` and `ROUND5_OWNER_CHECKS` keys (scripts/final_reconcile.py).

### Python semantics reproduced

- `str.splitlines()` (`splitLines`), `Path.read_text` universal newlines (`py::readText`), `json.loads` key order and
  `json.dumps` output for the planted ledgers (`py::loads`, `py::dumps`).
- `sorted()` of checkpoint names (ASCII names; plain byte order), `set` iteration only where the Python sorted it.
- Regexes: `FENCE` (`^```[^\n]*\n(.*?)^```` with M|S) is implemented as a line scanner (a fence opener line starting
  with three backticks, body up to the next line starting with three backticks); `EMAIL`, `PROFILE`, `ID_RE`, `USD`,
  `PATH_RE`, `ROW_RE` use `std::regex` per line where the Python used `re.M`.
- Python truncations `it[:80]`, `s.strip()[:120]` by code points (`py::cpPrefix`).
- `re.split(r"(?<=[.;:!?])\s+", ln)` (sentence split) by a scanner (std::regex has no look-behind).

### Registrations (tests/repo_check/batches/r6-275.cmake)

| CTest | Command | Pass expression (unchanged) |
|---|---|---|
| governance.handoff | `handoff` | `handoff: OK` |
| governance.handoff_negative | `handoff --self-test` | `handoff selftest: all [0-9]+ defects detected`, TIMEOUT 300 |
| docs.round5_handoff | `round5-handoff` | `round5 handoff: OK`, TIMEOUT 120 |
| docs.round5_handoff_negative | `round5-handoff --self-test` | `round5 handoff selftest: all [0-9]+ defects detected`, TIMEOUT 120 |
| governance.evaluation_protocol | `evaluation-protocol` | `evaluation protocol: OK` |
| governance.evaluation_protocol_negative | `evaluation-protocol --self-test` | `evaluation protocol selftest: all [0-9]+ defects detected` |

The old lines in tests/governance/CMakeLists.txt and tests/round5_handoff.cmake are replaced by one pointer comment
each (the pattern of MG-846/847/848); `governance.final_reconcile_round5_negative` stays in tests/round5_handoff.cmake.

### Dependants outside the batch (FR-006, US3-4)

- `tests/scripts/test_ledger_extend.py` and `tests/scripts/test_ledger_extend_round5.py`: `handoff_check.check(ROOT,
  ledger=p)` becomes a helper that runs `$MG_REPO_CHECK_EXE handoff --root ROOT --ledger p` and splits the output into
  `ERROR ...` lines and `info: ...` lines (same assertions). The two CTest registrations get
  `ENVIRONMENT MG_REPO_CHECK_EXE=$<TARGET_FILE:mg_repo_check>`; without the variable the two handoff tests are skipped
  with a reason (never silently passed as checked).
- `tests/scripts/test_reconcile_no_side_effects.py`: the two Round 5 handoff entries leave the Python guard list (the
  guard can only hook Python); the subcommand runs twice (live check and `--self-test`) with the same before/after
  checks of git tags, HEAD and the ledger bytes, plus "exit 0 or 1"; the C++ code itself has no socket or process API
  (portability scan in the evidence). Pass expression unchanged.

### Parity runner (evidence only)

`.autonomy/evidence/MG-851/parity_run.py` (pattern of MG-848): for each check, run old and new on the current tree; on
every planted root written by `mg_repo_check <sub> --plant DIR` (both sides on their own copy); and the self-test exit
codes. Defect lines = every output line except the pass/summary lines; compared sorted, planted roots scrubbed to
`<root>`. Writes `.autonomy/evidence/MG-851/parity.md` and `tests/repo_check/parity/r6-275.json`. The parity planted
roots live under `out/mg851/` in the slot (gitignored), so no user path reaches the evidence.

For the handoff planted cases the Python side reads the planted root's ledger, handoffs and checkpoints through
`--root`, so the same planted tree is judged by both.

## Files

- New: `tools/repo_check/checks/handoff.cpp`, `round5_handoff.cpp`, `evaluation_protocol.cpp`, `source_register.h`;
  `tests/repo_check/batches/r6-275.cmake`; `tests/repo_check/parity/r6-275.json`; evidence under
  `.autonomy/evidence/MG-851/`.
- Changed: `tools/repo_check/checks/provider_privacy.cpp` (uses the moved loader), `tests/governance/CMakeLists.txt`,
  `tests/round5_handoff.cmake`, `tests/scripts/test_ledger_extend.py`, `tests/scripts/test_ledger_extend_round5.py`,
  `tests/scripts/test_reconcile_no_side_effects.py`.
- Deleted: `scripts/handoff_check.py`, `scripts/round5_handoff_check.py`, `scripts/evaluation_protocol_check.py`,
  `tests/scripts/test_evaluation_protocol_check.py`.

## Project Structure

```text
tools/repo_check/checks/{handoff,round5_handoff,evaluation_protocol}.cpp, source_register.h
tests/repo_check/batches/r6-275.cmake
tests/repo_check/parity/r6-275.json
.autonomy/evidence/MG-851/
```

## Assumptions

- A1: `--root` is handled by the mg_repo_check entry point; `--ledger` is relative to the current folder as in Python.
- A2: The self-test copies of the live documents are made from the repository root the program runs on (`--root`), as
  the Python scripts copied from their own repository.
- A3: Imported constants are copied verbatim (spec Assumptions); a later port of the source scripts keeps them equal.
- A4: The dependant tests skip their handoff assertions only when `MG_REPO_CHECK_EXE` is unset (never in CTest).
- A5: Research-owned files mentioning the old scripts (docs/lab/process/..., docs/lab/round6/..., docs/lab/eng-support/...)
  are not edited; reported to the lead.
- A6: The engineering handoff pages keep their `python -I scripts/...` resume commands (required text of the checks).

## Known issues

- Historical engineering docs (round handoffs, protocol README, autocreator) still cite the deleted Python commands;
  changing them would change the checks' inputs and is out of scope (A6).

- Analyze I1 (MEDIUM): the prompt's count regex is unanchored at the end, so `governance\.evaluation_protocol` also
  matches `governance.evaluation_protocol_negative`; the count check lists 7 tests (the 6 named plus the batch's seventh)
  and the evidence lists all 7 names.
- Analyze U1 (LOW): tasks phases 3-5 serve US1 and US2 together (one subcommand per phase).

## Complexity Tracking

No constitution violations.
