# Research: MG-779 (E15)

- Decision: sample the IP Helper tables (GetExtendedTcpTable / GetExtendedUdpTable, owner-pid variants) from a runner
  thread every 100 ms. Rationale: on the development machine `Get-NetTCPConnection -OwningProcess` took 400-940 ms per
  call (546 system TCP rows; measured 2026-12-05) and `Get-NetUDPEndpoint` about 50 ms, so the cmdlets cannot hold the
  frozen 100 ms interval; the tables are the data the cmdlets return, need no administrator rights and take about
  1 ms. Alternatives: the cmdlets at their own pace (about 0.5-1 s: most studio calls end before a sample), netstat
  (a process per sample), an OS packet capture (optional extension, needs an owner decision). The self-test checks
  the cmdlets and the tables agree on a planted process. Reversible; recorded as a method note in deviations.md.
- Decision: first sample at process start, then every 100 ms until exit. Rationale: short calls get at least the
  start sample in most cases; unsampled ones are counted.
- Decision: the poller lives in run_experiment.py (the runner starts it, prompt step 3; few files rule); opt-in per
  call, so other analyses are unchanged.
- Decision (reversible): canary egress channels without a capture = an owned endpoint during the unit, or a canary in
  a mock payload of an undeclared category (Clarifications Q4); the envelope and output files are the run's own
  outputs (transcript content census).
- Decision: arm A (catalogued commands on canary songs) is added so the dry run measures real processes now; arm B is
  the entry's unit (24 briefs x full offline flow). Arm A never replaces arm B: B unobserved -> `not_estimable`.
- Decision (reversible): the brief file written for `song create` is JSON `{"text": ..., "notes": ...}`; the frozen
  build's brief schema (MG-696) is checked then.
- Decision: no `null` outcome (E15: "if null: n/a").
- Limit (measured 2026-12-05): the owner-pid TCP table lists listening, connecting, connected and closing sockets but
  not sockets that are only bound (`Get-NetTCPConnection` state Bound, 53 on the development machine); every other
  state count matched the cmdlet. Any connection attempt passes SYN_SENT and is listed, so egress is still seen
  (subject to the interval); the limit is stated in the result.
