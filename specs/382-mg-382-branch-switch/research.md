# Research: MG-382 Branch switch

Sources: S730 (new), S322 (existing; Logic Pro project alternatives). Notes: docs/round3/research/mg-382-branch-switch.md.

| Decision | Rationale | Alternatives |
|---|---|---|
| Switching is view state and writes no history record | A version-control switch moves only the working pointer; the history stays immutable (git-switch, S730) | Recording a branch.switched event (rejected: noise in history, writes on read-only workspaces) |
| Uncommitted local work is saved to its own branch before switching, or the switch is refused | git switch refuses to switch when local changes would be lost unless asked to discard or merge them (S730) | Carrying unsaved edits to the target branch (rejected: that is exactly accidental cross-branch application) |
| Alternatives are separate, named states; choosing one changes what the project shows, not the others (S322) | Logic Pro project alternatives keep their own settings and content | One shared state with overlays |
| Origin branch recorded with each pending work item; one guard before the service | The revision token alone cannot distinguish two branches whose heads are the same version | Comparing base revision's branch field (rejected: a fork shares its ancestors' versions) |
| Selection carried by stable ID (MG-435 remap rule) | IDs are stable across versions; ticks are kept, missing IDs dropped and counted | Clearing selection on every switch |
| No migration: origin in JSON record member written only when set | Old candidate records keep their exact bytes and hashes | A new column (rejected: migration cost, no extra guarantee) |
