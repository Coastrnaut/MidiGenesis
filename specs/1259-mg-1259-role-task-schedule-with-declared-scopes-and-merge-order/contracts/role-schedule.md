# Contract: role-task schedule (MG-1259)

- `Status validateRoleSchedule(const RoleSchedule&)`: pure; errors as in data-model.md.
- `Result<BatchReport> runScheduledBatch(service, ids, plan, base, schedule, jobs, budget, options)`: validates and
  matches before any job work; then MG-373 `runParallelBatch` with jobs in merge order and declared scopes. All
  MG-373 errors still apply.
- `std::vector<std::string> roleScheduleCard(const RoleSchedule&)`: merge-order lines
  `<pos>. <role>: <tracks joined by ", " | all tracks>, bars <a>-<b>`.
- `Json roleScheduleCardJson(const RoleSchedule&)`: `[{"position","key","role","tracks","first_bar","last_bar"}]`.
