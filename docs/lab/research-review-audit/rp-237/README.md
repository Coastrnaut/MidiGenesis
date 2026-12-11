# RP-237: one labelled history area (move table, README draft, move procedure)

Research draft, 2026-12-10 (EST). Planning only: nothing was moved, renamed, edited or deleted, and nothing was
committed. No holdout path was walked; the run-rulings file and cells files were not read.

Owner basis (verbatim, PM relay, 2026-12-10): 18:14 EST "its needs to remove all mentions of rounds and things from
tests and source code and documentation. we dont work in rounds anymore, its just current engineering work and the
feature backlog, that is a big part of the refactor and simplification"; 18:15 EST "All live files; frozen kept (Rec.)".
For this row they supersede steer §4's "no folder renames".

## Files

| File | What it is |
|---|---|
| [move-table.tsv](move-table.tsv) | one row per record: class, reader counts by area, verdict, reasons, proposed path |
| [history-readme-draft.md](history-readme-draft.md) | the README for `docs/lab/history/`, to be placed when the move is made |

## Counts

539 records: the RP-189 files (walk commit `23c675bff`) classed dated-record (489), frozen (46), registered (3) or
parked (1) that are still tracked at research/paper `aae322e60`.

| Verdict | Records |
|---|---:|
| can move | 424 (paper archive 56, research-review-audit 361, round7 5, process cleanup 2) |
| blocked: engineering doc readers | 6 (steering note of 2026-12-06, 3 round7 notes, 2 round8 notes) |
| stays | 109 (3 registration paths, 51 hash-pinned or manifest-named, 5 read by code, 49 cited by a spec folder, 1 cited by a ledger record; the parked record is among the spec-cited) |

No record that stays has a proposed path; no registration path, hash-pinned or manifest-named path is proposed for a
move. Of the 424 movable records, 364 have no full-path reader and 60 have 101 doc readers between them, to re-point in
the same change.

## Method (in words)

1. Records: RP-189's inventory rows with class dated-record, frozen, registered or parked, kept if still tracked.
2. Readers: every tracked text file (binary files, files over 5 MB, holdout paths, the run-rulings and cells files
   skipped) was searched for each record's full path as plain text. Audit listings (TSV files) and the cleanup
   inventories were not counted as readers. Readers were grouped as docs, engineering docs (under
   `docs/lab/engineering/`), code (src, tools, tests, scripts, cmake, workflow folders, and code or data files), specs
   (`specs/`), ledgers (the two ledger files) and manifests (file names with sha256, manifest, frozen or
   preregistration).
3. Verdict: "stays" if the record is a registration path (RP-189's list), frozen in RP-189, listed in RP-233's
   allow-list as registration or hash-pin, or has a manifest, code, spec or ledger reader, or is parked. Otherwise
   "blocked: engineering doc readers" when an engineering doc reads it, else "can move".
4. Limit: relative links by file name only are not counted; the move change recounts them (step 1 below).

## Move procedure (for the later change)

1. Recount at the move commit: rerun the method above; new records since RP-189's walk get a row.
2. Record the sha256 of every file to move.
3. Move each "can move" record to `docs/lab/history/` plus its path below `docs/lab/` (git move, one change).
4. Re-point every reader (full path and relative links); 0 dangling readers after (search again).
5. Update RP-233's allow-list: moved paths replaced by new paths; kept paths unchanged.
6. Recompute the sha256 of every moved file: equal before and after.
7. Place `history-readme-draft.md` (refreshed counts) as `docs/lab/history/README.md`.
8. Run the governance and docs tests through the build token at below-normal priority on the merged result.
9. The 6 engineering-read records move only in the same change as engineering's reader update.

## Blockers

- This run's no-move rule (the research lead schedules the move).
- RP-234 (renames by purpose): same reader check; the two should not move the same folder twice.
- Engineering B26 (reader re-pointing in engineering files) and B27 (allow-list check), no MG id yet.
