# Contract: parser-inputs.json

R6-230 copies `prompt_key_parser_fix.decision` + `merge_commit` and `prompt_tempo_parser_fix.decision` +
`merge_commit`/`commit_checked` into evidence-build.json and refuses the freeze when either decision is missing or a
`merged` commit is not an ancestor of the freeze commit.
