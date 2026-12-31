# Research: MG-1366

- Decision: classify in `normalizeResponse`. Rationale: the single function every real adapter already calls; scripted
  test providers do not pass it, so existing scripted tests keep their inputs. Alternatives: per-consumer checks (many
  places, easy to miss).
- Decision: keep the cut-off text in `truncatedText`. Rationale: MG-1128 continuation needs it; the person can read it.
- Decision: AC-2 needs no change: MG-2153 `injectionScan` (`include/midigenesis/analysis/reference_guard.h:69`) checks
  16-note runs (`kGuardRunNotes`) and 64-byte windows.
- 2026-12-31: the decision on `truncatedText` is withdrawn; see spec.md, Clarifications of that day.
