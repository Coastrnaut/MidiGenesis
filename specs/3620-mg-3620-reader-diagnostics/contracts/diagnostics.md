# Contract: MG-3620 findings and outputs

## Codes

| Code | Severity | Phase | Fires when (version 1 and 2 charts unless noted) |
|---|---|---|---|
| `chart.control.outside` | warning | check | a BEND, DIP, SWELL or CC line is never placed (after the last bar, or its step is past the end of a bar) (FR-1) |
| `chart.control.ramp_past_end` | warning | check | a placed control's ramp runs past its pattern's end (FR-2) |
| `chart.velocity.not_carried` | warning | check | once per pattern: later M lines play at 100 after an `@V` at least 10 away from 100 (FR-3) |
| `chart.velocity.rest_only` | warning | check | an `@V` on an M line with rests only (FR-4) |
| `chart.mark.short_ignored` | warning | check | a `'` mark on a G or S line (FR-5) |
| `chart.number.plus_sign` | warning, or error where the reader refuses | check / read | an option written `name=+N` (FR-6) |
| `chart.dialect.funk_only` | error | read | industrial charts only: `O` in a drum row, a bracket chord in N, a mark after an M length (FR-7) |
| `chart.clear.open_end` | warning | check | CHART 3: `CLEAR a:s` with no end step (FR-15) |
| `chart.version.unknown` | error | read | a CHART version newer than the reader; reported once, at its line (FR-23) |

Version 3 charts do not fire FR-2..FR-7 (their meanings are built in, FR-12..FR-17).

## Text form (FR-8)

`<severity> <code>: line N: <message>`, for example
`warning chart.control.outside: line 12: SWELL is never played: ...`. `midigenesis midi-export` prints one such line per
finding on standard error and uses the MG-3620 text as its refusal when the first error's line has one.

## Surfaces

| Surface | Behaviour |
|---|---|
| `midigenesis_ws studio chart check FILE --dialect D --json` and MCP `chart.check` | the findings in the check result; rules `mgchart-check/3` (version 1), `/4` (version 2), `/5` for CHART 3 (later `/6`, MG-3695) |
| `midigenesis midi-export FILE --dialect D --out FILE.mid` | the same findings on standard error; MIDI bytes and exit codes unchanged |
| CHART 3 songs | timing rules `mgchart-timing/2`; score metadata `mgchart.version` "3" (FR-19) |

Warnings never change an exit code or acceptance and never hold delivery; only errors do (FR-9, FR-18).
