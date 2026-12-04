# Contract: sealed.sha256

Path: `tests/fixtures/r6/holdout/sealed.sha256`. UTF-8, LF line endings, ends with exactly one LF.

```text
<64 lowercase hex>  <relative path>     (72 lines, sorted ascending by path, Python string order)
set <64 lowercase hex>                  (last line)
```

- Relative paths are relative to `out/r6-holdout/`, forward slashes, no `..`, no leading `/`, no drive letter.
- Exactly 30 paths `briefs/brief-NN.md`, 30 `sidecars/brief-NN.targets.json`, 12 `songs/song-NN.mgl`; every brief has the sidecar with the same NN.
- No duplicate path; no duplicate hash.
- `set` = sha256( "\n".join(file_lines) ) with no trailing LF in the hashed text.
- Any deviation fails `governance.r6_holdout_sealed` with a message naming the defect.
