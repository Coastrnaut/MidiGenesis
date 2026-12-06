# Contract: `studio bench run` (MG-719)

`midigenesis_ws studio bench run [--params JSON] [--out FILE [--overwrite]] --json` (also midigenesis_studio_core).
No song needed; read-only; offline; no provider; no process launches.

Params (closed): `grid` "smoke" | "full" (default smoke); `warmup` integer 0..10 (default 2); `iterations` integer
2..100 (default 10); `merge` array of 1..9 report files (earlier invocations); `out` file; `overwrite` bool.

Grids: smoke bars {8,16} x tracks {1,2}; full bars {8,16,32,64,128,256,512} x tracks {1,2,4,8,16}.

Result (`mg.bench.v1`, see data-model.md and docs/lab/engineering/rounds/round6/bench/schema.md): one stage entry for
each of mgl_compile, analyze_all, critic, export_smf, export_musicxml, pipeline per cell, plus `engines`.
With `--out` the result has `output` {format, bytes, sha256, written} and the file holds the result object.

Exit codes: 0 completed (`outcome` ok | stage_failed with `failed_stages`); 2 usage (`studio.usage.params` from the
schema: unknown grid, iterations < 2, unknown key); 3 `studio.io.bench_merge` (merge file unreadable) or
`studio.io.output`; 5 `studio.validation.bench_merge` (merge file not a bench report, or a different grid, counts or
build); 7 output exists or inside a project; 1 internal.
