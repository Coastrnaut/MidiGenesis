# P5 and MG-1101 probe: research check against CR-24 (RP-204)

Research doc-only check, 2026-12-10 ~18:35 EST (times EST, plain `date`). Spec: `specs/rp-204-p5-mg-1101-probe/`.
Outcome-blind: no P5, O or P2 run folder, index, cells file or run-log result field was opened, the rulings file of
2026-12-10 was not read (rulings are cited only by commit subject or by the lead's protocol text), and no holdout path
was touched. No build, binary, token, ctest or send. The lead's files were hashed and only their summary lines quoted.
This record gives verdicts per condition; the GO ruling itself is the research lead's.

Sources: CR-24 (steer.md at 93335f23b, closure register: "protocol sha with the probe's funding stated; GO; receipts",
predecessor "O ends"); steer.md 844e3741f §2 and §10 ("P5 + MG-1101 probe protocol (its funding stated)"); commit
4ad6ce480 subject ("rulings 112: P5 package verified against main (order, briefs, protocol, item 56); start floor
accepted; GO on driver sha + passing no-send test").

## 1. Protocol of record (lead-owned; cited, not copied)

| Item | Value |
|---|---|
| Path | `docs/lab/engineering/runs/p5-protocol.md` (main) |
| Commit | beedadd2d, 2026-12-10 18:01 EST ("P5 key-5 cost pilot: protocol, order file and deviation item 56") |
| Blob sha256 | 6b5b274e0d5ef5f8d7205e2c0b69a319b78be7a8d73616f0cafc4da2b129bf8f (equal to the lead's `C:/GIT/MidiGenesis-tmp/p5-protocol.md`) |
| Order file | `docs/lab/engineering/runs/p5-order.txt`, sha256 f2b3e1f1ab5cafef805bb0cb046411e56db6402441cdfac9f9b1aeeea02c140c (main = tmp = the sha the protocol states) |
| Deviation item | 56 (named by the protocol and the commit) |

## 2. Funding line for the MG-1101 probe

Protocol §2 states: the probe is "not run (no entry point in any built binary)"; MG-1101 sits on round8/integ-next
(f9d2b7633, merged by 9abd17afc) with ledger state pending, and no built binary (65bcd68d7, 0a05f7f21, main, frozen
3190b5597) contains it. "Its 0.01 USD stays inside the 5.00 and is held unspent (the 4.99 send ceiling below)."
Protocol §4 sets the send ceiling at S0 + 4.99.

The 5.00 itself is P5's sub-cap on O's ledger: O's cap rose 300 to 305 (owner, lead session "Yes, 300 -> 305
(Recommended)", steer.md at 93335f23b, 13.R10 §1.3), on key 5 (owner "Optimised build, key 5 (Rec.)", 13:30).

**Verdict: met.** The source of the probe's money (0.01 inside P5's 5.00, inside O's 305, key 5) and its disposal
(held unspent while the probe has no entry point) are stated. A later probe run needs a protocol amendment; it is not
covered by this check.

## 3. Driver and no-send test (lead files in `C:/GIT/MidiGenesis-tmp/`)

| File | mtime (EST) | sha256 |
|---|---|---|
| p5-run.sh (driver) | 18:21:47 | dd9ba63ca577b49ff94b96fcf9eb099b68d09b6770b8abcaf8289be84af5b6b1 |
| p5-run-test.sh (no-send test) | 18:24:20 | b256c4d649db32dd9e63d758f47fcdbf8338d28f46c16cb61424ab358c644560 |
| p5-then-p2.sh (chain) | 18:11:44 | 3635c291671941e5c36b02069285dfc97b99183aaffe687f970874e1d65a6964 |
| pause-lib.sh | 17:41:48 | 1d6ea8c5b6827bf3e5b682f50c1d726e94b0c61da471d10dade0fc8caff04407 |

| Test log | mtime (EST) | sha256 | Summary lines only |
|---|---|---|---|
| k5-p5-test-lead.log | 18:19:02 | bf58dfbfb880375eeaab8ebdb81a48c0bca94f28cd4d4b7b076e3846a3d50b83 | "TOTAL: 37 passed, 0 failed" (older than the driver and test above) |
| k5-p5-test-lead2.log | 18:24:10 | 0bba990bdf501390b5687e79d1a91e551139854eba637555090bcb15de6d61ef | "TOTAL: 36 passed, 1 failed" |
| k5-p5-test.out | 18:25:41 | 21f588d497dca63c4c44f32756df2357a2d80a72ff5e819273fc0a68d1bf908b | 10 FAIL lines, no TOTAL line |
| k5-p5-test-lead3.log | 18:26:47 | 9979e6d927f5d850c02346cf401cc6dc4599e9e027b953a5ff8162540acd7d25 | 7 FAIL lines, no TOTAL line (newest) |

**Verdict: open.** The only all-pass log (18:19) predates the current driver (18:21:47) and test (18:24:20); the newest
log has FAIL lines and no TOTAL. The lead was still changing the driver when this check was written. GO needs a log the
lead names for GO, produced after the driver sha it names, with "0 failed" and no FAIL line (handoff H1).

## 4. Lane rules in the protocol text (FR-010)

| Rule | Protocol section | Present |
|---|---|---|
| Key 5 only; a spend refusal stops the lane, no key switch; refused zero-call cell reruns only as the same cell on a later approved key | §4 Stops | yes |
| A 429 is operational, never a spend refusal or key switch; wait 60 s, redo the same cell from its dry run, at most 3 times | §4 Stops | yes |
| Uncertain or dispatched-without-result: stop, never resend | §4 Stops | yes |
| Sequential writes: first send needs O's ENDED mark; no other mg_qt_tests process from the binary path; P2 only after P5's ENDED mark | §1 | yes |
| One row at a time; PAUSE marker checked at every row boundary and "paused" logged | §4 Windows | yes (protocol names the global `C:/GIT/MidiGenesis-out/PAUSE`; the driver also checks the lane marker `midi-production/P5/PAUSE`, p5-run.sh lines 109-110) |
| Never in the quiet window; no row after Sat 12-12 22:30 EST | §4 Windows | yes |
| `fullsong --dry-run` and `--mock` never used as probes | §4 Send | yes |
| Binary sha256 checked at start and before every row; never run from a gate, slot or the frozen bin-root | §1 | yes |

## 5. Label and grep receipt

Protocol label (top of file): "P5 cost pilot, exploratory, not evidence". It "records cost and process outcomes only.
It is never pooled, never counted in any study's n and never compared between arms"; §5: "Recorded: cost and process
fields only (§80.5). No musical metric is computed, read or compared." **Verdict: met.**

**Pre-receipt** (2026-12-10 ~18:33 EST, research/paper working tree; manuscript.md and technical-report.md last changed
in ca2cbeb8c):

```
grep -n -w "P5" docs/lab/paper/manuscript.md docs/lab/paper/technical-report.md \
  docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.*.md
```

| File | Hits | Class | P5 values |
|---|---|---|---|
| manuscript.md | 7 (lines 105, 1091, 1097, 1398, 1499, 1536, 1579) | lane description, labels, the 5 USD cap, "had not started", key rule | 0 |
| technical-report.md | 1 (line 1542) | pointer to manuscript §6.4 | 0 |
| b105 part-1-design-v6.1..v6.6.md | 1 each (6) | "b98 P5 §2" = part 5 of review b98, not the lane | 0 |

**P5 values cited: 0** (the 5 USD cap is not a P5 value, spec FR-006). **Final receipt: open** until the lead reports
P5's ENDED mark; repeat the same command then.

## 6. GO conditions

| Id | Condition | Source | Verdict | Unblocks on |
|---|---|---|---|---|
| G1 | Protocol committed on main with sha | §1 | met | - |
| G2 | Protocol commit precedes the first P5 send | lead's first-send report | open (first send not yet reported to research) | the lead reports the first send time; research does not open the run log |
| G3 | Funding line names the probe's source | §2 | met | - |
| G4 | Driver sha named and a passing no-send test log on that sha | §3 | open | handoff H1 |
| G5 | Label: cost and process only, not evidence | §5 | met | - |
| G6 | 0 P5 values in RC1 or study text | §5 | met (pre-receipt); final open | P5 ENDED |
| G7 | Predecessor: O ended | protocol §1 quotes O-run.log line 1024 "O rows 1..80 END" 15:51:05 | met as quoted by the lead (log not opened by research) | - |
| G8 | Predecessor: MG-1101 | §2 | met as a process fact: probe "not run", 0.01 held | a probe needs an amendment |
| G9 | Start floor | protocol §4 marks it open for research; commit 4ad6ce480 subject "start floor accepted" | met per that ruling | - |

**Overall: open: G2, G4 (and G6 final).** Lead asks are in `specs/rp-204-p5-mg-1101-probe/handoff.md`.
