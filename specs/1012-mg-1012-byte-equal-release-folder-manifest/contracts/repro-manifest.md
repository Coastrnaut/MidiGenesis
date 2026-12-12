# Contract: cmake/repro_manifest.cmake

```text
cmake -DMODE=write   -DDIR=<folder> -DOUT=<manifest>              -P cmake/repro_manifest.cmake
cmake -DMODE=compare -DA=<manifest> -DB=<manifest>                -P cmake/repro_manifest.cmake
cmake -DMODE=check   -DDIR=<folder> -DMANIFEST=<manifest>         -P cmake/repro_manifest.cmake
cmake -DMODE=parse   -DMANIFEST=<manifest>                        -P cmake/repro_manifest.cmake
cmake -DMODE=scan    -DDIR=<folder> -DROOTS=<root>[|<root>...]    -P cmake/repro_manifest.cmake
```

Output lines start with `repro_manifest: `. Exit 0 pass, 1 difference or refusal, 2 usage error.

- write: refuses an empty folder and any DIR whose absolute path contains `out/r6-evidence`, `out/r6-holdout` or
  `.claude/worktrees/freeze-mg769` (exit 2, nothing read). Prints `wrote <n> files, qt <v>`.
- compare: `EQUAL <n> files` (byte-equal files) or one line per `DIFF`/`ONLY_A`/`ONLY_B`/`HEADER` and exit 1.
- check: builds the folder's entries and compares with the manifest's entries (and its qt value when the manifest is
  a release manifest): `MATCH <n> files, qt <v>` or `CHANGED|MISSING|EXTRA <path>` and exit 1. Same refusals as write.
- parse: `<n> entries, sorted` or `NOT SORTED at <path>` / `BAD LINE <k>` (exit 1).
- scan: `LEAK <path> <encoding> <root>` per finding, then `scan: <k> finding(s)`; exit 0 (information).

## Planted cases (build.repro_manifest)

| Case | Expectation |
|---|---|
| T1 equal pair (two folders, same files incl. subfolder) | compare EQUAL |
| T2 one byte changed in b/x.exe | compare exit 1 naming x.exe |
| T3 changed DLL vs manifest | check exit 1, `CHANGED` names the DLL |
| T4 missing file | check exit 1, `MISSING` |
| T5 extra file | check exit 1, `EXTRA` |
| T6 planted Qt6Core.dll containing "Qt 6.11.1 (x86_64..." | header `qt 6.11.1`; folder without Qt6Core: `qt none` |
| T7 root string planted in UTF-8 and UTF-16LE in two files | scan names both with encodings; a clean file is not named |
| T8 committed bin-root manifest | parse: 46 entries, sorted |
| T9 DIR under out/r6-evidence (path string only, never created) | write exit 2 |
| T10 excluded files (.pdb, Testing/x) | not in the manifest |
| T11 source check | option declared OFF; repro block adds no /O, /fp, -O, -ffast-math or warning flag |
