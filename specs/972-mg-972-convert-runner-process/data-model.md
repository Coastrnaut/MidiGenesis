# Data model: MG-972

- **Planted root** (per case): `docs/lab/round6/experiments-r6.md` (fixture registry, `{Exx}` replaced by entry sha256),
  `docs/lab/engineering/rounds/round6/claim-table-rules.md` (copy, unless rules=false),
  `scripts/experiments/validated_methods.json` (three planted methods, unless validated=false),
  `scripts/experiments/eNN/{analysis.py,_common.py}` (fixtures e90-e97), `tests/fixtures/r6/manifest.json`, `song.json`,
  then the frozen file by `freeze.py --write`; optional `bin/release/{midigenesis,midigenesis_studio_core}`, optional
  `docs/lab/engineering/rounds/round6/evidence-build.json` (schema midigenesis.r6.evidence_build.v1 from
  `midigenesis --version --json`, with overrides `source_commit`, `fixture_set_sha256`, `release.<field>`), optional git
  commit (fixture identity, dates 2026-12-01T00:00:00Z).
- **Assertion id**: `<prefix>-NNN` per case (RN runner, MGT method gate, RP raw p, WB wrong build, BR bin root, CT claim
  table, RH changed hash, NR null report, TL test lists); a `FAIL <id>: <message>` line per failure.
