# b142: technical-report fixes from b139

Doc-only research agent, 2026-12-10 (EST). Applies the 17 findings of `b139-tr-review.md` to
`docs/lab/paper/technical-report.md` (TR) and, where the same fact is stated, `docs/lab/paper/manuscript.md` (MS).
Old line numbers are at e63f64930 (the TR is unchanged up to 682ffa208); new line numbers are in the working copy after
this pass. Outcome-blind: no RC1 run output, no rulings file, no holdout path read. Line endings kept (TR LF, MS CRLF;
checked with `file` and a CR count before and after). Nothing committed.

## Counts

| Item | Count |
|---|---|
| Applied as proposed | 13 (F1, F2, F3, F4, F6, F7, F8, F10, F12, F13, F14, F15, F17) |
| Applied with a change (reason below) | 4 (F5, F9, F11, F16) |
| Not applied | 0 |
| MS sentences changed | 2 (limitation 19 scope, F3; LM Studio sentence, F13) |

## Fixes

| F | TR old -> new | Change | Verified source |
|---|---|---|---|
| F1 | after 23 -> 25-29 | New "Reading guide" paragraph (b139 text) | Section layout of the TR itself |
| F2 | after 25 -> 33-47 | New "Glossary of internal identifiers" (MG/RP/R6/EP, REV-N, 10A.N-M, OD-R8-N, claims and reasons, argument node, counted link, O/M/RL/G rules, X1-X8 and En, P1a, bin-root, Track A legs) | `v2/decision-rules.md:19,60,69,115`; `rev-status-2026-12-09.md:218-230`; `p1/RESULTS.md:83`; `engineering/autocreator.md:1754-1758` (R6-242 = MG-821); TR 1945 (manifest `cddd8b152`), 1958-1965 (Track A) |
| F3 | 1657 (limitation 14) -> 1692-1716; 2.5 end -> 470-472; 6.11 -> 1409-1411; T10 caption -> 1446-1448 | Limitation scoped to both builds; one sentence each in 2.5, 6.11 and the T10 caption: exploratory counts may include offline-filled role parts, X1-X8 unaffected | At f30c9b8d: `role.cpp:319-323` (failWith), `:400` (MaxTokens refusal), `:260` (label "; fallback: "), `melody_specialist.cpp:218-222` (Offline fill on `!ans.ok`), `specialist_util.cpp:162-165` (commentary Offline), `lead_composer.cpp:540-541` |
| F3 (MS) | MS 1374 (item 19) | Heading "in the RC1 build" -> "per role, in the RC1 build and already at the pin"; added: same path at the pin (`role.cpp:400`, `:260` at f30c9b8d; Section 3.5), Section 5.11 counts may include offline-filled parts, X1-X8 unaffected. MS 339 already stated the pin path | as above |
| F4 | 1923-1931 -> 1982-1994 | Past tense for the pin; CI test job on windows-2025 (one-ulp stats tests under windows-2022); X1 census now in CI for main; `.gitattributes` keeps fixtures LF | `.github/workflows/windows-ci.yml:153-156`; `tests/regression/CMakeLists.txt:93-95`; `tests/fixtures/x1_census/hashes_v1.tsv`, `hashes_v2.tsv`; T2 rows (abe6b4e4). "limitation 10" written as "manuscript limitation 10" (MS 1332, platform dependence; TR limitation 10 is a different item) |
| F5 | 612 -> 637-640; 636 -> 663; 638 -> 665 | Rows labelled "24 (X8)" and "25 (X5, X8)"; count sentence rewritten. **Changed:** b139's "five changes without one" is true of the labels, but three of those five are items 26-28 of the same list, so the sentence names them | `round6/paper-code-mismatches.md:233,239,245,254,262` (items 24-28), `:140,145` (16, 17) |
| F6 | 57 -> 80, 83 | "Table 23" -> "Sec 5.2" for 0.970 / 0.38; "(Table 23)" moved to the key sentence | `paper/evidence/literature/C01.json:111-112` (Fig. 1, Sec 5.2), `:2005-2006` (Table 23) |
| F7 | 413 -> 436 | `mainwindow.cpp:1342` -> `:1344` | `git show f30c9b8d:src/gui/mainwindow.cpp` 1343-1344 (`o.accounts = pool;` at 1344) |
| F8 | 1946 -> 2008-2009 | "passed 2007 of 2007 ... 921 of 921" -> "reported no failed test of 2007 Release and 921 core tests (tests skipped by design are in these totals; ..." | `paper/v2/reproduction-C.md:64-66` (4 Release and 1 core skipped by design) |
| F9 | 913-914 -> 940-943 | Numbers removed: "Many X8 plans wrote energy values at 0.5 or lower, where X3 found drum output identical in isolated previews (count not recomputed from a committed result file; section ENERGY feeds the drum `energy` parameter only where no PARAM energy is given, and how many drum parts it reached was not checked)". **Changed:** the counts are committed, but only in review records (`archive/review-wave2/answers-H3.md:58`, `pl.json:82`, `evidence/literature/C16.json:1954`, "verifier recount", flagged there as an upper-bound indicator), with no result file or script, so removal was preferred; b139's "1:1" clause made precise from `pl.json:82` (`src/mgl/compiler.cpp:261-263`). C16.json and assertionoutline.md still carry the numbers (not in scope) |
| F10 | 608 -> 633 | "Every experiment" -> "Every X1-X8 experiment" | TR Section 11 (RC1 on 3190b5597) |
| F11 | 1517 -> 1550-1552; RQ01, RQ04, RQ05, RQ11 status cells | Dated to the first revision; "Blocked (provider...)" -> "Blocked at the first revision (provider...)". **Changed:** b139's "None became an RC1 entry" was dropped, because it could not be checked outcome-blind against every RC1 entry; only E31/RQ18 (already in the table) is named | TR row RQ18; `paper/experiments.md:55` |
| F12 | 1776 -> 1834-1835 | "Everything after the model's output ..." -> "The compile step after an accepted plan can be re-executed on the same build and machine (X1, X8)." | TR Section 2.1 steps 5-6; X8 replays compiles only |
| F13 | 826 -> 853; MS 609 | "LM Studio is not such a design" -> "we found no documentation that LM Studio serves deterministically" (same sentence in MS) | no source for the original assertion in TR or MS |
| F14 | 1016 -> 1045 | "no (11/24)" -> "no (11 of 24 within 0.05)" | TR 1028 (13 of 24 moved by more than 0.05) |
| F15 | 1818 -> 1876-1878; 1822 -> 1881 | Past tense at the pin, with the b9fd5893 replacement noted; "are planned" -> "were planned after the pin; their status is not reported here" | T2 last row (b9fd5893); `paper-code-mismatches.md:262` |
| F16 | 1657 -> 1692-1716 | Moved under new heading "9.2a Limitation found in RC1: silent offline fallback per role", wrapped, code cited directly with b81 as secondary pointer. **Changed:** kept number 14 so no other limitation renumbers; the item now also carries the F3 pin scope | At 3190b5597: `role.cpp:265-276` (label), `coordinator.cpp:312-321` (`ProposalAuthor::fromProvenance`), `coordinator.cpp:518-535` (`account`, label of first provenance only) |
| F17 | 37-38 -> 61 | "We read SeraEdit ..." -> "The sixteenth, SeraEdit (Gao 2026), we read from ..." | TR 59-61 (fifteen of sixteen read in full) |

## Not changed

- The TR's "limitation 14" is referenced nowhere else in the TR or MS, so moving it under 9.2a breaks no reference.
- MS limitation 10 and MS Section 5.11 needed no change beyond item 19.
