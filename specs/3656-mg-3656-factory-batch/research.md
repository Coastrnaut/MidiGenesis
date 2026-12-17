# Research: MG-3656

- Decision: core runner in mg_core, routes behind an interface. Rationale: Qt-free rule; MG-3655 plugs in. Alternative:
  runner inside the Qt route (rejected: untestable without Qt, duplicates N=1 code).
- Decision: CLI route only in midigenesis_ws, wrapping ClaudeCodeCliProvider. Rationale: the only allowlisted process
  starts are in src/qt; midigenesis links mg_core only. Alternative: platform runBounded in the core (rejected: a new
  unallowlisted product launch).
- Decision: usage reading re-read before every CLI send with `readingFresh` (10 minutes, after the last send start).
  Rationale: the product guard rule (round 8 review); unattended runs wait for MG-3662.
- Decision: seam rule ported from the funk harness (`join_turns`), plus a held case for blank turns and a cut after
  whitespace. Rationale: proposal 3656a-FR-002.
- Decision: worker threads with one provider per worker. Rationale: providers are not shared across threads.
