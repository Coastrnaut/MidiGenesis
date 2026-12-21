# Quickstart: The frozen checks Q1-Q8 score a planted song file

Build target `mg_oracle_q1q8`, then run `ctest --preset agent-ninja-release -R "cap_0511\.ac01"`.

Expected: `backlog.cap_0511.ac01_q1_q8_planted_songs` and `backlog.cap_0511.ac01_q1_q8_frozen_text` pass.

## Fail-check

Release build, 2026-12-21. One rule was taken out of each implementation and one word of the frozen text was changed. Both tests
failed; with the files restored both pass.

| Change | Failure |
|---|---|
| first.cpp without the SysEx rule | "sysex: wanted 11011111, first 11111111, second 11011111" |
| second.cpp without the drum exemption | "drum_overlap: wanted 11111111, first 11111111, second 11111110" |
| "fails" changed to "passes" in the Q5 row of frozen-rules.md | "frozen-rules.md is not the design text" |
