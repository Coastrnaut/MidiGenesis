# Research: MG-3797

Sources are the product code at the branch head; nothing external was needed.

## R1 What is counted

- Decision: the existing process-wide transport counts (attempts, name lookups, network objects), the provider factory's
  observer (chains built) and the reads of an in-memory key store.
- Rationale: every request goes through the one guarded transport, which counts even refused attempts (MG-292). The key
  store is an interface, so its reads can be counted without touching the real one.
- Alternatives: a socket monitor on the computer. It needs special rights and also sees other programs.

## R2 When the tour is recorded as ended

- Decision: closing the studio window ends an open tour, which records "skipped" through the existing path.
- Rationale: the tour window is separate from the studio window and only records its end when it is closed itself.
- Alternatives: record "skipped" as soon as the tour opens. That would also cover a crash, but it changes the meaning of
  the stored state while the tour runs. After a crash the tour may be offered once more; this is accepted.

## R3 The planted failures

- Decision: one planted action reads the key store; another calls the guarded transport in offline mode, which is counted
  and refused before any network object exists.
- Rationale: both are what a faulty action would do, and neither can reach a provider.
