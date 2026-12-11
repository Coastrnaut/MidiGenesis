# b92: Table 11 rows 47-50 and the Section 4.5 summary of items 26-50 (2026-12-10)

Doc-only research agent, research/paper. Closes b91 follow-up 2 (items 47-50 had no Table 11 row and no Section 4.5
summary sentence in any source proposal). Nothing was built, run, sent or committed. Outcome-blind: the new text holds
process facts only (what changed, why, the owner-approved item, the evidence class); no RC1 or later-study value, no
result field and no run status taken from a result file. Deviation items are cited by number only; deviations.md,
v2/deviation-log.md and the other frozen or registered files were read and not edited.

Sources: `docs/lab/paper/deviations.md` items 42-50 (read on research/paper; `origin/main` has no item above 50 and no
E31 or E52 item either); style of the existing Table 11 rows 42-46 (b7 M20, applied as b44 Q02 by b91) and of b7 M15
(b44 Q05); Slot D's existing E44 wording (manuscript Section 6.2).

Method: one perl pass over `docs/lab/paper/manuscript.md` in raw mode, every anchor counted exactly once before the
edit, new text converted to CRLF. After: 1652 lines (was 1638; +4 rows, +10 summary lines), 0 bare LF, `file` reports
CRLF. Only manuscript.md was edited.

## Edits (old -> new)

### E1. Section 4.5, summary heading (line 529)

- Old: `**Summary of items 26-41.**`
- New: `**Summary of items 26-50.**`

### E2. Section 4.5, end of the summary (old lines 542-543, new 542-553)

- Old:
```
has ended, while the MIDI lane still runs. Evidence and reproduction use only the frozen commit, its binaries and
the stored outputs.
```
- New:
```
has ended, while the MIDI lane still runs. Evidence and reproduction use only the frozen commit, its binaries and
the stored outputs. Item 42 runs the recorded-corpus entries as frozen, with no route to the regenerated corpus; their
recorded-corpus parts are reported with a coverage table. Items 43 (T2), 44 (T1b) and 45 (RR) register three later
exploratory studies on 2026-12-10, and item 48 a fourth, protocol O (the frozen build against an optimised build, with a
tools-off pilot arm): none is an RC1 entry, none is pooled with RC1, and the MIDI-lane studies (T2, T1b, O) are "not
evidence" by their own entries. Items 47 and 50 change only how two lines are sent, after the frozen build's dry-run gate
refused each whole line before any send: RR-1 runs as one line per seed, and T1b line 2 as consecutive segments of about
10 cells, with the same cells, settings, order, analysis and caps; item 50 also stops the lane-process check from
counting lane O's binary. Items 46 and 49 each re-run one entry's analysis step alone on its recorded results, with no
studio call and no spend: E32's on a corrected analysis build (Section 6.2, Slot E), and E44's unchanged on the frozen
tool with the same 900 s bound (Slot D); each is reported beside the frozen record, never in its place. Protocol O and
plan16k are described in Section 6.4.
```
- The 42-46 part keeps b7 M15's wording (items 42-45, 46 and the closing pointer), extended with 47-50; item 46's
  sentence is merged with 49's (same kind of analysis-only rerun).

### E3. Table 11, four rows inserted after row 46 and before the `new` placeholder row

- Old: (no rows 47-50)
- New:
```
| 47 | RR-1 (item 45) runs as two lines in order, RR-1a (seed 31) then RR-1b (seed 32), because the frozen build's dry-run gate refused the registered whole-bench line before any send (its worst case exceeded the research share's room); same cells, pairs, estimand, analysis and 150.00 USD cap; the protocol file is not edited; exploratory, not RC1, not pooled | Section 6.4 |
| 48 | Protocol O: the frozen-build MIDI batch M3 (F) against one copied optimised build 65bcd68d7 (O) on 40 pairs, with an O-min arm whose roles are offered no tools ("exploratory tools-off pilot on development briefs", never pooled with O against F), then production batches; fixed before the first send; own ledger, key 5 only, hard cap 300.00 USD, run beside the frozen lines under its own lock, never in the quiet window (contention disclosed as a limitation); not evidence, not RC1, not pooled | Section 6.4; SLOT K |
| 49 | E44: the analysis step alone, which reached the runner's 900 s bound in the run of record, re-run unchanged on a hash-checked copy of E44-r2's recorded calls with the frozen tool copied out, the identical command and the identical 900 s bound; no studio call, no spend; reported apart as exploratory, beside the frozen record and never in its place | E44; SLOT D |
| 50 | T1b line 2 (item 44) runs as consecutive segments of about 10 cells, each with its own dry run, credit gate and cap, because the whole-line dry run was refused before any send; same 30 cells, settings and order, pooled as one line, with the split reported as a process fact; a refused segment ends the line and its later segments are recorded as not run (budget); the study cap is unchanged. Also: the shared lane-process check now excludes lane O's binary path only. Not evidence, not RC1, not pooled | Section 6.4 |
```

Fact check against deviations.md: 47 (seed split, gate refusal before send, same cells/pairs/estimand/analysis/cap,
protocol file not edited, amends 45); 48 (M3 baseline, 65bcd68d7 one copied build, 40 pairs, O-min `--role-tools off`
label, production after the pairs, own ledger, key 5 only, 300.00 cap, own run lock, not in the quiet window,
contention as a limitation per rulings §63/§64); 49 (only the analyze step, 900 s bound reached, unchanged command
and bound, frozen mg_evidence copied out, hash-checked copy of E44-r2, no studio call or spend, beside the frozen
record); 50 (whole-line dry run refused before any send, ~10-cell segments each with own dry run/gate/C, same 30 cells,
settings and order, pooled as one line, split as process fact, refused segment -> later segments not run (budget),
study cap 120.00 unchanged, laneproc excludes only lane O's path). Row 49's "reported apart as exploratory" matches
Slot D's existing E44-r2-analysis sentence. The E44 run-of-record status is not restated in the row (Slot D carries it
under rulings §72).

## Q04 and Q05 (b44 queue)

- PRE-3 is still open: deviations.md (research/paper and origin/main) ends at item 50 and holds no E31 or E52 item
  (the only E31 item is 30).
- Q04 and Q05 stay **skipped**, as briefed. Their content apart from PRE-3 is now covered by E1 and E2: Q04's heading
  already reads 26-50 (the highest item at this pass), and b7 M15's 42-46 text is inside E2. What is left of them is
  only PRE-3: when the lead numbers the E31 and E52 items, (a) raise the heading to the new highest item, (b) append
  Q05's clause ` Items <n1>-<n3> disclose how E31 ran on the frozen build, and item <n4> how E52 is reported (Section
  6.2, Slot H).` after `plan16k are described in Section 6.4.`, and (c) apply Q03, whose anchor (`| new | **[RC1
  placeholder, empty:`) is unchanged and now follows row 50, so its rows land after 50 as numbered.
- Q03, Q09, Q38 and Q55 are unaffected by this pass.

## Not touched

Unrelated working-tree changes (`agents-1210b/b76/r19-28-preregistration-coverage.md`, `b76/r19-32-readiness-register.md`)
belong to another agent. Table 11 still has no rows 37-41 (no RC1 slot cites them; outside this brief).
