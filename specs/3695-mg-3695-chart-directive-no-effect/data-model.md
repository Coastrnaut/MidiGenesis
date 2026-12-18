# Data model: MG-3695

## Diagnostic

| Field | Value |
|-------|-------|
| code | `chart.directive.no_effect` |
| severity | warning |
| phase | read |
| span | the SOUND or PROGRAM line |
| message | `warning: SOUND writes nothing into the MIDI (a preview setting only)`, or `warning: PROGRAM writes nothing into the MIDI (no program change)` |

## Check report

`rules` is `mgchart-check/6` for CHART 3. CHART 1 stays `mgchart-check/3` and CHART 2 stays `mgchart-check/4`.
