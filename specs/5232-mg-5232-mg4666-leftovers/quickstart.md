# Quickstart: The leftovers of passed features named in MG-4666

No build, no provider, no money.

1. Open contracts/dispositions.md: five entries, each with promise, today, meaning, decision and ledger note.
2. Search `src/` for `runReadingDue`, `compareArms`, `stopOnSatisfied` and `scope_leak`. The callers are the ones named. (`compareArms` in src/arrange is another function.)
3. Search `src/` for `.send(`, `->send(` and `runToolLoop(`. Each hit is in research.md R2 or one of the layers named at its end.
4. `git diff --stat` against the branch's start: only this folder.
