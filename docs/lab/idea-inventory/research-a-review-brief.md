# Brief: checking research's class-a "delivered" claims (research-a-review-N)

**Input.** `docs/lab/idea-inventory/merged/closing-tally/research-current.tsv` on your worktree (branch from
review/discovery). Take the rows whose `class` starts with `a(`: a(i+ii), a(i only) and a(i). Count them 1..1680 in
file order; that count is the ordinal. Your range is given in your prompt. Each row claims that the MG id in
`item_or_route` delivers the promise in `summary` (source in `source`).

**Code to check against.** `C:/GIT/MidiGenesis/.claude/worktrees/rv-main` is a read-only checkout of origin/main.
Read it, git grep it, and never edit it.

**Review standard.** For each row, compare the promise with an existing executable assertion (a test or a
checker) at a file:line. Give the evidence type and the exact residual for partials.

**Output.** Write `docs/lab/idea-inventory/merged/closing-tally/research-a-review-N.tsv` (tab-separated, header
first) with these columns:
`ordinal unit_id class mg verdict promise test_ref evidence_type would_fail_on_plant residual note`

- **verdict:**
  - `delivered`: an executable assertion checks the promise.
  - `partial`: some of it is checked. `residual` gives exactly what is not checked.
  - `not_delivered`: nothing on main does it, or the code does it but nothing asserts it. Say which in the note.
  - `wrong_target:MG-NNNN`: another MG delivers it.
  - `dup-eng`: the row's unit_id appears in the lead's engineering/Codex class-a review. Check this with
    `grep -l <unit_id>` over closing-tally/full-review-*.tsv; if it is there, skip the rest of the row.
- **promise:** the summary, cut to at most 160 characters.
- **test_ref:** `path:line` of the assertion on main, or `-`. Add the test name if it has one.
- **evidence_type:**
  - `executable`: a test or checker asserts it.
  - `static`: the code does it but no test asserts it.
  - `documentary`: only docs or specs say so.
- **would_fail_on_plant:** `yes` if breaking the promised behaviour would make that test fail, otherwise `no` or
  `unknown`.
- **note:** short. The spec path, or why the verdict.

**Working.**
- Commit every 50 rows: `git add` that one file, then `git commit -m "research-a-review-N: ordinals A-B"`.
- Do not push and do not merge; the lead researcher merges into review/discovery.
- Be quick but real. Open the test and see that it asserts the promise; a file merely existing is not evidence.
- About 280 rows means about 1-2 minutes per row. Prefer `git grep -n` in rv-main over reading whole files.

**Hard rules.**
- **Holdout:** never open, list, copy, hash or search `out/r6-holdout`, `C:/GIT/MidiGenesis-holdout-backup`,
  `MidiGenesis-out/holdout` or `docs/lab/engineering/protocol/prompts/holdout.json`. Prune "holdout" in every
  search, and pipe `git grep` and `git ls-files` through `grep -v -i holdout`.
- **Never open:** steer.md, codex-wave-*.tsv, codex-exchange-*.tsv, docs/lab/owner/** or `.specify/feature.json`.
- **What you may edit:** only your output TSV. No builds, ctest, binaries, paid calls or network.
- **Git:** no stash, no rebase and no force.
- **No attribution:** no AI attribution in commits.
- **No sub-agents.**
- **If you stop:** if you stop for any reason, commit first. If resumed, continue after the last ordinal in your file.

**Final report (under 120 words).** Give counts per verdict, the number of dup-eng rows, the last ordinal done,
the last commit sha, and anything blocked.
