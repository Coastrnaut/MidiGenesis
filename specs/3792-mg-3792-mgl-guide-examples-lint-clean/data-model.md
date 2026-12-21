# Data model: MG-3792

- **Guide example**: document (path), block number (1-based among complete blocks of that document), plan text.
- **Result**: findings (rule, severity, line, message), skipped rules. Clean = both empty.
- **Planted example**: a clean guide example plus one added sustained pad sharing a band; expected finding
  `lint.band.sustained_overlap` with both track names in its message or subjects.
