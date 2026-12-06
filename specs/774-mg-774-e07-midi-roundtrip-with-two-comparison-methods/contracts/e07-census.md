# Contract: E07 analysis result (MG-774)

- `outcome` in support | contrary | not_estimable; support needs every census unit observed and
  `secondary.drop_report.unreported == 0`; contrary lists every unreported difference (unit, kind, track, count).
- `primary`: `{metric, estimate (exact / notes), notes, exact, n_units, mde: "not_applicable: ..."}`; no p, no interval.
- `secondary.paths`: `{export: {...}, decompile: {status: not_estimable, reason}}`, X8 plans first in their lists;
  `secondary.recorded`: not_estimable with the missing sources when the corpus is absent.
- DEVIATIONS (module constant) names the RP-169 U1 MusicXML deviation; the runner writes it to deviations.md.
- Studio calls only: `--help`, `export --format package`, `snapshot`.
