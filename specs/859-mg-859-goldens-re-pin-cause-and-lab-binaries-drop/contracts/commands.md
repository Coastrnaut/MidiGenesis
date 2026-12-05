# Command contracts

Exit codes everywhere: 0 OK, 1 defects/FAIL/ERROR, 2 refused or usage error (the Python codes).

## Golden front end
`cmake -DREASON=TEXT [-DCLASS=mcp,regression,journeys,pins] [-DBUILD_DIR=DIR] [-DCONFIG=Release] [-DREPORT=FILE]
[-DROOT=DIR] [-DMCP_SERVER="exe|arg|..."] [-DVERSION=X] [-DREPO_CHECK=EXE] -P cmake/goldens_update.cmake`
`cmake -DCHECK_PINS=ON [-DROOT=DIR] -P cmake/goldens_update.cmake`
Lines: `update_goldens: REFUSED <text>` (2), `update_goldens: FAIL <text>` (1),
`update_goldens: <path> <n> line(s)[ tools_added=a,b][ tools_removed=..][ tools_changed=..]`,
`update_goldens: OK <n> changed (report <path>)`; `pins: <problem>` ... `pins: FAIL <n> problems` (1) /
`pins: OK <files> files <literals> literals` (0).

## mg_repo_check goldens
- `goldens check-pins [--root DIR] [--files LIST]`
- `goldens update --step preflight|mcp|pins|report ...` (driven by the front end; see plan.md Design)
- `goldens changed-lines DIR_A DIR_B` -> `changed lines: <n>`
- `goldens serve-planted --registry F --version X --model-ref-sha H --schema-sha H [--verbose] [--drop T]
  [--break nojsonrpc|both|extra]` (stdin JSON-RPC lines -> stdout replies)

## Re-pin cause
`cmake -DRANGE=A..B [-DREPO=DIR] [-DJSON=ON] [-DREPO_CHECK=EXE] -P cmake/repin_cause.cmake`;
`mg_repo_check repin-cause --dump DIR [--json]`.
Lines: `repin: <sha12> <path>: no cause[ (malformed Re-pin-cause value)]`, `repin: OK|FAIL <n> re-pin event(s), <m>
without a cause`, `repin: usage error: <text>` (2); `--json` prints {"events": [...], "violations": m} first.

## Lab binary drop
`cmake [-DREPO=DIR] [-DBUILD_DIR=DIR] [-DOUT=DIR] [-DKEEP=10] [-DDRY_RUN=ON] [-DALLOW_STALE=ON] [-DPRESET=NAME]
[-DQT_BIN=DIR] [-DNO_WINDEPLOYQT=ON] [-DTIMEOUT=60] [-DREPO_CHECK=EXE] -P cmake/lab_bin_drop.cmake`
Lines: `lab_bin_drop: dry run (nothing written)` + plan; `lab_bin_drop: OK <target> files=<n> deploy=<m>
captures=<ok>/<n> dirty=<b> pruned=<n>`; stderr `lab_bin_drop: REFUSED <text>` (2), `lab_bin_drop: ERROR <text>` (1).
`mg_repo_check lab-bin imports FILE` -> one DLL name per line, or `not a PE image` (exit 1).

## mg_repo_check model-ref-single-source
`model-ref-single-source [--root DIR] [--files LIST] [--with-planted] [--self-test]` ->
`governance.r6_model_ref_single_source: OK` (0) or `governance.r6_model_ref_single_source: FAIL <text>` (1), the
former test's lines; `--with-planted` adds the planted copy cases (the CTest registration passes it).
