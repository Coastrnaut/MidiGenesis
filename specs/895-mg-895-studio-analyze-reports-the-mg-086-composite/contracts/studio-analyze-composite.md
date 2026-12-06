# Contract: `studio analyze --composite [--weights NAME]`

- Without `--composite`: output unchanged (byte-identical). `--weights` without `--composite`: exit 2, `studio.usage.weights`.
- With `--composite`: existing keys unchanged plus `composite` = {profile, score, coverage, basis, source, excluded, interpretation, note?}.
- Profile: `--weights NAME` (unknown → exit 2 `studio.usage.weights`), else the song's recorded preset profile, else the default profile with `note` (legacy `profileNote` text).
- Values equal legacy `midigenesis analyze` `composite` fields for the same song and weights.
- Test: cli.r6_studio_analyze_composite.
