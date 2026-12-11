# b41: T2-run.log parser (process fields only; synthetic fixtures only)

MIDI lane exploratory study T2, not evidence. Written 2026-12-10, outcome-blind: no T2-run.log, result.json, wire
log or anything under MidiGenesis-out was opened. The line format was taken only from the driver source:
C:/GIT/MidiGenesis-tmp/t2run.sh.bak-068667a9 (sha256 068667a9…e059, pinned in protocol A8, cited by deviation item 43),
compared with .bak-d4c04da9 (rulings §30) and the current t2run.sh (611ed183, §32), plus the `keyswitch` log lines of
ks.sh (3893f7aa). The drivers are not committed in git (`git log --all -- '*t2run.sh'` is empty); the copies were
found by sha256 in MidiGenesis-tmp. The three driver versions write the same log lines except that 611ed183 adds
`row N skipped (before first row F)`.

## Files

- `t2_runlog.py`: `parse(path, start_keys=None)` and `parse_lines(lines, start_keys=None)`; CLI prints JSON.
- `test_t2_runlog.py`: 32 checks on the fixtures (`python -I -B test_t2_runlog.py`, 32/32 PASS on 2026-12-10).
- `fixtures/keyswitch.log`: key-2 refusal at row 3 with the ks.sh disclosure line, row 4 on key-3, then a second run
  with FROW 3 (rows 1-2 skipped, rows 3-4 attempt 2), a lead hand line and a stale env field on a start line.
- `fixtures/stops.log`: dry run refused (with the raw unstamped tail), tail alarm, credit gate fail, rc 7 stop, all keys
  refused, time stop. `fixtures/crlf-falsestop.log`: CRLF line ends, 0-song false stop, lead note.
- Every `send end` line carries decoy result values (`charged 9.876543 … DECOY`); the tests check they never come back.

sha256: t2_runlog.py aaad2d99b9e2e4c0404cb97dbe837124bd3cb22e2a91a6316ba14e24ca301442;
test_t2_runlog.py e87a6fabfcdeba83b5b44e948e2b567b5913da12149b1602253f1891290310cd;
fixtures/keyswitch.log f93e885d…0cd3; fixtures/stops.log ede29003…889e; fixtures/crlf-falsestop.log 2562a952…78b2.

## Output

`sessions`: one per `T2 blocks F..L start` line (session, start, first/last block, end, songs, stops, stop,
key_at_start). `rows`: one per (session, row) named in a row line, with row, session, block, status (sent, skipped,
not_started, dry_run_refused, gate_failed, logged), attempt, key, key_source, start, end (send start/end stamps), rc,
minutes, preceding_midi_batch, cell (brief, seed, role_max_tokens, role_tool_turns from the row line) and stop_reason
(key refusal, rc 3, tail alarm, credit gate, time stop, dry run, a following `STOP:`). Also
`ignored_line_numbers` and `stale_env_fields_dropped`.

Never read: S, W, C and the gate numbers; everything after `minutes=` on `send end` (charged, calls, failed,
tool_calls, committed, plan, uncertain, dwr: result values); the raw dry-run tail (unstamped lines); lead hand lines
(line numbers only); `reserve share reached 100.00 (S=…)` keeps only the reason.

## Rules and limits (read before using the columns)

- **Key.** The driver never logs the active key. The only key in the log is the refused key in ks.sh's
  `DISCLOSURE (register): T2 row N stopped on … HTTP 400 on K;` line: row N gets K and later rows in that run get the
  next label (2->3->4->5, ks.sh order). A run's starting key must be given (`start_keys={session: label}`, from the
  lead's facts: e.g. key-2 for the first T2 runs, key-3 for the `-a2` restart, rulings §31-32). It is not carried into
  the next run, because a switch made outside the driver (as for the restart after §31, where ks.sh's match had not
fired) writes no driver line. Without it the key is `None`.
- **Attempt.** Counted from `send start` lines of the same row across runs (1, 2, …). The folder suffix (SUF, e.g.
  `-a2`) is a driver argument that is not logged and applies to every row of that run, so a row first sent in the
  `-a2` run is attempt 1 here but lives in a `-a2` folder. Join to b27 by run (session) and SUF, not by this number.
- **Preceding MIDI batch.** The `preceding MIDI batch` field of the block start line, which is the driver's PREV
  argument: fixed at launch (t2-after-plan16k picks the newest of M5a/M5b run logs once) and repeated for every block
  of that run. It is exact for the run's first block only.
- **Stale env fields.** Per the lead's note (and b20 item 3, b32), `concurrent paid line` and `agents active` fields are
  stale start-time values. No t2run.sh version writes them; if any stamped line carries one, the field and the rest of
  that line are cut before matching, and only the count is reported.
- Time stamps are kept as written (`date` local time with a literal "EST").
- A `STOP:` line is attached to the row only when it follows that row's `send end`; it is always the run's `stop`.

## How t2_analysis.py would call it (not wired in)

```
import t2_runlog
log = t2_runlog.parse("<MidiGenesis-out T2-run.log>", start_keys={1: "key-2", ...})  # one entry per run start, from the lead
sent = [x for x in log["rows"] if x["status"] == "sent"]
# T2-T5 per block: preceding MIDI batch = sent rows' preceding_midi_batch of the run that produced the used attempt;
# key used = that row's key; rows start/end = its start/end.
```

Map b27's `used` folder (`<folder>` or `<folder>-a<n>`) to a run by the run's SUF (from the lead's launch facts),
then take that run's row. Run only after T2's last song has ended (no interim look), and run
`python -I -B test_t2_runlog.py` first on the same machine.
