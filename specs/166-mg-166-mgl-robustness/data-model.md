# Data model: MG-166 MGL robustness

- **FuzzOptions**: seed, iterations, maxMutations (1..4), maxInputBytes (64 KiB), caseSeconds (20 in tests), maxNotes (20000),
  maxDiagnosticBytes (1024), compile flag.
- **FuzzFinding**: kind (exception | timeout | unbounded | unsanitized | roundtrip), stage (lex | parse | format | schema |
  preview | compile | transaction | smf), index, detail, input (≤ 4 KiB).
- **FuzzReport**: cases, parsed, compiled, refused, maxCaseSeconds, findings; ok = no findings.
- **AdversarialCase**: name, text, expect (error code prefix or empty).
- **sanitizeText(s, maxBytes)**: `\xNN` for C0/DEL/invalid UTF-8 bytes, `\u{XXXX}` for bidi controls, `...` when clipped.
