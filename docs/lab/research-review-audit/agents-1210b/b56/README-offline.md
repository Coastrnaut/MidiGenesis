# b56: offline entry folder check (extension of verify_index_hashes.py), 2026-12-10 12:05 EST

Status: built and tested on planted fixtures only. **Not yet run on the out repo.** The offline check runs only after
the quiet window.

## How to run (after the quiet window)

```
cmd //c "start /belownormal /wait /b python -I -B verify_index_hashes.py C:/GIT/MidiGenesis-out --offline"
```

With `--offline` and no line given, the line is `rc1/offline`. Without `--offline` the script behaves as before: it
checks the paid-run index files only and never reads a bundle. Standard library only, at most 4 hash workers. Exit 0
means no fault and 1 means at least one fault.

## Where the formats come from

- Bundle: `tools/evidence/bundle.cpp` at 3190b5597 (`bundleWrite`, `verifyArchive`, `partRoot`). `bundle.zip` is a
  stored zip with entries `content/<rel>` and `environment/raw/<rel>`, plus `environment/environment.json` and
  `bundle-manifest.json`. The manifest has schema `midigenesis.r6.bundle_manifest.v1` and `files` rows
  `{path, part, size, sha256}`. A copy of the manifest is written beside the zip. `content_root` and
  `environment_root` are each the sha256 of `json.dumps([{path,size,sha256}...], sort_keys, (",",":"),
  ensure_ascii=False)` over that part's rows, in manifest order (`canonjson.h` Form::Compact).
- Run manifest: `tools/evidence/run.cpp` and `run_render.cpp` at 3190b5597. The fields that carry a hash are
  `raw_tables` (`raw.json` -> sha256), `recorded_inputs.index` + `index_sha256` (`recorded/index.jsonl`), and
  `songs.folder` + `index_sha256` (the folder is relative to the repo root of the run). The evidence-dir
  `runner-run.json` has `files_sha256`.
- Lead's split format: MidiGenesis-out commit b641bbc85. I read only `rc1/offline/E52-r2/bundle.zip.parts.sha256` and
  `bundle.zip.sha256`, plus the `.sha256` sidecar of 5d4fef48b (E32-r2). That commit has no README for the split; its
  only README is under reserve-build and was not read. The formats:
  - `bundle.zip.parts.sha256`: `whole <hex> bundle.zip <n> bytes`, then `part <hex> bundle.zip.part-NN <n> bytes`, then
    a `rejoin: cat bundle.zip.part-* > bundle.zip ...` line.
  - `bundle.zip.sha256`: `sha256 <hex>`, `bytes <n>`, `mtime ...`, and a free-text `not in git: ...` line.

  The file listing also showed the folder layout: `rc1/offline/<Exx[-r2]>/` holds the run folder `E-xx/`,
  `bundle-manifest.json`, then either `bundle.zip` or its parts, and the sidecars. No result file was opened.

## What is checked per entry folder

1. Parts list: for each listed part, its size and sha256. Listed parts must be in name order. A
   `bundle.zip.part-NN` on disk that is not listed is a fault. Then the whole sha256 and byte count are computed by
   streaming the parts in name order; the joined file is never written. If `bundle.zip` is also on disk, it is checked
   against the `whole` line as well.
2. Sidecar `bundle.zip.sha256`: checked against `bundle.zip` on disk, or else against the streamed parts. If neither
   exists, that is `bundle_missing`.
3. Zip contents: the whole file, or the parts through a read-only seekable `JoinedParts` stream (still no joined file).
   The zip contents are checked only when every part matched. Checks:
   - the inner `bundle-manifest.json` equals the copy beside the zip;
   - the schema;
   - every listed entry is present and matches its size and sha256 (the zip CRC is checked while reading);
   - no entry is unlisted;
   - both part roots are recomputed and match.
4. Run `manifest.json` and `runner-run.json` in any subfolder: the `raw_tables`, `recorded_inputs` and `files_sha256`
   targets. The songs index is checked only if its folder resolves under the entry or the out root. Otherwise the
   script writes an `info` row, which is not a fault. In the real offline tree the songs folders are recorded as
   repo-relative `out/experiments/...`, so expect `info` rows for them.

Output: one `offline` summary row per bundle folder and per manifest (checked, ok, zip_listed, zip_ok, faults), then
one row per fault. The fault kinds are:

- parts: `part_mismatch`, `part_size`, `part_missing`, `extra_part`, `parts_order`, `parts_no_whole`,
  `parts_unlisted`;
- whole file and sidecar: `whole_mismatch`, `sidecar_mismatch`, `sidecar_unreadable`, `bundle_missing`;
- zip and its manifest: `manifest_differs`, `manifest_schema`, `zip_unreadable`, `zip_no_manifest`,
  `zip_manifest_bad`, `zip_missing`, `zip_unlisted`, `zip_size`, `zip_sha256`, `zip_entry_unreadable`, `zip_root`;
- run manifests: `manifest_missing`, `manifest_mismatch`, `manifest_unreadable`.

Holdout-named items are skipped and never opened or printed. This covers folders (pruned before descending), files,
listed parts, zip entries and manifest targets. The last row, `skipped_blocked <n>`, gives only their count. That
row's label avoids the word, so the output never contains it.

## Not checked

- Disk files under `E-xx/` against their raw copies in the zip. `run.log` and `summary.json` can be written after
  bundling, so this would give false faults.
- `plan.json`, `journal.jsonl`, `selfcheck*.json`.
- The second copy named in a sidecar's free text (`C:/GIT/MidiGenesis-evidence-large/...`).
- The canonical form of `content/` entries.

A match means the bytes are as recorded. It says nothing about the result.

## Planted fixtures and tests

`make_fixtures.py OUT [good|all]` builds synthetic bytes in the bundle.cpp layout:

- E90: whole zip and sidecar, good.
- E91-r2: split into 4 parts with both sidecars, good.
- E92-r2: one byte of part-01 flipped.
- E93-r2: listed part-02 deleted.
- A folder whose name contains the blocked word. It holds a parts list with wrong hashes, so it would fault if it
  were read.

`python -I -B -W error::ResourceWarning test_offline.py` ran at 12:04 EST: **8 tests, all OK** (3.3 s).

- Good tree: exit 0. E90 is `bundle:whole` 1/1 with 7/7 zip entries; E91-r2 is `bundle:split` 6/6 with 7/7 zip
  entries read through the joined stream. The 4 run-manifest rows pass. `skipped_blocked 1`, and the blocked word
  never appears in the output.
- Corrupted part (E92-r2): exactly `part_mismatch` (part-01 only), `whole_mismatch` and `sidecar_mismatch`. The zip
  is not read.
- Missing listed part (E93-r2): `part_missing bundle.zip.part-02` and `bundle_missing`. The good folders stay clean
  and the placeholder is still skipped and counted.
- Tampering: the run manifest gives `manifest_mismatch` (raw.json changed) and `manifest_missing` (recorded index
  removed). The beside copy gives `manifest_differs`. One flipped byte inside a whole bundle gives
  `sidecar_mismatch` and `zip_entry_unreadable` (CRC).
- `JoinedParts` and `stream_sha` equal the concatenation, including an empty part and 200 random seeks and reads. No
  joined file is left on disk.
- Index mode is unchanged: an index.csv match passes and a changed .mid is a `mismatch`. Without `--offline`, no
  bundle is read.

Files (all in this folder): `verify_index_hashes.py` (extended), `make_fixtures.py`, `test_offline.py`.
