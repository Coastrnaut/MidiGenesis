# Contract: scripts/r6/<eNN>/analysis.py

`analyze(ctx) -> dict` (see result.md). ctx: entry (fields), mode, mock, seeds, root, out_dir, fixture_manifest,
fallback_active, methods_refused, `studio(config, program, args, request=None, timeout=300) -> (exit, envelope)`,
`exclude(unit, reason)`, `log(note)`. Programs: midigenesis_ws, midigenesis_studio_core (studio CLI only).
An analysis reads recorded LLM data only through scripts/r6/corpus/loader.py.
