# Rules: how a claim, a check and a test count are worded

Applies to every sentence in the papers, the README, the guides and a release note that reports a check, a test count or a
result. From RP-492 and RP-698.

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
