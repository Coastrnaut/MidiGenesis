# B46: consolidated Limitations draft for the manuscript (RC1 and post-RC1)

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead. Nothing was built, run, sent or committed, and
no existing file was edited. No sealed-set path was opened, listed or searched.
**Outcome-blind.** This draft states no RC1 outcome, adherence value, rank, interval or count derived from results. It
uses process facts and rulings only. Where a source holds a result (rulings §29, §36 ruling 3, §38's cluster count,
t1-report.md), it is cited by section only.

## 0. Where the current section is (docs/lab/paper/manuscript.md at 05f1cd502)

| Line | Heading or block |
|---:|---|
| 1103 | `## 8. Limitations` |
| 1105 | `### 8.1 Threats to validity` |
| 1109 | **Construct validity.** (X3, X6, X7 symbolic metrics; metrics read the plan; no oracle beyond registered) |
| 1120 | **Internal validity.** (X2 ceiling, X4, X6/X7 unlogged runs, X8 analysis timing) |
| 1126 | **External validity.** (one machine, one build, template prose, one fixture author, X8 development prompts) |
| 1130 | **Conclusion validity.** (small n, no sample-size analysis, X6/X7 shared-preset dependence) |
| 1136 | **Simulated reviews.** |
| 1139 | `### 8.2 Listed limitations` (items 1-19) |
| 1196 | item 19: `**[RC1 SLOT J, empty: limitations that appear only in the RC1 run outputs.]**` |
| 1200 | `## 9. Claims not made` |

Related lines outside Section 8: :8-16 (Status: "no human participants and no listening"; "exploratory and
descriptive"), :892 (6.1 "Every RC1 result is exploratory"), :909-927 (Slots E and H), :931-949 (Table 11).

## 1. Proposed placement

- Keep 8.1 and 8.2 items 1-18 as they are. They cover the pinned-build X1-X8 work.
- Replace 8.2 item 19 (SLOT J) with one line: "19. **RC1 and the later exploratory lines:** see Section 8.3."
- Add a new `### 8.3 RC1 limitations` with the text in section 2 below, after 8.2 and before `## 9`.
- Items marked **[after T6]** need a run status or record that exists only after T6 (earliest Sun 12-13, b13 §2).
  They hold no result value; they name what to fill.
- Two consistency edits elsewhere, both **[after T6]**: (a) the Status line (:9) says "no listening"; if the O4 owner
  listening runs, it becomes "no human participants beyond one blind owner listening session". (b) Slot E (:909-915)
  and Slot H (:924-927) take the b38 E31 wording, as §46 already rules.

## 2. Draft text for Section 8.3

### 8.3 RC1 limitations

RC1 is exploratory. Each limitation below holds whatever the results are. Section 8.1 still applies to every
symbolic metric used in RC1.

**Design**

1. **Exploratory by owner decision.** The owner ruled on 2026-12-09 that the freeze and its runs are exploratory. No
   RC1 result confirms a claim, and the registered grades stay outside the main text.
   <!-- source: manuscript.md:892 (6.1); rulings §25 (ii) labels; owner 2026-12-09 12:05 EST (RC1 exploratory) -->
2. **One frozen build.** All RC1 offline entries, RP-031 and the paid supplement ran on the frozen build 3190b5597.
   Later lines ran on other builds: T2 on the reserve build 8555d5e46, O and O-min on 65bcd68d7, and the E32
   re-analysis on a writer fix (c268946b9). Each is labelled by build and never pooled with RC1.
   <!-- source: rulings §25, §28, §30, §39, §47; deviations.md item 37 -->
3. **Development material, not a withheld set.** The tuning prompts and the MIDI-lane briefs were written by the
   project's research session, an AI agent of the same model family as the model under test, which knew the
   hypotheses. Wording that favours one arm cannot be ruled out, and its direction is unknown.
   <!-- source: manuscript.md:12, :1273-1276; b15 F20; rulings §42 (O-min label "on development briefs") -->
4. **Entries are not independent.** They share one build, one host and the same fixtures. E13 and E56-E58 read the
   same regenerated corpus, whose census was known before analysis. E11's pools are engine seeds of one plan. E31's
   album briefs are built from 24 songs, and neighbouring briefs share 5 of 6 songs.
   <!-- source: b40 §2 rows E11, E13, E56-E58, L43; rulings §42 note 1; b37 item 42 -->
5. **Order and load confounds.** In R-2 the low and high effort cells ran after the medium cells, so drift is
   confounded with effort. R-3 ran in three segments, and two M1 MIDI songs ran inside its pause. Offline entries ran
   beside paid lines and Round 8 agents; timing entries were moved to a quiet window after E15's third attempt timed
   out under load.
   <!-- source: b40 §3 rows R-2, R-3 (SPLAN §2.3); rulings §20.8, §37; b37 items 12, 13, 19 -->
6. **Arms that do not differ as registered.** In E31, arms B and C realise the same songs and both carry a bible, so B
   equals C by construction; the registered shared-bible contrast cannot be produced. In the later O line, O changes
   several settings at once and cannot isolate one cause, and the song context in role turns can differ between O and
   O-min.
   <!-- source: rulings §42 note 3, §27, §39 caveat; b38 §0; b40 L35, L37, L39 -->
7. **One model per provider, one route per line.** Paid lines used one pinned model id (`claude-opus-5-5`, as listed
   on 2026-12-09) and one route and template per line. Results may not hold for other models, versions, routes or
   effort settings.
   <!-- source: manuscript.md Table 11 item 35 (:947); b15 F21 -->

**Measurement**

8. **Metrics are guards, not quality.** Every RC1 metric is symbolic and product-defined, and none is validated
   against listeners. Several read the plan rather than the notes (Section 8.1). They show whether output stays in a
   band, not whether it is good.
   <!-- source: manuscript.md:1109-1119; 8.2 item 16; CLAUDE.md research rule "metrics treated as guards" -->
9. **Symbolic only.** All outcomes are computed from MGL and MIDI. No audio feature is measured, and MIDI export drops
   the chord map, motifs, planned energy and track roles that some metrics read.
   <!-- source: manuscript.md 8.2 item 16 (:1180-1189) -->
10. **One General MIDI render.** Listening excerpts are rendered with FluidSynth and one SoundFont (FluidR3_GM). The
    renderer is an untested confound for symbolic music. Levels are matched by RMS, not by BS.1770 loudness; LUFS is a
    logged guard only until the method is checked against the standard.
    <!-- source: rulings §34 (listening packet defaults), §44; b25 "Gaps found" and (1) RMS row -->
11. **One listener.** The only listening is one blind session by the system's owner, who built the system and knew two
    builds were compared. It reports counts only, with no test, and 45 s excerpts do not test form, endings or
    whole-song structure. It is not evidence about listeners in general. **[after T6: whether the session ran, and its
    excerpt counts as planned.]**
    <!-- source: b25 (2) proposed wording and short form; b37 items 32, 47, 48; b15 F25 -->
12. **Fields not recorded.** Turns per role loop, the role on each send and a budget-token counter are not in the run
    records. T2's reduced caps are therefore inferred from wire-log dispatch values and treated as an upper bound, with
    a sensitivity row without them.
    <!-- source: rulings §35, §37 (§35 update), §41; b40 L33, L34 -->

**Analysis**

13. **Newcombe interval mislabel.** The stats library and its C++ port compute Newcombe's method 8 (plain phi) under
    the label "method 10", and their test and the Round 8 oracle repeat the same formula, so neither could catch it. No
    RC1 registered entry calls the function; the paired-binary entries use exact McNemar. The one affected interval,
    the post-RC1 T1 study, is re-reported under true method 10, and later lines report method 10 with method 8 beside
    it.
    <!-- source: rulings §36, §38 (§36 update), §40; b11; b18; b37 items 35, 43 -->
14. **A validity guard stopped one entry.** E52 is not_run because its registered guard refused the cluster bootstrap:
    the data have fewer clusters than the method's validated minimum. No estimate is reported. No general check
    compared each method's minimum with the planned n before sealing.
    <!-- source: rulings §38; b37 item 36; b40 L29 (flagged, no requirement) -->
15. **Not run and not estimable parts.** E43, E63 and E32 part 2 were declared not run before the runs. E32's frozen run
    is not_run (analysis_error); its re-analysis on a corrected writer is reported beside it, never as a frozen-build
    result, and a later rerun would be exploratory. E31's primary, its link-based secondaries, A's order percentile and
    the diversity check have no source on the frozen build, so claim C18 is not evaluated in RC1. **[after T6: the
    final list of not_run entries, including any quiet-window failure and E15 attempt 4.]**
    <!-- source: manuscript.md :913-915, :924-927; rulings §25, §29 (status only), §37, §42, §46, §49; b38 §0, §3 -->
16. **No-source cells are not zeros.** E31's summary writes 0 for an arm with no values (`meanOr0`). We report those
    cells as "no source", from the per-cell nulls, never as 0 or "no effect".
    <!-- source: rulings §46; b38 §0 code fact -->
17. **Multiplicity.** The 17 registered primaries are Holm-adjusted at round level (m = 17) and remain exploratory. E31
    stays in the family at p = 1, which keeps m at 17 and is conservative. Secondaries are adjusted by BH within each
    entry, as the registry says; one registration text says Holm, and the registry governs. The many descriptive
    secondaries still invite selective reading; only the primaries are cited in the summary. The later exploratory
    lines are not part of the registered families.
    <!-- source: manuscript.md :909-912; b38 §1; rulings §46 (multiplicity); b15 F18 -->
18. **Definitions fixed during the runs.** Some analysis rules were fixed after runs began but before the values they
    govern were read: the arm C cell rule for route failures, the attempt and refusal rules (G1-G5), the T2 field map
    and the corrected reduced-cap rule. Two exposures are disclosed: one agent's screen showed one stage-2 cell's
    metric fields, unrecorded, and T2's per-attempt commit counts were read while T2 ran; no rule changed after either.
    <!-- source: rulings §20 (outcome-blindness), §20.6, §34, §35, §38 (§35 note), §41; b37 items 14, 45, 46 -->
19. **Intention to treat and missingness.** A refused or failed plan counts as 0 in arm C. A provider refusal before
    any answer is missing data, with a sensitivity row that counts it as 0. Arm C vs B per protocol is not estimable,
    because no arm B cell has a plan. The results depend on these registered and ruled definitions.
    <!-- source: rulings §20.6, §20.7, §34 G3-G4 -->

**Process**

20. **Deviations.** The deviation log grew during the runs. Owner-approved changes include the pinned model id instead
    of a live selection, arm C admitted on measured cost, extra exploratory paid cells, MIDI lines on an unfrozen build,
    the release of held corpus entries and the E32 re-analysis. Each is listed in Table 11 with its item number.
    **[after T6: deviations added during or after the runs.]**
    <!-- source: deviations.md items 32-41; item 42 (74acb434b), items 43-45, item 46 (main ca639d7ac); manuscript.md :931-949 -->
21. **Drivers changed after protocols froze.** T2's pinned driver was replaced twice (a spend read, then a rerun
    option) and T1b's once, and the key-switch matcher was widened mid-lane. Research diffed each change; none altered
    what was sent, the caps or the order.
    <!-- source: rulings §23, §30, §32; b40 L22 (flagged, no requirement); b37 items 27, 29 -->
22. **Stale operator-log fields.** From 2026-12-09 21:37 the operator log's concurrency field repeats one start-time
    value, and early entries name the paid line at their start only. Paid lines that overlapped each entry are taken
    from room.log and the MIDI run logs instead. The same log prints result fields beside process fields, so
    outcome-blind checks read the per-entry process files. **[after T6: the per-entry overlap list.]**
    <!-- source: b37 items 22, 41; rulings §20.9 (b), §24; b40 L47, L48 -->
23. **Key switches and attempt-2 reruns.** The evidence lane rolled from key 1 to key 2 once. On T2, key 2 refused
    rows 3-24 for credit before any token; the matcher missed this and the driver went on row by row. By the owner's
    rule all 22 rows were rerun as the same cells on the next key as attempt 2, which replaces the protocol's "not
    rerun" rule; a cell's outcome is its last attempt that reached the model, and attempt 1 stays in the log.
    **[after T6: any later switch and rerun count per line.]**
    <!-- source: rulings §20.2, §31 (and update), §32 (updates 1-3), §34 G2, §45 item 1; b37 items 28-30; CLAUDE.md "Paid key switching" -->
24. **Booked cost differs from billed cost.** The spend ledger books worst cases, and the key ring and the share book
    failed results differently. We report billed cost from the wire logs, with booked-not-billed amounts beside it.
    Ring spend alone understates billing.
    <!-- source: rulings §20.5, §31 (c), §34 G5, §45 (cost) -->
25. **Lost or overwritten attempts and false stops.** Earlier R-5 D1 rank attempts wrote the same folders as the final
    run and were overwritten. R-3 had one 39 s false stop, and T2 one false stop with nothing sent; both came from
    driver process checks.
    <!-- source: rulings §3b, §23, §20.8, §30; b37 items 12, 17, 27; b40 L23-L25 -->
26. **Readiness gaps known before the freeze.** E31's `auto log` fault was on record in a fixture and an equivalence
    note before the freeze but was not carried into the entry text or the readiness matrix. No readiness step ran
    every arm end to end or checked that registered arms differ on the build.
    <!-- source: rulings §49; b40 L39-L41 (flagged, no requirement) -->

**External validity**

27. **One host; same-host recomputation is not reproduction.** Every RC1 run used one Windows PC. Step W recomputes the
    reported numbers on that PC with the same frozen binaries; it checks repeatability, not independence. **[after
    T6: status of the Linux and macOS legs.]**
    <!-- source: deviations.md items 38-40 -->
28. **Narrow material.** Thirty tuning prompts and twenty MIDI-lane briefs, written by one agent, in Western popular,
    jazz and art idioms. Nothing is known about other briefs, styles or traditions.
    <!-- source: rulings §27 (briefs 2-20), §34 O-g; manuscript.md 8.2 item 9; b15 F20, F21 -->
29. **No people and no production use.** Apart from the one owner session, no listener, musician or producer took
    part, and no use inside a DAW was tested. The render is inspection audio, not a production sound.
    <!-- source: manuscript.md :9; b25 (2); b15 F25 -->
30. **Later lines are outcome-informed.** T1b, T2, RR, O, O-min, plan16k and any E32 rerun were designed or changed
    after earlier results were known. They are exploratory pilots for design input, not evidence for the paper's
    claims.
    <!-- source: rulings §25 (ii), §27, §39, §42; b40 §4 header "exploratory, not evidence" -->

## 3. Counts

| Group | Items | Need **[after T6]** |
|---|---:|---:|
| Design | 7 (1-7) | 0 |
| Measurement | 5 (8-12) | 1 (11) |
| Analysis | 7 (13-19) | 1 (15) |
| Process | 7 (20-26) | 3 (20, 22, 23) |
| External validity | 4 (27-30) | 1 (27) |
| **Total** | **30** | **6** |

Plus two consistency edits outside Section 8, both [after T6] (section 1).

## 4. Checks for the research lead before use

- Item 17's last sentence ("the later exploratory lines are not part of the registered families") is read from b40 §4
  and the multiplicity registry's RC1 scope; confirm against `multiplicity_registry.json` before use.
- Item 20 cites deviation items 42-46, which are on main, not yet on this branch's deviations.md (it ends at item 41).
- Item 28's "twenty MIDI-lane briefs" follows §27 (briefs 1-20) and §34 O-f (40 pairs, 2 seeds); confirm for M0-M4.
- Nothing here states an RC1 outcome. Keep E32's re-analysis value, T1's interval, E52's cluster count and T2's commit
  counts in their source rulings.
