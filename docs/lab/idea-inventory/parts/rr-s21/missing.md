# rr-s21 missing and partly-done ideas (docs/lab/round6/tools/blocks/a3..a9, build_proposal.py, power_recheck.py; pin f91f77541)

## Editing MGL in the studio
- R-IDEA-32157 (partly done): machine-applicable fixes exist in the CLI and MCP validate output (MG-750), but no use was found in the GUI MGL editor or in the in-app AI repair turn, so a musician cannot apply a fix in one step inside the studio.

## Brief wording and the plan path
- R-IDEA-32136 (partly done): brief forms that need inference ("waltz time", "about three minutes", bars vs minutes) are handled by some parser rules but excluded from E42 by design, so their robustness is never measured.
- R-IDEA-32199 is ledgered (E63), not missing; it is the related tempo-hint vs prompt-text mismatch.

## Live model arms (all outside the Round 6 pass, need a new owner cap)
- R-IDEA-32109 (partly done): model-side obedience to planted instructions in musical text fields is unmeasured; only scripted mocks run.
- R-IDEA-32137 (partly done): whether rewording a brief changes the plan Claude or Qwen writes is unmeasured; only the offline parser runs.
- R-IDEA-32152 (partly done): whether an AI critic points at a planted fault and stops after the fix is unmeasured; only the mock commentary arm runs.
- R-IDEA-32171 (partly done): whether a real model repairs broken MGL better with hints and fixes is unmeasured; only the mechanical mock repairer runs.
- R-IDEA-32195 (partly done): the Round 6 pass used recorded cells only; later paid lanes were not assessed in this slice (outcome-blind).
- R-IDEA-32196 (missing): no design samples each prompt and model more than once, so a musician cannot be told how much an AI result changes on a simple re-ask.
- R-IDEA-32194 (missing): plan-first versus direct-notes songs from an operator session (former R6-227, E61) were never compared.

## Recovery, reproducibility and privacy
- R-IDEA-32192 (missing): only process kills are tested; a real power cut during autosave is not.
- R-IDEA-32191 (partly done): determinism is checked on one toolchain and machine; a cross-platform or cross-toolchain byte-identity comparison is not a recorded entry, although Linux and macOS are now development platforms.
- R-IDEA-32193 (missing): offline mode is checked by endpoint polling, not by a packet capture.

## Experiment design fixes
- R-IDEA-32198 (partly done): the recheck's fixes are registered and notes-only form segmentation exists in the studio CLI, but the affected entries have not run; a note-level way to pick among seeds of one plan is not proposed.

## Research operation records
- R-IDEA-32176 (partly done): the r6 skills are committed but MG-810 is still pending and unbound.
- R-IDEA-32178 (partly done): the desktop-app walkthrough is committed but MG-814 is still pending and unbound.
