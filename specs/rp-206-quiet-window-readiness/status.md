# Status: RP-206 quiet-window readiness check (CR-23)

Date: 2026-12-10 ~18:45 EST. Base: research/paper 28f76ee28 working tree. Uncommitted (the research lead commits).

## Files written

- `docs/lab/research-review-audit/lanes/quiet-window-readiness.md` (deliverable)
- `specs/rp-206-quiet-window-readiness/` spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md,
  handoff.md, status.md, checklists/requirements.md, checklists/review.md

## Tasks

- Done (9/13): T001-T005, T007, T011-T013 (T013 from converge: check positions).
- Blocked (4): T006 (the lead's lane-to-wrapper list), T008-T010 (paused lines, start time, end/resume and
  builds/gates/tokens count, all at window time from the lead).

## Findings

Static check over 31 candidate scripts: 13 check a marker; 9 have no check (o-run.sh, t1bseg.sh, rr.sh,
rr-after-t1b.sh, chain2.sh, chain3.sh, offline-run.sh, -2, -3); chain.sh checks `chain-PAUSE` but logs nothing; 10
distinct marker paths; 3 pause-wording families; 3 helpers to state. Overall: not ready. Lead asks H1-H7 in handoff.md.

## Checklists

`grep -c "\- \[ \]"`: requirements.md 0, review.md 0.

## Analyze

0 critical, 0 high; 3 low (FR-011 ordering, constraints via the rules header).

## Lead list received (2026-12-10 18:44 EST state, C:/GIT/MidiGenesis-tmp/quiet-window-readiness.md)

- Running: p1b2-run.sh and p5-run.sh (global PAUSE), and p2-chain-wait.sh then p2-run.sh (marker). Ended: o-run, rr, rr-after-t1b, chain/chain2/chain3, offline-run/2/3, rp031. Not started: addon-block.
- New pause copies: offline-run3.pause.sh, chain.pause.sh (now logs), t1b-l3-l6.pause.sh and t1bseg.pause.sh. Markers set and cleared by qw-set.sh / qw-clear.sh (12 paths, test 28/0).
- Watchers: lane-watchdog stays on (lane-pause set). idle-watch and out-autocommit are suspended for the window.
- Blocker: the running T1b chain (t1b-l3-l6.sh to t1bseg.sh) checks no marker. It is switched at a segment boundary (planned at the L6 seg3 handover). t1bseg580 must carry the pause check, and its no-send test must include a pause case.
- Research verdict: NOT READY until that switch is logged. READY once it is logged and the qw-set dry run lists all 12 paths.
