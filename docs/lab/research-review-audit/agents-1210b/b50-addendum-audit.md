# b50: audit of the RC1 disclosure register addendum, items 7-52 (2026-12-10)

Scope: docs/lab/research-review-audit/rc1-disclosure-register.md, lines 510-1419 ("### Addendum 2026-12-10, part A: RC1"
to the end), at research/paper a6729d355. This is a read-only audit. No file was edited, nothing was built or run, and no
holdout-named path was opened, listed or searched. Line numbers are file lines. Each proposed fix gives old text that
occurs exactly once in the file (uniqueness checked with `grep -cF`). Where an old text wraps across a line, `⏎`
marks the line break and its indentation.

## Counts by check

| Check | Findings | Of which need an edit | Advisory only |
|---|---|---|---|
| 1. No RC1 outcome or adherence value | 7 | 3 (F1, F3 and F4, plus F2 if the PM does not accept it as process) | 3 (F5-F7) |
| 2. No custody language, no holdout-named path | 0 | 0 | 0 |
| 3. Citations exist | 2 | 2 (F8, F9) | 0 |
| 4. Owner quotes word for word, times in EST | 2 | 2 (F10, F11) | 0 |
| 5. Numbering 7-52 complete, no duplicate | 1 | 1 (F12) | 0 |
| 6. Contradictions with rulings §34-§50 (and internal) | 5 | 5 (F13-F17) | 0 |
| **Total** | **17** | **13-14** | **3** |

What was verified clean:
- **Check 2:** "holdout", "custody", "seal" and "sealed" do not occur in lines 510-1419.
- **Check 3:** all 37 nine-character shas in the addendum exist in this repository. 31 are reachable from HEAD, 3
  from origin/main (74acb434b, ca639d7ac, d411c809d), and 5 from their named branches (65bcd68d7, 8555d5e46 and
  a5e6992e2 on chore/reserve-role-tools-off; f1f4240ab and c268946b9 on round8/e32-nonfinite, whose tip is c268946b9).
  Two (78434d178, b641bbc85) are MidiGenesis-out commits and exist there, as do 358c4f95, 235d633f and dcb10585.
  About 30 file:line citations were spot-checked at 3190b5597, round8/integ-next or HEAD, and all matched: the
  real_validation.cpp, key_ring.cpp, e04.cpp, e32.cpp, stats.py, experiment_stats_proportion.cpp, test_effects.py,
  studio_stats.cpp, validated_methods.json, posthoc_genre.py, oracle proportion.cpp and golden, README.md:153, e31.cpp,
  e31/analysis.py:75, experiments-r6.md:565, round7/equivalence/e31.md:64, auto_log.json at b0e55ed88,
  midi-lane-studies-protocol.md:39-40 and t1-report.md:28 citations.
- **Check 4:** these owner quotes match their sources word for word, with matching times:
  - "Run as frozen (Recommended)", 21:44 (deviations.md item 42);
  - "for e32 go with whats receommneded", 09:22, and "Yes, append and run (Recommended)", 10:28 (item 46);
  - "Yes, approve it", 10:28 (rulings §29);
  - "restart the runs with the next key, dont lose any work", ~10:52 (§31 update);
  - "as recommended", 11:07 (§33, corrected from 11:13 in 995b0adf8);
  - "Yes, limited evidence", 11:01, and "for listening, i dont wanna spend more than 1 hour listening to songs",
    ~10:59 (protocol O, O4; the commit 63de26bfd text said ~11:00, and the current file says ~10:59, which the
    register follows);
  - "Fold into O, ~$30-100 (Recommended)", 11:04 (053bbbb6b);
  - "Tools off if ready, else 2", 11:08 (fe7489d06).
- **Check 5:** items run 7, 8, ... 52 with no gap and no duplicate. Part A is 26 items (7-24 and 35-42) and Part B is 20
  (25-34 and 43-52), as stated.

## Check 1: outcome and adherence values

**F1 (line 523, item 7): R-1 failure count stated. Edit.**
"The 63 loop_limit cells count as failures" gives the number of failed R-1 cells, which is a pass/fail count of songs.
- Old: `The 63 loop_limit cells count as failures (item 4).`
- New: `Cells that ended at loop_limit count as failures (item 4).`

**F2 (lines 664-669, item 14): per-arm plan-refusal list. Edit, unless the PM accepts it as process.**
The list is a per-arm failure rate of RC1 cells: 11 R-4 C-low refusals against none for C-high, plus "R-4 C-low's 11
charges". Rulings §4's heading already states "11/30 plan refused", so this is a policy question. If research and the PM
treat the ITT classification as process (as §4 and §23 do), record "accepted, not changed". Otherwise:
- Old: `18 rc 3 cells: 1 proposed`, together with the rest of that sentence through `stage-2 c2 P001, P009, P021, P025.`
- New: `rc 3 cells were classified by plan status: one proposed (R3-C3-P010), the rest refused (per-cell list in the lead's 09:12 classification record).`

The same decision applies to `For the 13 supplement refusals`, `R-4 C-low's 11 charges sum to` and `The 17 refused cells`
in the same item.

**F3 (lines 705-706, item 17): R-5 briefs without a plan. Edit.**
"10 briefs (P001, ...) gave rc 5 ... because they have no plan" is R-5's plan-production failure count per brief.
- Old: `` 10 briefs (P001, P011, P016, P018, P019, P021, P022, P023, P024, P025) gave rc 5 with ``
- New: `` the briefs without an R-5 plan (list in the D1 output folders) gave rc 5 with ``
- Also change the old text `ranked 20 briefs⏎      rc 0;` to `ranked the other briefs rc 0;`. That old text spans lines 704-705.

**F4 (lines 1321-1322, item 50): M3 (F arm) failure count. Edit.**
"The 11 rc 3 stops" is the F arm's song failure count. Rulings §34 also holds the per-code counts, but the register does
not need them.
- Old: `The only failure codes are provider.max_tokens and response.truncated. The 11⏎      rc 3 stops` (the line break
  falls after "11")
- New: `The only failure codes are provider.max_tokens and response.truncated. The rc 3 stops`

**F5 (lines 765-766 and 780, item 21): E32 threshold value. Advisory.**
"fold A's cross-fit threshold was k = +inf" and "graded ... with k = +inf" state an intermediate value of the E32
analysis. It is already in the public deviation item 46 and in rulings §25's heading, so it adds nothing new. No edit is
proposed. Research may choose to leave it, since the item quotes the deviation entry.

**F6 (line 1184, item 43): T1 verdict direction. Advisory.**
"The T1 verdicts are unchanged." reveals the direction (the post-RC1 T1, not an RC1 value). No limit is stated, so this
passes the brief. An optional softer wording:
- Old: `The T1 verdicts are unchanged.`
- New: `The T1 verdicts under method 10 are in §36 ruling 3 and t1-report.md.`

**F7 (lines 555-559 and the table, item 10): truncation counts per arm. Advisory.**
"R-4, 27 (26 C-high ..., 1 C-low ...)" gives truncated role answers per arm. The request table that K06 reconciliation
needs carries the arm label anyway, so no edit is proposed. A disclosure reader should know this is a process
reconciliation and not an arm comparison.

## Check 3: citations

**F8 (line 1185, item 43): wrong commit for T1's first report. Edit.**
T1's first report is 4030b3f67 (08:27:13, "T1 report (exploratory, not evidence)"). 2d3384181 (08:29) is the follow-up.
- Old: `T1 first reported 08:29 EST (2d3384181)`
- New: `T1 first reported 08:27 EST (4030b3f67; follow-up 2d3384181, 08:29)`

**F9 (line 1036, item 36): wrong pointer for E52's cluster count. Edit.**
The register says the cluster count "is in §38". §38 gives only the reason and the validated minimum ("below 12
clusters"), not the count.
- Old: `(the count is in §38 and the run record)`
- New: `(the count is in the run record; §38 gives the reason)`

## Check 4: owner quotes and times

**F10 (lines 916 and 923, item 30): wrong time for the key-switch quote. Edit.**
The register gives "~11:10 EST" for "next time we run into our spending limit for key 3 ...". That cannot be right:
- d411c809d, which added the quote to CLAUDE.md, was committed at 11:01:38;
- main's 1c5fcbf2a (11:02:29) corrected the time to ~10:56 EST from the PM's log, and main's CLAUDE.md:252 now says
  ~10:56.

The quoted words are an exact excerpt; the source sentence begins "learn the lesson from this stop and commit it to
memor and claude, ...".
- Old: `Owner, PM session, ~11:10 EST, verbatim`
- New: `Owner, PM session, ~10:56 EST (time per main 1c5fcbf2a), verbatim (excerpt)`
- Old: `owner rule ~11:10, 2026-12-10`
- New: `owner rule ~10:56, 2026-12-10`

Rulings §32 update 2 carries the same ~11:10. Research should append a dated correction line there rather than edit it.

**F11 (line 532, item 8): quote case. Edit.**
The source (rc1-supplement-block-checks.md:430) reads "Each switch is logged with its time, key label and the refused
run#, and goes into the RC1 disclosure register addendum."
- Old: `("each switch is logged ... goes into the RC1 disclosure register`
- New: `("Each switch is logged ... goes into the RC1 disclosure register`

## Check 5: numbering and counts

**F12 (lines 1414-1419): two count lines that disagree. Edit.**
The first says "Open: 9 (6 carried from b8, 3 new)" and the second says "Open: 8 (... 2 new; open 8 closed by §50)".
The first is stale. Also, open item 8 (line 1401) is listed under "New" although it is closed.
- Delete the first count line (old: `Open: 9 (6⏎carried from b8, 3 new).`, together with the rest of that paragraph and
  the `---` that follows it). Keep the second.
- Move "8. BS.1770 method check: **closed** ..." to the "Closed by this merge" paragraph, or strike it through.

## Check 6: contradictions with rulings §34-§50 and within the addendum

**F13 (lines 1301-1304, item 48): stale status after §50. Edit.**
The status still says the 48 kHz coefficient test "stays pending". §50 (b43) cleared it, and open item 8 already says
closed.
- Old: `Until then the 48 kHz` (and the rest of that sentence through `never a matching step.`)
- New: `§50 (agents-1210b/b43) found b36's method matches BS.1770-5 Annex 1 and cleared the 48 kHz coefficient test; LUFS stays a logged guard only, never a matching step.`
- Old: `Ruling:** protocol O §5 amendment O8; agents-1210b/b25; rulings §44.`
- New: `Ruling:** protocol O §5 amendment O8; agents-1210b/b25, b43; rulings §44, §50.`

**F14 (lines 1006-1008, item 35): which code produced T1's interval. Edit.**
The disclosure line says the stats library's function "affected" the T1 interval. Item 43 (and §38's update) says T1
was computed by research's own script with the same plain-phi formula, not by the library.
- Old: `The one reported interval it affected is the post-RC1 T1` (through `re-reported under method 10 (item 43).`)
- New: `Research's own T1 script used the same plain-phi formula, so the post-RC1 T1 MIDI study's interval is the one reported interval affected; it is re-reported under method 10 (item 43).`

**F15 (line 1396, open list): §50's T2 run-log facts are not carried. Edit.**
§50 (b41) needs, from the lead's process records, each T2 run's starting key, its folder suffix and the MIDI batch
beside each block. Without them these are reported "unknown". The open list does not carry this. Folding it into open
item 6 keeps the count at 8.
- Old: `6. Request times of the T2 rows 3-24 refusals, from T2-run.log (item 28).`
- New: `6. Request times of the T2 rows 3-24 refusals, from T2-run.log (item 28); and, per rulings §50 (b41), each T2 run's starting key, folder suffix and the MIDI batch beside each block, from the lead's process records (otherwise "unknown").`

**F16 (line 1399, open item 7, and the item 52 status at line 1383): §51's pre-GO check is missing. Edit.**
§51 (11:50, before this list's ~12:05 time) adds a pre-GO check that the O output folders and MidiGenesis-out/midi
hold no O-* file the real O run did not write. It also records the stray O-operator.log. This lies just outside §34-§50
but bears on open item 7.
- Old: `7. Protocol O pre-GO checks: ring contents logged, order file sha256 match, and research's check of both key-split`
- New: `7. Protocol O pre-GO checks (rulings §43, §51): no stray O-* file before the first send, ring contents logged, order file sha256 match, and research's check of both key-split`

**F17 (line 1020, item 36): duration wording. Edit.**
"exited 7 at 11:29 EST after 46 minutes" conflicts with the item's own When line: the run was 09:52:58-10:38:55 (46
minutes), then the bundle stage took about 51 more, and the exit came at 11:29:54. §38 has the same phrase, so the
fault is in the source.
- Old: `E52-r2 exited 7 at 11:29 EST after 46 minutes.`
- New: `E52-r2 exited 7 at 11:29 EST: the run took 46 minutes, the bundle stage about 51 more.`

Items checked against §34-§50 with no conflict: 19, 20, 21 (§48), 30 (§31 update, §32), 31 (§33, §43), 33, 34 (§39,
§42), 37 (§37), 42 (§42, §46, §48, §49), 44, 45 (§34, §45 and its §49 addendum), 46 (§35, §37 and §38 updates, §41),
47 (§34, §44), 49 (§34 O-g), 50 (§34 O-c), 51 (§39, §42, §47) and 52 (§43).
