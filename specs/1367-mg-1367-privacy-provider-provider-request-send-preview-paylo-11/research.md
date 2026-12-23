# Research: MG-1367

- Decision: in-process transport counters + network census as the capture substitute. Rationale: every product network
  object is created only in `src/qt/llm.cpp` (census MG-3303), and lookups only via `systemHostResolver`
  (`src/qt/netpolicy.cpp:149-154`), both counted. Alternatives: pktmon/Wireshark capture (admin, manual; offered as an
  owner check).
- Decision: events at the guarded transport, synchronous. Rationale: the single exit points are known (`llm.cpp:337-343`,
  `:428`); a short connection cannot be missed. Alternatives: polling netstat (gaps, the fail mode).
- Decision: key-check entries as their own audit session. Rationale: `AuditStore` already handles retention,
  encryption and deletion; no record format changes. Alternatives: a new log file (new retention rules).
- Decision: whole-word timing terms. Rationale: "remaining" inside e.g. "remainingMicros" identifiers is not prompt text;
  whole words in sent text are the rule of AC-2.
- Existing: MG-1228 call identity covers AC-5 (sampler fields sent/default; weights_sha256, runtime_name,
  runtime_version known or unavailable with a reason).
