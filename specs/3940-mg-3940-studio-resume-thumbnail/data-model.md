# Data model: MG-3940

- **ResumeItem**: `key` (task plan key, shown name), `role`, `state` (TaskState: Queued, Ready, WaitingApproval,
  Interrupted, Uncertain), `runsStarted` (int >= 0). Built from SessionTaskView; never written.
- **ResumeMark**: NotStarted | WaitingApproval | Interrupted | Uncertain; `shape`, `shortText`, `meaning`. Fixed table.
- **SizeClass**: Compact | Regular | Wide; `thumbnail` size; `available` (optional QSize it was read from).
- **Legend**: the distinct marks of the items, in ResumeMark order.

No state transitions are added: Resume uses SessionControls::resume; Not now writes nothing.
