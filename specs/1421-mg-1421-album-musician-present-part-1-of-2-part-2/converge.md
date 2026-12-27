# Converge (first look, the group 4 builder): MG-1421

Date: 2026-12-24. Commit: 5ae0ef074e (build-4.log; tests in group-logs/g4/test-all-1.log, 87 of 87 passed). Outcome: no gap found at this look (not claimed done: rule 8). Known condition (group brief rule 8): the acceptance text is to be amended
first (part 2, the album panel, is another feature); not claimed done. The converge that counts is the outside reader's (5b).

Entry point: `midigenesis_ws studio album arc --deciding-pair` src/cli/studio/studio_album_arc.cpp:89-93 ->
album::arcDecidingPair (src/composer/album_metrics.cpp) -> arcDecidingPairToJson; option schema :108.
Tests: cli.studio.album_arc_deciding_pair (tests/core/CMakeLists.txt:3179, in process through the command),
cli.r6_studio_album_arc and cli.album_arc_recorded_rerun (through the binary).

| Item | (a) Caller from ENTRY | (b) Gate test (result) | Gap |
|---|---|---|---|
| FR-001 failure sites per profile | ENTRY -> album_metrics.cpp | cli.studio.album_arc_deciding_pair pass | none |
| FR-002 option, only with a profile and compared orders | studio_album_arc.cpp:90 | same pass | none |
| FR-003 chosen order | album_metrics.cpp | same pass; plant planted-1421-album-always-chosen.patch red (B01-red.log) | none |
| FR-004 next best order | album_metrics.cpp | same pass; plant planted-1421-next-is-worst.patch red (B02b-red.log) | none |
| FR-005 deciding site | album_metrics.cpp | same pass | none |
| FR-006 no next best order | album_metrics.cpp | same pass | none |
| FR-007 advisory, read-only, deterministic | ENTRY writes nothing | same; cli.album_arc_recorded_rerun pass | none |
| SC-001..SC-004 | as above | same pass | none |
