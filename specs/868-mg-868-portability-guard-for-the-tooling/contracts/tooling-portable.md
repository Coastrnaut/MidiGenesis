# Contract: `mg_repo_check tooling-portable`

```text
mg_repo_check tooling-portable [--root DIR] [--files LIST] [--self-test]
```

- Scans the guarded files of the list (or a walk of DIR when no list is given).
- Exit 0: prints `ALLOWED <file>:<line> [<rule>] <text> (<reason short>)` per allowlisted hit, `RESOLVED <file>
  (temporary, <feature>)` per unused temporary entry, then
  `tooling portable: OK (<n> files, <a> allowlisted hits)`.
- Exit 1: one `DEFECT <file>:<line> [<rule>] <text>` line per hit outside the allowlist or not allowed by its entry,
  and `DEFECT <file>:1 stale allowlist entry (<rules>)` per stale permanent entry.
- Exit 2: a guarded file in the list cannot be read (`tooling-portable: cannot read <file>`).
- `--self-test`: runs the planted cases; prints `tooling-portable self-test: OK (<n> cases)` or the failing cases, exit
  0 or 1.

CTest: `governance.r6_tooling_portable` (PASS_REGULAR_EXPRESSION `tooling portable: OK`) and
`governance.r6_tooling_portable_selftest` (PASS_REGULAR_EXPRESSION `tooling-portable self-test: OK`).
