# Research: MG-1282

- Decision: refuse up front rather than use `\\?\` long paths. Rationale: SQLite, the Qt store opener and std::filesystem
  each need long-path support (machine-wide LongPathsEnabled plus a manifest); the product cannot guarantee it.
- Finding: MG-1139's `stagingDepth` assumed a 26-character backup folder name; `backupFolderName` gives 28
  (`20261201T123456789Z-0123abcd`). In the 2-character window the staging tree was placed beside a target whose
  deepest file then crossed the limit, which matches the gate's measured 118..124 failures.
- Finding: when the temporary folder is also too deep, `stagingParent` fell back to the target folder and the export
  failed midway; the refusal replaces that fallback.
- Decision: the bound is a function of the request (assets, renders) and both candidate staging parents, computed
  once; the same function decides the staging parent, so the check and the actual layout cannot disagree.
