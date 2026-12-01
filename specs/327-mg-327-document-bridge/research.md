# Research: MG-327 Document bridge

Sources: S520 (optimistic offline lock), S521 (QUndoStack), S523 (HTTP If-Match). Note:
docs/round3/research/mg-327-document-bridge.md.

- Decision: every studio gesture is prepared against the observed head token and committed with compare-and-commit;
  a moved head is refused (`ws.service.stale`), never merged. Rationale: S520 - validate before commit that no other
  session changed the data, in the same system transaction; S523 section 13.1.1 - a precondition on the current
  representation prevents lost updates and the method must not be performed when it fails. Alternative: last writer
  wins (rejected: the stale overwrite the ADR removes); pessimistic per-edit locking (rejected: the project lock
  already admits one writer process; inside it optimistic checks suffice).
- Decision: approvals carry the token their proposal was prepared against and the bridge never substitutes the
  current head token. Rationale: S523 strong comparison - the request is blocked if the representation changed at all.
  Alternative: re-validate the proposal against the new head automatically (rejected here; disjoint rebase is a later
  orchestration feature and must be explicit).
- Decision: undo/redo append versions whose content equals the target and keep in-session lists; a new edit clears
  redo. Rationale: S521 - pushing a command after undo deletes the undone commands; history in the workspace is
  append-only so the list holds revision ids instead of deleting anything. Alternative: move the branch head back
  (rejected: rewrites history).
- Decision: attached mode behind a studio option; legacy mode default. Rationale: autocreator.md section 7 (old studio
  available until parity). Alternative: switch everything at once (rejected: legacy import is MG-333).
- Decision: synchronous commits on the GUI thread in this feature. Rationale: MG-323 thread affinity (connection owned
  by its thread) and one small transaction per completed gesture. Alternative: WriterQueue with futures (kept as the
  follow-up; the bridge API does not change).
