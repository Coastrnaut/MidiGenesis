# Data model (MG-660)

## BindObservation
- `endpointHost` (string): host of the local endpoint as configured (name, IPv4 literal or IPv6 literal, brackets allowed).
- `resolvedAddresses` (list of strings): addresses the host resolved to (caller-supplied). Empty + IP-literal host ->
  the literal is used. Empty + name -> unknown.
- `listenAddresses` (list of strings): addresses the server listens on (caller-supplied, may be empty = unknown).

## AddressClass
`Loopback` (127.0.0.0/8, ::1, ::ffff:127.0.0.0/104), `Wildcard` (0.0.0.0, ::), `NonLoopback` (any other valid address),
`Invalid` (unparseable; treated as non-loopback).

## ConnectionWarning
- `code`: one of `ai.local.bind_all_interfaces`, `ai.local.bind_non_loopback`, `ai.local.resolves_non_loopback`,
  `ai.local.bind_unknown`, `ai.host.relay_endpoint`.
- `subject`: the address or host concerned.
- `text`: one plain sentence (no secrets, no prompt text).

## Rules (localBindWarnings)
1. Effective resolved = resolvedAddresses, or the host literal when empty and the host is an IP literal.
2. Effective resolved empty -> one `ai.local.bind_unknown` (subject = host).
3. Each resolved address that is not Loopback -> `ai.local.resolves_non_loopback` (Wildcard, NonLoopback, Invalid).
4. Each listen address: Wildcard -> `ai.local.bind_all_interfaces`; NonLoopback or Invalid -> `ai.local.bind_non_loopback`;
   Loopback -> nothing.
5. Output order: resolution warnings, then listen warnings, in input order; duplicates kept out.

## Rules (auditHosts)
Host normalised (scheme, user info, path, port, brackets, trailing dot removed; lower case); flagged when equal to or
ending in `.` + a relay suffix; one warning per flagged input host, subject = normalised host, text names the service.
