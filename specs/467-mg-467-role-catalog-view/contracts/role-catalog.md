# Contract: role catalog (MG-467)

Header `include/midigenesis/orchestration/role_catalog_view.h` (mg_core, no Qt/network/filesystem).

| Function | Contract |
|---|---|
| `roleCapability(profile)` | values from role, task-kind, coordinator and tool tables; `runnable` = task kind or coordinator stage |
| `roleWorkFromSession(view)` | one item per task: role = current assignment role, state = MG-357 name, `skipped` when the row status is skipped |
| `roleWorkFromComposerSession(rec)` | one item per task; MG-330 words mapped per spec clarification 2 |
| `buildRoleCatalog(work, source)` | 20 entries in `builtinRoleProfiles()` order; status rules of data-model.md; unknown roles counted apart |
| `roleCatalogSources(service, branch)` | None, then durable sessions newest first, then the composer session when the latest checkpoint holds one; read-only |
| `roleCatalogFor(service, source)` | read-only; any load error -> catalog with `problem` set and every status Unknown |
| `RoleCatalog::text()` | one line per role: `<symbol> <title> - <word> (<counts>)`; no `%` |

Cue table (`agent_viz.h`, `vizCue(word)`):

| status | symbol | colour token | icon |
|---|---|---|---|
| available | ○ | statusOffline | — |
| assigned | ▶ | statusSaving | task |
| skipped | ⊘ | statusLocked | — |
| completed | ✓ | statusAccepted | accepted |
| contract only | ◇ | textDisabled | — |
| unknown | ? | statusUncertain | uncertain |

Panel `mg::gui::RoleCatalogPanel`: `refresh()`, `sourceCount()`, `selectSource(int)`, `roleCount()`,
`roleText(int)`, `detailText()`, `statusText()`, `catalog()`, `listingText()`. Accessible names on every control.
