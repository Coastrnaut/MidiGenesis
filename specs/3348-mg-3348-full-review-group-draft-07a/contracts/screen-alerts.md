# Contract: `studio screen --alerts` and `mg.screen.alerts/1`

`studio screen --references REFS --score SONG [--threshold X] [--mode M] --alerts --json` adds `result.alerts`
(`mg.screen.alerts/1`, see data-model.md) with stage "studio screen". Without `--alerts` the result is unchanged.

Alert text: `"<source>: song <track> bars A-B (ticks S-E) matches reference <source> <track> bars C-D (ticks S-E);
feature: <features>; reference set: <n> source(s) (<label> (<provenance>), ...); threshold <value> (<status>); stage
<stage>"`. An unlocated passage reads `song <track>, passage not located (<reason>)`.

Errors from the builder: `screen.alert.report` (not a screen report), `screen.alert.stage` (stage empty, longer than 64
bytes or with control characters). Exit codes are those of `studio screen`.
