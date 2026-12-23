# a-recheck brief (one shard per agent)

**Goal:** apply the single-item rule to every research `a:` crosswalk row in your shard. This is doc-only work: make no commits.

**Inputs:**
- Your shard is a-recheck/shard-NN.tsv, with columns `id part`.
- Look each id up in ../ideas.tsv (11 columns: id part source summary kind status evidence finding_key crosswalk decision_record detail).

**For each row:**
1. Read summary, evidence and detail, and list the separate behaviours the finding asks for.
2. If it asks for one behaviour, and the named item's scope AND acceptance cover it, keep it: `keep a:<id>`.
3. If it asks for more than one behaviour, check whether the named item's scope AND acceptance cover all of them. If they do, keep it. If the named item covers only part, move it to `b:<primary id>`, where the primary is the item that covers the largest part (usually the named one).
4. Never move a row to `c` here. If no item covers any part, write `b:new` and flag it.

**What counts as covering:** read the item's scope and acceptance, not only its title.
- MG items: main's ledger copy at C:/Users/<user>/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/main-ledger-69bdf1c16.json
- RP items: docs/lab/paper/ledger.json
- Specs, where scope is thin: `MSYS_NO_PATHCONV=1 git show origin/main:specs/<folder>/spec.md`

**Calibration:** a blind sample of 40 rows (a-rejudge-40.md) found 14 rows that should be `b`. Typical cases:
- a finding spans several MG batches;
- it also needs another named item;
- part of it is uncovered (for example a command no item names).
One-to-one R6→MG mappings and single-ask findings stayed `a`.

**Output:**
- a-recheck/result-NN.tsv with columns `id old new behaviours reason` (reason: about 15 words).
- a-recheck/checkpoint-NN.txt, written after every 50 rows (last id done), so the work can resume.
- Decide row by row: no keyword bulk rules.

**Never open:** codex-wave-*.tsv, codex-exchange-*.tsv, reader-receipts/, docs/lab/engineering/steer.md, docs/lab/owner/**, .specify/feature.json, or anything with "holdout" in its path.

**Report:** about 6 lines: rows done, kept, moved to b, moved to b:new.
