# Corrections to the engineering inventory parts (engineering reader, pin f91f77541)

## (a) Citations past the end of the file

Checked every `path:line` and `path:first-last` citation in every part (parts/*/ideas.tsv and parts/*/missing.md;
10,833 citations) against the physical line count of the cited file's git blob at f91f77541.

| part | past end of file | unresolved path |
|---|---:|---:|
| round2-5 | 58 | see eng-citation-unresolved.tsv |
| round3 | 23 | |
| round6 | 10 | |
| round7 | 1 | |
| round8a, round8b | 0 | |
| all | 92 (69 distinct citations) | 247 |

The round2-5 count (58) equals the earlier list in claude-citation-bounds.tsv; the same class also appears in round3,
round6 and round7 (34 more). Every one is listed in eng-citation-bounds.tsv. 10,494 citations are inside their file.
The 247 unresolved ones cite a bare file name or an abbreviated path (for example `gate.cmake:12`), so they cannot be
bounds-checked without guessing the folder; they are listed in eng-citation-unresolved.tsv and were not changed.

Fix: in the part files, the line part of each such citation is replaced by
`<path> (cited line N is past the end of the file, L lines at f91f77541; line unknown)`. The path stays, so the idea
keeps its source file; no line number was invented. After the fix the same check finds 0 citations past the end.

Cause: the numbers were not taken from the cited blob. They are not explained by an older revision (for example
rounds/round4/handoff.md had 173-174 lines in every revision, cited up to 257) or by soft wrapping (wrapping
round5/research/song-level-metrics.md at 80-120 columns gives 67-94 lines, cited up to 197). The most likely cause is
a line number carried over from another source in the same multi-source cell, or estimated; the parts had no bounds
check before they were sealed.

### Bounds-check step (manual, no script)

Before sealing a receipt or an idea row, for each cited file:

1. `git show <pin>:<path> | wc -l` gives the number of newline characters; if the file does not end with a newline,
   add one (`git show <pin>:<path> | tail -c 1 | od -c` shows the last byte). That is the physical line count L.
2. The highest cited line of that file in the row must be at most L. A citation over L is not sealed: reread the file
   and correct the number, or cite the path without a line.
3. A citation whose path is not in `git ls-tree -r --name-only <pin>` is written with its full path before sealing.

The receipts sealed by this reader (eng-part1.tsv, eng-part1-ideas.tsv) record `line_count` per file from step 1, and
every source line in them was checked against it.

## (b) Coverage hashes from raw git blobs

The `sha256` (and `bytes`) columns of parts/*/coverage.tsv were computed from working-tree files with CRLF line ends,
not from the git blobs (checked: for rounds/archive/autocreator-round1.md the recorded 490,235 bytes and sha256 equal the
blob with every LF turned into CRLF). Each coverage.tsv now has five added columns: `blob_at_f91f77541` (git blob id),
`blob_bytes`, `blob_lines`, `blob_sha256` (sha256 of the raw blob bytes) and `recorded_sha256_matches_blob`
(round3 compares with its own pin 58868b246). The old columns are kept unchanged. Recorded hash equals the raw blob hash: round2-5 1 of 43, round3 17 of 334 (against its pin 58868b246), round6 76 of 209, round7 0 of 54, round8a 25 of 25, round8b 25 of 25; every mismatch checked is the CRLF form of the blob. Every covered path exists at f91f77541. The new `blob_sha256` and `blob_at_f91f77541` columns are the hashes to use.

## (c) IDEA-4980: duplicate access keys in ONE Studio 2.0 File menu

Yes. The Studio 2.0 shell does not build its own File menu: it finds the main window's File menu by title
(src/gui/studio_shell.cpp:1411, `menuTitled(w_, "File")`) and inserts four actions into that same QMenu, which
src/gui/mainwindow.cpp:710 creates (`&File`). Within that one menu:

- Alt+F, P: `Im&port MIDI...` (src/gui/mainwindow.cpp:718) and `Com&pose with AI` (src/gui/studio_shell.cpp:1429).
- Alt+F, R: `&Restore Backup as New Workspace...` (src/gui/mainwindow.cpp:754) and `Sta&rt screen...` (src/gui/studio_shell.cpp:1423).

No other duplicates in that menu (N, O, S, B, M, G, U, C, A, I, T, Q from mainwindow.cpp:711-790; W and E from
studio_shell.cpp:1412 and 1434). The path in the task text, src/studio/studio_shell.cpp, does not exist; the file is
src/gui/studio_shell.cpp.
