# Quickstart: The frozen checks Q1-Q8 score a planted song file

Build targets `mg_oracle_q1q8` and `midigenesis_studio_core`, then run `ctest --preset agent-ninja-release -R "cap_0511\.ac01"`.

Expected: `backlog.cap_0511.ac01_q1_q8_planted_songs`, `backlog.cap_0511.ac01_q1_q8_frozen_text` and
`backlog.cap_0511.ac01_q1_q8_product_export` pass.

One song folder: `mg_oracle_q1q8 score <song folder>`. tests/oracles/q1q8/PROTOCOL.md describes the folder and the exit codes.

## Fail-check

Release build, 2026-12-21, before research's ruling was applied (the changed rules: below). One rule was taken out of each implementation and one word of the frozen text was changed. Both tests
failed; with the files restored both pass.

| Change | Failure |
|---|---|
| first.cpp without the SysEx rule | "sysex: wanted 11011111, first 11111111, second 11011111" |
| second.cpp without the drum exemption | "drum_overlap: wanted 11111111, first 11111111, second 11111110" |
| "fails" changed to "passes" in the Q5 row of frozen-rules.md | "frozen-rules.md is not the design text" |

After the ruling, Release build, 2026-12-21: the old reading of Q3 (track name, text and copyright not expected) in first.cpp and the
old reading of Q6 (only tempo and meter on the conductor) in second.cpp. With the files restored all three tests pass.

| Test | Failure |
|---|---|
| planted songs, Q3 | "text_copyright_name: wanted 11111111, first 11011111, second 11111111" |
| planted songs, Q6 | "conductor_with_marker: wanted 11111111, first 11111111, second 11111011" |
| product export | "exit 4; Q3 and Q6 must be 1 in both implementations" |
