# Contract: brief key item (MG-2040)

- Input: a brief with a key (tonic, scale) and a song.
- Verdict: `satisfied == (keyVerdictNotesOnly(requested, song).status == "met")`. The declared key never changes it.
- Actual text:
  - met or violated: `<E> (estimated from the notes; declared <K>, not used)`, or `<E> (estimated from the notes)` when
    no key is declared.
  - ambiguous: `<E> (estimated from the notes: <tie|third_poor>; declared <K>, not used)`.
  - not estimable: `not run: the key <why>` plus `; declared <K>, not used` when a key is declared.
- MCP: `evaluate.adherence` description says "key against the key estimated from the notes (the declared key is shown
  and not used)"; `brief.key` says "compared with the key estimated from the notes".
- Test: `adherence.requested_vs_estimated_key` (planted: declared D minor, notes E major, D minor brief -> not satisfied).
