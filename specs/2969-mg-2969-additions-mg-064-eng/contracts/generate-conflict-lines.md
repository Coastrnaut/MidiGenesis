# Contract: `midigenesis generate --prompt` conflict lines (MG-2969)

- For each conflict of the compiled prompt, in order, standard output carries exactly one line `conflict: <text>`.
- Position: after the `prompt preset:` / `notice: no genre word ...` line, before the `wrote ...` line.
- Printed also with `--key`, `--tempo`, `--meter`, `--duration`, `--bars` or `--preset`.
- No conflict: no line, output unchanged.
- Exit code unchanged (0 on success); conflicts never fail the command.
- `--project`: metadata `promptConflicts` as in data-model.md.

Texts (MG-064, unchanged):
- `several keys requested; using the first (<tonic> <scale>)`
- `several tempi stated; using the first (<bpm> BPM)`
- `tempo <n> BPM is unusual for <preset> (<min>-<max>); explicit choice kept`
- `calm mood requested with a fast tempo`
- `tempo outside 40-200 BPM`
