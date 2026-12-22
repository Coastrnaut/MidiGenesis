# Contract: conflict audition

- Core: `ws::conflictAudition(staged, key)`; errors `ws.merge.audition_key`, `ws.merge.audition_none`.
- Dialog controls: `mergeHearConflict` ("&Hear this conflict"), `mergeAuditionPlay` ("Pla&y / pause"), `mergeAuditionSwitch` ("S&witch sides"), `mergeAuditionStop` ("St&op"), `mergeCompareBase` ("Compare with b&ase"), `mergeAuditionStatus`. Every mnemonic in the dialog is unique.
- Side labels: "current" | "base", "incoming"; suffix " (absent in <side>)".
- No-note row text: "This conflict has no notes to hear."
- Stop and release: another row, Merge, Cancel or closing the dialog.
- Writes: none.
