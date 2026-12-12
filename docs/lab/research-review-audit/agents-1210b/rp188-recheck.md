# RP-188: non-writer re-check of the manuscript and technical report fixes

Doc-only research record for RP-188 (`specs/rp-188-rc1-internal-first-draft`), 2026-12-10 (EST).
**Re-checker:** a doc-only research agent that wrote none of the b117, b123, b137, b138 or b142 edits (internal,
AI-assisted; not peer review). **Input:** research/paper 28f76ee28; `docs/lab/paper/manuscript.md` (MS, 1,909 lines,
1,909 CR = 1,909 LF) and `docs/lab/paper/technical-report.md` (TR, 2,124 lines, 0 CR), both last changed in ca2cbeb8c.
**Outcome-blind:** no run output, cells file, MidiGenesis-out folder, rulings file or holdout path was read. Where a fix
cites "rulings §N", the check is against the non-rulings sources only (`paper/deviations.md`, MS slot text, code); this
is stated in the row. No file was edited (no defect found). Register: `rp188-disposition-register.md`.

## Totals

| Item | Count |
|---|---|
| Places checked (b139 F1-F17, b133 J1-J7 and L1-L8) | 32 |
| Supported | 32 |
| Unsupported | 0 |
| Contradicted | 0 |
| RC1 slots and post-run placeholders listed | 29 (MS 26, TR 3); placeholders 29 of 29 |
| Outcome sentences | 0 |
| Fixes applied by this re-check | 0 |

## A. b139 places (fixed in ca2cbeb8c)

| Id | Place now | Claim checked | Source | Verdict |
|---|---|---|---|---|
| F1 | TR 25-29 | two evidence bodies; X1-X8 on f30c9b8d; RC1 on 3190b5597 in Sections 7, 11 | TR headings 52, 314, 631, 824, 1469, 1980 (layout); TR 633, 2007 | supported |
| F2 | TR 33-48 | R6-242 = Paper v2 claim-table item built as MG-821; REV files; P1a; bin-root manifest cddd8b152 | `docs/lab/engineering/autocreator.md:1754-1758`; `research/paper:docs/lab/research-review-audit/rev-status-2026-12-09.md` exists, 72 `rev[0-9][0-9]-*` files; TR 2007 | supported |
| F3 | TR 466-471, 1409-1411, 1446-1448; MS 1374 | the silent per-role fallback path exists at the pin | f30c9b8d: `src/orchestration/role.cpp:400` (`failWith("answer truncated at the token budget")`), `:260` (`"; fallback: "`), `melody_specialist.cpp:218-222` (Offline on `!ans.ok`), `specialist_util.cpp:162-164` (commentary Offline) | supported |
| F4 | TR 1982-1994 | CI test job on windows-2025 because four statistics tests differ by one ulp on windows-2022; X1 census registered; fixtures kept LF | `.github/workflows/windows-ci.yml:153-156` (names core.r7_stats_portable_math, core.r7_stats_power, core.r7_stats_python_rng, governance.r6_stats_parity; same on main); `tests/regression/CMakeLists.txt:94-98`; `.gitattributes:58-59`; `tests/fixtures/x1_census/hashes_v1.tsv`, `hashes_v2.tsv` | supported |
| F5 | TR 637-640, 663, 665 | rows 24 (X8), 25 (X5, X8); 23 item numbers = 1-25 minus 16, 17; items 26-28 named | `docs/lab/round6/paper-code-mismatches.md:140, 145, 233, 239, 245, 254, 262` | supported |
| F6 | TR 80, 83 | 0.970 / 0.38 at Sec 5.2; key 0.719 / 0.767 at Table 23 | `paper/evidence/literature/C01.json:111` (locator Fig. 1, Sec 5.2), `:2005-2006` (Table 23, key 0.719 and 0.767) | supported |
| F7 | TR 436 | account pool wired at `mainwindow.cpp:1344` | f30c9b8d `src/gui/mainwindow.cpp:1344` (`o.accounts = pool;`) | supported |
| F8 | TR 2008-2009 | no failed test of 2007 and 921, skipped tests in totals | `paper/v2/reproduction-C.md:62-66` (4 Release and 1 core skipped by design) | supported |
| F9 | TR 940-943 | counts removed; section ENERGY feeds `energy` only where no PARAM energy is given | f30c9b8d `src/mgl/compiler.cpp:264-266` (`if (p.name == "energy" && !in.params.count("energy"))`) | supported |
| F10 | TR 633 | X1-X8 ran on f30c9b8d | TR 25-27 and 2007 (RC1 on 3190b5597) | supported |
| F11 | TR 1549-1552, 1558-1561 | statuses dated to the first revision; E31 registered RQ18 | TR 1562 (row RQ18); `paper/experiments.md` E31 (named, not re-read for outcomes) | supported |
| F12 | TR 1834-1835 | compile step re-executable (X1, X8) | TR Section 2.1 steps 5-6 (role tasks call the model); X8 replays compiles (TR 27) | supported |
| F13 | TR 853; MS 609 | "we found no documentation that LM Studio serves deterministically" | wording states an absence; no counter-source in TR or MS | supported |
| F14 | TR 1045 | "11 of 24 within 0.05" | TR 1057 ("13 of 24 pieces moved by more than 0.05"; 11 + 13 = 24) | supported |
| F15 | TR 1876-1881 | sampler and four chaotic engines replaced after the pin; fix status not reported | commit b9fd58932 message (mg::pmath for the gaussian sampler and the four ds_* engines) | supported |
| F16 | TR 1692-1716 | code at 3190b5597: label, proposal author, first provenance only | 3190b5597 `role.cpp:265-276` (`Provenance::label`, fallback suffix), `coordinator.cpp:312-321` (`fromProvenance`: Offline or fallback -> default author), `coordinator.cpp:518-535` (`account`) | supported |
| F17 | TR 61 | the sixteenth system is SeraEdit | TR 59-61 (fifteen of sixteen read in full) | supported |

## B. b133 places (fixed in 4cd677201 and 75b5553dc)

| Id | Place now | Claim checked | Source | Verdict |
|---|---|---|---|---|
| J1 | MS 539, 565-567, 1055-1058, 1485; TR 698, 701 | deviations file has 54 items; items 53, 54 as summarised | `paper/deviations.md:278-290` (items 50-54; this branch now carries 53-54, commit 9838edc74) | supported |
| J2 | MS 1055, 1093-1096 | cap 195.00 USD from the key-4 console reading; 2.00 USD room rule | `paper/deviations.md:286-287` (item 53) | supported |
| J3 | MS 1362, 1398-1399 | lane and listening-session status dated "as of 2026-12-10 evening" | dating only; no lane fact added (b137 Notes) | supported |
| J4 | TR 22 | "Rulings §N" defined by reference to MS Section 6.1 | MS Section 6.1 rulings pin sentence (b123 #1) | supported |
| J5 | TR 46, 1412 | P1a = earlier pilot P1, not the production lane | MS 1091-1092 (P1 production lane, "not the earlier pilot P1 of Section 5.8") | supported |
| J6 | TR 2031-2033 | E26 not run; timeout mismatch not rerun; no stored timeout field | `paper/deviations.md:289` (item 54: E26 not run); MS 1745-1747 | supported (rulings §98 not read, by rule) |
| J7 | TR 1525-1527 | E31 B vs C reported as "no source" | MS 975-978 and Slot H (B equals C by construction) | supported (rulings §42 not read, by rule) |
| L1 | TR 703 | TR cites deviation 23, item 46 (7.2) and 38-40 (11) | TR 1497-1498 (item 46); TR 2017-2033 (Track A legs, items 38-40) | supported |
| L2 | MS 913; TR 1438 | Rajesh et al. 2026, Section 3 | b128 full-text check (verified Section 3); MS 1247 same locator | supported |
| L3 | TR 83, 84 | Table 23 (key), Table 2 (trained 4B, 0.580) | `C01.json:2005-2006`; b138/b133 L3 (Table 2) | supported |
| L4 | MS 1409-1410 | from 2026-12-10 main-branch builds and gates outside quiet windows | `CLAUDE.md:248-253` (owner amendment ~13:20 EST) | supported |
| L5 | MS 1535 | T1 is among the outcome-informed lines | `research-review-audit/midi-lane-studies-protocol.md:13` via b138 (rationale from earlier MG-375 / RP-031 arm B results) | supported |
| L6 | TR 2119 | Xu et al. (2026, OneFlow, arXiv:2601.12307) | MS reference list entry for Xu et al. 2026 (MS 1775 at b133) | supported |
| L7 | MS 1619; TR 1797 | 124 metrics now, 110 at the pin | `docs/metrics/metric-registry.json` count 124 = 124 entries (checked now); b138 table for f30c9b8d = 110 | supported |
| L8 | MS 731; TR 1192, 1427-1428 | `llm_song_plan.cpp:161-165` repair block; 148,284 of 156,372 = 94.8% | `docs/lab/p1/RESULTS.md:14-17` (33,109 + 40,493 + 56,566 + 18,116 = 148,284; 35,221 + 42,136 + 59,920 + 19,095 = 156,372), `:68` (94%) | supported |

## C. RC1 slots and post-run placeholders

Search: every bold bracketed marker (`**[`) in both files. Every one is a placeholder: it says what goes there and
holds no run value.

| File:line | Marker | Placeholder |
|---|---|---|
| MS 56 | RC1 SLOT A, empty | yes |
| MS 91 | post-run: arm C against arm D estimate (Slot G) | yes |
| MS 144 | post-run: any RC1 negative result | yes |
| MS 457 | RC1 SLOT B, partly filled (the filled part is the pre-run freeze record, 451-457; the marker itself is empty) | yes |
| MS 946 | RC1 SLOT C, empty | yes |
| MS 948 | RC1 SLOT D, empty | yes |
| MS 954 | T6: the one sentence fixed in rulings §79 | yes |
| MS 965 | RC1 SLOT E, empty | yes |
| MS 991 | RC1 SLOT E, E32 rows, empty | yes |
| MS 994 | RC1 SLOT F, empty | yes |
| MS 999 | RC1 SLOT G, empty | yes |
| MS 1006 | RC1 SLOT H, empty | yes |
| MS 1059 | RC1 placeholder, empty: deviations added during or after the runs | yes |
| MS 1104 | SLOT K, empty | yes |
| MS 1117 | SLOT L, empty | yes |
| MS 1224 | RC1 SLOT I, empty | yes |
| MS 1375 | RC1 SLOT J, empty | yes |
| MS 1436 | post-run: build commit and manifest sha256, whether the session ran | yes |
| MS 1448 | post-run: count of arm B cells | yes |
| MS 1481 | post-run: list of null and negative results | yes |
| MS 1487 | post-run: deviations added during or after the runs | yes |
| MS 1494 | post-run: per-entry overlap list | yes |
| MS 1501 | post-run: later key switch and rerun count | yes |
| MS 1506 | post-run: per-send reconciliation | yes |
| MS 1522 | T6: the one sentence fixed in rulings §79 | yes |
| MS 1529 | post-run: status of the Linux and macOS legs | yes |
| TR 1471 | TR SLOT 7, empty | yes |
| TR 1475 | TR SLOT 7.1, empty | yes |
| TR 1540 | TR SLOT 7.2, empty | yes |


## D. Outcome screen

Method, in plain words: every line in either file that names RC1, an E-number (E01-E63), a supplement block R-1..R-6, a
P lane (P1-P5), lane O or protocol O was listed (MS 204 lines, TR 53 lines) and read. A line counts as an outcome
sentence if it states or implies a run's grade, rate, count of passes or failures, or an effect's direction or size.
Run status (not run, stopped, timed out, segments, false stops), caps, dates, build ids and rule descriptions are
process facts, not outcomes.

Result: **0 outcome sentences** (MS 0, TR 0). Lines read closely as nearest to the line:

- MS 1374 / TR 1694-1697 (silent fallback): describes a code defect seen in the evidence build; no grade, rate or count.
- MS 1407-1411 (8.3 item 4): order, segments and a timeout under load; process facts.
- MS 1519-1521 and Table 11 row 49 (E44): analysis step hit the runner's 900 s bound; run status fixed by ruling.
- MS 1003-1005 and 1504-1506 (12.57 USD gap): spend accounting, not a result.
- MS 542-545 (pre-freeze development disclosures, e.g. a core test scoring 2 of 288 pairs, E47): development use
  before the freeze, already disclosed as deviation items 26-31; not an RC1 result.
- MS 1726 (rebuild gave different bytes for 7 of 8 tool binaries): an engineering reproducibility fact, not a run result.
- TR 1511-1513 (M-3 input "not available (E26 not run)", so O-1 gives "holds" (no link)): a rule-application note about a
  modifier input fixed by ruling before T6; it names no primary's grade.

## E. Defects and handoffs

None found. No engineering handoff (see `specs/rp-188-rc1-internal-first-draft/status.md`).
