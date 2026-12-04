# MG-568 Accessibility usability test: research notes

No new external source. Registered sources reused: S410 (WCAG 2.2: keyboard operability SC 2.1.1 and visible focus SC
2.4.7 as desktop design targets), S411 (Narrator guide: start keys and scan mode named in the owner checks), S412
(Accessibility Insights: FastPass with tab stops, owner-run, FP1), S783/S784 (contrast themes, HC scripts), S785.

| Decision | Basis | Alternatives | Test |
|---|---|---|---|
| Automate W7 step 1 (keyboard only) in both shells with key events only and a pointer counter | S410 SC 2.1.1 as target; MG-539's pointer-counter pattern | Owner-only pass (slower feedback, no regression guard) | `test_keyboard_journey` |
| Soft per-step checks with a failure register that fails on new and on stale entries | "Failures tracked" acceptance; MG-315 rule that unperformed work stays pending | QEXPECT_FAIL in code (invisible to the owner) | `test_keyboard_journey`, `governance.keyboard_journey` |
| Owner checks KB1, NR1..NR5, HC1..HC3, FP1 stay pending | S411, S412 limitations: one machine and one voice, tools find only some problems | Claim the automated run as accessibility evidence (rejected) | `governance.keyboard_journey` |

Limitations:

- Offscreen key routing is Qt widget behaviour, not Windows UI Automation; no screen reader ran.
- One scripted path per shell; it shows that the path exists, not that people find it.
- Findings are tracked against owner features (MG-454, MG-530, MG-538); one finding (KJ-F8, MG-402) was fixed here.
