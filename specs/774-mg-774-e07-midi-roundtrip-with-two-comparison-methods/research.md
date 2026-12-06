# Research: MG-774 (E07)

- Decision: package export gives SMF, MusicXML and the drop report in one call (0.46 s for main-01). Alternative:
  separate `--format mid` and `--format musicxml` exports (no drop report for the SMF; rejected).
- Decision: re-import with `studio snapshot --input A.mid --out B.mid`. Checked on main-01: 1152 notes, tempo and metre
  maps identical by both methods although the bytes differ (meta events), which is why the comparison is on notes, tempo
  and metre and not on bytes.
- Decision: the decompile path is discovered from the catalog. On main no studio command decompiles; `midigenesis mgl
  decompile` exists but the runner may only call studio CLI programs. Alternative: widen the runner's program list
  (rejected: the preamble requires studio CLI only).
