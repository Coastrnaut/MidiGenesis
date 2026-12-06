# Research: Pipeline self-check

## R1 Out-of-process connection measurement

- Decision: reuse the R6-002 runner's `poll_process` (iphlpapi owner-pid tables every 100 ms, the tables
  Get-NetTCPConnection and Get-NetUDPEndpoint report; plus a `Get-NetTCPConnection -State Bound` sweep once a second and
  at the end).
- Rationale: no administrator rights; already reviewed and accepted by research for E15 (deviation note: connections
  shorter than 100 ms can be missed; the sweep covers bound-only sockets).

## R2 Loopback rule (R6-047)

- Decision: an endpoint violates when its remote address is set and not loopback (127.0.0.0/8, ::1), or when it is a
  listening or bound socket on a non-loopback local address (0.0.0.0 and :: included).
- Rationale: R6-047 requires loopback-only binding; any remote non-loopback peer is an outbound attempt.

## R3 Planted outbound attempt that stays on the host

- Decision: the planted probe child opens a listener on 0.0.0.0, finds the host's own non-loopback address (UDP
  connect to a documentation address sends no packet), connects to it and holds the connection 2 s.
- Rationale: a real non-loopback connection with no packet leaving the machine; if the host has no non-loopback
  address the listener on 0.0.0.0 still violates the loopback-bind rule.

## R4 Swapped binary

- Decision: compare R6-003 `--version --json` fields, never binary hashes (MSVC binaries embed paths and timestamps).
