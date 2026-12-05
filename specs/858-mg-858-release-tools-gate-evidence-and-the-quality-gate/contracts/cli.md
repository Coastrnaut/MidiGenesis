# CLI contract: MG-858

## mg_repo_check gate-evidence
```
mg_repo_check gate-evidence manifests [--manifest PATH ...] [--latest N] --known-commits FILE [--root DIR]
mg_repo_check gate-evidence verify --manifest PATH [--ctest-list FILE] [--ci-json FILE] [--ci-log FILE] [--out FILE]
                                   --known-commits FILE [--root DIR]
mg_repo_check gate-evidence revisions [--manifest PATH ...] [--latest N] [--root DIR]   # driver helper: "revision <sha>"
mg_repo_check gate-evidence selftest --head SHA
```
Output and exits as the script: `manifest ...`, `FLAKY ...`, `REFUSED ...`, `gate_evidence_check manifests: OK (N
manifest(s))`, `gate_evidence_check verify: OK`, `gate_evidence_check self-test: OK (27 planted defects detected, 1
flaky pass accepted)`; 0 verified, 1 refused, 2 unreadable input or missing `--known-commits`.

## cmake/GateEvidence.cmake
```
cmake -DMG_RC_EXE=<mg_repo_check> -DROOT=<repo> -DMODE=manifests|verify|ctest-list|selftest [-DCI=ON]
      [-DARGC=n -DARG0=..] -P cmake/GateEvidence.cmake
```
`ctest-list` takes `--revision SHA --out FILE [--build-root DIR]` as ARG<i>. `CI=ON` (verify) reads the hosted run with
`gh` (read-only). The script ends with the mg_repo_check exit code (FATAL_ERROR on non-zero, message names it).

## mg_repo_check quality-gate
```
mg_repo_check quality-gate check [--file PATH] [--config C] [--registered FILE | --registered-error TEXT]
                                 [--probe-output FILE --probe-exit N] [--files LIST] [--commits FILE] [--root DIR]
mg_repo_check quality-gate scan [--files LIST] [--commits FILE] [--root DIR]
mg_repo_check quality-gate run --junit FILE [--config C] [--revision R] [--probe-output FILE --probe-exit N]
                               [--files LIST] [--commits FILE] [--root DIR]
mg_repo_check quality-gate negative [--registered FILE] [--probe-output FILE --probe-exit N] [--files ..] [--commits ..]
```
Output and exits as the script (`quality gate report: OK (...)`, `quality gate report: N violation(s)`, `ERROR ...`,
`scan: ...`, `stale-check: skipped (no --build-dir)`); `negative` prints `quality-gate negative: OK (13 cases)`.

## cmake/QualityGate.cmake
```
cmake -DMG_RC_EXE=<mg_repo_check> -DROOT=<repo> -DMODE=check|scan|run|negative [-DBUILD_DIR=..] [-DCONFIG=Release]
      [-DPROBE=<exe>] [-DPROBE_PROGRAM=name] [-DJUNIT=..] [-DJOBS=8] [-DFILE=..] -P cmake/QualityGate.cmake
```
