# Contract: CLI parameter integrity (MG-653)

## midigenesis preview ID [--param K=V[,K=V]] [--seed N] [--start-bar N] [--bars N] [--strict] [--manifest FILE.json] [--out FILE.mid] ...

| input | exit | output |
|---|---|---|
| value not a complete finite number, empty, duplicate name, item without `=` | 2 | `error: --param item '...' ...` |
| unknown name | 5 | `[registry.unknown_param]` (unchanged) |
| requested value outside range | 5 | `[registry.param_range]` |
| fractional value for an integer or round-down parameter | 0 | stderr `warning: [cli.param_rounded] parameter 'NAME' = R is not a whole number; using E` |
| same with `--strict` | 5 | `error: [cli.param_rounded] ...`; no MIDI, no manifest |
| `--seed/--bars/--start-bar` malformed | 2 | `error: --NAME ...` |
| `--seed/--bars/--start-bar` fractional | 0 | `warning: [cli.option_rounded] option '--NAME' = R is not a whole number; using E` (5 under `--strict`) |
| value whose effective value is not the default, with output equal to the default output (a rounded value keeps `rounded`) | 0 | `warning: [cli.param_no_effect] parameter 'NAME' = R has no effect on this output (same as default D)` (also under `--strict`) |
| `--manifest` path not writable | 3 | `error: ...` |

Stdout keeps the existing `preview ...` line; with any `--param`, one line per entry follows:
`param NAME requested=R effective=E action=A`.

## midigenesis generate
`--seed`: whole-number option rule above (`cli.option_rounded`, `--strict`). `--tempo`: complete finite number, else exit 2.

## Exit codes
Unchanged table: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation, 6 generation. No new code.
