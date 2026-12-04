# Contract: scripts/round5_handoff_check.py

Usage: `python -I scripts/round5_handoff_check.py [--root DIR] [--ledger PATH] [--self-test]`

Exit codes: 0 OK, 1 violations (`ERROR R5H<n> ...` lines), 2 missing or unreadable input. Information lines start with
`info:`. Success line: `round5 handoff: OK (IDs: <n>; <status>: <count>; ...)`, one count per status present (for example
`round5 handoff: OK (IDs: 32; pass: 31; in progress: 1)`).
Without a `round5` block in the ledger: `round5 handoff: OK (not checked: the ledger does not declare Round 5)`.
Self-test success line: `round5 handoff selftest: all <N> defects detected`.

Rules:

- R5H1 `docs/lab/engineering/rounds/round5/handoff.md` exists and has the sections `## Status`, `## What changed in Round 5`,
  `## Round 5 features`, `## Owner holds`, `## Known follow-ups`, `## Resume`, `## One-shot prompt for the next session`,
  `## Future backlog`; Status names the research preview, the release HOLD and a source revision (8+ hex).
- R5H2 the features table has each Round 5 ID (from `round5.baseline_count + 1` to `baseline_count + new_count`)
  exactly once, no other ID, and every ledger Round 5 ID.
- R5H3 every status is one of the allowed set.
- R5H4 `pass` only when the ledger records pass; merged statuses need the spec directory; blocked/failed ledger records
  shown as `blocked` or `owner hold`.
- R5H5 `## Owner holds` names `OD-4`, `MG-642` with a USD amount, `MG-621`, `MG-609` and every
  `final_reconcile.ROUND5_OWNER_CHECKS` key.
- R5H6 `## Resume` has a fenced block with `git pull --ff-only origin main`, `python scripts/ledger.py validate`,
  `python -I scripts/final_reconcile.py verify`, `python -I scripts/round5_handoff_check.py`; the one-shot prompt block
  names `CLAUDE.md`, `.autonomy/ledger.json` and `docs/lab/engineering/rounds/round5/round5-plan.md` and has no attribution text.
- R5H7 every backticked repository path (starting with `docs/`, `scripts/`, `specs/`, `tests/`, `.autonomy/`, `.github/`)
  exists.
- R5H8 no e-mail address and no user-profile path.

Never touches the network; never edits the ledger.
