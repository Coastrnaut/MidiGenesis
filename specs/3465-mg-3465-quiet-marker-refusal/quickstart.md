# Quickstart: MG-3465

```text
ctest -C Release -R "^governance\.(gate_quiet|build_token|gate_unknown_option)$" --output-on-failure
```

Expected: `gate_quiet: OK`, and build_token and gate_unknown_option pass as before.

## Evidence

2026-12-18, Windows Release, slot-7 (branch feat/mg-3434-3465-tooling from 6e8dba723):

- governance.gate_quiet passed (1.46 s, 13 checks): run and prepare refused under the marker with its path and first
  line only; no run folder, no gate.owner, gate.lock not taken; an empty marker refused with the path; step and
  commands not refused; GATE_TOKEN_DIR=OFF not refused; without the marker the pass-probe run passes and writes its
  run folder.
- governance.build_token passed (26.73 s; cases 31-34, the wrapper's quiet stretch, unchanged).
- governance.gate_unknown_option (1.17 s) and governance.r6_test_honesty (2.20 s; the new reason entry) passed.
