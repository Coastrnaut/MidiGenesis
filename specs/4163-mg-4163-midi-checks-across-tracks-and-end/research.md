# Research: MG-4163

Refutation attempt on fb5dd0b012 (the base of this branch): none of the four is cured.
- validate.cpp:99 `LastEnds lastEndByPitch;` inside the track loop: memory per track. Real.
- findings.cpp:380-385 looks for `n.start >= wantEnd` only. Real.
- smf.cpp:956-972 makes one part per channel with "name chN" and writes no report line. Real.
- smf.cpp:707-726 keeps tempo changes at their tick with no line; meters (754-766) and keys (811-814) inside a bar do get one. Real.

Decisions:
- Cross-track overlap is a new code, always a warning: `score.overlap` with OverlapPolicy::Reject is an error, and turning cross-track overlaps into errors would fail songs that pass today (gate, compile at compiler.cpp:1384, mutations). Alternative: reuse score.overlap (rejected: changes errors).
- Channel 10 left out: GM drum sounds are one-shot.
- One-bar ring-out: a held last chord or cymbal is normal; more than a bar is a longer song.
- Split line only for format 1 and 2: format 0 is read per channel by definition.
- New import lines are open notes (isOpenNote), so every reader that already shows open notes shows them as notes; validate learns to print notes.
- CHART: src/analysis/chart_analysis.cpp reads analysis.h metrics; no metric reads validate, findings or import lines (grep of `diagnostics` in src/analysis: analysis.cpp only sets `passed` from errors).
