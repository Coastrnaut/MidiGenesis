# Data model

- **Golden plan file** (`--step preflight` output, `key=value` lines): `classes` (comma list), `version`, `mcp_exe`,
  `server` (`|`-joined), `tests_exe`, `sessions` (`;` list), `oversized` (`;` list). Read by cmake/goldens_update.cmake.
- **Snapshot folder**: `index.txt` (one repository-relative path per line) and `files/<rel>` copies of every existing
  target file before any class runs. Written list: `written.txt` (paths the classes wrote).
- **Golden report** `mg.goldens.report/1`: schema, reason, revision (string or null), dirty (false), classes, files[]
  {path, old_sha256 (null for new), new_sha256, changed_lines, tools_added, tools_removed, tools_changed},
  changed_files.
- **Pin manifest** `mg.pins.manifest/1` (unchanged): roots, rules[{glob, class, why, property_check?}],
  files[{path, class, count, values?, property_check?, why}]; classes determinism, behaviour, input.
- **Repin dump folder**: `shas.txt` (rev-list output), `<n>.status`, `<n>.msg`, `<n>.patch` per commit index n,
  or `error.txt` (usage error text).
- **Lab plan file** (`lab-bin prepare` output, `key=value`): stage, target, qt_bin, deploy_targets, windeployqt
  (path or empty), deploy_error, capture_<i>_key/exe/start/error, plus the values finish needs.
- **Lab drop manifest** `mg-lab-bin-drop/1` (unchanged): build_dlls, build_preset, captures{key: {status, stdout |
  error}}, commit, created_utc, dirty, dirty_excludes, dirty_paths, executables, qt_deploy, schema, sha256{rel: hex},
  short_sha, stale_executables (keys sorted).
- **Parity record** tests/repo_check/parity/r6-284.json: batch, mg, note, checks[{check, tests, replaces, cases[{case,
  old{exit, defects, defects_digest}, new{...}}]}].
