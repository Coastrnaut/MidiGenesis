# Quickstart: MG-3459

Run from the repository root after the Release build. Until the one full test run these steps are written, not run.

1. `mg_repo_check moved-paths-unread` prints the wave tables, 0 defects and the number of retired pages.
2. `mg_repo_check moved-paths-unread --self-test` passes, the retired cases included.
3. `ctest -R "ai.untrusted_text_boundary"` passes with 31 record schemas from `tools/evidence/record-schemas.json`.
4. Read an old note: `git show <base>:<path>`; the base commit is in the first line of `pages.tsv`.
