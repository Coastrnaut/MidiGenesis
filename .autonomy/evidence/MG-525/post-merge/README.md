# MG-521..525 branch after merging main (fee8776f)

This run merged main (255892aa) into the worktree branch so the lead gets a branch that is already reconciled with main.

## Conflicts and how they were resolved

| File | Resolution |
|---|---|
| `src/gui/mainwindow.h` | Main renamed the MG-520 strip type from `PianoKeyboardWidget` to `KeyAuditionStrip`. The branch kept main's type and added its own MG-521..525 members and accessors. |
| `docs/research/sources.json`, `source-register.md`, `docs/round3/research/research-review.md` | Main's versions were kept. S600..S609 were then re-added, and S151, S601 and S602 were re-linked to their features by the same registration script, run for each feature. Checks: `research_check` reports 353 sources and 165/165 features; `research_review_check` reports 0 defects. |
| `docs/round3/ux/inventory.{json,md}` | Regenerated from the merged studio with `scripts/ux_inventory.py generate`. Checks: capability map 0 orphans, stale or defects; glossary 0 defects. |

## Checks on the merged tree

**Release build** (-j 16): clean.

**Targeted Release ctest** (`ctest-release-targeted.log`): 96 of 98 tests passed. Scope:
- every MIDI, export and playback-accessibility suite;
- key audition, edit, studio and transport;
- keyboard map, naming and focus;
- `ux.*`, `governance.*`, `docs.*` and research.

The two failures were `governance.round2_audit` and `governance.round3_migration`. Both reported that main's ledger `source_revision` 3b19bd22 was "not an ancestor of HEAD" because the merge was not committed yet. After the merge commit, both passed (`ctest-governance-after-merge-commit.log`, 3/3).

**Qt-free core** (debug preset): 285/285 passed (`core-build-debug.log`, `ctest-core-debug.log`).
