# Outside converge: MG-3437

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome converged (gaps 0)

Entry chain (CLI `studio smf diff`, both hosts): src/cli/studio/studio_core.cpp:336 `addBuiltinCommands` ->
src/cli/studio/studio_commands.cpp:290 `addMusicInputCommands` -> src/cli/studio/studio_music_inputs.cpp:590 row
"smf diff" (handler `cmdSmfDiff`, :592) -> `cmdSmfDiff` :125 -> `--target` block :175-210.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | chain above; `sd::parseBarScope(str(inv,"target"))` :176 (src/midi/smf_doc.cpp:728) | cli.mg_3437.smf_diff_target; tier_gate; Passed (tests/cli/CMakeLists.txt:2730, script tests/cli/studio/smf/smf_diff_target.cmake, `--target Lead:5-8`) | catalogue param text "TRACK:N or TRACK:N-M (MG-3436 cell scope)..." :599; listed in command-catalog.md (governance.r6_studio_catalog_docs, Passed) | no |
| FR-002 | :207-209 adds `target`, `out_of_scope_changes`, `in_scope_changes`; multiset difference :195-206 | cli.mg_3437.smf_diff_target; Passed (scoped: outside 0, inside 4, target "Lead:5-8") | result fields; checked by the script | no |
| FR-003 | `locateCell` per file :180-183; inside = same track index and onset in [begin,end) :187-188 | cli.mg_3437.smf_diff_target (leak_bar, leak_track >0); core.mgl_cell_isolation (tier_gate; Passed) for the cell rule | none | no |
| FR-004 | `validation()` :68 prefixes `studio.validation.`; :177, :181, :183; ppq refusal `studio.usage.target` :179 | cli.mg_3437.smf_diff_target (syntax x2, unknown_track, usage.target); ambiguous_track and metre codes from locateCell checked in core.mgl_cell_isolation (tests/core_standalone/mgl_cell_isolation_check.cpp:106,109; Passed) | "--target needs two files with the same ticks per quarter note"; code checked, message text not | no |
| FR-005 | block entered only when `target` is a string :175; earlier fields untouched | cli.mg_3437.smf_diff_target (absence of out_of_scope_changes without --target); cli.r7_smf (tier_gate; Passed) | none | no |
| FR-006 | catalogue info :599 and result schema :604; generated tests/resources/generated/reference/cli/command-catalog.md:25321, cli-reference.md:1632 | governance.r6_studio_catalog_docs; generated-staleness,tier_fast,tier_gate; Passed. governance.r6_studio_cli_reference; generated-staleness,governance,tier_fast,tier_gate; Passed. cli.r6_studio_help_json; tier_gate; Passed | catalogue/help text; staleness checked | no |
| SC-001 | as FR-002 | cli.mg_3437.smf_diff_target; Passed | - | no |
| SC-002 | as FR-003 (same track other bar; other track same bars) | cli.mg_3437.smf_diff_target; Passed | - | no |
| SC-003 | as FR-004 (three bad targets: `Lead`, `Drums:1`, `Lead:0`) | cli.mg_3437.smf_diff_target; Passed | codes checked | no |

## Gaps

None.

Observations (not gaps): `--target` with `--what events` or `--what maps` (spec Edge Cases: applies to every --what) is
handled by the same code path but not tested; the refusal message text is not checked, only the code; the catalogue
types `target` with the `file(...)` string helper (a plain string schema, minLength 1), which reads as a file in the
helper name only.
