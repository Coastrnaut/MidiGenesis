# Cleanup lane D: stale references and readable research code and docs

Research, 2026-12-12 (EST). Branch research/clean-d from 130dbf97c; reference for "exists on main" is `origin/main`
6ffe60140. Spec: `specs/rp-288-stale-refs-readability/`. Items: RP-288, RP-291, RP-225, RP-325, RP-326, RP-226,
RP-708, RP-330. No builds, no binaries, no network; nothing moved; no path containing "holdout" opened or listed.

## Files

| File | Item | What it is |
|---|---|---|
| [stale-refs.tsv](stale-refs.tsv) | RP-288 | refreshed 2026-12-22: every docs line naming a deleted script, class a (run instruction) or b (record); see [../rp288-stale-script-refs.md](../rp288-stale-script-refs.md). The 2026-12-12 version (all missing paths) is at 0786b94713 |
| [commit-ids.md](commit-ids.md) | RP-291 | commit ids in research frozen text: all resolve to commits on main |
| [python-readability.md](python-readability.md) | RP-225, RP-325, RP-326 | the one script edit, its byte-for-byte check, and a disposition for every research regex site |
| [experiments-readability.tsv](experiments-readability.tsv) | RP-226 | per-file findings for `scripts/experiments` (engineering's) |
| [engineering-asks.md](engineering-asks.md) | all | eight asks with file:line, change and acceptance |
| [history-move-list.tsv](history-move-list.tsv) | RP-330 | the 539 RP-237 records with readers recounted today and a verdict |
| [offline-song-index.md](offline-song-index.md) | RP-708 | proposed `songs/index.csv` per offline entry folder, with readers |

## Counts in words

- Stale references (RP-288): the scan found 5,059 references, across the 1,101 research `.md` files scanned, to paths or commit ids
  not on main. 8 were in living reference pages and now name the current path; 2 in the dated production map now
  have a dated note beside them; 1,534 were not real (protocol method names, placeholders, shortened file families,
  relative paths that resolve, and folders that are gitignored by design); the other 3,515 are in records (audits,
  inventories, frozen plan text, the paper's statements about a pinned build) and stay as written. One living owner
  page is engineering's to fix (ask LD-03).
- Commit ids (RP-291): every commit id in the research frozen and generated files is a commit in main's history.
- Python (RP-225, RP-325, RP-326): one script edited, four regex calls replaced, output identical; 12 research regex
  sites left with reasons.
- History move (RP-330): of 539 records, 227 can move now, 175 more could move if rev-pinned finding locators are ruled
  not to block, 136 stay, 1 waits for an engineering doc's update, 0 are gone.
- Offline songs (RP-708): 12 entry folders hold 33,325 `.mid` files without an index; one new index file each is
  proposed.

## Method (in words)

1. Stale references: every tracked `.md` file under `docs/lab` (not under `docs/lab/engineering/`, no holdout path)
   was read line by line. A text that starts with a top-level repository folder name (`scripts/`, `tools/`, `src/`,
   `tests/`, `cmake/`, `specs/`, `docs/`, `.autonomy/`, `.github/`) was compared with the list of files and folders on
   `origin/main`; a backticked run of 7 to 40 hexadecimal characters was looked up as a git object. Hits were classed by
   reading: living pages fixed, dated maps noted, records kept, and non-paths set aside. A second scan after the
   fixes confirmed the fixed lines no longer appear.
2. Before editing a reference page, the product checks that read it were looked up on main (for example the guide
   fact check and the MCP document checks); only free-text cells and sentences were changed.
3. The script check, the move list recount and the experiments findings are described in their own files. All
   helper scripts were throwaway, run with `python -I` from a scratch folder, and are not committed.
