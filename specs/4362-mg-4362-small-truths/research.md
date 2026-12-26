# Research: MG-4362

- R1 US1/US4: note, not wiring. Wiring is a new capability (needs its own id). Alternative: wire now (rejected: scope).
- R2 US5: `flush()` leaves bytes in OS buffers; durability needs FlushFileBuffers/fsync. The caller order (line, then send) is checked in T001.
- R3 US6: the hash covers max_tokens, reasoning, grammar_sha256, cache_prefix (`audit.cpp:125-129`); keeping the plain values lets the message name them.
- R4 US7: `lock_check.cpp:327` gives `region:malformed`; the window cannot unlock what it cannot read; the way out is the song's lock list or an earlier version.
