# Contract: mg_repo_check no-python-tooling

`mg_repo_check no-python-tooling [--root DIR] [--files FILE] [--self-test]`

Output, in order:
1. `DEFECT <file>:1 [not-allowed] Python or PowerShell file outside the allowed places` per file.
2. `DEFECT <file>:1 [stale] stale allowlist entry (<reason>)` per missing permanent file entry.
3. `DEFECT <doc>:<line> [deleted-script-in-docs] names deleted script <name>` per docs hit.
4. `DEFECT scripts/README.md:1 [readme] scripts/README.md missing` or
   `DEFECT scripts/README.md:1 [readme] does not name <path>`.
5. `ALLOWED <entry> (<n> files): <reason>` / `PENDING <successor> <entry> (<n> files): <reason>` / `RESOLVED <entry>`.
6. `no python tooling: OK (<t> files, <a> allowed, <p> pending)` or `no python tooling: FAIL (<d> defects)`.

Exit: 0 OK, 1 defects, 2 input error (unreadable doc or file list). Self-test: `no-python-tooling self-test: OK (<n>
cases)`.
