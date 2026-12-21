# Research: MG-2207

## R1 How is a word judged unsupported?
- Decision: by effect. Remove the word (blanked to `x` of the same length) and compile again; if the reading is equal,
  and the word alone compiles to the reading of an empty prompt, the word is unsupported, unless it is a common word or
  part of the matched genre phrase.
- Rationale: the compiler reads by substring, alias table and regular expressions; any static word list would drift
  from what it really does. The effect test names exactly what is ignored ("darkness" is read, "fast" is not).
- Alternatives: a dictionary of supported words (drifts, and misses substring reads); listing every word not in a
  keyword table (names "minor", "120" wrongly).

## R2 What is compared?
- Decision: a fingerprint string of genre, preset id and fallback flag, tempo and its start/end, tempo stated/range/
  quarters-per-beat, key, duration, metre, instruments, mood, creativity, complexity and conflicts (FR-004). The quoted
  matched text is not compared, because blanking a neighbour may change a quote without changing the plan.
- Alternatives: comparing the whole plan (needs a seed and preset lookups; slower, same answer).

## R3 Where does the notice go?
- Decision: `FallbackReport.unsupportedNote` on the offline path (as `keyNote`), and one stdout line in
  `generate --prompt`. Not into project metadata or lab JSON (Clarifications).
- Alternatives: a field in the compile result itself; rejected because every compile (GUI, lab) would pay the word
  check.

## R4 Relation to MG-3110 (composer brief unused words, branch feat/g-task-runs)
- Decision: independent code in `src/ai`; MG-3110 reads briefs through the composer and is not in this base. No code
  is copied. A later refactor may let the brief check call `ai::unsupportedPromptWords`; reported to the lead.
