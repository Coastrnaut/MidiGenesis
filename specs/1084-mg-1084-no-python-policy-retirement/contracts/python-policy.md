# Contract: `mg_repo_check python-policy`

Inputs: `--files <tracked-file list>` `--tests <ctest json-v1 listing>` `--exceptions <tsv>` `--census <tsv>`
`--retirement <tsv>`. Reads only those files; never runs git, Python or the network; never walks holdout paths.

Output: one line per finding `<kind>\t<path or test>`, sorted; summary line `python-policy: N findings`.

Exit: 0 no findings; 1 findings; 2 unreadable or malformed input.

Self-test (`governance.r8_no_python_selftest`): fixture inputs with one planted item per kind; passes only when exit
is 1 and every planted item is named.
