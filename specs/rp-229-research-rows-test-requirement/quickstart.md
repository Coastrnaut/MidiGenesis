# Quickstart: RP-229

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

While parked, the only check is: every implementation task in tasks.md is unticked and marked "blocked: parked until rc.2".

After unparking, each check below must pass:

1. The number of research-derived requirements equals the number of distinct requirement ids in the research rows.
2. Every no-test row has a reason.
3. A planted missing result shows as missing and a planted stale result shows as stale.
4. The check file covers every tenth row and every disagreement is fixed or explained.
5. Rows contain no status.
6. `git status --short` shows only this feature's new files.
