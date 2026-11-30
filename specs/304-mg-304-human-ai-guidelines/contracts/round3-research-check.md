# Contract: scripts/round3_research_check.py

```
python -I scripts/round3_research_check.py [--feature MG-304|...|all] [--root DIR]
```
- `--root` (default: repository root) lets the self-test run the checker on a temporary copy containing
  `docs/research/sources.json`, `docs/round3/research/*.md` and any paths the doc references.
- Exit 0 and a final line `round3 research <ID>: OK (<summary>)` per feature; exit 1 with one `ERROR <ID> ...`
  line per violation and `FAIL: N violation(s)`; exit 2 on unreadable input.
- Common rules: document exists; required sections `## Scope and non-goals`, `## Sources`, `## Method`,
  `## Evidence status`, `## Limitations`; Evidence status contains the marker sentence
  "No statement in this note is observed MidiGenesis user evidence."; no forbidden observed-evidence phrase;
  every cited `S###` exists in the register; every cited S310..S349 source lists the feature in `informs` and has
  non-empty `method`, `alternatives`, `test`, `locator`, `access_date`, `verification_level`; every profile-required
  source is cited; every `MG-NNN` in feature columns is in MG-302..MG-581.
- Profile MG-304: rows G1..G18 per data-model.md.
