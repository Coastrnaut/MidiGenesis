# Data model: Evidence build freeze

## Evidence-build record (docs/lab/engineering/rounds/round6/evidence-build.json)

Schema `midigenesis.r6.evidence_build.v1`, UTF-8, LF, keys sorted, 2-space indent.

| Field | Type | Rule |
|---|---|---|
| schema | string | `midigenesis.r6.evidence_build.v1` |
| feature | string | `MG-769` |
| source_commit | string | full 40-hex freeze commit (the field the runner reads) |
| recorded_utc | string | ISO-8601 UTC |
| bin_root | string | `out/r6-evidence/<source_commit>` (relative to the main checkout) |
| source_worktree | string | `out/r6-evidence/<source_commit>/src` (the detached worktree, removed after the build) |
| fixture_set | object | `path` tests/fixtures/r6/manifest.json, `sha256` of the file, `set_sha256` from it |
| fixture_set_sha256 | string | equal to `fixture_set.set_sha256`; the top-level key the MG-790 self-check preflight and the reuse key already read (implement, lead decision) |
| holdout_hash_file | object | `path` tests/fixtures/r6/holdout/sealed.sha256, `sha256` of that file only |
| parser_inputs | object | `prompt_key_parser_fix` {decision: merged, merge_commit, commit_checked}; `prompt_tempo_parser_fix` {decision: merged or excluded, merge_commit or null, commit_checked} |
| checked | array | one {id, state, revision} per ledger predecessor and precondition id, sorted by id |
| supersedes | string or null | previous record's source_commit |
| binary_sha256_note | string | states that binary sha256 values are informational only |
| configurations | object | exactly `release`, `core-release`, `fp-fast-probe` |

## Configuration (configurations.<name>)

| Field | Type | Rule |
|---|---|---|
| preset | string | configure preset: `windows-msvc` (release, fp-fast-probe) or `windows-msvc-core` |
| named_as | string | `windows-msvc-release`, `windows-msvc-core-release` or `windows-msvc-release with /fp:fast` |
| configure_command | string | the command as run, tree path relative to the bin-root |
| build_command | string | the command as run |
| extra_flags | string | `""` or `CXXFLAGS=/fp:fast` |
| compile_flags | string | CMAKE_CXX_FLAGS plus CMAKE_CXX_FLAGS_RELEASE from the tree's CMakeCache.txt |
| build_type | string | `Release` |
| fp_mode | string | `fast` for fp-fast-probe, `precise` otherwise |
| qt | bool | true for release and fp-fast-probe, false for core-release |
| compiler | string | `--version --json` compiler, equal across configurations |
| engine_version | string | `--version --json` engineVersion |
| clis | array | CLI names present and checked |
| bin_dir | string | `out/r6-evidence/<source_commit>/<name>` |
| build_tree | string | `out/r6-evidence/<source_commit>/trees/<name>` |
| binary_sha256 | object | name -> sha256 (informational) |

## Freeze-preconditions record (docs/lab/engineering/rounds/round6/evidence-build-preconditions.json)

Schema `midigenesis.r6.evidence_build_preconditions.v1`: `source` (amendment 2026-12-06 Part A), `ids` [{id, why}]
with MG-890, MG-891, MG-894, MG-895. Ids may be added before the freeze; never removed without a deviation note.

## Check summary (stdout of build-check)

`{"check": "record|after-products|configurations", "outcome": "ok|pre_freeze|<defect>", "problems": [...]}` and a
final line `evidence build <check>: OK` when the outcome is ok or pre_freeze.

## State transitions

`pre_freeze` (no record) -> `frozen` (record committed) -> `stale` (build-input change after source_commit, record
check fails) -> `frozen` again (new record with `supersedes`, plus a deviation and rerun of registered entries).
