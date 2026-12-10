# Data model: MG-1028

## Name map (evidence/name-map.tsv)

Columns: `kind	old	new	stable_id_kept`

| kind | old | new | stable id kept |
|---|---|---|---|
| file | tools/repo_check/checks/r6_274_text.h | tools/repo_check/checks/note_text.h | - |
| file | tools/repo_check/checks/r6_277_jobs.h | tools/repo_check/checks/doc_jobs.h | job protocol file names of tests/repo_check/drivers/r6-277-jobs.cmake |
| file | tools/repo_check/checks/r6_278_util.h | tools/repo_check/checks/register_util.h | - |
| file | tools/repo_check/checks/r6_280_py.h | tools/repo_check/checks/py_values.h | - |
| file | tools/repo_check/checks/r6_283_util.h | tools/repo_check/checks/gate_text.h | - |
| file | tools/repo_check/checks/r6_284_util.h | tools/repo_check/checks/golden_util.h | - |
| file | tools/repo_check/checks/round3_guides.cpp | tools/repo_check/checks/user_guides.cpp | subcommand round3-guides |
| file | tools/repo_check/checks/round3_research.cpp | tools/repo_check/checks/human_factors_notes.cpp | subcommand round3-research |
| file | tools/repo_check/checks/round4_accessibility_gate.cpp | tools/repo_check/checks/accessibility_gate_report.cpp | subcommand round4-accessibility-gate |
| file | tools/repo_check/checks/round4_journeys.cpp | tools/repo_check/checks/scripted_journeys.cpp | subcommand round4-journeys |
| file | tools/repo_check/checks/round4_research.cpp | tools/repo_check/checks/onboarding_research.cpp | subcommand round4-research |
| file | tools/repo_check/checks/round5_handoff.cpp | tools/repo_check/checks/handoff_record.cpp | subcommand round5-handoff |
| file | tools/repo_check/checks/round5_research.cpp | tools/repo_check/checks/song_craft_register.cpp | subcommand round5-research |
| file | tools/repo_check/checks/round6_migration.cpp | tools/repo_check/checks/migration_audit.cpp | subcommand round6-migration |
| namespace | mg::repo_check::r274 | mg::repo_check::notetext | - |
| namespace | mg::repo_check::r277 | mg::repo_check::docjobs | - |
| namespace | mg::repo_check::r278 | mg::repo_check::regutil | - |
| namespace | mg::repo_check::r6_280 | mg::repo_check::pyvalues | - |
| namespace | mg::repo_check::r6_283 | mg::repo_check::gatetext | - |
| namespace | mg::repo_check::r284 | mg::repo_check::goldenutil | - |
| registration | round3_guides | user_guides | subcommand round3-guides |
| registration | round3_research | human_factors_notes | subcommand round3-research |
| registration | round4_accessibility_gate | accessibility_gate_report | subcommand round4-accessibility-gate |
| registration | round4_journeys | scripted_journeys | subcommand round4-journeys |
| registration | round4_research | onboarding_research | subcommand round4-research |
| registration | round5_handoff | handoff_record | subcommand round5-handoff |
| registration | round5_research | song_craft_register | subcommand round5-research |
| registration | round6_migration | migration_audit | subcommand round6-migration |

Namespace aliases inside other files (for example `namespace r277 = mg::repo_check::r277;` in round6_migration.cpp)
are renamed with their target. Validation: every `old` exists at the base revision, every `new` at the head revision,
no two `new` names collide (checked against the existing checks folder: none of the new names exists today).

## Caller map (evidence/caller-map.tsv)

Columns: `candidate	kind	static_callers	dynamic_registration	external_use	successor	decision	reason`

- kind: `forward`, `duplicate`, `unused`.
- static_callers: `file:line` list or `0`.
- dynamic_registration: registered subcommand or CTest name that reaches it, or `none`.
- external_use: documentation or CI files naming it, or `none`.
- decision: `deleted` (callers moved to successor, count 0 after) or `kept`.
- reason: required for `kept`; for `deleted`, the successor's contract line proving identical results.

Rule: a row with any remaining caller and no successor is `kept` (AC02 "unresolved caller blocks").

## Recorded subcommand list (tests/governance/r8/repo_check_subcommands.txt)

One subcommand name per line, sorted (byte order), LF endings, a two-line `#` header naming MG-1028 and the base
commit it was captured from. Excludes the built-in `list` and `self-test`.
