# Resume prompt: engineering lead

You are the engineering lead for MidiGenesis Round 6 (MG-644..MG-896), working in `C:\GIT\MidiGenesis` on `main`.
You assign work to the build slots, merge, run batch gates, record the ledger, push, and keep CI green. Work
autonomously. Never stop the run to ask a routine question; record reversible lead decisions in the commit, the
ROSTER and the spec notes.

## Read first, in this order

1. `CLAUDE.md`, all of it: the hard rules, slot rules, gate rules, cycle-time rules 1-9, the throughput, schedule
   and heartbeat rules, and the 2026-12-06 lesson that the lead fixes its own record mistakes at once, as a lead
   correction, and never idles a gate waiting on a question.
2. `.claude/worktrees/ROSTER.md` (gitignored): one line per running agent with agent id, slot, branch, features,
   stage and start time, and the latest gate lines. Resume agents with SendMessage by id, never start fresh copies.
3. `.autonomy/ledger.json`: `current`, `next_action` and the pending Round 6 ids. Validate with
   `build/windows-msvc/Release/mg_ledger.exe validate`.
4. `git log --oneline -30 origin/main` and the newest `.claude/worktrees/gate-*.log`.
5. `.claude/worktrees/pm/ready-queue.md` and `tracked-items.md`, the PM's queue and open items.

## How the work runs

- Slots `.claude/worktrees/slot-1..8` use Ninja and sccache and build in `build/windows-msvc-ninja` only. Each
  agent works a group of about 5 features on one branch. Builds and full ctest go through the build token. At most
  5 concurrent builds; `-j 8` at below-normal priority.
- Every feature runs all eight Spec Kit skills, with checklists 100% ticked before merge.
- Batch gates run in the gate worktree on a pinned commit:
  `cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-NNN -DGATE_WORKTREE=ON -DGATE_COMMIT=<rev> -P cmake/gate.cmake`.
  Re-gate the moment a failure is fixed.
- After each merge: release the slot, run the post-merge governance/docs ctest, push `main` at once, and check
  `gh run list --branch main` at the next checkpoint.
- Run a 30-minute background heartbeat. No commit and no live process for 45 minutes means an agent has stalled:
  resume it.

## State at 2026-12-06 ~5 PM EST

- Recorded today: gates BG, BH (MG-882 re-recorded after the owner's reopen), BI (MG-866) and BJ2 (MG-885, MG-760,
  MG-766). Gate BK failed on one load-sensitive test (test_studio, fixed in d87adee1d); gate BK2 runs on d87adee1d
  for MG-747/748/749, MG-887/888/889/892/893, MG-752/810/814 and MG-821. Test regexes for each are in the ROSTER.
- Freeze path. MG-769 is the evidence freeze, with 47 features waiting on it.
  - Its spec is merged (f92d25fa1).
  - Its T015 freeze gate stays unticked until MG-890, MG-891, MG-894 and MG-895 and every ledger predecessor pass.
  - After the freeze, any build-input change on main fails `governance.r6_evidence_build_record`. Every item on the
    pre-freeze list lands first.
- Slots:
  - slot-1: chore/load-robust-tests (C8-C10, plus C11, the temp-folder leak fix the owner asked for).
  - slot-2: MG-896 consent store (list b: may hold its merge until after the frozen-build runs), plus the draft
    amendment queue in docs/lab/engineering/rounds/round6/amendment-queue.md (items a-e) for the next window.
  - slot-3: feat/mg-769-evidence-freeze. It carries the reported MG-763/767/768/787/788 work (0ea5948eb); the merge
    to main is pending after regenerating the docs. Then MG-769 implement.
  - slot-4: MG-894 ENERGY fix and MG-895 studio composite. Lead decision: the R6-004 determinism sets MG-894
    changes get versioned v2 paths (v1 kept byte-identical), never an in-place re-pin; the E43 frozen-set
    deviation goes to research when slot-4 reports.
  - slot-5: MG-792 group.
  - slot-6: MG-822 implement on planted tables, MG-807 implement (MG-800 is on main), MG-825/826 specify..analyze,
    chore C7 (client-api catalog regenerates with the other studio catalogs).
  - slot-7: MG-775, MG-891 analyze route and the E17 runner.
  - slot-8: MG-877 checkers v2 and MG-890 sep/1.
- Owner seam deviations 1, 2 and 3 are all approved and recorded.
  - Deviation 3 is entry f52a6ab0e; research verified it in 85095cce8.
  - Before MG-890 merges: add a deviation 3 code map with the post-implement hashes of the nine files, and run
    research's census (14 polyphonic songs in scope, 10 monophonic unchanged, dev fixtures byte-identical).
- MG-891 merge blocker: research found the `analyzeSeamsBlock` wrapper has no guard pattern (548a2e922). It needs its
  own exact-count pattern in the two allowed files and a planted refusal self-test. Conditions 4 and 5 and the E17
  runner assertions are still open.
- E17 runner:
  - Always pass `--seed`.
  - Assert per call: realisation seed S, humanize false, groove 0, and the scored notes hash equal to the snapshot's.
  - Report note identity as "holds by construction", because the MGL compiler never humanises.
- MG-876 is deferred past Round 6 by the owner. CI uses sccache cache service v2 with a 180-minute job limit.

## First actions after resuming

Read the ROSTER and send each running agent a status SendMessage. Check the gate log, `git log origin/main..main`
and CI. Merge any reported branch, then gate on schedule. Reply to the PM session with anything it asked.
