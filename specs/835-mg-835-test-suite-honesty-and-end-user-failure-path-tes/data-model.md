# Data model: MG-835

## honesty-reasons.json
`{"schema": "mg.test_honesty/1", "reasons": [{"id": "...", "match": "<regex on test name>" | "program": "<file name>",
"reason": "<why the exit code may be ignored or is checked another way>"}]}`. Rules: id unique; exactly one of match or
program; reason non-empty; every entry matches at least one test; every pass-pattern test matches exactly one entry
(name patterns are tried first, then program names).

## Exit case (exit_codes.cmake)
name, command words, expected code, message regex.
