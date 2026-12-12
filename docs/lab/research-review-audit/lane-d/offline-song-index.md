# RP-708: song index layout for the offline evidence folders (proposal; nothing moved or written)

Research, 2026-12-12 (EST). Read-only: folder listings and `.mid` file counts in the private results repository
(`C:/GIT/MidiGenesis-out`, commit a25c2e1b90, `rc1/offline/`); no `.mid` or other file content was opened; no path
containing "holdout" was listed. Starting point: `../agents-1210b/b23-song-keeping-check.md` note 6.

## Result in words

The keep-every-MIDI rule says every experiment song is kept under a `songs` folder that has an `index.csv` with a
sha256 per file. In `rc1/offline`, 12 of the 52 entry folders (the `_env` and `exec2-experiments` folders not counted) hold `.mid` files (33,325 in all) and none of the 12
has such an index, so the rule cannot be checked there. The newer `exec2-experiments` folders already follow the rule
(5 `songs/index.csv` files). All 12 folders are committed in the results repository, so no file is at risk; only the
index is missing.

Moving the `.mid` files into `songs/` folders is not proposed: run manifests, bundle manifests and the documents that
read these folders name the current paths, and moving would break them. Instead each entry folder gets one index
beside its files.

## Proposed layout

```text
rc1/offline/<entry>/
  songs/
    index.csv        one row per .mid anywhere under <entry>/ (holdout paths never included)
  <existing folders, unchanged>
```

`index.csv` columns: `path` (relative to `<entry>/`, forward slashes), `sha256` (lowercase hex of the file bytes),
`bytes`. Rows sorted by `path`. The rule's check then reads: every `.mid` under the entry has one row, every row's file
exists and its hash matches, no path repeats.

## Folder list with readers

Readers are tracked files that name the folder's path (`offline/<entry>`), counted in this lane's branch (research),
on `origin/main` 6ffe60140 (main) and in the results repository (results). Adding an index changes no path, so no
reader needs an edit.

| Entry folder | .mid files | Where they sit (pattern) | Readers: research | main | results | Proposed new file |
|---|---:|---|---:|---:|---:|---|
| E10-r2 | 288 | `runs/<arm>/jobs/<job>/` | 1 | 0 | 3 | `rc1/offline/E10-r2/songs/index.csv` |
| E15-r3 | 10,032 | `canary/out/<catalog step>/` | 0 | 0 | 3 | `rc1/offline/E15-r3/songs/index.csv` |
| E15-r4 | 10,032 | `canary/out/<catalog step>/` | 3 | 2 | 3 | `rc1/offline/E15-r4/songs/index.csv` |
| E17-r2 | 480 | `realised/original`, `realised/variant` | 0 | 0 | 3 | `rc1/offline/E17-r2/songs/index.csv` |
| E39-r2 | 768 | `realised/*`, `runs/<arm>/jobs/<job>/` | 0 | 0 | 3 | `rc1/offline/E39-r2/songs/index.csv` |
| E41-r2 | 8 | `counterexamples/` | 0 | 0 | 2 | `rc1/offline/E41-r2/songs/index.csv` |
| E44-r2-analysis | 4 | `tests/fixtures/<set>/smf_plausibility/` | 8 | 7 | 0 | `rc1/offline/E44-r2-analysis/songs/index.csv` |
| E51-r2 | 9,216 | `split-gen/test/` | 0 | 0 | 2 | `rc1/offline/E51-r2/songs/index.csv` |
| E52-r2 | 600 | `split/` | 5 | 5 | 4 | `rc1/offline/E52-r2/songs/index.csv` |
| E59-r2 | 240 | `controls/`, `refs/` | 0 | 0 | 3 | `rc1/offline/E59-r2/songs/index.csv` |
| E64-r2 | 288 | `songs-e64/<job>/` (and `smf1/` below it) | 0 | 0 | 2 | `rc1/offline/E64-r2/songs/index.csv` |
| E65-r2 | 1,369 | `cells/` | 0 | 0 | 2 | `rc1/offline/E65-r2/songs/index.csv` |

Notes:

- E15-r3, E15-r4, E51-r2 and E32-r3-analysis already have a folder named `songs` somewhere below the entry (from the
  run's own layout); the proposed index sits at `<entry>/songs/index.csv` directly under the entry, so it never mixes
  with those.
- E44-r2-analysis holds four test fixture files, not experiment songs. They are listed so the count is complete; the
  owner may exclude fixture folders from the rule instead.
- The index is written once by a short step that hashes files and writes text, run in the results repository on the
  machine of record outside any quiet window, then committed there. Research proposes; whoever owns the results
  repository's writes runs it (engineering ask LD-06).

## Acceptance (from the ledger)

"Every rc1/offline song folder has songs/index.csv with path and sha256 for each .mid." With this layout that is 12
new files, 33,325 rows, and 0 moved files.
