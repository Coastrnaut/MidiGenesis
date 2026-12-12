# Brief: research check of the lead's capability ranges (research-check-RN)

Ranges were set by the lead on 2026-12-12. The files are under
`docs/lab/idea-inventory/merged/closing-tally/` on review/discovery, in your worktree:
- inputs: `full-review-cap1.tsv` (CAP-0001..0316) and `full-review-cap2.tsv` (CAP-0317..0631);
- drafts: `c-allocation-draft.tsv`;
- the standard: `review-standard.md`. Read it first and follow it. If it is missing, run `git fetch origin
  review/discovery` and `git merge origin/review/discovery`.

## Ranges (skip rows with verdict codex_pcps)

- **R1:** cap1 rows with verdict keep or merge_with. Make a second, independent check that each AC is real,
  discriminating, on one actor and one artifact, and not already met on main.
- **R2:** cap2 rows with verdict keep or merge_with. Same check as R1.
- **R3:** cap1 rows with fix_ac or split, CAP-0001..0158.
- **R4:** cap1 rows with fix_ac or split, CAP-0159..0316.
- **R5:** cap2 rows with fix_ac or split, CAP-0317..0474.
- **R6:** cap2 rows with fix_ac or split, CAP-0475..0631.

For R3-R6, write the corrected rows. For a split, give the new features (actor, artifact, name). For each AC, give
the acceptance, the planted failure, the test name and the oracle. These become the ledger acceptance text, so
write them as finished, plain-English sentences.

## Output

Write `closing-tally/research-check-RN.tsv`: tab-separated, header first, one line per AC (repeat item_id).
Columns:

`item_id range new_verdict ac_no actor artifact acceptance planted_failure test oracle evidence reason needs_research_ruling`

- **new_verdict:** `confirm` or `change:<verdict>`, for example `change:fix_ac` or `change:split`.
- **evidence:** a `path:line` on main. Use the read-only checkout `C:/GIT/MidiGenesis/.claude/worktrees/rv-main`
  with git grep, and never edit it. Also check whether the AC is already met.
- **needs_research_ruling:** `y` or `n`. Write `y` with the reason when the row's ask comes from the research
  inventory (the source column in c-allocation-draft.tsv) and needs a research ruling, for example a claim about a
  measurement, a statistic, a frozen experiment or an owner-only funding question.

## Working

Commit every 25-50 rows and push to origin review/discovery yourself:
1. `git add` your one file, then `git commit -m "research-check-RN: <first>-<last>"`;
2. `git fetch origin review/discovery` and `git merge --no-edit origin/review/discovery`;
3. `git push origin HEAD:review/discovery`. If the push is rejected, repeat from step 2.

Never rebase or force, and never commit another file. If a merge conflicts on a file that is not yours, run
`git merge --abort`, report it and stop.

## Hard rules

- **Holdout:** never open, list, copy, hash or search `out/r6-holdout`, `C:/GIT/MidiGenesis-holdout-backup`,
  `MidiGenesis-out/holdout` or `docs/lab/engineering/protocol/prompts/holdout.json`. Prune "holdout" in every
  search, and pipe `git grep` and `git ls-files` through `grep -v -i holdout`.
- **Never open:** steer.md, codex-wave-*.tsv, codex-exchange-*.tsv, docs/lab/owner/** or `.specify/feature.json`.
- **Do not run:** builds, ctest, binaries, paid calls or network access other than git fetch and push.
- **No attribution:** no AI attribution.
- **No sub-agents.** No stash.
- **If you stop:** if you stop for any reason, commit and push first. If resumed, continue after the last item_id
  in your file.

## Final report (under 120 words)

Give the rows done, the counts of confirm and change by verdict, the needs_research_ruling count, the last
item_id, the last pushed sha and anything blocked.
