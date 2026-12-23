# Contract: role change report (mg.role_change_report/1)

API (namespace mg::orch):
- `Result<std::vector<RoleChange>> roleChangesFromJson(const Json&)` - [{role, author?, accept_state?, patch}].
- `Result<Json> roleChangeReport(const Composition& base, const std::vector<RoleChange>&)`.
- `std::vector<int> changedBars(const Composition& base, const NotePatch&)` (sorted, unique, 1-based) - refuses nothing;
  unknown ids are checked by `roleChangeReport`.

Rules: changed bars = start bar of each add, of each removed base note, and the old and new start bar of each modified
base note; changed tracks = add.track and the base track of removed/modified notes. Roles in order of first change;
role `changed_bars` = union of its changes. Text line: "<role> change <n>: bars <b, ...|none>, tracks <t, ...|none>,
author <author>, <accept state>".
