# Quickstart: MG-3986

No step contacts an AI. All plans are made up or come from the built-in planner.

1. Configure (new test files), build, then list and run:
   `ctest -C Release -R "ai\.plan_edit|ai\.brief_key_text|core\.ai_song_flow|plan_editing|plan_editor_panel|test_ai_song_flow|plan_value_choice|r6_studio_song|studio_song" --output-on-failure`
2. Expected: all pass. List the names with `-N` first; an empty list isn't a pass.
3. Planted faults, one at a time; the named test has to fail:

| Fault | Test |
|---|---|
| in `generationPlanText`, ignore a key that can't be read | `ai.plan_edit_key` |
| in `planKeyFromText`, leave out the prompt reader (a key needs a space) | `ai.plan_edit_key`, `ai.brief_key_text` |
| in `generationPlanText`, skip the pass over `from` (names only) | `ai.plan_edit_section`, `test_ai_song_flow` |
| in `generationPlanText`, match rows by position | `ai.plan_edit_section` |
| in `src/mgl/format.cpp`, write a section's energy before its type; or in `generationPlanText`, put the sections in the order of their names | `ai.plan_edit_section` (section lines written out; example plans) |
| in `sectionNameProblem`, compare a row only with the first row of its name | `ai.plan_edit_section` |
| in `readBriefFile`, don't read the key first | `ai.brief_key_text` |
| in `planTranslation`, compare the texts of the keys | `ai.plan_edit_key`, `ai.brief_key_text` |

4. By hand, optional: studio, Compose with AI, Continue offline, in the plan editor rename a section and type `F#m`; approve. The plan shown has
   the new name, the section's old energy, and F# minor.
