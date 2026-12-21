# Contract: core.theme_search.returns_and_distractors (MG-3046)

Command: `mg_core_tests theme_search_distractors_check`

- Prints every hit (track, voice, family, type, start) and every oracle problem.
- Exit 0 with `theme_search_distractors_check: OK (<hits> hits, 3 returns, 6 distractors, 3 planted runs rejected)` only when:
  the oracle has no problem on the planted song; the report JSON is identical on a second run; each planted run (inverted
  return removed; retrograde replaced by a transposed copy; rhythm-altered return reordered) yields at least the expected
  problem.
