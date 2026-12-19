# Research

- Decision: diagnose at build time (Builder), where verbatim notes and lanes are known and diagnostics are collected;
  every caller (chart check, exports, MCP) already lists the builder's problems. Alternative: in writeSmf (rejected:
  it returns bytes only, no diagnostic channel).
- Decision: classify through the existing expand table (message text -> code), as every builder remark is.
- Source of zero-length notes: only verbatim (TAKE) notes; pattern notes under 5 ticks are dropped by the writer's
  same-pitch trim (chart_smf.cpp soundingGroups). The v1 400 charts have no TAKE lines (checked), so the census is
  expected to be 0.
