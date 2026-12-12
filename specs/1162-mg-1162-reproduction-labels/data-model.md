# Data model: MG-1162

## LegInput (`mg.reproduce_leg_input/1`, JSON)

leg_id, ran (bool), inputs_present (bool), host {os: windows|linux|macos, wsl: bool, record_host: bool, toolchain},
build {source_sha, source_tree_hash, applied_patches[], manifest_sha256}, input_set, input_manifest_sha256, log_path,
log_sha256, optional macos_build_log {path, sha256}, macos_host_record {path, sha256}.

## LegRecord (`mg.reproduce_leg/1`, canonical JSON; field names fixed by FR-008/FR-011/FR-012)

| Field | Value |
|---|---|
| leg_id | from input |
| origin_label | one of `same-host`, `WSL host and toolchain change`, `independent (verified)`, `same-team cross-platform (independence not verified)`, `patched`, `not_run` |
| outcome_label | one of `exact`, `tolerance`, `failed`, `unavailable` |
| source_sha, manifest_sha256, os, toolchain | from input (always present) |
| patch_status | `none` or `patched` |
| input_set, input_manifest_sha256, log_path, log_sha256 | from input |
| entry_verdicts | list of `{entry, verdict}`, verdict in `reproduced`, `reproduced within tolerance`, `failed`, `not reproduced` |
| entry_counts | count per verdict (all four keys, zeros included) |
| label_conflict | `yes` or `no` |
| macos_build_log_sha256, macos_host_record_sha256 | present only when given |

## ProtocolRow (`protocol.tsv`)

`leg_id<TAB>allowed_origins` (labels separated by `|`); header `leg_id\tallowed_origins`.
