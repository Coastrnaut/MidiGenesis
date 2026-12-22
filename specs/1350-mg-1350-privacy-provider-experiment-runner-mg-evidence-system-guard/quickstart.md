# Quickstart: MG-1350 cap-prefix

Build (agent slot, through the token): `--target mg_evidence`. Test:

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0064\.ac01_check_capped_run_equal_uncapped_pref$"
```

Expected: `cap prefix: OK`. The script plants checkpoints in its work folder for: equal pair (pass, cap point 4,
prefix 3), digest changed at position 2 (fail, `differs`), key changed (fail), capped longer (fail, `longer`), no cap
point, cell mismatch (seed differs), damaged line, paused run, settings missing, holdout-named path (all refused), resumed and tool-loop checkpoints (refused),
cap point 1 (pass, prefix 0). See contracts/cap-prefix.md for codes.

Operator use on real records (owner or operator only, never an agent): run the two fullsong cells of one brief and seed
with and without the cap on a consented lane, then `mg_evidence cap-prefix --capped <ckpt> --uncapped <ckpt>`.
