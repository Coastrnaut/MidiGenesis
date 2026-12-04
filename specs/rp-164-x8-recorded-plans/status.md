# Status: RP-164 (X8)

- Stage: done. Converge pass 1 appended T014-T015 (LOW partial: duplicate-key assertion, contract field names), both implemented; pass 2 converged. Rerun of x8_analyze.py is byte-identical.
- Analysis plan committed 582394f2 (23:53:39Z) before the first command (23:54:48Z).
- Run: 1036 commands, 0 non-zero exits, 26 s, 0 USD, no provider, no network; pinned binary hashes verified.
- Headline: 183/183 recorded plans validate and compile on the pinned build; 183/183 byte-identical reruns; roundtrip
  identical 181/183 (8 same-pitch overlap notes dropped by the decompiler in 2 Qwen tool-arm plans); census 183/183
  identical to the recorded MIDI hash (181 directly, 2 only after version-1 re-encoding; re-encoder self-check 183/183).
- Measure 5: realised LLM plans matched the tempo hint and stated key in every realised cell; ITT losses come from
  failed recorded cells (Claude 2, Qwen 44 of 118 LLM cells). Parser-only P-text missed 10/30 stated keys (fell back
  to D minor on hyphenated accidentals and some bare tonics) and the tempo hint by design.
- Checklists: requirements 16/16, research-quality 26/26.
- Independent verification (2026-12-03): sound with fixes. All ten requested fixes applied to x8_analyze.py and the
  regenerated x8-results.md/json (x8-plan.md untouched, frozen). Two consecutive reruns are byte-identical. Numbers for
  measures 1-4 are unchanged; measure 5 now reports b/c counts with one exploratory key p per LLM arm (PP, seed 2026).
