# Quickstart: MG-3707 validation

Prerequisites: MG-3706 merged; a Release slot build through the build token. Tests use synthetic inputs under
`tests/resources/analysis/range/gate/`; none read the Lakh dataset or the owner's picks.

## 1. Product tests

```
ctest --preset agent-ninja-release -R "^analysis\.range_(gate|guard)" -j 8
```

Expected: every rule boundary (5.0% passes, 5.5% fails; exactly-floor within, floor + 1e-9 beyond), C10 inside/outside
handling, unknown → 0, byte-identical record reruns, AUC and C equal hand values on the planted 20-item example, sealed
picks refusal, and the guard refusing an ungated range profile on every guarded path while funk, industrial and
industrial-v2 paths behave as before.

## 2. Real run (after MG-3706's profiles exist; inputs in MidiGenesis-tmp)

1. Write and score the C0-C10 variants of the three sets (MG-3706 `studio range variants`, MG-3703 batch).
2. `studio range coverage` from the per-rotation bounds and the per-file values.
3. `studio range gate` without agreement → commit the record (state `pending` or `fail`).
4. When Music has sealed the picks: `studio range agree`, then `studio range gate --agreement ...` → commit the new record.
5. Only a record with `verdict: pass` and the matching profile sha256 unlocks the target guard.
