# MG-444 Agent overlay: evidence

Worktree agent run on 2026-11-30, on top of MG-443 (837e1f1).

## Red phase

`red-phase-build.log`, `red-phase.log`: header and `core.agent_overlay` written first; with a stub the check failed
at its first assertion (`o.items.size() == 6`).

## Build and tests

- `build-release.log`: full Release build, /W4 /WX, exit 0 (one AUTOGEN timestamp reset was needed for the new
  `Q_OBJECT` panel, as documented for this repository).
- `ctest-release-targeted.log`: 137/137 passed (agent overlay, region locks, arrangement suites, composer session,
  workbench, workspace, MCP, envelope/state suites, `ux.*`, `docs.*`, `research.*`, `governance.*`).
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset 16/16; after convergence
  task T011 `agent-overlay-converge.log` (Release) and `ctest-core-debug-converge.log` (core) pass.

`core.agent_overlay` (Qt-free, real records on an in-memory workspace): two candidates stored with
`ws::saveCandidate` (workbench, harmony) and a composer-session record stored with `ws::saveDraft`; a person-made
alternative branch is excluded. Items and order (p1, p2, p3, three tasks); per-candidate counts (A: +2 ~3; B: harmony);
cells lead/chorus ~3, bass/verse +2, harmony/bridge, untouched cells empty; the listed ids are the stored proposal ids,
candidate revisions and branches, and the revisions resolve with `snapshotAt`; tasks placed by role, the bass task
"scope not recorded", p3 "stored candidate not found"; no '%' in any text; branch heads, version count and latest
checkpoint identical before and after reading; after the person edits main the proposals are marked "prepared against
an older version" and the diff counts the new difference; an assistant candidate outside the session is listed as
"candidate" with its branch and revision; an unreadable session record is reported while candidates are still shown;
T011: a new track maps to row -2 and a note after the last section to column -1.

`test_agent_overlay_panel` (offscreen): naming scan clean; legacy mode explains that AI work lives in a workspace;
attached SQLite workspace with a stored candidate: grid rows/columns, the chorus cell shows "~1" without '%', the verse
cell is empty, `selectCell` returns `revision:<stored id>` and `branch:<stored branch>`, the detail list carries the
revision id, and the version history is unchanged.

## Other checks

`arch-check.log`, `research-check.log` (S622 new; S310 also informs), `ux-capability-check.log` (6 rows, 0 orphans).

## Spec Kit

- Analyze: 0 critical, 0 high (1 medium accepted: overlapping sections use the first in list order).
- Converge appended T011 (low, partial: untested new-track and outside-section paths), done.
- Checklists left unchecked for the lead: requirements.md 0/16, agent-overlay.md 0/16.

## Limitations

- Read model only: accept/reject stays with the composer session and workbench panels.
- Tasks record only role and status, so task coverage is shown through proposals of the same role.
- The panel is not docked; no user study.
