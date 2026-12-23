# Contract: role commitment record (mg.role_commitments/1)

Record (input and written form):
```json
{"schema":"mg.role_commitments/1","base_tracks":["drums"],
 "roles":[{"role":"harmony","writes":["chords"],"merge_position":1},
          {"role":"bass","writes":["bass"],"merge_position":2,"depends_on":["chords","drums"]}]}
```

API (namespace mg::orch):
- `Result<RoleCommitmentRecord> parseRoleCommitments(const Json&)` - refusals in data-model.md.
- `Json roleCommitmentsToJson(const RoleCommitmentRecord&)` - omits `depends_on` when not declared.
- `Json checkRoleCommitments(const RoleCommitmentRecord&)` - report {schema, kind:"check", ok, roles, findings}.

Rules: met = the last writer with a smaller merge position (source role), else a base track (source base_song); unmet
reasons in priority order: `self_dependency` (the role writes the track), `later_writer` (only same or later writers),
`missing_track` (no writer, not in base). Reports only; never runs or refuses a batch.
