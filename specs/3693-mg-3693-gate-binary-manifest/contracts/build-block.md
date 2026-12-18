# Contract: the `build` block of a gate manifest

```json
"build": {
  "compiler_version": "Microsoft (R) C/C++ Optimizing Compiler Version 19.51.36231 for x64",
  "compiler_path": "C:/Program Files/.../Hostx64/x64/cl.exe",
  "qt_version": "6.11.1",
  "preset": "windows-msvc-ninja",
  "commit": "<40 hex>",
  "clean_tree": true,
  "output_dir": "build/windows-msvc-ninja/Release",
  "output_present": true,
  "binaries": [{"name": "midigenesis.exe", "sha256": "<64 hex>"}]
}
```

- The key comes after `steps`, and before `gate_worktree` when that is present. No earlier key moves.
- `compiler_version` and `qt_version` are never empty strings.
- Readers that do not know `build` (mg_ledger record, repo_check gate-evidence) ignore it.
