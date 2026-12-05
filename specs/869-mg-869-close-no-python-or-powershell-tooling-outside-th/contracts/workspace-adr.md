# Contract: mg_repo_check workspace-adr

`mg_repo_check workspace-adr [--root DIR] [--adr PATH] [--sources PATH] [--self-test]`

Same as the retired scripts/workspace_adr_check.py (MG-317 contract specs/317-mg-317-workspace-adr/contracts/
adr-structure.md): `ERROR <rule>: <text>` lines then `FAIL: <n> violation(s)` (exit 1);
`workspace_adr_check: OK (<a> alternatives x <c> criteria, <s> sources, <o> ownership rows)` (exit 0);
`ERROR cannot read input: <message>` (exit 2). Relative --adr/--sources paths resolve against the current directory.
