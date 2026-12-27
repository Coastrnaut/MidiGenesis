# Implementation Plan: A cap never changes what is sent before the cap point (MG-1350)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1350-mg-1350-privacy-provider-experiment-runner-mg-evidence-system-guard/spec.md`

## Summary

A new read-only command `mg_evidence cap-prefix --capped FILE --uncapped FILE [--json]` reads two fullsong checkpoints
written by the paid-run client (`ReplayProvider` in tests/tools/real_validation.cpp:1590..1695 and the `settings` line
of `fullsongSettings`, real_validation.cpp:5138..5245). It checks that both are single uninterrupted runs of the same
cell (settings lines equal except `song_cap_usd` and `budget_profile_sha256`), finds the capped run's cap point (the
first `failed` line with `before_sending: true` and a cap code) and compares the dispatch lines before it, key and
`request_hash` (the audit digest of ai::requestHash, include/midigenesis/ai/audit.h:79: max_tokens, model, schema_hash,
system, turns), position by position with the uncapped run. Exit 0 pass, 5 fail, 7 refused, 3 unreadable, 2 usage.
The client and its records are not changed.

**Operator boundary**: making the real capped/uncapped pairs is owner- or operator-run work on consented paid lanes,
never an agent task. The tests use planted checkpoints written in the client's exact line format (mock-labelled).

## Technical Context

**Language/Version**: C++20 (mg_evidence, Qt-free, network-free)

**Primary Dependencies**: tools/evidence `cli.h` (Command, Args, EvidenceError, kExit* constants), `files.h`
(`readBytes`, `pathFromUtf8`), `refusals.h` (`refusedPath`: registered-input refusals before any read), `canonjson.h`
(the `--json` report); mg_core `midigenesis/core/json.h` (line parsing)

**Storage**: none (read-only; writes only the report to standard output)

**Testing**: `backlog.cap_0064.ac01_check_capped_run_equal_uncapped_pref` — a cmake -P script
tests/evidence/cap_prefix/cap_prefix.cmake over `$<TARGET_FILE:mg_evidence>` that writes planted checkpoints into its
work folder and runs every case (PASS_REGULAR_EXPRESSION "cap prefix: OK"), registered in tests/evidence/CMakeLists.txt
(the area's own CMakeLists, so not tests/privacy_provider.cmake)

**Target Platform**: Windows x64 of record; Linux/macOS development builds

**Project Type**: CLI tooling (research evidence tool)

**Performance Goals**: two checkpoints of 1,000 requests each checked well inside the test TIMEOUT (300 s; a 1,000-dispatch case is in the test)

**Constraints**: reads only the two named files; starts no program, reads no environment variable or credential,
opens no connection; report carries keys, digests, positions and codes only (FR-007); zero outbound connections in
tests (planted files, no provider, no mock process)

**Scale/Scope**: one source file (~220 lines), one test script, three one-line list edits

**Shared with**: sibling experiment-runner ids MG-1322/1323/1324/1326/1341/1351/1352 also add commands to
tools/evidence/commands.cpp and commands.h, sources to tools/evidence/CMakeLists.txt and tests to
tests/evidence/CMakeLists.txt. This feature owns only the `cap-prefix` command, `tools/evidence/cap_prefix.cpp` and the
`tests/evidence/cap_prefix/` folder; edits to the shared lists are append-only lines. MG-1352 reads the same paid-run
records (wire log) but owns its own file and command; nothing here is reused by name across ids.

## Constitution Check

- I Native toolchains: C++/CMake, no new language. PASS
- II Local-first, offline, deterministic: no network, no program start, no clock; mg_evidence links no Qt or network
  library (guarded by `governance.r7_evidence_no_qt`, in the targeted regex). PASS
- III Safe optional integrations: no provider involved; nothing is sent, resent or queued. PASS
- V Proportionate verification: one planted-checkpoint script covering every acceptance scenario, including the
  planted fault of AC-1 (a digest changed before the cap point). PASS
- VI Honest claims: a mock pair is labelled mock in the report and never counted as real-model evidence. PASS
- VII Privacy: no prompt, response, request id, key label or absolute path in the report; the sealed holdout is refused
  before any read. PASS

Post-design re-check: PASS (no new dependency, no record format change, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/1350-mg-1350-privacy-provider-experiment-runner-mg-evidence-system-guard/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/cap-prefix.md
└── checklists/requirements.md, checklists/cap-prefix.md
```

### Source Code (repository root)

```text
tools/evidence/cap_prefix.cpp        # capPrefixCommand(): read, identity, cap point, compare, report
tools/evidence/commands.h            # Command capPrefixCommand();  // MG-1350 (shared list, append only)
tools/evidence/commands.cpp          # all.push_back(capPrefixCommand()); (shared list, append only)
tools/evidence/CMakeLists.txt        # cap_prefix.cpp  # MG-1350 (shared list, append only)
tests/evidence/cap_prefix/cap_prefix.cmake   # planted checkpoints, every case
tests/evidence/CMakeLists.txt        # backlog.cap_0064.ac01_check_capped_run_equal_uncapped_pref
```

**Structure Decision**: one self-contained command in the evidence tool, like attempt_ledger.cpp and backup.cpp; no
library change, no change to the paid-run client. New CLI name: `mg_evidence cap-prefix`; new schema literal
`mg.evidence.cap_prefix/1` (the interface index lists no mg_evidence commands or `mg.evidence.*` schemas today, so it
needs no regeneration; the build agent re-runs the index check to confirm 0 defects). No new test driver program (the
test is a cmake script with PASS_REGULAR_EXPRESSION like the g005 scripts, which are already covered by the honesty
reasons of their driver `cmake`); the build agent checks `mg_repo_check test-honesty` and adds a row only if asked.

## Splits

- None needed. Comparing real pairs on paid lanes is operator work, not a code split.

## Complexity Tracking

None.
