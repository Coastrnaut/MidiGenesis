# Did a swapped engine slip into a result of ours? (group R64, 2026-12-23)

Status: method fixed before the verdicts. Reading only: no product program, build, test or provider was run.

## Question

When an engine cannot write a part in a section (for example because the part's REGISTER is under an octave), the program lets another
engine write it and gives the warning `mgl.compile.engine_fallback`. Some tools drop that warning (`false-success-mcp.md`, fault 1).
Does a result in our papers rest on a part that was written by another engine than the one named?

## Method

1. **Code.** Read the fallback and its callers at the papers' pin `f30c9b8d` and at the frozen build `3190b5597e`, from `git archive`.
   Words in the two texts are not enough: for each caller, read whether the option is on, and where the warning goes.
2. **Studies.** For each experiment that names, counts, compares, ranks or searches engines or seeds: find the build it used. The commit that
   brought the fallback decides: `git merge-base --is-ancestor` tells whether the build has it.
3. **Could it happen?** Compare the registers and section lengths used with `docs/lab/reference/catalog/engine-limits.md`.
4. **Record.** Look for a count of swapped parts or for the warning in the record that the result page names. A file outside
   `docs/lab` is opened only when a result page names it exactly. No search through a result folder.
5. **Verdict**, one of three:
   - NOT AFFECTED: the build has no fallback, or the path turns it off, or no engine writes notes in the study, or the record shows zero, or the
     registers and lengths used cannot cause it.
   - AFFECTED: the record or the inputs show a swapped part inside a number that is said to belong to the named engine.
   - CANNOT BE TOLD: the build has the fallback, the inputs allow it, and the record says nothing. What is missing is written down.
   A sentence about whole songs or whole programs ("the offline program") is not affected by a swap only because it happened:
   the swap is part of that program. It is affected when the sentence names engines.

A small script reads plans and lists the parts whose register or section length is below the measured limit of their engine. The limits
were measured in one key and with one chord row, so "above the limit" is strong evidence and no proof.

**Planted statements** (the method must sort them correctly):

- P1, true: "The fallback is younger than the papers' pin: a study on the pin cannot hold a swapped part."
- P2, false: "Every experiment on the frozen build kept a count of swapped parts in its record."
- For the script: a made-up plan with `bass_walking` in C2..G2 must be listed; the same plan with C2..C4 must not.

P1 was already likely when this was written: the word search showed the function at `3190b5597e` and not at `f30c9b8d`.
