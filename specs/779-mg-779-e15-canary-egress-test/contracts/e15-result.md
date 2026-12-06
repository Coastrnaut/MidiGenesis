# Contract: E15 result and poller

- `ctx.studio(config, program, args, request=None, timeout=300, poll=False)`: unchanged when `poll` is false; with
  `poll=True` the attempt record adds `endpoints` and `poll` (data-model.md) and the call returns as before; `ctx.last_poll` then holds the
  whole poll block (method, interval_ms, samples, achieved_interval_ms, endpoints, and `error` when a table could not
  be read).
- Poll interval 100 ms (frozen in E15); method `iphlpapi GetExtendedTcpTable/GetExtendedUdpTable (owner pid)`.
- Self-test: a planted child bound to 127.0.0.1 TCP (listening) and UDP is seen with both endpoints and its pid; the
  cmdlets `Get-NetTCPConnection`/`Get-NetUDPEndpoint -OwningProcess <pid>` see the same local ports.
- Result keys: data-model.md (Result); `primary.mde` = "not_applicable: census of a frozen set (no interval, no p)".
- Outcome rule: plan.md (Design, Outcome).
