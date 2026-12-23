# Contract: lint.theme.bar_sum with a theme upbeat (MG-1962)

Code `lint.theme.bar_sum`, severity warning, location and path of the THEME statement, theme subject = the theme name.

| Theme | Finding |
|-------|---------|
| no upbeat, total whole bars | none (unchanged) |
| no upbeat, total not whole bars | message and hint byte-identical to before |
| upbeat, body whole bars | none (new) |
| upbeat, total whole bars | none (unchanged) |
| upbeat, neither | "THEME M lasts B whole notes after its U upbeat, which is not a whole number of L-whole-note bars"; hint "add X (a rest or a longer last note) to fill N bar(s)" [", or shorten it to K bar(s)" when K > 0], counted on B |

`lint.theme.barline_crossing` is unchanged (it already starts counting at the bar holding the upbeat).
Surface: `midigenesis mgl validate --lint`, MCP `mgl.lint`, the planner's lint advisories; codes and rule order unchanged.
