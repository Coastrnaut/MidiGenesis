# MG-465 Composer accessibility: evidence

Worktree agent run, 2026-12-01, on the branch after merging main (MG-447..461). Automated offscreen checks only; the
Narrator walkthrough of the composer is owner-pending (MG-540).

| File | What it shows |
|---|---|
| red-phase.log | `core.composer_access` failing against the empty catalogue stub; `test_composer_accessibility` failing |
| red-phase-gui.log | the GUI test's failure before the change: no alert was posted for a composer outcome |
| build-release.log | Release build after the change, /W4 /WX |
| ctest-release.log | 100/100 targeted Release tests: the feature's tests, every MG-447..464 composer panel suite, shell, dock, naming, focus, keyboard map, accessibility gate and review, UX inventory and capability map, governance, docs |
| core-build-release.log, ctest-core-release.log | Qt-free core Release build and tests |
| source-revision.txt | base commit; the feature's changes are the commit that adds this folder |

Notes:
- 15 composer tabs and 31 catalogued controls checked in the live Studio 2.0 window; 0 naming defects; 0 access-key
  clashes with the 7 menu-bar access keys.
- 19 captions of the MG-447..463 panels changed their access key (or lost it when no free letter remained) because
  they used a menu-bar letter or repeated a letter within the panel; texts are otherwise unchanged.
- `docs/round3/ux/inventory.*` regenerated with `scripts/ux_inventory.py generate` for the new composer tabs.
- Personal profile paths in logs are replaced by <user-profile>.

## Amendment 2026-12-01: the studio follows approvals made in the AI composer (follow-up F6 of the MG-555 journey)

The guided journey (finding F6) saw main gain the approved version while the studio's song view kept the earlier song
until the workspace was reopened: the Approvals tab commits through the workspace service, not through the studio
document's bridge. `StudioDocument::followCommittedHead()` stores pending edits, re-reads the committed head and lets
the views re-read the song and the save state; the shell calls it after every decision of the Approvals tab
(`ApprovalInboxPanel::decided`), after a session promotion (Run controls, MG-369 follow-up) and the candidate decisions
window (MG-507..510) uses it instead of a bare bridge refresh. The other writer's version is the next undo step.
Test (written first): `test_journey_followups` (approvalInTheApprovalsTabIsShownByTheStudio: the shown song and revision
token equal main's head right after the approval). Logs: `followup-journeys-20261201/red-test_journey_followups.txt`,
green run alongside. Also recorded in `docs/round3/migration.md`.
