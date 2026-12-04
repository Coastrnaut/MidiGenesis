# MG-644 (R6-001) evidence

Revision: 465f3ed64e (branch feat/mg-644-r6-bootstrap, main 06411907 merged; logs re-run after that merge). All commands run with `python -I`; zero network, 0 USD.

| Log | Command | Exit | sha256 |
|---|---|---|---|
| baseline-ctest.log | `ctest --preset windows-msvc-release -R "^(governance\|docs)\." -j 8` (before changes) | 8 (pre-existing failures) | 17f094120c7bb6805c8136b81de314e46f93ad5bd1cccda5c3ea51be9cb5522d |
| red-phase.log | `new tests before implementation` | 1 (expected red) | 0a4931868b5d2e2a335505707493699748ca245bc97a78b5b7eae1d678ee32c0 |
| configure.log | `cmake --preset windows-msvc` | 0 | f7542f11ee0b61f1e35d94aa2d8017463d61cd917e59f3134dc6f2802443c91c |
| governance-docs-ctest.log | `ctest --preset windows-msvc-release -R "^(governance\|docs)\." -j 8` | 8: 131/134 passed; 3 docs.* need rebuilt binaries | 9ede5ef96d3de604e29d31bd5ef5570a060e0836cb166864691e718cebf4df12 |
| simulated-extend.log | `scratch simulate: extend --round 6 on a temp ledger copy, validate, round6/round5 audits` | 0 | 84c293a7d37ec286a984631d23ec64f73536c25963d1e580ccf8fa9e737749ca |
| owner-review.md | `ledger.py owner-review on the simulated copy` | 0 | 23b6206fbcba354bec7b9fe3bfde0662c5d077e74039048f41d98f5531e97145 |
| round6-migration.log | `python -I scripts/round6_migration_check.py check` | 0 | 68a913ef1abbfce70d52dbc911eafa5437e60feb04e7171980d7d5c7665ba060 |

Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.|docs\.)"` lists 134 tests, including governance.ledger_extend_round6 and governance.round6_migration.

Known: docs.check, docs.song_album_guide_mg640 and docs.song_album_guide_negative fail only because the slot's Release binaries predate main's MG-640 commands (UNKNOWN-COMMAND/TOOL/METRIC from the live usage); this feature changes no C++ and builds nothing (research-only kind); the batch gate builds Release. core-release skipped (B6, gate covers).

Simulated extend: 643/643 prior records canonical-identical, 184 pending with R6 id notes, validate OK, second extend refused, round6 migration OK (extended), round5 migration OK (extended). Owner review of the copy lists no R6 proposal notes (its en dash was decoded with replacement characters in the capture; cosmetic).
