# Research: MG-4920

- `keyVerdictNotesOnly` compares a modal target by root and note set with an estimate that `estimateKeyWith` takes from 24 major and minor keys: it can't match, so the verdict is always `violated` (or a tie).
- Readers: `promptAdherence`, the plan check, `findings`, the key recheck of a revision (prints the estimate only). Through the plan check: the autonomous loop, which skips a null `pass`.
- `section.key_estimate` in `structure_adherence.cpp` compares on its own, with the same fault.
- A null `pass` already means "did not run" (MG-3519). Decision: reuse it. Alternative: a new status; rejected, each reader would need it.
- `findings_check.cpp` K2 pins `violated` for D dorian: it stays for V1 and gets the new value for V2. No other test or fixture asks for a mode here.
