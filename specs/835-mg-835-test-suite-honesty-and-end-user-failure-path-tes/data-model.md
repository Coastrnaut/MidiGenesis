# Data model: MG-835

## honesty-reasons.json
`{"schema": "mg.test_honesty/1", "reasons": [{"id": "...", "match": "<regex on test name>" | "programs": ["<program key>", ...],
"reason": "<why the exit code may be ignored or is checked another way>"}]}`. Program key: the script file name after
`-P` for cmake, the first non-option argument for python, otherwise the executable file name (case-insensitive).
Rules: id unique; exactly one of match or programs; a program key in at most one entry; reason non-empty; every entry matches at least one test; every pass-pattern test matches exactly one entry
(name patterns are tried first, then program keys).

## Exit case (exit_codes.cmake)
name, command words, expected code, message regex.
