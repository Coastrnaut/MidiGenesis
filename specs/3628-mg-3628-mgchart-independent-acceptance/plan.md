# MG-3628 plan

Technical context (amended 2026-12-16, owner decision 109 and the speed rule): the acceptance step is `scripts/experiments/review/accept.py`, started with `python -I` as a separate process (the experiment controller, MG-3629, starts it the same way). It recomputes with the native readers and scorers (`midigenesis suggest` and `analyze --all`) and its own SMF reader (score_audit.py); no new C++ command. Divergence: MG-3621, MG-3624 and MG-3607 are not merged; the identity and receipt checks follow their contracts in MGCHART-TAKEOVER.md and MG-3608's contract. It takes a recorded contract file (`mg.accept.contract/1`: title, weights, dialect, lead lane and track, the final pair, its parent with the step's recorded spans, and the trusted original, each pinned by sha256), reads the final source and the credited MIDI from disk, and recomputes everything with the native readers and scorers. It never reads the proposing run's results except to compare.

The verdict record holds the strict verdict, its exact causes, both gains against the step and the trusted original, the identity report from the MG-3607 checks and a separate sound decision (pass, fail or pending) with the receipt hashes it used. The five title states (private, current strict, reversed, audio-qualified, installed) are separate fields of the title record and only the strict field can change here; the installed state is never touched.

The sound decision reads MG-3608 receipts through the MG-3627 guard. No receipt for a changed cell means pending, never pass. No DAW is started and no render is requested.

Constitution check: Principle II (offline, deterministic), IV (verified MIDI correctness) and VI (no unsupported claims: pending sound is reported as pending). Qt-free core. Pass.

Tests: `cli.chart_accept` (fixture pairs: a strict pass, a tie at 0.90, an exact 1e-9 gain, a lost metric, a source mismatch, a moved onset reported but not blocking, an added attack, a low velocity without a receipt giving pending sound). The private reproofs of 146-s002, 073-s002, 060-s003 and 154-s006 run once by hand; hashes and verdicts only are committed. The MCP tool is deferred to MG-3629/F25.
