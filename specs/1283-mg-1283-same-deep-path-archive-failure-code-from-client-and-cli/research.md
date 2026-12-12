# Research: MG-1283

- Finding (G-R8-10, a9ca8b445): client `ws.store.permission` at the backup snapshot and CLI `ws.archive.io` at the
  extraction came from the same program at different path depths; the client adds no code of its own.
- Decision: make the program's code depend on the cause, not the step: the up-front refusal (MG-1282) covers every
  file the export writes. Rejected: reclassifying later failures (cannot act after a passed check, T006). Rejected: mapping codes in the client (would hide the cause from the CLI).
- Decision: equal depth by padding each side's project folder to the same absolute length, so the test compares the
  surfaces, not the paths.
