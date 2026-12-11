# RC1 sections: consistency check of Methods, Limitations, Related Work and the reading guide

Status: non-writer review, research, 2026-12-11 EST, on research/paper. Doc-only: nothing built, run or sent; no token;
0 USD. No existing file was edited.

Subject (line numbers are those of the files as read for this check):

- M = `docs/lab/paper/v2/rc1-methods-draft.md` (367 lines)
- L = `docs/lab/paper/v2/rc1-limitations-draft.md` (289 lines)
- R = `docs/lab/paper/v2/rc1-related-work-draft.md` (88 lines)
- G = `docs/lab/paper/v2/how-to-read-the-rc1-reports.md` (124 lines)

Exposure: outcome blind. Not opened: `rulings-2026-12-10.md`, anything under
`docs/lab/research-review-audit/steer13/`, any cells file, MidiGenesis-out, any lane log, any run output, any git log
subject, any held-out path. Besides the four files, only a file listing of `docs/lab/paper/v2/` and
`docs/lab/research-review-audit/lanes/` and lines 49-53 of `lanes/p2-check-key5-release.md` (to check a line citation)
were read. Nothing in this check is a result.

## Verdict: FAIL

Four major items (G-1, G-2, X-1, X-2), one major group on result-implying wording (L-1..L-4), and the reboot gap (section
6). Everything else is minor. All fixes are wording; no rule changes.

## 1. Names: lanes, arms, row classes, builds

| # | Sev. | Where | Problem | Fix |
|---|---|---|---|---|
| X-1 | Major | M 9, 34-36, 48, 102, 113, 315-332 vs L 35, 56, 77, 98, 169-172, 248 and G 9, 25-29, 89, 97, 107-109 | M cites `rp031-report.md`; L and G cite `rp031-report-v2.md`. Both files exist. G line 9 names `-v2` as the report the owner will see. | M: replace every `docs/lab/paper/v2/rp031-report.md` with `docs/lab/paper/v2/rp031-report-v2.md` after checking the cited section and item numbers still match in `-v2` (sections 1, 2, 5, 8, 9). |
| N-1 | Minor | M 28-29, 48, 89, 130; L 39-40 | "paid supplement (stage 2)" (M 29) equates the two; M 48 "RP-031 stage 2 and supplement" and the 4.1 heading "RP-031 stage 2 and the paid evidence supplement" treat them as two things; M 130 calls RR a "post-RC1 replication supplement". Three uses of "supplement". | M 28-29: state once what "stage 2" and "the paid evidence supplement" are and whether they are one line; use that name in M 48 and M 89. M 130: "RR-1..RR-5 (post-RC1 replication lines)". |
| N-2 | Minor | G 72-80 vs M 251-254, L 133, 195-200 | G calls a segment a "part", then quotes "line total (sum of segments)". | G 72 heading: "Why a lane that changed key is reported per segment"; G 76-77: "...those two segments differ on a setting, so the report gives the average and maximum cost **per segment**"; add "(the reports call a part a segment)". |
| N-3 | Minor | M throughout; G 72-73; L 194-200 | "lane" and "line" are both used and neither is defined. The per-segment rule (M 251) applies to a line; G 72 says "a lane that changed key". | M section 1, add: "A lane is a paid pot with its own key and cap (the frozen ring, the MIDI lane, O, P1, P2, P5); a line is one run under one protocol inside a lane (for example RR-1, T1b L3, P3 seed 33)." G 72: "a line that changed key". |
| N-4 | Minor | M 132, 134, 145 | RR uses "seed labels 31 and 32"; P3 uses "new engine seeds 33, 34"; RP-031 (M 104-105) separates request seed from engine seeds 1-5. | M 145: "new seed labels 33, 34 and onward" (or, if they are engine seeds, say so for RR too). |
| N-5 | Minor | M 188 | P5's two arms are unnamed ("the tool-use route and without"). | Give the arm names used in `lanes/p5-check.md` section 1. |
| N-6 | Minor | G 13 | G's list of closeouts omits P1 and the production batches; the owner may meet P1 figures as a scale reference (M 223-224). | G 13-14, add: "P1 is not a closeout; its numbers appear only as a labelled scale reference (`lanes/p1-scale-reference-fields.md`)." |
| N-7 | Pass | M 236-242, G 41-49, L 147-148 | Row-class names are identical in all three. | none |

## 2. Contradictions

| # | Sev. | Where | Problem | Fix |
|---|---|---|---|---|
| G-1 | Major | G 66-67 | "Each lane ran a different build (the frozen build 3190b5597, or the unfrozen 8555d5e46 for T2)". Contradicts M 48-52: most lanes share the frozen build; O, P2 and P5 use the optimised 65bcd68d7; P1 is labelled "65bcd68d7 + p1-stream patch". Also states a run fact ("ran"). | G 66-68: "Lanes were designed for different builds (the frozen 3190b5597; the reserve build 8555d5e46 for T2; the optimised 65bcd68d7 for O, P2 and P5; P1 as its field list records), and they differ in settings, key and spending pot." |
| G-2 | Major | G 69 | "the reports never pool or compare lanes". Contradicts M 297-298 and L 130-132: comparisons a lane's own section allows are permitted (lane O's F vs O; the production-batch halves, descriptive). | G 69: "the reports never pool lanes, and compare them only where a lane's own section allows it (lane O's F vs O, and the two halves of the production batches, descriptively)". |
| X-2 | Major | M 244 vs M 275-276; L 156-157 vs L 174-176; G 60 | "Classes 3-7 are never imputed" sits beside "in RP-031 these cells count 0 under ITT". A reader sees a contradiction. | Add one sentence in M section 5 after line 244 and point L 157 and G 60 to it: "RP-031's registered ITT rule scores a cell in classes 3-7 as 0; that is the registered scoring rule, not imputation, and those zeros are shown apart in tables T2b and T4b." |
| C-1 | Minor | G 83-85 vs M 252-256, G 76-77 | G says the median "is used for costs"; M and G section 4 give mean and maximum USD per cell. | G 83-85: "used for adherence and, where a report says so, for costs; the closeouts give mean and maximum per cell". |
| C-2 | Minor | G 18 vs M 28-33 | G: the ruling covers "the runs on the release-candidate build (RC1)". M: the ruling covers RP-031 stage 1 and stage 2; other lines are exploratory under their own protocols, and several ran on unfrozen builds. | G 18: "you ruled that the RC1 freeze runs (RP-031 and its supplement) are **exploratory**; every other paid line of the window carries the same label under its own protocol". |
| C-3 | Minor | G 115-121 vs L 25-29 | G 115-117 calls the 400 USD study "the only planned place where a claim firmer than 'exploratory' could be made", then G 119 says it is not confirmatory. L says plainly it is exploratory. | G 115-117: "That next study, capped at 400 USD, is planned as a pre-specified exploratory study; a firmer claim would need the new owner decision described below." |
| C-4 | Minor | R 69-71 | "RC1 is registered" holds only for RP-031 (the Holm family); T1/T2 have an analysis plan, the closeouts are process facts. | R 70: "RP-031 is registered but labelled exploratory by owner decision, and the other RC1 lines are exploratory by protocol". |
| C-5 | Minor | R 86-87 vs M 278, G 101-102 | R: "report cost from provider token counts"; M and G: billed USD from the wire logs, booked beside. | R 86: "report billed cost from the provider's logs, with the booked worst case beside it, and not to pool...". |
| C-6 | Minor | L 230-231 (cites `review-closeout-shells.md` T-7) vs M 241, G 48 | "a class 6 first attempt stays the record; a later complete attempt is listed" implies a stopped-mid-cell cell can have a later attempt, while M and G say class 6 is never resent. | L 230-231: add "(a later attempt can exist only under a written ruling, for example after a host interruption; it never replaces the record attempt)". See section 6. |
| C-7 | Pass | Pooling (one O + P2 row), per-segment five settings, ITT definition, $2 floor, key rules | Consistent across M 259-260, M 209, L 131-132, G 69-70; M 251-254, L 120-122, G 74-80; M 108, L 169-170; M 268-271, L 142; M 75-85, L 190-193. | none |

## 3. Duplicated text that should live in one place

| # | Where | Fix |
|---|---|---|
| D-1 | M 54-62 and M 66-68 state P1's build twice. | Delete M 66-68. |
| D-2 | M section 9 (items 1-11) repeats L1-L11 in short form. | Replace M 311-341 with: "Limitations are set out in `docs/lab/paper/v2/rc1-limitations-draft.md`." Keep the citations in L. |
| D-3 | Per-segment rule in M 251-254, L 133-135 and L 194-200, G 74-80. | Keep M section 5 as the paper's copy (it already cites notes 002/003); in L 119-123 and L 190-193 cite "M section 5" instead of restating the five settings. G stays as the plain-language version. |
| D-4 | Row classes in M 233-244 and G 41-49. | Acceptable (G is the plain version); both already name note 001 section 1.2 as the one home. No change. |
| D-5 | G 25-31 repeats M section 9 items 5-7. | Acceptable in a reader guide; once D-2 is applied, G 25-31 should cite L4, L6/L7 and L11 rather than the report's section 9 only. |

## 4. Terms used but defined in none of the four

| Term | First use | Fix |
|---|---|---|
| S0 | M 191, 204, 268 | M section 6, line 264: "S0 is the share's spent value logged just before the line's first send". |
| room / room rule | M 116, 239, 264 | M section 6: define room once for all lines (it is only defined for P1/P2 at M 268). |
| ENDED mark | M 192, 205 | "the lane's logged end line (for example 'P2 ENDED' with S0, final S and spend)". |
| E63 rule | M 107 | "the E63 brief-adherence rule (attributes checked on realised notes, `scripts/experiments/prompt_attributes.json`)". |
| MDE | M 112 | "minimum detectable effect (MDE)". |
| Newcombe method 8 vs 10 | M 112-113, 142; G 87 | One clause in M: "two published ways of computing a paired-proportion interval; the registered method is named per line". |
| Holm family; Hodges-Lehmann | M 110-111 | Short glosses in M 4.1 ("Holm: multiplicity correction over the three tests"; "Hodges-Lehmann: median paired shift"). |
| k* | M 52 | Spell out or cite the protocol line that defines it. |
| M-batch list; batch M3 | M 171, 174; L 101 | "the lead's 20-brief MIDI-lane list (`midi-lane-studies-protocol.md` A3)"; say what M3 is. |
| C-formula check; key-room floor; reserve limit | M 239-240 | Point to M section 6 for each. |
| frozen ring | M 30, 125; G 13 | M 4.2 heading line: "the frozen ring: the frozen-build paid lines run one at a time on key 3 (key 5 after release)". |
| cell vs row | M 233 "(row, song)"; G 38 | Use one word; G 38's definition ("one brief, one seed, one setting") is the clearest; copy it into M 233. |
| per-protocol | M 108; L 160 | "per-protocol: only cells that reached a model outcome". |
| MGL | M 95-96; R 17-25 | "MGL, the product's text score language". |
| record attempt | defined M 233-234; used in L 229 | Pass. |

## 5. Sentences that state or imply a result or run fact

| # | Sev. | Where | Text (short) | Fix |
|---|---|---|---|---|
| L-1 | Major | L 148-150 | "They fall late in the window, so they hit the arms and lines that run last (... arm C, which is the first of the four compared arms to be hit ...; in lane O, the O-min rows skipped for cap priority)" | "If such rows occur, the fixed order puts them late in the window, on the arms and lines that run last (in RP-031 the C2 and variance blocks, then arm C, the first of the four compared arms in that order; in lane O, any O-min rows skipped for cap priority)." |
| L-2 | Major | L 175-177 | "late stops fall on arm C first ... Because stops near the end fall on arm C first (R-2), the net push is expected to be against C" | "if late stops occur, the fixed order puts them on arm C first; in that case the net push would be against C, and only tables T2b and T4b show where any zeros fell." |
| L-3 | Major | L 252, 254 | "Every paid line ran on one Windows machine." / "the provider window has closed" (the window closes Sat 2026-12-12 23:59 EST, after this draft's date) | "Every paid line was designed to run on one Windows machine." / "and the provider window ends Sat 2026-12-12 23:59 EST." |
| L-4 | Minor | L 194 | "The key rule changed during the window." | Acceptable as a rule fact (`CLAUDE.md`); add "(the rule, not any line's run)". |
| G-3 | Minor | G 30 | "Several runs were added or changed while they ran" | "Several lines were added after their parent line or the registered study started, and the key rule changed during the window (`surplus-options/README.md`; `CLAUDE.md`, 'Paid key switching')." |
| M-1 | Minor | M 219-221; L 122, 125 | P1-a / P1-b segments and the "65bcd68d7 + p1-stream patch" label are process facts recorded during the line. Not outcomes, and already marked "outside the design"; keep, but L 125 should add "as recorded during the line". | L 125: "...a build the P1 field list, fixed during the line, labels ...". |
| R-1 | Pass | R whole file | Literature figures only; nothing about RC1 results. | none |
| R-2 | Minor | R 69-70, 87-88 | Doubled phrases: "directly: no committed source." and "has no committed source: no committed source." | R 70: end the sentence at "directly." R 88: "...denominator has no committed source." |
| R-3 | Minor | R 1-13 | No "exploratory, not evidence" label, no exposure statement, no date, unlike M, L and G. | Add the label line and a one-line exposure statement in the M/L form. |
| G-4 | Minor | G 57 | Cites `lanes/p2-check-key5-release.md`, "line 51" (correct today, line 51 is the censored-rows row) | Cite "section A3" for a stable reference. Also map "censored" to a row class (class 4 if refused before dispatch, class 6 if cut after dispatch) in G 56-57, L 141-155 and M 272-273; no file says which. |

## 6. Written before the two host-reboot events

All four files predate both host reboots. None mentions an operational pause for a host restart, a cell cancelled by a
reboot, or the rerun of never-sent cells at the end of a lane or ring. Nothing is added here; these are the places that
would need a mention (each citing the governing ruling by section, once research may cite it):

| File | Lines | What would need a mention |
|---|---|---|
| M | 40-42 (hard stop) | A reboot pause uses window time; "not run (time)" may follow from it. |
| M | 233-244 (row classes) | Which class a "cancelled (host reboot)" cell takes: never dispatched (rerun as attempt 1 later, not a resend), dispatched with no result (class 6, never resent), or not reached before the stop (class 5). Record-attempt rule for each. |
| M | 245-246 (balance line) | Where a reboot-cancelled cell sits in the balance line. |
| M | 251-254 (per-segment rule) | Whether a reboot alone starts a new segment (by the five-setting rule it does not, unless a setting changed). |
| M | 280-285 (tail alarms, no resend) | A third kind of pause: "operational pause (host reboot)", logged with stop and restart times; the no-resend rule for in-flight cells. |
| M | 289-292 (closeout reports) | "start and end times and pauses" should name operational pauses and end-of-lane reruns. |
| M | 125-147 (frozen ring order) | Never-sent cells rerun at the end of the ring move out of planned order. |
| M | 327-330 (order and drift; one host) | Reboots as a disclosed host event (or in L once D-2 is applied). |
| L | L6, 147-162 | A reboot is another source of rows lost or moved late; not random in time. |
| L | L7, 174-178 | End-of-ring reruns change arm order; could shift which arm late stops hit. |
| L | L8, 194-200 | Rows before and after a reboot differ in time even within one segment. |
| L | L9, 213-220 | Wall time of a cell that spans a pause must exclude or flag the pause. |
| L | L10, 226-243 | End-of-lane reruns of cancelled cells; distinction between first send of a never-sent cell and a resend; T-7 later attempts (see C-6). |
| L | L11, 252-256 | One host, now with two restarts disclosed. |
| G | 41-49 (class table) and 51-58 | Plain words for "operational pause" and "cancelled (host reboot)", and which class each becomes. |
| G | 58 ("429 is only a pause") | Add: a host reboot is also a pause, logged; it never switches keys. |
| G | 101-104 (what reports will give) | Pauses and their reasons listed with times in EST. |
| R | 80-85 (reliability) | Optional: no committed source on reporting host interruptions in API studies; say so if mentioned. |

## 7. Summary of fixes per file

- M: X-1, N-1, N-3, N-4, N-5, X-2, D-1, D-2, D-3 (cite), section 4 definitions, G-4 censored mapping, section 6 rows.
- L: X-2 pointer, C-6, D-3, L-1, L-2, L-3, L-4, M-1, G-4 censored mapping, section 6 rows.
- R: C-4, C-5, R-2, R-3.
- G: G-1, G-2, G-3, G-4, N-2, N-3, N-6, X-2 pointer, C-1, C-2, C-3, section 6 rows.
