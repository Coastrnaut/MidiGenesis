# Contract: mg_oracle_lock command line

```
mg_oracle_lock score --base BASE.mid [--output OUT.mid] --case CASES.json --id ID [--theory-notes FILE] [--plant NAME]
mg_oracle_lock compare RESULT.json CASES.json ID [--planted] [--theory-result THEORY.json]
```

- `score` prints one result (`mg.oracle.lock.result/1`, keys in a fixed order, integers only, one line per key group)
  and exits 0 whatever the score. Without `--output` the output is missing (ruling 3).
- `compare` checks each field of the case's `expect` against the result; with `--planted` it substitutes the case's
  planted value first. It prints `MATCH <field>` or `MISMATCH <field>: expected <v>, got <w>` per field and a last
  line `oracle lock compare: <n> fields, <m> mismatches`; exit 0 when m = 0, else 1.
- `--theory-result THEORY.json` (G21): the `key.estimate` finding's `evidence.key` of `mg_oracle_theory check` output
  becomes the result's `key` field before the comparison, so the key label is compared like any other field.
- `--theory-notes FILE` writes the scope track's output notes as `mg.theory.notes/1` (one voice "scope", ppq 480,
  the base metre) for `mg_oracle_theory check FILE --profile kk`.
- `--plant lifo|overlap|set|reduce|index` (test only) switches on one deliberate defect.
- Exit codes: 0 ok, 1 internal or compare mismatch, 2 usage, 3 I/O on the base or the cases file, 5 case validation
  (unknown key, bad tick, base invalid).
- Messages: `usage: ...`, `io error: <path>: <reason>`, `validation error: <case>: <reason>`.
