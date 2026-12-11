# H1 owner card: the lock step of the 400 USD study

Writer: research (doc-only card writer; this session wrote none of the runbook, checklist, command pack, grammar, F16
table or design). **Status: staged.** Written 2026-12-11 (EST), doc-only, outcome-blind. It adds no rule: where this
card and the runbook or design differ, they govern (runbook `h1-staging/h1-runbook-v3.md` with notes
`h1-runbook-v3-note-001.md` and `-002.md`; design `b105/part-1-design-v7.1.md` §23a, §23b; registration draft
`b195-h1-registration-v8.md`; readiness `b197-v7.1-readiness.md`). Paths below are under
`docs/lab/research-review-audit/agents-1210b/`.

## 1. What "locking" means, and why it comes first

H1 is a fingerprint (a sha256 hash) of the study design file `b105/part-1-design-v7.1.md`, taken from the exact bytes
stored in git at one commit (design §23a). Before H1, the design has 24 blank fields marked `⟨LOCK⟩`. The lock step
fills them with facts that must be fixed before anyone sees a price, a brief or a result: which old run files the
study's timing profile may use and the cut-off time for them, the hashes of the scripts that will read those files,
the grammar hash, the exact model id, the hidden dev seed's fingerprint, the two independent sessions' ids, the rule
files' hashes and your OS-5..OS-9 words. Research then commits the filled file once and logs its fingerprint.

Why first: once the fingerprint exists, anyone can later check that no rule was bent after the numbers came in. The
design requires H1 before the price receipt (F0b-4) and before the evaluation-brief writer or the dev writer gets any
input (design §23b; runbook step 0 "Hard limits"). No study run, pilot or paid call happens before it.

## 2. Who does what (in everyday words)

| Role | Who | What they do in this step |
|---|---|---|
| G-1 grammar writer | research | Wrote the brief grammar (`h1-staging/grammar-v3.md`); its hash goes in the lock. RT checked it. |
| G-2 session starter | PM (project manager session) | Starts two fresh sessions: ST, the statistics reviewer, and CU, the custodian. Logs their ids and start messages. Writes no design text. |
| G-3 seed maker | PM | Draws 32 random bytes (the dev seed), keeps two private copies, commits only their fingerprint. Shows the bytes to nobody. |
| G-4 H1 committer | research | Copies each value from its named source into the design (chooses nothing), makes the H1 commit and writes the H1 record. |
| G-5 script writer | EL (engineering lead) | Owns the scripts that list and read the old run files; runs them and commits the "roots record" (which run folders count) and the file list (manifest). |
| G-6 model reader | EL | Reads the newest Opus id once from Anthropic's public models page and saves the page. |
| RT | red-team reviewer (wrote none of the checked files) | Re-checks everything with its own commands; any FAIL stops the step. |

ST reviews the statistics and its comments go into the H1 commit; CU guards the seed and checks it later, at H2 (design
§22, §23 L3).

## 3. Preconditions (all must be true before you are asked)

1. **Scripts on main through a gate.** The script commit EL will cite is part of `origin/main`, which only takes work
   that has passed a gate, and it holds every engineering change the runbook marks "pending engineering sha" (runbook
   P7, P8, §10).
2. **RT re-check PASS on the final script bytes.** RT's checks of the scripts are done at that final commit: the
   extraction script reads only the allowed fields and publishes only the allowed values, and the script files are the
   committed bytes (runbook 4b, 4d, 4e; `h1-staging/rt-command-pack.md` §1). If the script commit moves, those checks
   are run again.
3. **Dry run PASS.** Every rehearsal E1-E9 (EL) and R1-R13 (RT) in `h1-staging/dry-run-checklist-v3.md` is marked done
   with its record, on fixtures and scratch copies only (runbook P5).
4. **Lanes ended for the roots record.** Every paid lane that feeds the profile (P1, P2 and the frozen ring on keys 3
   and 5) has ended and its last record commit is pushed (runbook step 2a). A lane still running is a wait, not a
   failure.

The other checks (design file unchanged at the pre-lock bytes, owner-words record unchanged, grammar and F16 table at
the checked bytes, no price receipt yet) are run by the PM at the start (runbook P2-P4, P6, P9, P10).

## 4. What you are asked to say, and what happens next

You are asked for **one go word** for H1. The PM records it word for word with the EST time in
`h1-record/pm-h1-log.md` (runbook P1). Nothing else is needed from you on the normal path
(`h1-staging/redteam-h1-runbook.md` item 7). H1 does not publish anything: publishing the H1 and H2 hashes is a separate
approval needed before the first pilot send (OS-2).

Right after the word, in this order (runbook steps 1-9): the PM starts ST and CU (1); research sets the cut-off time
T_cut by the clock and EL pins the run-record commit (2); EL commits the script record, roots record and manifest (3);
RT runs its checks (4); EL reads the model id (5); research fills 22 values (6); RT and the PM recompute all of them
(7); the PM draws the seed, last (8); research makes the H1 commit, RT recomputes the fingerprint on it, and only then
is the branch pushed and the H1 record written (9). The PM logs "H1 done" with the time.

## 5. What cannot be changed after the lock

- None of the 24 lock fields. "A change to any H1 cell after the H1 commit is a new design, never a fix" (runbook
  step 9 stop rule; design §23b).
- After the seed draw, the model id and the saved models page are never read again, for any reason (runbook step 5).
- The pinned run-record commit and T_cut never move (runbook 2c).
- The extraction script runs on real data only after H1, with the locked hash (runbook 3f).
- A seed problem after H1 does not undo H1: it becomes a deviation-log entry, that seed is never used, and the seed
  check at H2 records FAIL (runbook step 9, "After H1").

## 6. How long it takes

No file sets a duration. The fixed clocks are: the model-id read must be at most 3 hours old when the seed is drawn
(runbook 5); the H1 commit must land within 15 minutes of the timestamp written into it (runbook 9a); and the start
waits for the last lane to end (runbook 2a). This writer's estimate, not a rule: a few hours of work across the PM, EL,
RT and research if nothing fails, plus any wait for lanes to end and for the ST review.

## 7. If a check fails

- **Any stop halts the whole step.** The PM logs it in `h1-record/h1-stop-log.md` and reports to you. The failed step
  is fixed and re-run from its start; RT checks it again. A second FAIL on the same RT item stops the step for the PM to
  report (runbook step 0 "Global stop", step 4).
- **Late run records.** If a lane record is committed after T_cut, the step goes back to 2a and research sets a new
  T_cut by the same clock rule; the first one stays on record (runbook 2c).
- **Timing source not shown for a build.** Its latency values are published as "absent", counted per build; this is
  not a stop (note 002 item 2).
- **Seed void and replacement.** Seed 1 is void if seed bytes are made twice, both copies are lost, the grammar or F16
  table bytes change, or any other lock value changes after the draw (a model-id re-read included). Then the PM marks
  it void and makes **one** replacement draw after the changed value is re-checked. Losing one copy while the other is
  intact is not a void. Restarts never re-draw (runbook step 8).
- **Parking.** A second seed void **parks H1**: no third draw, and the PM reports to you. A second unavoidable model-id
  re-read after the draw also parks H1 (runbook steps 5 and 8).
- **Failed fingerprint on the H1 commit.** That commit is not H1 and is not pushed. Research restores the blanks and
  re-runs steps 6-9 from the same sources, with the same seed and the same model read (runbook step 9 restart).
