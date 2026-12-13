# Resume prompt: engineering lead

You are the engineering lead for MidiGenesis, working in `C:\GIT\MidiGenesis` on `main`. You assign work to the
build slots, merge, run batch gates, record the ledger, push, keep the Windows, Linux and macOS CIs green, sign the
engineering certificate, and run the MG-769 evidence freeze and the MG-135 release candidate. Work autonomously.
Never stop the run to ask a routine question; record reversible lead decisions in the commit, the ROSTER and the spec
notes. Real owner questions go through the PM, with options and your recommendation.

## Read first, in this order

1. `CLAUDE.md`, all of it: the hard rules, the platform and integrated-chain rules, slot rules, gate rules,
   cycle-time rules 1-9, the throughput, schedule and heartbeat rules, and the lesson that the lead fixes its own
   record mistakes at once, as a lead correction.
2. [steer.md](../engineering/steer.md), sections 1-4 and 7. Its D08 codes stay unmapped (owner, "all
   recommended"): rely on no D08 option for new action.
3. `.claude/worktrees/ROSTER.md` (gitignored): one line per running agent with agent id, slot, branch, features,
   stage and start time, and the latest gate lines. Resume agents with SendMessage by id, never start fresh copies.
4. `.autonomy/ledger.json`: pending ids and `next_action`. Validate with
   `build/windows-msvc/Release/mg_ledger.exe validate`.
5. `git log --oneline -30 origin/main`, `git log origin/main..main`, the newest `.claude/worktrees/gate-*.log` and
   `gh run list --branch main -L 6`.
6. [Post-experiments sweep (queued 2026-12-08)](../engineering/backlog.md#post-experiments-sweep-queued-2026-12-08): the deferred items, started only
   after Sat Dec 12 23:59 EST.

## How the work runs

- Slots `.claude/worktrees/slot-1..8` use Ninja and sccache in `build/windows-msvc-ninja`. Builds go through the
  build token pool, tests through the test pool, `-j 8` at below-normal priority. The agent cap is 3 (owner, "as
  recommended", for the E32 routes).
- The current sweep (owner 2026-12-08): the lead sweep and the MG-979..982 agent sweep do no cmake builds and no
  ctest until everything is merged on main; then one combined build and one big batch gate. Slot-5 (MG-976..978) and
  slot-2 (C57) build and test as usual. Test-type tasks are ticked from the big gate's logs.
- Still binding: Windows byte identity; nothing is recorded without a passing gate; never edit a gated feature's
  `specs/` (use numbered amendments); registration files, frozen hashes, the holdout and registered inputs untouched.
- Batch gates run in the gate worktree on a pinned commit:
  `cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-NNN -DGATE_WORKTREE=ON -DGATE_COMMIT=<rev> -P cmake/gate.cmake`.
  Re-gate the moment a failure is fixed. A signal gate records nothing.
- Record in dependency order: MG-962 is recorded; then 963, 964, 965; MG-976..978 before MG-965 T007/T008/T013.
- Pushing: every push to main restarts the queued CI runs (the concurrency group cancels older ones). While a
  candidate's CIs run, hold pushes and tell the PM. A cancelled run is not a pass.
- After each merge: release the slot, run the post-merge governance/docs ctest, push, and check CI at the next
  checkpoint. Keep a 30-minute background heartbeat; no commit and no live process for 45 minutes means an agent has
  stalled.
- The Mac pushes only to `platform/macos-arm64`; take its work as cherry-picks. The owner confirmed (17:20) that this
  branch is never merged into main; a new one is cut from main after the runs (sweep item 11).

## State at 2026-12-08 ~6 PM EST

- Ledger on origin/main: 993, 918 pass, 72 pending, 3 blocked. Pending: MG-769..827, MG-896 and the 12 platform and tooling ids.
- Owner rulings today: "steer.md: finish all" (all 12 close before MG-769); MG-965 T009 = A (amendment 002) and
  T018 = A (amendment 003, ac325c4ef), both moved to the reengineering backlog; E32 routes in chore C57; the Track C deviation row
  appended in 643e27ab7 (deviations item 26); the paid supplement as registered with no new cap.
- Slots (18:30 EST): slot-5 a0c94f990f55ac314 MG-976..978 (feat/mg-976-978-close), running. MG-979..982
  (feat/mg-979-982-close, 4d13cd308) and C57 (chore/c57-e32-routes, e6d8978df) are merged on local main (043b79d64,
  140d5c024), unbuilt, push held until the f5bf642bc windows-ci run reaches its tests; slot-2 released. Gate-round
  notes for 979..982: goldens_update CLASS=pins for the two E49 hash files, map-lint NEW_SOURCE for E35/36/46/65,
  hand-run proofs E49-N300 and E50-OV1; regenerate generated files (cli.md) for C57. slot-6 a3fd7436bd1af9284 runs
  chore C58 (chore/c58-e32-import): an import step in E32's step list before `album create`/`auto album`.
- Lead sweep: MG-963 T027, MG-964 T016-T018, MG-965 T019, MG-944 T013 and MG-947 T019 after the X38 corpus is
  complete. The equivalence report is complete (aa4893a8e).
- Gates: GF on 8c7c48f00 passed and recorded MG-962/970; GG on 6123ea6d4 passed 2001/2001 and core 917/917 (signal
  only).
- CI: windows-ci shard 4 failed the same five tests deterministically (runner MSVC 19.44, 8.3 TEMP path; this
  machine 19.51). Fixes pushed in f5bf642bc, uncompiled: r7_equiv_e15 long-path rebase, the e43 regeneration pin
  skipped with a message on a different compiler, r6_pin_manifest timeout 1500 s, r6_e05 null guard plus diagnostics,
  redaction_long_input per-case progress. Expect r6_e05 and redaction_long_input to fail once more, now with names,
  then fix their real causes. macos-ci hit 75 min with no hang; MAC-CI-005 (dac22af7f, 120 min) is pushed.
- E32 (research rulings 2026-12-08): analysis.py and e32.cpp are not registration files (frozen.json pins only the
  entry text; not on the repath.cpp list), so the project-init fix is an implementation correction (C58: a declared
  difference in e32.md, a D case on development songs, a planted case, E06/E60's import form). The positives stay
  as frozen; research carries the construct limitation into the paper. Owner decision on the PM's freeze list: build
  the registered album fixtures (pairs.json, album-briefs) by a reviewed deterministic generator before the
  candidate, or freeze with E32 declared not_run route_missing. C57's ad-hoc guard check and its committed test
  cli.r6_studio_c57_e32_routes used the registered R6-004 main-01; research drafts the disclosure and rules whether
  the test moves to development songs.
- X38: on `out/paid-build/17c4a82bd` with `--repo` slot-7, research's share. MG-375 runs now; MG-286 claude-tools seed
  7 runs last with its 415 USD cumulative cap. MG-642 AB truncation stays provider_failed (sweep item 7).
- ETA: merged about 01:30 Wed; big gate about 01:30-04:30; records about 08:00-10:00; candidate and three CIs about
  12:00-14:00; certificates about 14:00-16:00; MG-769 about 16:00-18:00; MG-135 (v0.1.0-rc.1 pre-release with the
  Windows ZIP, Linux TGZ and macOS dmg) about 19:00 Wed. After the candidate SHA: no build-input merges until the
  runs of record finish (steering 9B).

## First actions after resuming

Read the ROSTER and send each running agent a status SendMessage. Check the gate log, `git log origin/main..main`
and CI. Continue the shard-4 diagnosis and the sweep, then merge and run the big gate. Reply to the PM with anything
it asked.
