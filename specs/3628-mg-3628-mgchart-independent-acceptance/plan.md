# MG-3628 plan

Technical context: C++20, Qt-free core, offline fixtures. Add one acceptance command, `midigenesis chart accept`, that the experiment controller (MG-3629) starts as a separate process. It takes the experiment workspace and the title ID, reads the recorded contract, the final source and the credited MIDI from disk, and recomputes everything with the native readers and scorers. It never reads the proposing run's results except to compare.

The verdict record holds the strict verdict, its exact causes, both gains against the step and the trusted original, the identity report from the MG-3607 checks and a separate sound decision (pass, fail or pending) with the receipt hashes it used. The five title states (private, current strict, reversed, audio-qualified, installed) are separate fields of the title record and only the strict field can change here; the installed state is never touched.

The sound decision reads MG-3608 receipts through the MG-3627 guard. No receipt for a changed cell means pending, never pass. No DAW is started and no render is requested.

Constitution check: Principle II (offline, deterministic), IV (verified MIDI correctness) and VI (no unsupported claims: pending sound is reported as pending). Qt-free core. Pass.

Tests: `core.chart_accept` (thresholds, ties, gains, lost metric, hash mismatch), `cli.chart_accept_archive146` (archived 146 evidence reproves to its verdict), `cli.chart_accept_negatives` (nonmusical controls, moved hook onset, 16 ms nudge, cell without a receipt), `mcp.chart_accept` (same verdict through stdio).
