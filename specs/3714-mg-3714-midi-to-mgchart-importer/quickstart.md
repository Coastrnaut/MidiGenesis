# Quickstart: MG-3714

1. Build: agent-ninja-release through the build token.
2. `ctest --preset agent-ninja-release -R "^(core\.chart_import|cli\.chart_import|core\.chart_reference|core\.chart_lossless|mcp\.)"`
3. Manual: `midigenesis chart-import planted.mid --out s.mgchart` then `midigenesis midi-export s.mgchart --dialect funk
   --out s.mid`; compare with `core.chart_import`'s fixture comparison.
Expected: all pass; reruns byte-identical.
