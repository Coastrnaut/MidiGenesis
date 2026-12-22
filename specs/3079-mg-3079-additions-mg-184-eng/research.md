# Research: MG-3079

- Decision: the listener rule is a separate switch (`--deny-listeners`), not a change of `--allow-loopback`.
  Rationale: the studio and the command line may still talk to a loopback model server as a client; only stdio-only programs
  promise no listener. Alternatives: `--deny-loopback` for the MCP step (rejected: it would also flag the harness's own loopback
  client use if any appeared, and it already exists without catching the listener case specifically); changing `classify`
  (rejected: changes every report).
- Decision: a listener is a TCP row in state LISTEN or any UDP row (UDP rows are bound sockets).
  Rationale: the tables report these two forms of a socket that accepts traffic. Alternative: only TCP LISTEN (rejected: a UDP
  socket on loopback also accepts traffic).
- Decision: the planted listener is the existing `child seeded` helper; the client-only control is a new `child connect N`
  helper that connects to a sink the probe itself opens (outside the watched tree).
  Rationale: no platform-layer change; seeded's listener lasts its whole 0.4 s run, so the sampler (5 ms) sees it.
- Decision: register the new test on Windows only, where the runs of record are; the Linux observer is unchanged.
