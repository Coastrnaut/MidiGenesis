# MG-594 Contextual AI actions - evidence

Worktree branch `worktree-agent-a04dd2e31acd58331`, base `fcbe57fa` (Round 4 extend). Automated, offscreen checks on this
host; no provider was contacted (the provider route used only a scripted seam labelled mock).

| File | What it shows |
|---|---|
| `analyze.txt` | /speckit-analyze report (0 critical, 0 high; 100 % FR coverage) |
| `configure.log` | `cmake --preset windows-msvc` |
| `red-phase-build.log`, `red-phase.log` | the new check built against the stub (every entry point `ctx.unimplemented`): 7 of 7 cases failing |
| `build-release.log` | full Release build, /W4 /WX clean |
| `ctest-release-targeted.log` | core.contextual_actions, test_context_ai_actions, the reused engine checks (variant jobs, region instructions, approval inbox, revision request, inline correction) and the studio / keyboard / shortcut / dock / focus / professional-mode / journey suites: 33/33 passed |
| `ctest-release-governance.log` | governance, docs, shell, ux, policy, inventory, palette, research selection before the UX fixes (5 failures, see below) |
| `ctest-release-ux.log` | after the fixes: every ux.* test and test_context_ai_actions pass; governance.ledger_extend_negative still fails (pre-existing, see below) |
| `core-configure.log`, `core-build-release.log`, `ctest-core-release.log` | Qt-free core Release build and the core checks |

## What was fixed after the first regression run

- `ux.capability_map`: the new controls had no capability rows and two naming sites were not literal; names are now
  literal and 30 rows were added to docs/round3/ux/capability-map.md.
- `ux.inventory_drift`: the three window shortcuts (Ctrl+Alt+G / Y / E) were added to docs/round3/ux/inventory.{json,md}
  with `scripts/ux_inventory.py generate`.
- `ux.usability_baseline`: a visible toolbar in the classic studio pushed the Composer session Cancel button out of view
  (J4 novice step N2). The classic studio now starts with the toolbar hidden (shortcuts still work from the window); the
  Studio 2.0 shell shows it. The baseline is unchanged and passes.

## Not caused by this feature

- `governance.ledger_extend_negative` (`test_pre_extend_valid_with_round4_planned`: "current feature invalid") fails on
  this tree because the ledger was already extended to Round 4 at the base commit; this feature does not touch the ledger
  or the ledger scripts.

## Limitations

- No real provider run (MG-590 fallback chain is built in parallel; the studio leaves the seam unset, so the provider
  route reports "unavailable" and offers the offline engine).
- Each action opens one guided session with one task; panels that follow "the latest open session" may pick it.
- No timing measurements; previews compute at most 8 regenerations of the target.
- Automated checks are not user research.
