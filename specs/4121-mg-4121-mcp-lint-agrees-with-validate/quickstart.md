# Quickstart: checking MG-4121

After the shared build, from the slot root:

```
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --test-dir <build>/build/windows-msvc-ninja -C Release -j 8 --timeout 900 -R "mg4121|cap_0255|mcp_mgl|mgl_lint"
```

Run `ctest -N -R` with the same regex first; an empty list is not a pass.

Expected:
- `mcp.mg4121_lint_validate.{named,fixtures,valid}`: "mgl_lint_validate_check <case>: OK".
- `backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch`: the new archived and twice cases pass, and the
  OK line names them.
- `backlog.cap_0255.ac02_mgl_lint_invalid_plan_not_ok`: unchanged.

By hand, through an MCP client: `mgl.lint` on a plan with `TRACK BASS { ENGINE no_such_engine; ROLE bass }` answers
`ok: false` with a finding `mgl.sem.unknown_engine` on that line.
