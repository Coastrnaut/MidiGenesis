# Data model: MG-570

## Gate manifest (input, written by run-gates.ps1)

`feature`, `run_id` (YYYYMMDDTHHMMSSZ), `source_revision` (40 hex), `worktree_dirty` (must be false), `kind`,
`environment`, `steps[]` (`name`, `command`, `exit_code` 0, `log` repo-relative path, `log_sha256` 64 hex).

Required step groups: configure; build-release; test-release; core-configure; core-build | core-build-release (command
contains `--preset windows-msvc-core-`); core-test | core-test-release (command contains `ctest --preset
windows-msvc-core-`).

## Registered test list (ctest-list output)

```text
revision: <40 hex>
# comment lines
[windows-msvc-release]
<test name per line>
[windows-msvc-core-debug]
...
```

## CI run record (input from gh or --ci-json)

`{"runs": [ {databaseId, headSha, status, conclusion, createdAt} ], "run": {databaseId, headSha, status, conclusion,
workflowName, url, jobs: [{name, conclusion, steps: [{name, conclusion}]}]}}`

## Verification report (output)

`schema` "midigenesis.gate-evidence", `version` 1, `manifest`, `feature`, `run_id`, `source_revision`, `steps[]`,
`tests{step: count}`, `ctest_list{file, sha256, revision, presets{}}`, `ci{run_id, head_sha, status, conclusion, url,
jobs[], other_runs[]}`, `findings[]`, `verdict` ("verified" | "refused").
