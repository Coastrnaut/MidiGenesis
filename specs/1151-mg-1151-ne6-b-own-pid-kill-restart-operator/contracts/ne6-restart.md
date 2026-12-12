# Contract: NE6' kill, restart and operator scan (MG-1151)

## Platform seam (include/midigenesis/core/platform.h)

- `std::optional<std::string> processStartTime(long long pid)`: start time of a live process, nullopt when not alive or
  not readable.
- `StopOutcome stopRecordedProcess(long long pid, const std::string& startTime)`: stops the process (and, on Windows,
  nothing else) only when its live start time equals `startTime`. Outcomes `stopped`, `not_alive`, `pid_reused`,
  `failed`. Never looks a process up by name or command line.
- `BoundedOptions::onStarted` (`std::function<void(long long pid, const std::string& startTime)>`, empty by default):
  called once, before the child runs any of its own code. Empty: behaviour byte-identical to MG-1027.
- Linux start gate, after the callback: no start record = started; a whole record = the start failed with that error
  number; a read error, a short record or a gate that could not be opened = the start failed for an unknown reason
  (FR-009). On both failures the child is ended and reaped and the run is `StartFailed`.

## Driver behaviour (NE6' driver of MG-1150)

| Situation | Log line (operator log and cell log) | Effect |
|---|---|---|
| child started | `child_started pid=<p> start=<t> cell=<id>` | PID file line flushed first |
| driver stop | `stopped pid=<p>` / `not_alive pid=<p>` / `PID reused pid=<p>` | only recorded children |
| PID file missing/unreadable at restart | `ne6.halt.unknown_children` | stop nothing, no send, exit 7 |
| lock held by a live driver | `ne6.lock_held pid=<p>` | exit 7, no send |
| lock holder dead | `lock_holder_dead pid=<p> start=<t>` then `journal_replayed entries=<n>` | then resume |
| replay fails | `ne6.halt.journal_replay` | study-level halt, no send, exit 5 |
| held request at resume | `cell=<id> stopped: held request` | no send, hold kept |

Exit codes (MG-1023 table): 0 run ended normally, 7 refused to stop, start or resume, 5 study-level halt (journal
replay failed), 2 usage, 1 internal error only.

## `mg_evidence ne6-operator-scan`

`mg_evidence ne6-operator-scan --run <run dir> --console <captured console file> --fields <list file>`

- Scans every regular file under `<run dir>/operator/` and the console file.
- Hit: a whole field name from the list as a JSON object key, or followed by optional spaces and `=` or `:`.
- rc 0, stdout `ne6-operator-scan: 0 hits in <n> files`; rc 5, one line per hit `<file>:<line>: <field>`; rc 2 on a
  missing option; rc 7 when an input is missing or unreadable (message names it) (MG-1023 table).

## CTest `ne6.kill_restart_hold` cases (mock adapter, transport spy)

1. child killed `before_reserve`; 2. `after_reserve`; 3. `after_dispatch`; 4. `after_settle`; 5. driver killed
`holding_lock`: for each, open holds byte-equal before and after restart, same cell id and order position, spy 0 sends
total; every started child has its PID file line and cell-log line (pid and start time); case 3 ends with `stopped: held request`; case 5 shows `lock_holder_dead` before `journal_replayed` before any
check line.
6. decoy process with the child's program name started by the test: alive after the driver stop; every recorded child
gone. 7. reused PID (PID file line with a wrong start time): `PID reused`, process untouched. 8. PID file removed before
restart: `ne6.halt.unknown_children`, exit 7, 0 sends. 9. two restarts in a row: second changes no journal byte.
10. corrupt journal before restart: `ne6.halt.journal_replay`, exit 5, 0 sends. 11. kill during workspace creation: no
journal change, new empty workspace. 12. operator scan on the clean mock run (sealed records contain Q fields): rc 0, 0
hits. 13. planted Q line copied into the operator folder: rc 5 naming file and line. 14. `status.json` keys equal the
operator record field set. 15. q-fields.txt sha256 equals the pin. 16. restart while the
recorded lock holder (a live test process) is alive: `ne6.lock_held`, exit 7, lock file unchanged, 0 sends.

The test checks the quiet-window marker first (the machine-wide `.claude/worktrees/build-tokens/quiet-window` in
the main checkout, or the `MG_QUIET_WINDOW` test override) and skips (CTest skip code) when a quiet window is active; it uses only
temporary folders under the build tree. A skipped run is never evidence: it does not count as a pass for this feature
(constitution V), and the recording gate must show the test run and passed, not skipped.
