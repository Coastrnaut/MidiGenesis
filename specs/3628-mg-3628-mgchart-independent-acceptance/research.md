# Research: MG-3628 independent acceptance (backfill, 2026-12-18)

Backfilled after the gate under the 12-17 rule (every MG feature has the plan phase's research.md and quickstart.md).
It records the decisions already taken in spec.md, plan.md and amendments 001-008; nothing here changes them. The
folder is gated, so spec.md and plan.md are not edited; the T004 closure is amendment 009.

## R1 Where the acceptance step runs
- Decision: `scripts/experiments/review/accept.py`, started as a separate `python -I` process, recomputing with the
  native readers and scorers (`midigenesis suggest`, `analyze --all`) and its own SMF reader.
- Rationale: owner decision 109 and the speed rule (2026-12-16); a separate process can only read the files on disk
  and the recorded contract (FR-1). The experiment controller (MG-3629) starts it the same way.
- Alternatives: a C++ `midigenesis chart accept` command (the original T001-T006); superseded by amendment 001 and
  rescoped task by task in amendment 007.

## R2 Two records, never a sum (10A)
- Decision: the final pair is reproved against the immediate parent and against the trusted original O; each record
  has its own gains, terms and identity counts; step deltas are never summed.
- Rationale: review choice 10A; a chain of small gains must not add up to a credit O does not support (SC-4, 154).

## R3 Strictness at the boundaries
- Decision: strict pass needs CHART above 0.90 and both gains above 1e-9; an exact tie or an exact 1e-9 gain is not a
  pass (FR-2). Boundary fixtures are in `cli.chart_accept` (amendment 008, T002).

## R4 Identity, hook and timing (owner Q2, 2026-12-18 ~09:55: "Report-only (Recommended)")
- Decision: FR-3 as amended for decisions 128 and 136 governs. Attack counts per lane, chunk layout, tempo map, meter,
  credit and named lead are checked; hook and lead re-pitch, register moves, timing and length changes are allowed.
  A moved hook onset and a 16 ms nudge are reported (`onsets_moved` in each record; `hook` "not judged
  (report-only, decision 136)"; `hook_survival` with `--hookmap`, report only) and never become a cause.
- Rationale: the owner's Q2 answer resolves amendment 003's C2 (SC-2 asked for non-pass verdicts on these two cases,
  FR-3 allows them). SC-2's hook-onset and nudge cases are read as report-only expectations.
- Alternatives: make them blocking (the original SC-2 wording); rejected by the owner's Q2 choice. MG-3607's own
  identity check still fails such moves when it is run on its own (`core.chart_identity`: onset_shift_too_far above
  15.0 ms, onset_shift_in_hook); accept.py does not use that result as a cause.

## R5 Sound decision
- Decision: stage 4 reads MG-3608 receipts through the MG-3627 guard; a cell below the lane minimum with no receipt
  makes the sound decision pending, never pass and never a measured failure (FR-5, FR-6, FR-12; amendment 006 for
  exact receipts).

## R6 Count once and corrections
- Decision: one ID per title; a replay adds nothing; a restored historical result is a correction record in the
  MG-3632 revision store (`mg.revision.correction/1`, amendment 008, T003).

## R7 Privacy
- Decision: the four manual reproofs (146-s002, 073-s002, 060-s003, 154-s006) run privately; only hashes and
  verdicts are committed (SC-4). Tests use the repository's funk fixture only.
