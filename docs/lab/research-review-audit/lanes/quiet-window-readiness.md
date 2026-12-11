# Quiet-window readiness check (RP-206, CR-23)

Research doc-only record, 2026-12-10 ~18:45 EST (times EST, plain `date`). Spec: `specs/rp-206-quiet-window-readiness/`.
Outcome-blind: built from the text of the lead's driver scripts in `C:/GIT/MidiGenesis-tmp/` (hashed and grepped
only); no run folder, index, cells file, run log or rulings-2026-12-10.md was opened; no holdout path was touched; no
marker was created or removed; no driver, build, binary, token, ctest or send.

Sources: CR-23 (steer.md at 93335f23b: "marker logged 'paused' by every driver", before the quiet window, blocks
"quiet window start"); steer.md 844e3741f §2 ("Every driver must check the PAUSE marker at its boundaries ... and every
lane must log 'paused' before the window starts"); CLAUDE.md (quiet window E06/E29/E41/E46/E49 with nothing else on the
machine; gates and builds pause in quiet windows); lead's `cr23-pause-README.md` (pause-lib.sh 1d6ea8c5,
pause-test.sh be4db5c2: "30 passed, 0 failed"); b148 A2-3.

## 1. Driver list: candidate, lead to confirm

The lead's lane-to-wrapper list does not exist yet (asked in b148 A2-3; handoff H1). Research's candidate list, by lane
(lanes from steer.md 844e3741f §2 and b134):

| Lane | Candidate drivers and wrappers |
|---|---|
| Frozen ring: T1b lines | t1bseg.sh, t1bseg.pause.sh, t1bext-seg.sh, t1b-l3-l6.sh, addon-block.sh (draft) |
| Frozen ring: RR, P3 | rr.sh, rr.pause.sh, rr-after-t1b.sh, rr-after-t1b.pause.sh, rrx.sh (draft) |
| O (key 5) | o-run.sh, o-run.pause.sh (O ENDED 15:51:05 as quoted by the P5 protocol) |
| P1 (key 4) | p1-run.sh, p1-run.pause.sh, p1b-run.sh, p1b2-run.sh |
| P5, P2 (key 5) | p5-run.sh, p5-then-p2.sh, p2-chain-wait.sh, p2-run.sh |
| RC1 supplement chains | chain.sh, chain2.sh, chain3.sh |
| RP-031 stage 2 | rp031-s2.sh, rp031-s2b.sh |
| Offline entries | offline-run.sh, offline-run2.sh, offline-run3.sh |
| Helpers | lane-watchdog.sh, idle-watch.sh, out-autocommit.sh |

**Status: candidate; not confirmed** (T006 blocked on the lead's list).

## 2. Static table (driver text only; a changed sha256 voids its row)

| Driver | mtime | sha256 (16) | Marker(s) checked | Pause log wording | Verdict |
|---|---|---|---|---|---|
| o-run.sh | 12-10 12:03 | 480fd08ed95fd1a6 | none | none ("O paused: key-5 refused" is a key event, not a marker) | **no check** |
| o-run.pause.sh | 12-10 17:41 | af62a76c731ccd11 | `$O/PAUSE` (midi/O) via pause_gate | family A | checks |
| p1-run.sh | 12-10 14:40 | 3c5af55f0f067d2d | global `C:/GIT/MidiGenesis-out/PAUSE` | family B | checks (global only) |
| p1-run.pause.sh | 12-10 17:41 | a422d60bec9e8da8 | global + `midi-production/P1/PAUSE` | B and A | checks |
| p1b-run.sh | 12-10 17:43 | 6bb5a8f6e04ae88f | global | B | checks (global only) |
| p1b2-run.sh | 12-10 18:03 | cd9a6a2726672a3c | global | B | checks (global only) |
| p5-run.sh | 12-10 18:21 | dd9ba63ca577b49f | `midi-production/P5/PAUSE` + global | B | checks |
| p2-run.sh | 12-10 18:25 | c63e14ec5c3532ab | `midi/O-ext/PAUSE` + global | B | checks |
| p5-then-p2.sh, p2-chain-wait.sh | 18:11, 18:22 | 3635c291671941e5, 79edf304712e8986 | none (wrappers; they start the gated p5/p2 drivers) | none | wrapper (gated via the drivers) |
| t1bseg.sh | 12-10 12:51 | 0266fca50e89a509 | none (only the tail-alarm mark T1b-PAUSED) | none | **no check** |
| t1bseg.pause.sh | 12-10 17:42 | 5ca7009b7ef90411 | `midi/T1b/PAUSE` via pause_gate | A | checks |
| t1bext-seg.sh | 12-10 18:24 | 4f464b6692f12fa4 | `midi/T1b/PAUSE` via pause_gate | A | checks |
| t1b-l3-l6.sh | 12-10 17:41 | 8b17ad4f0a8b336f | none (chain; stops on ENDED/STOPPED/PAUSED marks) | none | wrapper (lead to state which driver it calls) |
| addon-block.sh (draft) | 12-10 18:15 | 4bf3bc89c435d3b9 | tail-alarm marks only | none | wrapper (gated via t1bext-seg/rrx) |
| rr.sh | 12-10 11:58 | 508048a97dcb42b1 | none (tail-alarm RR-PAUSED only) | none | **no check** |
| rr.pause.sh | 12-10 17:42 | ea0e4ed61e53121d | `rc1-supp/RR/PAUSE` via pause_gate | A | checks |
| rr-after-t1b.sh | 12-10 11:59 | 50052f16ff33588b | none; calls rr.sh | none | **no check** |
| rr-after-t1b.pause.sh | 12-10 17:41 | de1fca4d4e64640a | via rr.pause.sh | A | wrapper (gated) |
| rrx.sh (draft) | 12-10 18:24 | efda8d44901935d1 | `$RR/PAUSE` via pause_gate | A | checks |
| chain.sh | 12-09 22:56 | 9c521034c7d67334 | `C:/GIT/MidiGenesis-tmp/chain-PAUSE` (before each block) | **none: waits silently** | checks, no log line |
| chain2.sh, chain3.sh | 12-10 00:04, 00:05 | 2c8dc0520ad87213, a58f94217c2b909d | none | none | **no check** (lead to state if ended) |
| rp031-s2.sh, rp031-s2b.sh | 12-09 18:17, 18:50 | cd2c32c4daf09447, 591180f5994541e8 | `C:/GIT/MidiGenesis-tmp/rp031-pause` | family C | checks |
| offline-run.sh, -2, -3 | 12-09 21:44, 21:48, 12-10 09:00 | 14714dc1f12a59e0, 8afefb77f6c1377d, b5d44dce58382fc6 | none | none | **no check** (b148 A2-3) |
| lane-watchdog.sh | 12-10 11:05 | 83025a118e5fac10 | reads `C:/GIT/MidiGenesis-tmp/lane-pause` as "planned pause" | alert line if idle 10 min with no planned pause | helper: set lane-pause in the window or it alerts |
| idle-watch.sh | 12-10 18:02 | 6b1a91e8cb4d05f5 | none | none | helper (lead to state) |
| out-autocommit.sh | 12-10 15:14 | e06f3a7d43bed93e | none | none | helper: runs during the window unless stopped (lead to state) |

**Check position (FR-002)**, from the driver text and the CR-23 README: o-run.pause.sh at the top of the row loop,
before yield, time stop, dry run and send; p1-run.sh, p1b, p1b2 before each song (global PAUSE wait), p1-run.pause.sh
also before the time stop, dry run and send and before a 429 redo; p5-run.sh and p2-run.sh at every row boundary
(lines 109-110 and 172-173), before the cutoff, writer check, S read, dry run and send; t1bseg.pause.sh and
t1bext-seg.sh before each segment's time stop, dry run and send (not in dry mode); rr.pause.sh and rrx.sh before each
line's time stop, and before each RR-3/RR-5 brief; rp031-s2/s2b before each step; chain.sh before each block (r3..r6).
Every gate sits between sends, never inside one; key-switch continuations are not gated (README).

Counts: 13 drivers check a marker; 9 have no check (o-run.sh, t1bseg.sh, rr.sh, rr-after-t1b.sh, chain2.sh, chain3.sh,
offline-run.sh, offline-run2.sh, offline-run3.sh), each with a `.pause.sh` successor where one exists; 1 checks
without logging (chain.sh); 3 helpers to state. Before the window the lead must confirm that the no-check drivers
are ended or replaced by their gated copies (handoff H2).

## 3. Marker set and accepted pause wording

**Marker set the lead must create for the window** (every distinct path the drivers check):

1. `C:/GIT/MidiGenesis-out/PAUSE` (global: p1, p1b, p1b2, p5, p2)
2. `C:/GIT/MidiGenesis-out/midi/O/PAUSE` (o-run.pause)
3. `C:/GIT/MidiGenesis-out/midi-production/P1/PAUSE` (p1-run.pause)
4. `C:/GIT/MidiGenesis-out/midi-production/P5/PAUSE` (p5-run)
5. `C:/GIT/MidiGenesis-out/midi/O-ext/PAUSE` (p2-run)
6. `C:/GIT/MidiGenesis-out/midi/T1b/PAUSE` (t1bseg.pause, t1bext-seg)
7. `C:/GIT/MidiGenesis-out/rc1-supp/RR/PAUSE` (rr.pause; rrx uses `$RR/PAUSE`, lead to state its folder)
8. `C:/GIT/MidiGenesis-tmp/rp031-pause` (rp031-s2, -s2b)
9. `C:/GIT/MidiGenesis-tmp/chain-PAUSE` (chain.sh)
10. `C:/GIT/MidiGenesis-tmp/lane-pause` (lane-watchdog's planned-pause flag)

The P5 protocol §4 names only marker 1, but p5-run.sh also checks marker 4 (see RP-204 handoff H4).

**Accepted "paused" wording** (a line that matches none of these does not count):

| Family | Wording | Drivers |
|---|---|---|
| A (pause-lib `pause_gate`) | `PAUSED before row <N> (marker) <path>` | o-run.pause, p1-run.pause, t1bseg.pause, t1bext-seg, rr.pause, rrx |
| B (`waitfor absent`) | `paused: PAUSE marker <path> before row <N>` (p5, p2), `paused: <text>` (p1, p1b, p1b2) | p1*, p5-run, p2-run |
| C (`waitpause`) | `PAUSE before <step> (quiet window)` | rp031-s2, rp031-s2b |

chain.sh writes no line while it waits; it needs a log line or the lead's statement that it has ended (handoff H3).

## 4. Window table (filled at window time from the lead's reports)

| Lane | Driver | "paused" line or ENDED reference (lead-quoted) | Time (EST) | Verdict |
|---|---|---|---|---|
| Frozen ring | {driver} | {..} | {..} | open |
| O | o-run(.pause).sh | ENDED 15:51:05 (as quoted by the P5 protocol); lead to confirm no process | {..} | open |
| P1 | {p1 driver in use} | {..} | {..} | open |
| P5 | p5-run.sh | {..} | {..} | open |
| P2 | p2-run.sh | {..} | {..} | open |
| RC1 supplement chains | chain*.sh | {..} | {..} | open |
| RP-031 stage 2 | rp031-s2*.sh | {..} | {..} | open |
| Offline entries | offline-run*.sh | {..} | {..} | open |
| Helpers | lane-watchdog, idle-watch, out-autocommit | {stopped / harmless, lead} | {..} | open |
| Window runner | runner of E06/E29/E41/E46/E49 | the one process allowed; not gated | - | - |

## 5. Window record

| Field | Value |
|---|---|
| Markers created (lead) | {list of section 3 markers, time} |
| Latest "paused"/ENDED line | {..} |
| Window start (must be after the latest line) | {..} |
| Window end | {..} |
| Resume (markers removed by the lead) | {..} |
| Builds, gates, token holds in the window (lead's process log) | {..} (acceptance 0) |
| **Overall** | **not ready** (driver list not confirmed; 9 no-check drivers and 3 helpers to state; chain.sh silent; 0 of 9 lanes paused) |
