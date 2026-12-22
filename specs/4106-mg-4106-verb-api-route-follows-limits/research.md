# Research: MG-4106

- Decision: a key of the values the session is built from, not MainWindow::spendSafetyKey. Rationale: spendSafetyKey includes the
  song (the workspace service pointer) and request/token budgets that the verb route does not use; rebuilding on a song change would
  drop the per-song consent held in the session. Alternative: spendSafetyKey plus the model (rebuilds too often).
- Decision: a free function for the decision, used by both the hand-out and the early return. Rationale: one rule, testable without a
  key or a connection; the planted fault (today's early return) lives in it.
