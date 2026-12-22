# MG-3916 converge (2026-12-22, slot 5, head after 9cd1e61817)

Read spec.md, plan.md, tasks.md, src/midi/tuning_table.cpp, src/midi/smf.cpp, src/export/package.cpp and
tests/core_standalone/tuning_gap_kept_check.cpp. Constitution: Qt-free core holds (all changes in src/midi and src/export,
mg_core; no Qt include); offline (FR-005).

| Item | Met by | Result |
|---|---|---|
| FR-001 key tuning before / restore after, on a channel whose bend does not move, allowing for the bend at start | tuning_table.cpp:202 (single-note change), :222-245 (channel choice: same-key overlap skip, bend-moves skip, bendAtStart), :242 RPN 3 enable; test tuning_gap_kept_check.cpp:109-134 (every note within 1 cent, 17 notes heard) | met |
| FR-002 report `tuning_gap` / `changed` "<n> notes tuned by key, not by bend" | package.cpp:1420-1421; test :136 | met |
| FR-003 not-kept note listed `dropped` with count; unreadable record one item | package.cpp:1422-1424, :1417; test :145-152 (bend moves during note, count 1), :154-162 (track -1 item) | met for the bend-moves path; the same-key overlap path (tuning_table.cpp:228-231) has no test |
| FR-004 no tuning record gives the same bytes; tuned songs whose notes all find a channel keep their bytes | test :164-173 (no key tuning written, no gaps, plain and roomy cases); bytes pinned by tuning_table_check same_bytes corpus (mgl.tuning_table.* ) | met |
| FR-005 offline | test is in-process mg_core_tests, no provider | met |
| SC-001 0 notes lose tuning, 0 `dropped` | test :134, :136 | met |
| SC-002 same-key overlap gives exactly one `dropped` with count 1 | not tested: the test's not-kept case is a bend change, not a same-key overlap | gap (partial) |
| SC-003 no tuning, byte-identical (hash recorded in the test) | test :169 plus tuning_table_check same_bytes; no hash in this test (deviation in tasks.md T005 note) | met by the corpus check; wording differs |
| SC-004 planted `still-dropped` refused | test :139-143 | met |
| US1/AC1 | as SC-001 + FR-002 | met |
| US1/AC2 | as FR-004 | met |
| US1/AC3 unreadable record one item | test :154-162 | met |
| Edge: same-key overlap keeps today's route, counted | code tuning_table.cpp:228-231 | code met, untested (SC-002 gap) |
| Edge: bend changes on every channel | test :145-152 | met |
| Edge: key returns to equal temperament after the note | restore message in tuning_table.cpp (after the note); test listen() tracks key tuning in force per later note | met |
| Edge: drum parts never tuned | tuning_table.cpp:72, :109 skip channel 10 | met (no new test) |
| Planted product fault (T007) | key tuning forced off: backlog.cap_0501.ac01 failed; restored: passes (2026-12-22) | met |

Outcome: one finding, F1 partial HIGH on SC-002 (no same-key overlap test). Appended as T009.
