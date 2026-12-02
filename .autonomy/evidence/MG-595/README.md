# MG-595 AI activity view - evidence

Worktree branch `worktree-agent-a04dd2e31acd58331`, base `7c143150` (MG-594). Automated, offscreen checks on this host;
nothing is sent to any provider; the view only reads durable records.

| File | What it shows |
|---|---|
| `analyze.txt` | /speckit-analyze report (0 critical, 0 high; 100 % FR coverage) |
| `configure.log` | `cmake --preset windows-msvc` with the new check registered |
| `red-phase-build.log`, `red-phase.log` | the check against the stub (`act.unimplemented`): 3 of 3 cases failing |
| `build-release.log` | full Release build, /W4 /WX clean |
| `ctest-release-targeted.log` | core.ai_activity, test_ai_activity_view, MG-594 and the reused read-model checks, studio / keyboard / dock / focus / journey / notification suites, every ux.* test and the governance and docs checks |
| `core-build-release.log`, `ctest-core-release.log` | Qt-free core Release build and core checks |

## Placement

- Studio 2.0 shell: dock `dockAiActivity` (right area, hidden until opened) plus the permanent status-bar button.
- Classic studio: the status-bar button opens a non-modal tool window `aiActivityWindow`. A first version added the
  dock and a View > Panels command in both shells; that changed the classic dock set checked by
  `test_keyboard_action_map`, `ux.inventory_drift` and `governance.screenshot_inventory`, so the classic studio keeps its
  dock set and the UX inventory is unchanged. MG-584 decides the final home; `installAiActivity` is one call.

## Not caused by this feature

- `governance.ledger_extend_negative` fails on this tree since the base (the ledger was already extended to Round 4);
  this feature does not touch the ledger or its scripts.

## Limitations

- Cost numbers are the MG-463 estimates (person's prices and recorded usage); unknown costs make the total a lower bound.
- No timing measurements; automated checks are not user research; no real provider run.
