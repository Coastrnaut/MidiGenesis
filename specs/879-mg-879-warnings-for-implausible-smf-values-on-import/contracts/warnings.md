# Contract: MG-879 warning lines

`describeImportWarning(w)`: `<code> at track <N> tick <T>: value <V>; <message>` (N = track index + 1) or
`<code> at end tick <T>: value <V>; <message>` when track is -1.

- `midigenesis validate F.mid`: `warning <describe>` (stdout), exit unchanged.
- `midigenesis_ws import F.mid --into D`: `warning: <describe>` (stdout); `--json`: the string in `warnings`.
- `midigenesis_ws studio ... --input F.mid`: `warning: <describe>` (stderr) and in `warnings` (JSON).
