# Contract: MG-1218 resume

- `--checkpoint FILE` with `--backend cli`: loops checkpointed (data-model.md); single-turn requests as before.
- Resume: answered loop (same hash) served, no process; dispatched-only loop `real.uncertain` + wire
  `uncertain_not_resent`; differing hash `real.replay_diverged`.
- `--attempt N` 1..99 (default 1), both backends; outside the range exit 2.
- Checkpoint backend differs from `--backend`: exit 2 `real.checkpoint_backend`, nothing started.
