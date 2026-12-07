# Contract: mg_evidence bundle and lineage (MG-910)

```
mg_evidence bundle write RUN [--out FILE] [--json]
mg_evidence bundle verify BUNDLE [--json]
mg_evidence bundle compare --reference A --candidate B [--report-dir DIR] [--root DIR] [--json]
mg_evidence lineage write BUNDLE --tables LIST [--out DIR] [--json]
mg_evidence lineage query ID [--lineage DIR] [--json]
mg_evidence lineage check BUNDLE [--lineage DIR] [--json]
```

- Envelope, output and exit rules: G1's (mg.evidence.cli/1; 0 done, 2 usage, 3 io, 5 validation).
- Results: the Python documents (data-model.md); schemas `mg.evidence.bundle.write/1` ... under docs/cli/schema/
  (evidence-bundle-write, -verify, -compare, evidence-lineage-write, -check, -query).
- Errors (Python parity): bundle write: run folder missing or empty 3 `evidence.io.run`; zip64 3 `evidence.io.zip64`;
  verify: not a zip 3 `evidence.io.bundle`, no valid manifest 5 `evidence.validation.manifest`; compare: a bundle
  missing 3, missing --reference/--candidate 2; lineage write: no --tables 2, table list unreadable 3, malformed 5,
  result missing from the bundle 5; check: bundle missing 3, lineage folder missing 3; query: no record 3.
- Outcomes never change the exit code (verdict in the result), as in Python.
- Defaults: bundle write `--out RUN/bundle.zip`; compare `--report-dir <root>/out/cleanroom/compare-report`, root the
  current directory; lineage `--out`/`--lineage` the `lineage/` folder beside the bundle (query: `./lineage`).
