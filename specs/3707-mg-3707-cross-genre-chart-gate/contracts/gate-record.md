# Contract: `mg.range_gate/1`

Fields: [data-model.md](../data-model.md). Rules a reader can rely on:

1. Sorted keys, LF, trailing newline, 6-decimal shares plus integer counts: equal inputs give equal bytes.
2. `verdict` is `pass` if and only if `robustness == "pass"` and `agreement.state == "pass"`.
3. `profile_sha256` is the manifest sha256 of `analysis.profile.range-<genre>-v4`; the guard compares it exactly.
4. The record holds no title, reason, per-song pick, Lakh path, md5 or per-file row.
5. `rules.amendments` lists dated amendment files (`amendments/NNN.md`) in force; empty at first.
6. A failed record stays committed as a report; a new profile version gets its own record beside it.
