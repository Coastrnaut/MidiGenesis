# Status: RP-205 P2 protocol check and key-5 release facts (CR-25)

Date: 2026-12-10 ~18:40 EST. Base: research/paper 28f76ee28 working tree. Uncommitted (the research lead commits).

## Files written

- `docs/lab/research-review-audit/lanes/p2-check-key5-release.md` (deliverable: Part A check, Part B release record)
- `specs/rp-205-p2-protocol-key-5/` spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, handoff.md,
  status.md, checklists/requirements.md, checklists/review.md

## Tasks

- Done (10/16): T001-T007, T009, T015, T016.
- Blocked (6): T008 (lead's P2 first-send report), T010-T014 (O, P5, P2 ENDED + reconciliation; fence lift; ledger
  totals; frozen no-send dry run; per-send key list), all from the lead after the lanes end.

## Verdicts

P2: P-G1, P-G3, P-G4 (driver c63e14ec, log 32/0), P-G5 met; P-G2 and P-G6 (owner-word time "~18:40" vs commit
18:33:22) open. Key 5: **not released** (0 of 4 facts).

## Checklists

`grep -c "\- \[ \]"`: requirements.md 0, review.md 0.

## Analyze

0 critical, 0 high; 3 low (constraints via the task rules header; alloc vs protocol resolved by clarification; per-send
key report format asked in handoff H5).

## P2 start (lead report, process lines verbatim)

- 18:49:02 EST no-overlap check: 75 P2 briefs vs 375 registered/sealed brief texts, 0 overlaps.
- 18:49:02 EST P2 start: driver c63e14ec, binary 128b46a9 (65bcd68d7), order f419985b.
- 18:49:05 EST S0 52.479228 (P5 final S); first C 101.127048 = S + min(W 48.647820, room 90.000000), as in section 114.
- 18:49:05 EST row 1 pair 1 arm O p2-001 s1 attempt 1, key-5, send start.
- Key-5 account room: the spend-plan estimate is about 148.8 (152.61 - 3.80). The exact ledger figure is owed in P2-lead.log (T008 stays open until then).

## Key-5 room at the P2 start (lead, P2-lead.log 18:49:31, read-only ledger read)

- Optimised stream ledger: cap 200.000000, spent 51.189000, reserved 0.184092, room 148.626908. This covers the 90.00 line. T008 is done.
- Main ledger: key-5 is fenced (exhausted since 12:37) until the section 84 release after P2 ENDED. Key-3 main room is 101.512092.
- Reconciliation note: the driver's S0 is 52.479228, but the ledger spent is 51.189000 (gap 1.290228). These are different measures (driver sum vs ledger booking). The gap is labelled "unreconciled, under review" and carried to the reconciliation. It does not change any gate.
