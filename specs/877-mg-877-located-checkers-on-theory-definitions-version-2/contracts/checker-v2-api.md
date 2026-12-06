# Contract: checker API, definitions version 2 (MG-877)

- `checkVoiceLeading(passage, VoiceCheckOptions{definitionsVersion = 2})` applies V5-V8, V11, V13; version 1 output
  is byte-identical to today's.
- `checkCadences*(..., CadenceOptions{definitionsVersion = 2})` applies V8 to resolution checks; version 1 unchanged.
- Performed input: `inputKind = performed` requires `preprocessing = "pre/1"`, else `Result` error with field
  `preprocessing`.
- CTest `core.r6_theory_v2_checkers` prints `r6_theory_v2_checkers_check: OK (12/12 labels, reference agrees N/N)`.
