# Preflight (MG-1188)

- Files in the five folders: 164 (moved-before.txt), including the MG-1184/1185 fixtures added under
  tests/governance/r8 on this branch.
- Registration paths (`mg_ledger registration-paths`, 25): none under the five folders. Tracked `*frozen.json`: none
  names them.
- Hash lists: tests/fixtures/pins-manifest.json registers by path the sha256 values inside
  tests/governance/r8/mg965_reconciliation.tsv, recorded_history.cmake, resources_digests.cmake and
  tests/journeys/r6/goldens/*.txt (also named in .gitattributes). MG-1187 owns tests/fixtures/, so these five files stay
  at their paths (spec Clarifications) with `file ... hash-pin` rows in engineering-allow-list.tsv and a README in
  each old folder naming the new folder. 159 files moved.
