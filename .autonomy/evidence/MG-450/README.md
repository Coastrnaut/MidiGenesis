# MG-450 Prompt history: evidence

Worktree agent run on 2026-12-01, on top of the MG-449 commit.

## Red phase

- `red-phase-build.log`, `red-phase.log`: migration 0008, the storage port (memory and SQLite), `prompt_history.h`,
  `core.composer_history`, `test_prompt_history_sqlite` and `test_prompt_history_panel` were written first; with the
  composer layer stubbed all three built and failed (`core.composer_history` at the first record).

## Build

- `build-targets.log`: the targets after the implementation.
- `configure.log`, `build-release.log`: full Release build with /W4 /WX, exit 0, no warnings.
- `core-configure.log`, `core-build-release.log`, `ctest-core-release.log`: Qt-free core preset in Release (lead rule
  change 2026-12-01: core Release only); `core.composer_*` and `core.workspace*` 46/46 passed. An earlier core Debug run of
  this feature (before the rule change) was removed from the evidence.
- `arch-check.log`, `threat-check.log`: clean.

## Tests

`ctest-release-targeted.log` (163 tests: every `core.composer_*`, every `*_panel`, the wizard, the prompt history
SQLite test, every `workspace`, `session`, `backup`, `restore` and `archive` suite, all `governance.*`, `docs.*`,
`research.*`, `ux.*`): 163/163 passed. A first run found two problems, both fixed before this run:
`core.workspace_schema_standalone` reported that the new foreign-key columns had no index (indexes
`prompt_history_branch` and `prompt_history_revision` added to 0008 and the pin updated; the migration is unreleased),
and `ux.inventory_drift` needed the regenerated inventory for the new delete confirmation dialog.

Schema: migration `0008_prompt_history.sql` (schema 8, pinned SHA-256), additive table with CHECKs (source, sizes,
erased rows with empty text) and foreign keys to branches and revisions; `requiredTables` lists `prompt_history`; the
Qt-free schema check, the SQLite adapter test, the Python schema oracle (new 0008 upgrade test with constraint
refusals) and the SQLite file oracle were updated for version 8.

`core.composer_history` (Qt-free, memory store): three entries with sources plan / quick_start / reuse recorded with the
branch head (a manual edit between requests gives a different version); refusals (source, invalid brief, unknown
branch); after reopening the list is newest first with equal briefs; search oracle table (case, description,
genre, mood, constraint, empty query, no match) and query refusals; reuse returns the stored brief; erase leaves the
song fingerprint (branch heads, checkpoints, versions, event, decision, session, proposal, audit and transcript counts,
sequence) identical, empties the texts, sets the marker, hides the entry from search and refuses reuse; erase twice,
unknown, agent actor and read-only are refused; the bound refuses a new entry without removing any; save-and-record:
the stored draft and the newest entry exist when a dispatcher would run, a read-only store gives no ticket.

`test_prompt_history_sqlite` (real file): entries survive reopening; search finds them; after erasing one and folding
the write-ahead log the erased words are absent from `workspace.sqlite` while the other entry's words remain and the
head version is unchanged; `user_version` is 8; a schema-7 file upgrades in place with its version unchanged.

`test_prompt_history_panel` (offscreen): Plan song records the entry before `planRequested`; naming scan clean; search
narrows; Reuse fills the brief exactly and starts nothing (no transport activity); declined delete keeps the entry;
confirmed delete erases it, shows the copies notice and keeps the head version token. `test_quick_start_wizard` now also
checks that the wizard records a quick_start entry before planning.

## Spec Kit

- Analyze (`analyze.md`): 0 critical, 0 high (2 medium, 2 low).
- Converge: two tasks appended and completed (T015 wizard history assertion; T016 no forwarding needed in
  HealthGuardedStore, which returns the inner transaction).
- Checklists left unchecked for the lead: requirements.md 0/16, prompt-history.md 0/21.

## Limitations and merge notes

- Migration number 0008 may collide with another branch's migration; the lead renumbers on merge if so (pins and the
  version-8 expectations move with it).
- Copies of an erased prompt may remain in checkpoint drafts, backups and archives made earlier (disclosed in the notice).
- The panel is not docked (seam for MG-402..406). No provider was contacted.
