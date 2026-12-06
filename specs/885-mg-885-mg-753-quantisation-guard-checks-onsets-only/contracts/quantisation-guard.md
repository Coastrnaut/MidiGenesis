# Contract: quantisation guard versions (MG-885)

| Guard | Selected by | Note off-grid when | Report field |
|-------|-------------|--------------------|--------------|
| V1 (default) | default options | onset or end is not a multiple of PPQ/4 and not a multiple of PPQ/6 | none |
| V2 | `quantisationGuard = V2` | onset is farther than PPQ/16 ticks from every PPQ/4 and PPQ/6 grid point | `quantisation_guard: "v2_onset_pre1"` |

`pre/1` onset snap helper: input tick and PPQ; output the nearest PPQ/4 or PPQ/6 grid point within PPQ/16 (inclusive,
PPQ/4 first on a tie) or no value. Scope flags and precedence are those of MG-753 FR-023/FR-018.

Seam metrics: always V2; seam reports carry `cadence_quantisation_guard: "v2_onset_pre1"`.
