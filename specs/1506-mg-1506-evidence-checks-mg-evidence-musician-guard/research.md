# Research: MG-1506

- **R1 Where.** Decision: `kit verify`. It already compares an index with a folder and has the result format. Rejected: a
  new command with a second copy of the comparison.
- **R2 Parts list.** Form used in the results repository since 2026-12-09: `whole <hash> bundle.zip <n> bytes`,
  `part <hash> bundle.zip.part-00 <n> bytes`, and a free line `rejoin: ...`. A research script reads the same form; it is
  not ported, only the order of its checks (parts, joined hash, inner list, roots).
- **R3 Memory.** The largest bundle is below 1 GB; reading it whole is what the existing bundle check does.
- **R4 Sealed names.** The test plants folders named after the sealed set in its own scratch folder; no real one is opened.
