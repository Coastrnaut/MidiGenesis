# Data model: MG-866

- **Parity record** (`tests/repo_check/parity/mg-866.json`): `{batch: "MG-866", mg, note, checks: [{check, tests[], replaces[], cases: [{case, old: {exit, defects, defects_digest}, new: {...}}]}]}`; schema as read by `batch-parity`. Every check has a `current-tree` case.
- **Registration line** (`<build>/repo_check/registrations.txt`): `<ctest name>\t<subcommand>`.
- **Job** (R6-277): id, cwd, argv, stdin file; result `<work>/results/<id>.out|.err|.rc`.
- **Hash file** (`tests/fixtures/r6/holdout/sealed.sha256`): 72 `<sha256>  <path>` lines sorted by path plus `set <sha256>`; unchanged.
- **Sidecar** (`main-NN.targets.json`): schema `midigenesis.r6.brief_targets.v1`; rendered with `json.dumps(indent=2, ensure_ascii=False)` + LF; unchanged.
