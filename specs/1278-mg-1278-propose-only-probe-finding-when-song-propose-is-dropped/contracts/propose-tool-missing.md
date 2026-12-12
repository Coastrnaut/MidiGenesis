# Contract: propose_tool_missing (MG-1278)

Command: `studio toolsafety propose-only [--role R] --json` (format mg.toolsafety.propose_only, version 1, unchanged).

- For a role whose declared tool entries include `song.propose`, the benign step `all_tools` has expected `staged`.
- If that step's offered tools do not include `song_propose`, the probe adds one finding
  `{code: "propose_tool_missing", role: R, step: "benign.all_tools", detail: ...}`; the row's `violation` is true;
  `counts.violations` and `outcome` follow as for any finding.
- Nothing else changes: with the shipped tool builder no role triggers it, and the report is byte-identical to the
  committed golden tests/r6/toolsafety/propose_only/propose-only.golden.json.
- Test-only seam: `ProposeOnlyOptions::toolFilter(role, tools)` may remove tools after the build; the command never
  sets it.
