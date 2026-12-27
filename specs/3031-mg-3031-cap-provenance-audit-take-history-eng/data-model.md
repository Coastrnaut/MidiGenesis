# Data Model: MG-3031

- **TakeEntry**: `attempt` (int >= 1), `kind` (string from post.json, "" when not posted), `take` (optional: `path`
  "attempt-N/song.mid", `sha256` 64 hex), `reason` (optional code), `details` (codes; for not_built the post reasons,
  for held built takes the held reasons), `state` (post.json state or "").
  Invariant: exactly one of `take` / `reason` is set.
- **TakeHistory**: `schema` "mg.factory.takes/1", `song` (folder name), `clean` (bool), `scope` "attempt folders only;
  the event log is checked by factory state", `attempts` [TakeEntry].
- Reason codes: `factory.take.not_posted`, `factory.take.not_built`, `factory.take.missing`, `factory.take.differs`,
  `factory.take.unreadable`. Not clean: missing, differs, unreadable.
