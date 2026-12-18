# Quickstart: MG-3478

From the slot root (build through the build token, as in CLAUDE.md):

```text
ctest --preset agent-ninja-release -R "^evidence\.r7_selfcheck$" --timeout 900
```

Expected: `r7_selfcheck: OK`, 9 of 9 planted documents equal, plus the MG-3478 cases: census, check and by_construction
results without interval and MDE pass; contrast and weightless results fail with "E35: result without interval".

Stored verdicts: copy each `MidiGenesis-out/rc1/offline/<run>` to a temporary folder, run
`mg_evidence selfcheck --phase post --root <repo>` on the copy with a copied-out binary, and compare with the stored
`selfcheck.json`; hash the stored folders before and after (evidence/stored-verdicts.md).
