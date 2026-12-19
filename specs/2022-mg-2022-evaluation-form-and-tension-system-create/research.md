# Research: MG-2022

## R1 Linux mechanism
- Decision: seccomp-BPF in the child after fork, before exec (QProcess child modifier), with PR_SET_NO_NEW_PRIVS. Deny
  `socket` unless the domain is AF_UNIX (errno EACCES), deny `io_uring_setup` (io_uring can create sockets), deny x32
  calls and kill on a foreign audit architecture. The filter survives exec and is inherited by children.
- Alternatives: network namespaces (unshare(CLONE_NEWNET) needs user namespaces, often disabled); Landlock network rules
  (kernel 6.7+, TCP only).
- prctl and the seccomp syscall are async-signal-safe, so they are allowed in the child modifier.

## R2 macOS mechanism
- Decision: run the extension as `/usr/bin/sandbox-exec -p "(version 1)(allow default)(deny network*)" <exe>`; the
  Seatbelt profile is inherited by children. sandbox-exec is present on every macOS release (deprecated wording only).
- Alternative: sandbox_init in the child modifier (not async-signal-safe; deprecated API).

## R3 Fail closed
- Decision: on Linux/macOS a missing mechanism (unknown architecture, no sandbox-exec, test override) refuses the start
  with `worker.isolation`; in the Linux child a failed filter install exits 126 before exec, so the handshake fails.

## R4 Test override
- Decision: environment `MG_TEST_NET_ISOLATION=unavailable` makes the seam report "unavailable" (only ever more
  restrictive: the start is refused), so the fail-closed path is testable.
