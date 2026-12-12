# Quickstart: checking cleanup lane D

1. Protected paths unchanged: `git diff --stat <base> -- docs/lab/paper/ledger.json CLAUDE.md tools scripts src tests
   docs/lab/owner docs/lab/round6/prompts.md docs/lab/round6/experiments-r6.md` prints nothing (base 130dbf97c).
2. Every fixed path exists: for each `living fixed` row of `stale-refs.tsv`, `git cat-file -e origin/main:<new path>`
   succeeds.
3. The edited script is equivalent: run `python -I docs/lab/research-review-audit/agents-1210b/b104-make-tsv.py` at
   the base and at the lane head in the same tree state; the written TSV and the printed lines are byte-identical;
   then `git checkout -- docs/lab/research-review-audit/agents-1210b/b104-coverage-rows.tsv`.
4. Every engineering ask names file:line, a change and an acceptance test.
5. No file moved: `git diff --name-status <base>` shows only `M` and `A` rows.
6. `status.md` names a proposed status and its evidence for all eight items.
