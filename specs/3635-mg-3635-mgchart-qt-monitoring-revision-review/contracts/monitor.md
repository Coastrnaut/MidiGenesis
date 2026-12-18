# Contract: experiment monitor (MG-3635)

- Start: `midigenesis_studio --monitor DIR` opens the monitor window on DIR, reads at once and every 5 s; with
  `--smoke-test` it quits after 200 ms.
- Folder layout read: `<DIR>/experiment-<run_id>/` (or any folder with `experiment.json`), any folder with `run.json`
  (`mg.experiment.run/1`), `<DIR>/revisions/*.json`, `<DIR>/pointers/<title>.json`, `<DIR>/pointers/<title>.journal`.
- Writes: `cancel` in a run workspace (review runner: `{"at": ns}`; controller: its own cancel request), and the pointer
  plus journal on rollback. Nothing else.
- Refusals: `monitor.root.unavailable`, `monitor.run.id`, `monitor.run.unknown`, `monitor.run.unreadable`,
  `monitor.cancel.not_running`, `monitor.diff.unavailable`, `monitor.rollback.title|no_pointer|stale|no_prior|unverified|journal`.
- Keyboard: Ctrl+F, Escape, Up/Down, Return, F5. Object names used by tests: `monitorCancel`, `monitorRollback`.
