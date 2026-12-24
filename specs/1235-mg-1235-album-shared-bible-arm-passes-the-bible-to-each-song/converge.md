# Outside converge: MG-1235 (album shared-bible arm passes the bible to each song)

Date 2026-12-24. Commit fc642405e1. Batch batch-04 (outside converge, decision 446 A3, 5b).
Outcome: converged. Gaps: 0.

Entry point: CLI `studio auto album --arm shared-bible|independent` (an experiment command; not in the studio window or MCP, by plan T010).
A = src/cli/studio/studio_auto.cpp, B = src/composer/album_bible_arm.cpp. Chain: A:1118 (command table, cmdAutoAlbum) -> A:910 cmdAutoAlbum
-> A:952 runBibleArm -> A:903 album::realiseBibleArm -> B:108.
Gate tests: `ai.album_bible_arm` (labels ai, tier_gate; Passed), `cli.auto_album_bible_arm` (tier_gate; Passed).

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 | chain -> B:112-117 bible block (B:60, names the bible id) in each request's system text | ai.album_bible_arm (Passed) | system block "Album bible <id>: ..." (checked by ai.album_bible_arm) | none |
| FR-002 | A:899 bible only for shared-bible; B:113 empty block | ai.album_bible_arm (Passed) | - | none |
| FR-003 | B:133 applyBibleToPlan (B:76) | ai.album_bible_arm; cli.auto_album_bible_arm (applied = tempo for t1..t3) (Passed) | - | none |
| FR-004 | B:123-141 track, bible id, request hash, song SHA-256, applied; JSON B:26 | ai.album_bible_arm; cli.auto_album_bible_arm (Passed) | JSON fields of `mg.album_bible_arm/1` (A:1011 output schema) | none |
| FR-005 | B:54 albumBibleId (hash of canonical bible JSON) | ai.album_bible_arm (Passed); cli rerun equal | - | none |
| FR-006 | A:900 one seed for both arms; B:137 | cli.auto_album_bible_arm (rerun equal, arms differ only where the bible applies) (Passed) | - | none |
| FR-007 | B:110, B:128, B:131, B:139 stated codes; A:904 maps to studio.validation.* | ai.album_bible_arm (error flows) (Passed) | codes album.bible_arm.songs/provider/mgl; codes checked, message texts not | none |
| FR-008 | module in mg_core, mock/no-op provider (A:883 BriefPlanProvider sends nothing) | governance.qt_free_core, build.qt_free_core_guard (Passed) | - | none |
| FR-009 | A:912-918 arm values and loop-only options refused; A:925, A:948 provider refused; A:1132 no writes for bible arms | cli.auto_album_bible_arm (Passed): unknown arm, --passes, --provider claude, project unchanged | "--arm must be loop, shared-bible or independent", "only the album loop (--arm loop) takes --<opt>"; codes checked, texts not; --scripts/--budget/--stop/--album-patience/--guard refusals not each tested (same code path) | none |
| FR-010 | B:77-105 empty applied list when nothing changes | cli.auto_album_bible_arm (t4 applied 0) (Passed) | - | none |
| SC-001 | as FR-003 | ai.album_bible_arm (Passed) | - | none |
| SC-002 | as FR-001 | ai.album_bible_arm (Passed) | - | none |
| SC-003 | as FR-010 | ai.album_bible_arm (negative control) (Passed) | - | none |
| SC-004 | CLI chain above | cli.auto_album_bible_arm (Passed) | - | none |

Notes (not gaps): refusal message texts are not checked by a test, only their codes and exit numbers.
