# Rules: how a claim, a check and a test count are worded

Applies to every sentence in the papers, the README, the guides and a release note that reports a check, a test count or a
result. From RP-492, RP-698 and RP-709.

1. A passed check is reported as that check only. It is not evidence that the music is better.
   Why: integrity, replay and lock results were read as musical results. From: RP-492 c308, c404.
2. A claim names the raw result or committed record behind it, the build and the settings.
   Why: one version number can hide different engines or settings. From: RP-492 c399.
3. For a source, say which of these holds: copy held, edition checked, stated by the author, read by us.
   Why: a complete reference list does not show support. From: RP-492 c395.
4. A row without a result names its later run, or says there is none.
   Why: an empty row was read as a null result. From: RP-492 c398.
5. Before a finding is applied to a result, name the metric that the finding is about and the metric that the result
   reports, and check that they are the same.
   Why: a true finding about a secondary detector was applied to a registered primary with the same score, and a valid
   result was called empty for an afternoon. From: rulings §176, withdrawn by §184 (2026-12-12).
6. Every test count says which kind it is: registered (exists in the build), observed (passed in a named gate at a named
   commit) or conditional (skipped without a device, a person or a provider).
   Why: registered counts were read as passes. From: RP-698 CX016-0161.
7. Test counts and their growth are not evidence of new behaviour. Say what the test checks.
   Why: helper targets raise the count. From: RP-698 CX016-0159, CX016-0160.
8. Round each shown number once, from the full-precision value. Never round a number that was already rounded.
   Example: 0.207473 is shown as 0.207. Rounding first to 0.2075 and then to 0.208 is wrong.
   Why: rounding twice changed a printed interval limit in the first T1 report. From: RP-709 i43612, i44205.
9. One rounding rule: a value exactly halfway goes to the even last digit (half-even), as Python's `format` and C++
   fixed formatting do it. Example: 0.125 to two decimals is 0.12. The lane closeouts use half away from zero, as
   their own fixed rule says (`exploratory-closeouts-deviation-001.md`); they keep it, and a number taken from them is
   rounded again from the unrounded source, not from the closeout.
   Why: two report rules disagreed, and half-even is what the table writers already do. Research decision of
   2026-12-12, reversible. From: RP-709 i44245.
10. A verdict uses the unrounded value. If the shown value equals its decision threshold after rounding, print more
    decimals beside it and say on which side it lies. Example: 0.050004 at three decimals is "0.050 (at the
    threshold; 0.050004, above 0.05)". If a p value is within 1e-12 (relative) of its threshold, or a BCa endpoint's
    position is within 1e-9 of a whole number, call it threshold-adjacent and print a higher-precision value beside it.
    Why: a reader cannot tell which side a rounded value is on. From: RP-709 i7202; `v2/deviation-log.md` line 56.
