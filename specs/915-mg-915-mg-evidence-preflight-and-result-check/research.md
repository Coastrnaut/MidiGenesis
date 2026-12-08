# Research: MG-915 runner checks

## D1 Reuse the MG-914 freeze port
- Decision: entry parsing, frozen.json reading, registry_problems, rules_sha256 and result_p_problems come from
  tools/evidence/freeze.h (MG-914); preflight does not re-port freeze.py.
- Rationale: one implementation of the freeze rules (row O1 and O3 share it).

## D2 Process starts
- Decision: the clean-tree state uses proc.h runGit(root, {"rev-parse","HEAD"}) and {"status","--porcelain"}; the
  evidence-build step uses runProgram(<cli>, {"--version","--json"}) with the Qt bin folder on PATH as
  run_experiment.py qt_path_env does. Nothing else starts a process.
- Alternatives: caller-supplied state (moves logic back into Python).

## D3 Poller as a separate executable
- Decision: tools/evidence/poll builds `mg_evidence_poll`; Windows reads GetExtendedTcpTable/GetExtendedUdpTable
  (owner pid, IPv4 and IPv6) every 100 ms and the bound sweep (Get-NetTCPConnection -State Bound equivalent through
  the same tables' bound rows) every 1000 ms, reusing the offline probe's Observer layer where it fits; POSIX prints
  outcome not_supported and exits 0.
- Rationale: the mg_evidence Qt-free guard refuses network libraries; the offline probe layer is already allow-listed.
- Known difference: run_experiment.py ran the Bound sweep through PowerShell; the port reads the same TCP table rows in
  state bound directly (no PowerShell start), recorded in the equivalence log with the planted bound-only socket.

## D4 Oracle use in tests
- Decision: expected outputs are pinned once from run_experiment.py and evidence.py on the planted inputs (scratch
  oracle described in equivalence.md); the tests also run the live Python when Python3 is found, as G1 does.

## D5 Exit codes
- Decision: preflight 0 pass, 7 refused (report printed), 2 usage, 3 io; result check 0 when it ran (outcome
  valid|invalid), result wording 0/5/3 as evidence.py, deviations 0/2/3 as run_experiment.py.
