# Quickstart: MG-1180 (validation guide, after implementation)

1. Build Release with the agent preset through the build token (CLAUDE.md slot rules).
2. Run the four tests through the test token: `governance.spec_archive_resolve`, `governance.spec_archive_negative`,
   `governance.spec_archive_migration`, `governance.spec_archive_tag_policy`. Expected: all pass; the negative driver
   and the tag policy driver together show each of the 8 planted cases failing with its own code.
3. On the real tree: `mg_ledger spec-archive catalog-check` and `protected-check` print OK; `tag-check` prints
   `archive tags: OK (0)`.
4. `mg_ledger registration-unchanged --base <merge base>` passes (FR-009).
5. `git diff --name-status <merge base>` shows no `D` or `R` entry under `specs/`, `.autonomy/evidence/` or any tag
   change (FR-010).
