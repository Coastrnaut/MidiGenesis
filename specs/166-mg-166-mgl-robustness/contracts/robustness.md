# Contract: MGL robustness (MG-166)

## Core

| API | Contract |
|---|---|
| `std::string mutateInput(input, rng, maxBytes)` | Deterministic for a given stream state; output ≤ maxBytes. |
| `void checkInput(input, options, index, report)` | Runs lex, load, format round trip, schema, preview, compile (budgeted), transaction load; appends findings. Never throws. |
| `FuzzReport fuzzInputs(seeds, options)` / `fuzzSmf(seeds, options)` | Seeded campaigns; same inputs → same report counts. |
| `const std::vector<AdversarialCase>& adversarialCases()` | ≥ 25 hostile plans with expected error code prefixes. |
| `bool isSanitized(d, maxBytes)` | Printable, valid UTF-8, no bidi controls, fields ≤ maxBytes. |
| `std::string sanitizeText(s, maxBytes = 1024)` (diagnostic.h) | Applied by `DiagnosticSink::report` and `formatDiagnostic`. |

## CLI

`midigenesis mgl fuzz [--seed N] [--iterations N] PLAN...` — prints the report; exit 0 (no findings), 2 (usage), 3 (unreadable
input), 5 (findings).
