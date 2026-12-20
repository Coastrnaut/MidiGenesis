# Data Model: Plan instrument name follows a program change (MG-1981)

- **TrackStmt** (plan track, existing): `instrument` (optional catalogue name), `role` (optional), `program` (0..127).
  After an `adjust_track` program change: `program` = new program; `instrument` = catalogue name with that program and
  the compiled role, or absent; `role` written when `instrument` is removed and `role` was absent.
- **Score track** (existing): `program` and sound chosen as before (MG-3552).
