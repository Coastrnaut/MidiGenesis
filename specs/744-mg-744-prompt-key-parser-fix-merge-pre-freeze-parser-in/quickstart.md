# Quickstart: MG-744

1. `git merge-base --is-ancestor 4effd7d0 HEAD && echo ok`
2. `ctest --preset windows-msvc-release -R "^(core\.prompt_key|cli\.prompt_key_bare|cli\.prompt_key_default|cli\.prompt_key_flat)"` -> 4 pass.
3. Read docs/lab/engineering/rounds/round6/parser-inputs.json; every `merge_commit` passes the ancestry check.
