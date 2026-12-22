# Research: MG-3847

- **Decision**: reuse `BatchSender::cancel` (MG-3801), which asks the route to cancel and closes the batch with finished results kept. **Rationale**: it already books answered requests and worst-cases the rest and never submits. **Alternatives**: a new cancel path in the window (duplicates booking rules).
- **Decision**: outcome per request as an optional record field written only on cancelled records. **Rationale**: keeps finished records byte-identical and old records readable. **Alternatives**: a new schema `mg.ai.batch/3` (breaks readers and fixtures for no gain); keeping outcomes only in the window note (the ledger asks for the record).
- **Decision**: shortcut Alt+W with `Qt::WidgetWithChildrenShortcut` on the provider window, the pattern of the agent filters and approval inbox panels. **Rationale**: B is no menu access key (F, E, G, T, N, V, H). **Alternatives**: Esc (taken by dialogs and the roll), Ctrl+period (the transport Stop is the period key).
- **Decision**: Stop disabled while the window is busy. **Rationale**: an in-flight submission ends as sent, refused or uncertain under MG-3801's rules; cancelling it would turn a definite answer into an uncertain one.

## Implementation note: the key moved from Alt+B to Alt+W

The regenerated UX inventory listed Alt+B twice: the Generators dock already uses it for "Keep as B". Both shortcuts are
scoped to their own dock, but the inventory reports them as a duplicate, and FR "no Alt clash" asks for none. Alt+W is
used by no control in the studio and is no main menu access key (F, E, G, T, N, V, H), so the Stop button uses Alt+W.
