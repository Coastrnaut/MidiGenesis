# Rules: keeping research records correct and checkable

Files named here that are missing from this branch (working notes, findings, finished specs) are on branch `research/paper`.

Applies to every research record: ledger items, registered and frozen files, closeout records, deviation entries,
review reports and any number quoted in the paper from a run.

1. Never edit a registered, frozen or closed record to fix it. Add a dated correction beside it: in the "Dated
   corrections" section below, or in the record's closeout note, naming the file, line, what is wrong and what is
   right.
   Why: registered bytes are pinned by hash; an edit breaks the pin and hides what was first written.
   From: RP-485 finding i44250.
2. A done ledger item reads as done: no open progress text, counts that match the closing review, a full title.
   Why: done items with open text or placeholder titles were read as unfinished or as stating old claims.
   From: RP-485 finding i41760; see `docs/lab/paper/rules/RP-723-ledger-schema.md` rules W1-W4.
3. A count quoted from a raw run goes into a committed generated file before it is quoted. If the raw file is lost,
   label the count by how it can be checked (committed record, derived, from Git, or raw only and not re-checkable),
   as `docs/lab/research-review-audit/rev04-x8-disclosure.md` does. If a lost raw file returns, compare it with the
   committed hashes first, then re-check the counts.
   Why: after the 2026-12-07 loss some numbers could no longer be recomputed.
   From: RP-485 findings i42343, i42350.
4. When a count comes from a ledger entry because the logs behind it are not committed, say so beside the count.
   Why: evidence-build test counts were quoted as if read from logs that are not in the repository.
   From: RP-485 finding i10429.
5. Deviation entries get their number when they are written, not when reserved. Each study has one place for its
   amendments. Use the fixed phrases "RC1 exploratory" (the runs on the frozen RC1 build) and "post-RC1 exploratory
   study" (later work). Keep rulings short: decision, reason, date, who.
   Why: reserved numbers left gaps, amendments sat in several files and the two exploratory labels were mixed.
   From: RP-485 finding i10609.
6. Before deleting a file that a frozen record names, add a row to the history locator table: the deleted path, its
   last commit and where its content now lives. Frozen records are not edited.
   Why: frozen records must still resolve every path they name.
   From: RP-485 finding i11204 (doc-cut decision 5, option A).
7. Independent verification reports are committed beside the record they verify, never kept only in a scratchpad.
   Why: a claim of byte-for-byte reproduction was unverifiable because its report lived outside the repository.
   From: RP-485 finding i41336.
8. New ledger items follow the ledger schema; the proposed close record (spec commit, closed-by file sha256, links to
   MG ids, a read-only check) waits for the owner's ruling on RP-723.
   Why: a self-declared done cannot be checked by a reader.
   From: RP-485 finding i42854; `docs/lab/paper/rules/RP-723-ledger-schema.md` sections 7-9.
9. At each merge of main into `research/paper`, the research lead checks for deviation entries after the last one
   carried into the manuscript and carries them.
   Why: a review left "check for deviation items after 35" open for the next merge of main.
   From: RP-485 finding i7609.
10. Paused reviews resume in order when the owner lifts the pause: REV-03, REV-12, REV-15, REV-16, then the post-run
    REV items after REV-17. The research lead tracks them; nothing here restarts them.
    Why: the pause is recorded only in the research lead's notes and could be forgotten.
    From: RP-485 finding i6514.
11. A batch report states the planned range and the planned number of rows. The reader counts the rows first, before
    reading any result.
    Why: a batch was reported complete when only the block range that had been launched was done.
    From: RP-717 findings i43739, i42376.
12. A quoted owner approval carries the time read from a clock, with its zone. The time is never later than the commit
    that holds it. In Git Bash use `TZ=EST5EDT` or plain `date`, never `TZ=America/New_York`, which falls back to GMT.
    Why: one protocol quoted an approval later than its own commit, and one approval was stamped in UTC.
    From: RP-717 findings i44035, i44032.
13. Every paid batch names its commit, any patch on top of it, and the sha256 of its binary in a committed file.
    Why: the P1 build was named only in rulings. See the dated P1 note in
    `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`.
    From: RP-717 findings i7244, i7245.
14. A ledger entry that rests on a gate names that gate run, and a report that others rely on has a recorded sha256.
    From: RP-717 finding i44114.

## Checklist items

- Is every fix to a registered, frozen or closed record a dated note beside it, with the record's bytes unchanged?
- Do done items have empty or closed progress text, matching counts and full titles?
- Does every count from a run point to a committed generated file, or carry its check label?
- Is a count taken from a ledger entry marked as such?
- Is a new deviation entry numbered at writing time, in its study's one amendment place, with the fixed phrase?
- Does every deleted path named by a frozen record have a locator row?
- Is every verification report committed beside its record?
- At a merge of main, were deviation entries after the last carried one checked?
- Does each batch report give its planned range and row count, and were the rows counted first?
- Is every quoted approval time in EST and not later than the commit that holds it?
- Does every paid batch name its commit, patch and binary sha256 in a committed file?
- Does every entry that rests on a gate name the gate run?

## Prompt guidance

- When briefing an agent to fix a record, say "add a dated correction beside it; do not edit the file" and name the
  section to write in.
- When an agent quotes a run count, ask for the committed file and line it came from, or the check label.

## Dated corrections

- 2026-12-12, `docs/lab/paper/v2/reproduction-rules.md` line 75 (registered; not edited). The line calls `f3557d99...`
  a "blob sha256" of `docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt`. It is the sha256 of the
  file's committed bytes (line endings LF). The file's Git blob id is a different value, `874881e3...` (SHA-1).
  Rechecked at 130dbf97c: the committed bytes hash to `f3557d99db5e5a4b...` and the blob id is
  `874881e3380e6cb2...`. Read "blob sha256" on that line as "file sha256".

## Spot check of five records, 2026-12-12 (RP-485)

| Record | Rule | Result |
|---|---|---|
| `docs/lab/paper/v2/reproduction-rules.md`, line 75 | 1 | Pass. The registered file is unchanged since 01c45bfe0 and the correction stands above. The committed manifest bytes were hashed again: `f3557d99...`, blob id `874881e3...`. A Windows checkout with CRLF line endings hashes differently, so hash the committed bytes, not the working copy. |
| `docs/lab/research-review-audit/rev04-x8-disclosure.md` | 3 | Pass. Each X8 count carries a label that says how it can be checked, and the counts that came from the lost files are marked as not re-checkable. |
| `docs/lab/paper/ledger.json`, done items RP-094, RP-105 and RP-132 | 2 | Fail until the prepared text fixes are applied: RP-094 is still titled "same", RP-105 quotes replaced wording and RP-132 keeps a denied claim. The fixes are in `docs/lab/idea-inventory/ledger-updates/apply.py`. |
| `docs/lab/paper/deviations.md`, items 64 and 65 | 5 | Pass. Each item has its own number and date, and later corrections are appended as dated addenda. Items 66 to 72 were written on main and reach this branch at the next merge (rule 9). |
| `docs/lab/research-review-audit/agents-1210b/b26-method10-text-fixes.md` with `t1-report.md` | 1 and 7 | Pass. The wrong T1 interval is corrected by a dated note that keeps the old value readable, and the recalculation is committed beside it. |
