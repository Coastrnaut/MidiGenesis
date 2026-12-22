# Research: MG-2808

## R1 Where the text is built
- Decision: a pure core function; the label only formats times and installs the text.
- Rationale: testable without Qt; one rule for the margin, shared with the write guard constant.

## R2 Free space source
- Decision: `QStorageInfo(workspaceFolder).bytesAvailable()` in the studio, injectable for tests.
- Alternatives: a core filesystem probe (core is filesystem-free by MG-335's design; rejected).

## R3 Refresh
- Decision: on `saveStateChanged` and on a 60 s timer owned by the label.
- Rationale: free space changes outside the studio; a minute is enough before the 64 MiB margin is reached in normal use.

## R4 Units
- Decision: decimal GB/MB with one decimal for free space; MiB for the margin (as MG-335 states it).
