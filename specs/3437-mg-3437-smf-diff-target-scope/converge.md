# MG-3437 converge, first look (group 2, 2026-12-23, code copy; speckit-converge through the Skill)

Outcome: converged by reading; tasks.md unchanged. The converge that counts runs after the final merge of main (brief 5b).
Entry point: `midigenesis_ws studio smf diff --a A.mid --b B.mid --target TRACK:N-M --json` -> the studio command table ->
src/cli/studio/studio_music_inputs.cpp smf diff handler, the `--target` branch at :175-209 (catalogue text :597, schema :604).

| Item | Entry point, input | Visible result | Stored | Code | Registered test |
|---|---|---|---|---|---|
| FR-001 | `studio smf diff --a a.mid --b b.mid --target Lead:5-8` | accepted | nothing (read only) | :175-176 parseBarScope | cli.mg_3437.smf_diff_target (tests/cli/CMakeLists.txt:2745) |
| FR-002, FR-003, SC-001, AC-1 | scoped-edit fixture | `target`, `out_of_scope_changes` 0, `in_scope_changes` | nothing | :185-209 | same |
| SC-002, AC-2 | planted leak_bar, leak_track | out_of_scope_changes > 0 | nothing | same | same (smf_diff_target.cmake:84-88) |
| FR-004, SC-003 | `Lead`, `Drums:1`, metre, different ppq | `studio.validation.smf.scope.*`, `studio.usage.target` | nothing | :176-182 | same (:91-105) |
| FR-005 | no `--target` | no new fields, others unchanged | nothing | :175 guard | same (:112) |
| FR-006 | `studio --help`, catalogue | names `--target` | - | :597 | generated command catalogue (renewed by the joiner) |

Plant: C:/GIT/MidiGenesis-tmp/spec-handover/planted-3437-bars-ignored.patch (the bars are not checked) must turn the test
red. Open: `ctest -N` names and labels in the build of the final commit; the run.
