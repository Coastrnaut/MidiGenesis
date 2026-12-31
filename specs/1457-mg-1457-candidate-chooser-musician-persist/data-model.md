# Data Model: MG-1457
- **KeptDraft**: `stage` (plan | foundation | rhythm | orchestration), `branch`, `revision`, `unfinished` (only the last one can be: the failed stage's own draft).
- **StageFailure**: `stage` (foundation | rhythm | orchestration), `code`, `message`, `kept` (stage order, plan first).
- **FullSongOptions.salvageOnStageFailure**: bool, default false.
- JSON: `"stage_failure": {"stage":"orchestration","code":"ws.service.read_only","message":"...","kept":[{"stage":"plan","branch":"song/plan","revision":"...","unfinished":false},...]}` only when set.
