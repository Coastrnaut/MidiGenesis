# B46: consolidated Limitations draft for the manuscript (RC1 and post-RC1)

**Revision 1, 2026-12-10 (EST), doc-only research agent.** Brought current with rulings §50, §53, §56, §57, §62, §64,
§65, §66, §67, §68 and b70 part 4. Added items 31-39 in a new group, "Added in revision 1". Marked items 10, 15, 18, 24
and 30 as updated or superseded in part, with a pointer to the new item; their original text is kept. Section 3 counts
are updated. Still outcome-blind: §55 (the T2 result) was not read, and no value from it, from a glimpse or from any
result file appears here.

**Revision 2, 2026-12-10 (EST), same agent.** Item 37 now states E44's not_run of record and the owner-approved
analysis-only rerun (§69). Added item 40, the silent offline fallback after a truncated role answer (§70). Total 40.

**Revision 3, 2026-12-10 (EST), doc-only research agent (b90).** Applied the outcome-free proposals of the R19-17
register (`b76/r19-17-limitations-register.md`): section 0's line map refreshed; items 2, 8, 11, 19, 27 and 29
reworded or extended; items 41-44 added (route B, corpus gap, model drift, negative-results reporting rule). Change log:
`b90-r19-17-apply-log.md`. Still outcome-blind. Total 44.

**Placement, 2026-12-10 (EST), doc-only research agent (b99).** Placed in manuscript Section 8.3 (31 items, renumbered;
items 18 and 32 merged, items 24 and 35 merged), with item 33 as manuscript 8.2 item 23. Items 1, 8, 9, 11, 19 and
42 match 8.2; items 15-17 are covered by Slots E and H; item 40 is dropped in favour of 8.2 item 19 (newer, with the
U and L bounds); item 38 was reworded to match Section 10.3. Log: `b99-fix-log.md`.

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead. Nothing was built, run, sent or committed, and
no existing file was edited. No sealed-set path was opened, listed or searched.
**Outcome-blind.** This draft states no RC1 outcome, adherence value, rank, interval or count derived from results. It
uses process facts and rulings only. Where a source holds a result (rulings §29, §36 ruling 3, §38's cluster count,
t1-report.md), it is cited by section only.

## 0. Where the current section is (docs/lab/paper/manuscript.md, research/paper working tree after b99's placement and b100's minor fixes)

Line map refreshed by b100 (2026-12-10, EST). The draft below is now placed as manuscript Section 8.3 (see the
placement note above); the map shows where Section 8 stands after that placement.

| Line | Heading or block |
|---:|---|
| 1232 | `## 8. Limitations` |
| 1234 | `### 8.1 Threats to validity` |
| 1238 | **Construct validity.** (X3, X6, X7 symbolic metrics; metrics read the plan; no oracle beyond registered) |
| 1249 | **Internal validity.** (X2 ceiling, X4, X6/X7 unlogged runs, X8 analysis timing) |
| 1255 | **External validity.** (one machine, one build, template prose, one fixture author, X8 development prompts) |
| 1259 | **Conclusion validity.** (small n, no sample-size analysis, X6/X7 shared-preset dependence) |
| 1265 | **Simulated reviews.** |
| 1268 | `### 8.2 Listed limitations` (items 1-23) |
| 1330 | item 19: silent offline fallback in the RC1 build (kept; this draft's item 40 was dropped in its favour) |
| 1331 | item 20: `**[RC1 SLOT J, empty: limitations that appear only in the RC1 run outputs.]**` |
| 1338 | item 23: lane O ran beside the frozen lines (this draft's item 33) |
| 1344 | `### 8.3 RC1 limitations` (this draft, 31 items after renumbering) |
| 1488 | `## 9. Claims not made` |

Related lines outside Section 8: :8-16 (Status: "No listening result is reported here; the only listening planned is
the owner's own blind session"; "exploratory and descriptive"), :921 (6.1 "Every RC1 result is exploratory"), :944-972
(Slot E), :984-993 (Slot H), :997-1030 (Table 11).

## 1. Proposed placement

- Keep 8.1 and 8.2 items 1-19 as they are. Items 1-18 cover the pinned-build X1-X8 work; item 19 is the silent
  offline fallback, which item 40 below repeats (drop one when placing).
- Replace 8.2 item 20 (SLOT J) with one line: "20. **RC1 and the later exploratory lines:** see Section 8.3." (B44
  Q30 is the alternative; the lead picks one, never both.)
- Add a new `### 8.3 RC1 limitations` with the text in section 2 below, after 8.2 and before `## 9`.
- Items marked **[after T6]** need a run status or record that exists only after T6 (earliest Sun 12-13, b13 §2).
  They hold no result value; they name what to fill.
- Two consistency edits elsewhere: (a) is done and no longer waits for T6: the Status line (:9) no longer says "no
  listening"; it says that no listening result is reported and that the only listening planned is the owner's own
  blind session, reported apart (manuscript Section 6.4), which agrees with 8.2 item 16 (the owner session is planned
  and has not run). After T6 it states whether that session ran. (b) **[after T6]** Slot E (:944-972) and Slot H
  (:984-993) take the b38 E31 wording, as §46 already rules.

## 2. Draft text for Section 8.3

### 8.3 RC1 limitations

RC1 is exploratory. Each limitation below holds whatever the results are. Section 8.1 still applies to every
symbolic metric used in RC1.

**Design**

1. **Exploratory by owner decision.** The owner ruled on 2026-12-09 that the freeze and its runs are exploratory. No
   RC1 result confirms a claim, and the registered grades stay outside the main text.
   <!-- source: manuscript.md:892 (6.1); rulings §25 (ii) labels; owner 2026-12-09 12:05 EST (RC1 exploratory) -->
2. **One frozen build.** Every RC1 run (offline entries, RP-031 and the paid supplement) used the frozen build
   3190b5597. Not every registered entry ran: E43 and E63 are not run (sealed by design), and item 15 lists the rest.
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
   band, not whether it is good. Four disclosure-register caveats apply to named entries: the key verdict passes C
   major on no evidence; known default values (energy_arc_fit 0.5, role_separation 1.0, leap_recovery 1.0) enter as
   if measured; two different composites exist (the fitness mean C_F and the weight-profile composite C_W), and each
   report names which one it uses; and E59's composite changes meaning on the SMF route.
   <!-- source: manuscript.md:1121-1131; 8.2 item 16; CLAUDE.md research rule "metrics treated as guards"; rev 3: rc1-disclosure-register.md section 4, top caveats 1, 2, 3, 6 -->
9. **Symbolic only.** All outcomes are computed from MGL and MIDI. No audio feature is measured, and MIDI export drops
   the chord map, motifs, planned energy and track roles that some metrics read.
   <!-- source: manuscript.md 8.2 item 16 (:1180-1189) -->
10. **One General MIDI render.** Listening excerpts are rendered with FluidSynth and one SoundFont (FluidR3_GM). The
    renderer is an untested confound for symbolic music. Levels are matched by RMS, not by BS.1770 loudness; LUFS is a
    logged guard only until the method is checked against the standard.
    **[Updated in revision 1: §50 found the loudness method matches BS.1770-5 Annex 1, and §67 makes a 0.1 LU match to
    reference values part of the packet tool's acceptance. The renderer confound stands. See item 34 for the build.]**
    <!-- source: rulings §34 (listening packet defaults), §44; b25 "Gaps found" and (1) RMS row; rev 1: §50, §67 -->
11. **One listener.** The only planned listening is one blind session by the system's owner, who built the system and
    knew two builds were compared. It has not run: its packet tool does not exist yet (item 34). If it runs, it reports
    counts only, with no test, and 45 s excerpts do not test form, endings or whole-song structure. It is not evidence about listeners in general. **[after T6: whether the session ran, and its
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
    **[Updated in revision 1: §53 K5 scopes "not evaluated in RC1" to C18-R2 and the E31 B vs C contrast; C18-R4 keeps
    E32 as its route, at p = 1 from the frozen not_run (§68.1). E44's halt is item 37.]**
    <!-- source: manuscript.md :913-915, :924-927; rulings §25, §29 (status only), §37, §42, §46, §49; b38 §0, §3; rev 1: §53, §68 -->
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
    **[Superseded in part by revision 1: "two exposures" is no longer the full list. Two more agent glimpses are
    item 32.]**
    <!-- source: rulings §20 (outcome-blindness), §20.6, §34, §35, §38 (§35 note), §41; b37 items 14, 45, 46 -->
19. **Intention to treat and missingness.** A refused or failed plan counts as 0 in arm C. A provider refusal before
    any answer is missing data, with a sensitivity row that counts it as 0. Arm C vs B per protocol is not estimable
    by ruling (rulings §20.7; see item 41). The results depend on these registered and ruled definitions.
    <!-- source: rulings §20.6, §20.7, §34 G3-G4 -->

**Process**

20. **Deviations.** The deviation log grew during the runs. Owner-approved changes include the pinned model id instead
    of a live selection, arm C admitted on measured cost, extra exploratory paid cells, MIDI lines on an unfrozen build,
    the release of held corpus entries and the E32 re-analysis. Each is listed in Table 11 with its item number.
    **[after T6: deviations added during or after the runs.]**
    <!-- source: deviations.md items 32-50 (all on this branch; file order 42, 44, 45, 43, 46-50); manuscript.md Table 11 (:997-1030) -->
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
    **[Superseded in part by revision 1: part of the shares-minus-ring difference is explained and part is not; see
    item 35.]**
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
    reported numbers on that PC with the same frozen binaries; it checks repeatability, not independence. The build is
    not byte-reproducible: a rebuild of the same commit gave different bytes for 7 of 8 tool binaries, so the frozen
    bin-root bytes are the only exact identity of what ran. **[after T6: status of the Linux and macOS legs.]**
    <!-- source: deviations.md items 38-40; rev 3: manuscript.md "Planned reproduction order" (:1378) -->
28. **Narrow material.** Thirty tuning prompts and twenty MIDI-lane briefs, written by one agent, in Western popular,
    jazz and art idioms. Nothing is known about other briefs, styles or traditions.
    <!-- source: rulings §27 (briefs 2-20), §34 O-g; manuscript.md 8.2 item 9; b15 F20, F21 -->
29. **No people and no production use.** Apart from the one planned owner session (item 11), no listener, musician or
    producer took part, and no use inside a DAW was tested. The render is inspection audio, not a production sound.
    <!-- source: manuscript.md :9; b25 (2); b15 F25 -->
30. **Later lines are outcome-informed.** T1b, T2, RR, O, O-min, plan16k and any E32 rerun were designed or changed
    after earlier results were known. They are exploratory pilots for design input, not evidence for the paper's
    claims.
    **[Updated in revision 1: T2's stop at 6 of 24 blocks is item 31; lane O's overlap with the frozen lines is item
    33.]**
    <!-- source: rulings §25 (ii), §27, §39, §42; b40 §4 header "exploratory, not evidence" -->

**Added in revision 1 (rulings §50-§68, b70 part 4)**

31. **T2 closed at 6 of 24 blocks.** The launch command set blocks 1-6, so 24 of the 96 planned rows ran. No cap,
    time stop or alarm cut it short. The range was set before any T2 result existed, but research read the 6-block
    result before it learned the range was short, after a "complete" report. Blocks 7-24 are not run, because adding
    them now would follow the result. T2 is reported as "24 of 96 planned rows; the block range was set at launch",
    with this order of events disclosed. Its power is well below the protocol's plan.
    <!-- source: rulings §56 (fact, ruling, lesson); §55 cited by number only, not read -->
32. **Two more agent glimpses.** Two doc-only agents saw outcome fields while collecting process fields: one displayed
    the `result_outcome` field of six registered entries, and another tallied cells.jsonl `status` values in six paid
    folders and saw a role-result token. The values were not recorded or used, and the research lead has not seen
    them. The six entries had their analysis frozen before they ran, so no rule could follow from the first glimpse.
    Briefs now exclude these fields. Both are in the disclosure register. We cannot prove that no later wording choice
    was touched by them; we can show that no registered rule changed after them.
    <!-- source: rulings §53 (agent glimpse), §65 (glimpse, register item 55) -->
33. **Lane O ran beside the frozen lines.** By the owner's choice, the exploratory O line ran in parallel with the
    frozen paid lines, on its own run lock, key 5 only, under a joint credit gate, and never inside the quiet window.
    The two lanes competed for the same host, network and provider. Timing, provider errors and retries in either lane
    may reflect that load. Each O row logs the other lane's line, so the overlap is known per row, but its effect is
    not measured. This is a disclosed limit, not a deviation.
    <!-- source: rulings §63 (conditions), §64 -->
34. **The listening packet uses a Round 8 build.** The packet tool (render, blinding, loudness) does not exist on the
    frozen build or on main. It is a new Round 8 id built on a Round 8 branch, and the packet is made from a
    hash-pinned copy of that build, labelled "exploratory listening; round8 build, not main". The songs themselves come
    from the frozen and later lines; only the packaging and render path are newer. The listening session cannot start
    until that tool passes its own tests. **[after T6: the build's commit and manifest sha256, and whether the session
    ran.]**
    <!-- source: rulings §66 G1, §67 -->
35. **An unreconciled spend gap.** The research, engineering and reserve shares exceed the key-ring total by about
    12.57 USD. About 4.20 of that is T2's 22 zero-token key-2 credit refusals, booked in the reserve share but never
    billed. About 6.40 USD is still unexplained. It is reported as "unreconciled, under review", never as zero, until
    the lead's per-send list closes it. Cost statements carry this gap. **[after T6: the per-send reconciliation.]**
    <!-- source: rulings §62 (shares minus ring) -->
36. **Route failures are classified by a rule.** A provider error after a plan was proposed (for example HTTP 503) is
    a route failure, not a plan refusal. It is not resent and is not counted as a failed plan in the refusal tally. In
    arm C it follows the §20.6 cell rule. Results depend on this classification, and a different rule would move cells
    between the failed and route-failure counts.
    <!-- source: rulings §65 (R-3 P010), §20.6 -->
37. **E44 is not_run of record.** Its recorded calls and gate finished, but the analysis step hit the runner's 900 s
    bound under load, with a paid MIDI line and Round 8 agents running. The not_run stands. The owner approved an
    analysis-only rerun on the recorded calls, with the identical command and the identical 900 s bound, at a low-load
    moment and outside the quiet window. It is reported beside the not_run, never in its place. If it times out
    again, that is reported as is. E44 is a census entry, not a primary, so no Holm term changes. **[after T6: the
    rerun's status.]**
    <!-- source: rulings §69 (fact, terms, owner approval ~12:13 EST); §68.5; rulings §53 (T6 snapshot) -->
38. **The follow-up study was redesigned.** The planned 400 USD study first used the share of eight-bar windows
    accepted on the first attempt. That rate is computed by the product's own validator, which the tool arm also calls,
    so it partly measures compliance with the grader. Research's review proposes a binary endpoint instead: a complete
    song that passes an independent oracle on the exported MIDI, under one equal resource ceiling for all arms. This is
    research's position, not yet an owner decision. RC1 and the earlier pilots used the older, grader-based framing and
    cannot answer the owner's complete-song question.
    <!-- source: b70 part 4 §1 (verdict on (a)), §2, §5; b70-r4-research-input.md -->
39. **What "tools" means depends on a flag.** In the frozen code the harness song readers and the draft check are
    offered only with `--rich-tools yes`. With `--rich-tools no`, the tool arm gets only the three `evaluate_*`
    critique tools, which return metric values and overlap with the guards. The tool set named in the earlier study
    drafts does not exist under the flag they froze. Any statement about tool access, in RC1 or the earlier MG-375
    runs, must name the flag and the offered list; the exact list for the 2026-12-02 medium run is unverified. No MCP
    claim is made for these in-process tools.
    <!-- source: b70 part 4 §6.3 (rv:2029, 2041-2044; fsw:396; durable_critique.cpp:428-447); midi-tooluse-evidence.md :36-39; b70 part 5-7-8-9-11 D2 -->
40. **Songs called model-written may hold offline parts.** When a role answer stops at the token limit, the product
    refuses it and the specialist falls back to the offline generator without announcing it. The song still ends with
    rc 0. The run's result file records no role provenance and no fallback reason; a coordinator log line carries the
    fallback label only for a step's first provenance (b81 Section 1.2), so the records the analyses read do not show
    which parts came from the fallback. This is a measurement limit for every paid line
    that counts or scores model output: RP-031, R-1..R-6, the MIDI lane, T1, T1b, T2, RR and O. Where a role answer
    was truncated, the song is not known to be fully model-written. No result is reclassified. At T6 each line
    reports its count of truncated role answers beside its result, with the words "includes offline fallback parts
    where roles were truncated". The silent fallback also breaks the product's own no-silent-fallback rule.
    **[after T6: per-line truncated-role counts.]**
    <!-- source: rulings §70 (role.cpp:422; specialist_util.cpp:161-163 at 3190b5597); disclosure register item 56 -->

**Added in revision 3 (R19-17 register, b76; b90)**

41. **Arm B's tool route, as registered.** Arm B's tool route ran under the registered tool-iteration bound
    (`--tool-iterations 2`) and its final-turn rule. Any statement about arm B describes that route as registered, not
    tool access in general; a route that stops at its bound shows a route limit, not evidence against tools. The
    per-protocol C vs B row is not estimable by ruling (§20.7). The tool bound and the final turn need a new design
    for the next study. **[after T6: the count of arm B cells that ended at the bound, from the released records.]**
    <!-- source: rulings §20.7; b40 §3 rows RP-031 stage 1 and R-1 (b19 2.2); steer.md 6fad041ef :454 -->
42. **The X8 corpus is lost; RC1 corpus entries read a new sample.** The X8 plans came from the MG-286 record, which
    is lost; X8's counts stand as recorded but cannot be recomputed (manuscript 8.2 item 17). The eleven RC1 entries
    tagged K-COR in the disclosure register (among them E13, E48 and E56-E58) read regenerated material, the X38
    corpus or, for E48's stage 2, the regenerated MG-642 critiques. That material is a new sample from a later build,
    not a restore, and is never pooled with the X8 census.
    <!-- source: manuscript.md 8.2 item 17 (:1203-1207), Table 11 item 23; rc1-disclosure-register.md K-COR key and rows E13, E48, E58 -->
43. **The same model id may not mean the same model later.** Each paid line used one pinned model id on its run
    dates, and the run checks only that the requested and served id strings equal the pin. Whether the model behind
    an id stays unchanged over time cannot be checked from the records, and hosted outputs often differ even at
    temperature 0. X8 replays answers from one older version of each model, and the regenerated corpus may come from
    a later model snapshot. RC1, X8 and the next study therefore cannot be assumed comparable on the model step.
    <!-- source: manuscript.md Table 11 item 35 (:959), 8.1 External validity (:1138-1140), 9 item 10 (:1233-1235); rc1-disclosure-register.md row E13 item 1 -->
44. **Null and negative results get equal weight.** Null and negative RC1 results, and entries that did not run, are
    reported in Sections 6 and 7.1 with the same prominence as positive ones; a final unresolved disposition is
    reported with its reason and implications. **[after T6: the list of null and negative results.]**
    <!-- source: steer.md 6fad041ef :716, :726 ("nulls count equally"); rev-integration-log-2.md R12-M7 (reporting rules for the post-run slots) -->

## 3. Counts

| Group | Items | Need **[after T6]** |
|---|---:|---:|
| Design | 7 (1-7) | 0 |
| Measurement | 5 (8-12) | 1 (11) |
| Analysis | 7 (13-19) | 1 (15) |
| Process | 7 (20-26) | 3 (20, 22, 23) |
| External validity | 4 (27-30) | 1 (27) |
| Added in revision 1 (and 2) | 10 (31-40) | 4 (34, 35, 37, 40) |
| Added in revision 3 | 4 (41-44) | 2 (41, 44) |
| **Total** | **44** | **12** |

Plus two consistency edits outside Section 8, both [after T6] (section 1). Revision 1 marks items 10, 15 and 30 as
updated and items 18 and 24 as superseded in part; none is removed. When the lead places the new items, 31, 32, 35, 36
and 37 may move into Process or Analysis, and 33 and 34 into Design or Measurement; renumber then.

## 4. Checks for the research lead before use

- Item 17's last sentence ("the later exploratory lines are not part of the registered families") is read from b40 §4
  and the multiplicity registry's RC1 scope; confirm against `multiplicity_registry.json` before use.
- Item 20 cites deviation items 32-50. All are on this branch's deviations.md, which has 50 items (checked by b100,
  2026-12-10; the earlier note that it ended at item 41 is stale).
- Item 28's "twenty MIDI-lane briefs" follows §27 (briefs 1-20) and §34 O-f (40 pairs, 2 seeds); confirm for M0-M4.
- Nothing here states an RC1 outcome. Keep E32's re-analysis value, T1's interval, E52's cluster count and T2's commit
  counts in their source rulings.
- Revision 1: item 38 states b70 part 4 as research's position; change it if the owner rules on the 400 USD design.
  Item 39's "earlier MG-375 runs" relies on midi-tooluse-evidence.md, which marks the exact tool list unverified.
  Item 37 follows §69 (revision 2); the rerun waits for the lead's deviation item and research GO on the command. The share figures in item 35 (12.57,
  about 4.20 and about 6.40 USD) are process cost figures from §62, not outcomes.
