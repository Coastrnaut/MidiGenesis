# Quickstart: MG-4887

Build the target `mg_core_tests`, then run `ctest -R mg_4887`.

| Case | Shows |
|---|---|
| `core.mg_4887.ac01_stored_edits` | after a stored transpose, velocity and regenerate edit the song's text says so, and the notes give the same music |
| `core.mg_4887.ac01_long_song` | the parts of a long text joined are the whole |
| `core.mg_4887.ac02_open_again` | opening again takes the changed file, names the difference and keeps the drafts |
| `core.mg_4887.ac02_project_refused` | edit and export on the project are refused after a change |
| `core.mg_4887.ac02_draft_told` | edit and export of a draft work and name the difference |
| `core.mg_4887.ac02_layout_gone_broken` | layout only, file gone, file not usable, file changed back, private file |

Fields and texts: [contracts/plan-file.md](contracts/plan-file.md).
