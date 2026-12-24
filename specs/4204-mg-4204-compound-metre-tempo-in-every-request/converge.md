# Converge (first look, the group 4 builder): MG-4204

Date: 2026-12-24. Commit: 5ae0ef074e (build-4.log; tests in group-logs/g4/test-all-1.log, 87 of 87 passed). Outcome: gap (FR-015 text unchecked). The converge that counts is the outside reader's (5b).
Note for the lead: FR-002/FR-003 change the text of requests sent to a model (compound metres only); that code is already on
main (before this group); this group changed none of it (brief rule 7).

Entry points (ENTRY): `midigenesis factory pool|plan|prompt|post|reprove` (src/cli/factory_batch_cli.cpp:607,
src/cli/factory_cli.cpp:299, src/cli/factory_post_cli.cpp:173) -> src/orchestration/factory_brief.cpp:531 (tempo text 2 for a
compound metre), :633 (stored only when not 1), src/orchestration/factory_prompt.cpp:440 (the TEMPO number line),
src/orchestration/factory_post.cpp:57-77, :646 (remark factory.tempo.felt), src/orchestration/factory_reprove.cpp:578.
E = cli.factory_compound_tempo (tests/cli/CMakeLists.txt:519-524, tests/cli/factory_compound_tempo.cmake, through the binary).

| Item | (a) Caller from ENTRY | (b) Gate test (result) | Gap |
|---|---|---|---|
| FR-001 new compound briefs carry tempo text 2 | factory_brief.cpp:531 | E; core.factory_brief pass | none |
| FR-002, FR-003 the TEMPO number in every request | factory_prompt.cpp:440 | E; core.factory_prompt, cli.factory_prompt pass | none |
| FR-004, FR-005 other metres and old briefs unchanged | factory_brief.cpp:633 | E (old bytes kept); core.factory_brief pass | none |
| FR-006, FR-007 hash and pool check | factory_brief.cpp | E; core.factory_brief pass | none |
| FR-008 plan counts old compound briefs | factory_batch_cli.cpp:607 | E pass | none |
| FR-009..FR-011 remark on post | factory_post.cpp:57-77, :646 | E (four posted replies) pass | none |
| FR-012 records without a remark keep their bytes | factory_post_cli.cpp:173 | E; cli.factory_post pass | none |
| FR-013 old harness regeneration | factory_cli.cpp:299 | E; cli.factory_prompt pass | none |
| FR-014 prompt sheets unchanged | - | core.factory_prompt pass | none |
| FR-015 documentation | docs/cli/README.md factory commands | no test of the text named here | text unchecked |
| FR-016 no model contacted | mock route | E | none |
| SC-001..SC-004 | as above | E pass | none |
