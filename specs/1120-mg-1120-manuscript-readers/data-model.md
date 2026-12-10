# Data model: MG-1120

- **Base results** `tests/r6/paper/drift/fixtures/base-results.json`: `{ "base": <40-hex>, "drift": { "clean": {pass, counts}, "planted": {pass, caught, benignPassed}, "unmarked": {pass, counts} }, "tables": { <table id>: <sha256> } }`.
- **Marker finding**: `{ file, line, kind: "r6:table"|"r6:num", id, section }`; any finding under an `## Appendix` heading (or in the topic-3 file) fails.
