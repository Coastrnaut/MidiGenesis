# Quickstart: MG-928

```text
midigenesis_ws studio validity paraphrase-audit --briefs tests/fixtures/r6/main/briefs --sidecars tests/fixtures/r6/main/sidecars --paraphrases tests/r6/metamorphic/briefs --json
  -> outcome clean, paraphrases 240, set.set_matches true
midigenesis_ws studio validity plan-fields --a a.mgl --b b.mgl --json   -> per-field same/flip
midigenesis_ws studio theory key --batch --inputs list.json --estimator kk --mode notes_only --json  -> one row per input
midigenesis_ws studio theory key --batch --inputs list.json --estimator as --json   -> exit 2 key.unknown_option
ctest --preset agent-ninja-release -R "^(core\.r7_paraphrase_audit|core\.r7_plan_fields|cli\.r7_paraphrase_audit|core\.r7_key_batch|cli\.r7_key_batch)$"
```
