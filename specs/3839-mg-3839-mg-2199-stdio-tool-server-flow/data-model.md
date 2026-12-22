# Data model: W7-106 stdio tool server flow (MG-3839)

- **FlowResult**: `ok` (bool), `step` (one of start, initialize, tools/list, song.read, song.propose, exit, reopen),
  `reason` (text). The first failing step ends the run.
- **FlowRun inputs**: program path, arguments (`--workspace <dir> --grant-propose`), extra environment (stand-in
  mode and real program), workspace folder.
- **Replies kept**: the read reply's `revision_token` and the propose reply's `candidate_revision`, `candidate_hash`,
  `candidate_branch`, `base_revision`, used by the reopen step.
- **PlantedCase**: mode text and expected failing step: `relay-empty=song.read` → song.read; `relay-error=song.propose`
  → song.propose; `eof` → initialize (reply timeout); `relay-hang` → exit (exit timeout); `relay-noise` → exit
  (extra line). Control `relay` → ok.
