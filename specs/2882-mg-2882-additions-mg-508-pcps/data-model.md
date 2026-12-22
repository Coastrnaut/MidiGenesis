# Data Model: MG-2882

- **Selection proposal** (`ws::SavedCandidate`): `branch` (`partial-<target head sequence>`, suffix -2, -3 when taken),
  `revision` (author agent:<role>, kind agent_patch), `hash` (= preview hash), `origin` (the target branch).
- **Reason**: `partial proposal of <candidate revision> (<candidate hash>): <selection>; preview <preview hash>: <caller reason>`.
- **Lifecycle**: preview (nothing stored) -> proposal (draft branch, target unchanged) -> person's approval (one
  version on the target, kind approval, content = preview) or left unapproved. The candidate never changes.
