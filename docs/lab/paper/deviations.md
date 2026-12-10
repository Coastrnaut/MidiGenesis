# Deviations and pre-run checks (append-only)

1. **2026-12-03, pre-run interface check (not a result).** The `generate --key NOTE:scale` spelling was checked on
   preset `house` (not a paper brief) for F#, Eb, Bb, C# and Ab. All were accepted and stored the right tonic, so the
   structured arm cannot fail on note spelling. Nothing was tuned.
2. **2026-12-03, X3 parameter set.** The catalog of the pinned build lists 6 strategies with a parameter named
   `density`, 6 with `energy` and none named `velocity`.
   - The preregistered "velocity/dynamics parameter where exposed" is therefore not available under that name.
   - `energy` is run as an **exploratory** secondary on both notes per bar and mean velocity, labelled exploratory.
   - Parameter levels map L in {0.2, 0.4, 0.6, 0.8} onto each parameter's own [min, max] range.
3. **2026-12-03, X4 deferred.** The workspace CLI (`midigenesis_ws`) was not part of the first clean build (target
   `midigenesis` only). X4 runs after a second build of that target from the same pinned source, or is reported as
   not run.
4. **2026-12-03, pinning.** The worktree HEAD carries paper-doc commits on top of f30c9b8d.
   `git diff f30c9b8d HEAD -- src include CMakeLists.txt CMakePresets.json cmake tests` is empty, so the built source
   equals the pin.
5. **2026-12-03, X6 gap fill (found after the run, not tuned).** The CLI `analyze` of the pinned build reports 39 of
   the 110 registered metrics. `interval.gap_fill` is not among them, so all 120 of its X6 values are missing.
   - This is recorded as "not measurable through the CLI": neither a pass nor a metric failure.
   - The other 7 X6 metrics are reported as run.
   - Measuring the remaining registry metrics would need the in-process registry (a product-side harness), which this
     paper does not add.
6. **2026-12-03, X2 ceiling (found after the run).** Both arms satisfied every scored constraint on all 24 briefs, so
   the paired test has no non-zero differences.
   - The template prose is regular enough for the offline parser, so X2 cannot discriminate.
   - It is reported as a ceiling or null result, with the template named as the limitation.
   - Any paraphrase follow-up is exploratory and is labelled so.
7. **2026-12-03, X4 run (`exp/x4_run.py`, binary `build/windows-msvc/Release/midigenesis_ws.exe`).**
   - Edits go through `change.commit`, which takes a whole replacement score. There is no operation that names a
     track or note by reference, so "a reference to a nonexistent track or note id" cannot be expressed as written.
     The id faults were run as an unallocated note id (at or above `nextId`), a duplicate note id and a duplicate
     track id. The 10 invalid types were fixed from the score reader and envelope validator before the run.
   - 56 of 80 invalid edits were refused with exit 4 (`ws.command.param`, score reader), not 5 or 7. They count as
     refused under the brief's rule ("or an explicit refusal in the response", `ok: false`). The exit-5/7-only rate is
     reported beside the primary rate (24/80).
   - The X4 log keeps the `common.run` record format but stores the full stdout of each `command` request, because a
     400-character tail can cut off the refusal code.
   - A harness smoke test ran once on B09 (not in the X4 set) into a scratch folder before the recorded run. No case
     was changed after it.
   - Stale-base edits are built on the older revision's exported score and sent with that revision's token. Each
     locked-track case locks the drawn track first with `lock_change` if it is not already locked (41 recorded
     setup commits, all accepted).

## Entries added after the adversarial review (2026-12-03; disclosures and post hoc analyses, nothing re-tuned)

Items 8-16 record departures that the first draft did not disclose, found by the adversarial review
(`adversarial-review.md`) or while checking it. No brief, seed, level, threshold or preregistered result was changed.
Every post hoc analysis is labelled exploratory, reads the saved run outputs, and writes to
`out/paper-exp/run1/posthoc/`. The scripts are `exp/posthoc_genre.py`, `exp/posthoc_x3_levels.py`,
`exp/posthoc_x5_losses.py` and `exp/posthoc_x7_null.py`.

8. **Preregistration is internal, and the X4 harness was committed after the X4 run.**
   - `preregistration.json` was committed at 8e671c2c (2026-12-03 04:36 UTC), 11 minutes before the first logged run
     (04:47 UTC). It was not lodged with any third-party registry.
   - The preregistration names no X4 fault types and no case order. `exp/x4_run.py`, which fixes the order
     (control, stale, invalid, locked) and the 10 invalid types, was first committed in dae20ac6 (04:56 UTC), after
     `attempts_x4.jsonl` was written (04:51-04:53 UTC). Deviation 7's "fixed before the run" therefore has no
     timestamped artefact behind it.
9. **Unlogged `analyze` runs (X6, X7).** `x567_run.py` `analyze()` runs `analyze` twice: once through the logged
   `common.run` (output kept as a 400-character tail), then a second time without logging and without checking the
   return code, to capture the full JSON. All X6 and X7 values come from those 360 unlogged runs. The 360 logged runs
   all exited 0 and their saved JSON parsed. The statement "each command is logged" (manuscript 4.6) was wrong for
   these 360 runs.
10. **Accent alignment was misassigned to the "should drop" list (X6).** A rhythm metric cannot change under a pitch
    shuffle, and MG-287 had already reported it unchanged as expected. This is the same kind of preregistration error
    as interval entropy. The X6 known-groups result is therefore "5 of 5 testable pitch metrics passed; 2 misassigned;
    1 not measurable".
11. **Newcombe intervals were promised but not computed.** The preregistration and manuscript 4.4 promise Newcombe
    intervals for differences of proportions; the original analysis has none. Computed post hoc
    (`posthoc_genre.py`, Newcombe 1998 method 10 for paired data): for the X2 secondary constraints tempo, key and metre
    at seed 1 the structured minus prose difference is 0 with 95% interval -0.138 to 0.138 for each.
12. **X2 genre fallback (post hoc finding) and the wording of deviation 6.** Deviation 6 said the template prose "is
    regular enough for the offline parser". That holds for tempo, key, metre and duration only. The project metadata
    shows that the prose arm produced the requested preset in 6 of 24 briefs at seed 1 (18 of 72 over seeds 1-3); the
    other 18 fell back to `progressive_trance`. The structured arm got 24 of 24. Genre was not a preregistered X2
    constraint, so the preregistered result stands; the genre comparison is exploratory (exact McNemar b = 18, c = 0,
    p = 7.6e-6; difference 0.75, Newcombe 95% 0.51-0.88). As a consequence, 19 of the 24 seed-1 prose projects used
    for X4-X7 are `progressive_trance`, and 190 of the 240 X7 composites used that weight profile.
13. **X3 levels were truncated to integers.** `density` is an integer parameter (catalog: min 1, max 4). The mapping
    of deviation 2 sent 1.6, 2.2, 2.8 and 3.4, which the engine truncates to 1, 2, 2 and 3 without warning; level 4
    was never sampled. The "step function" in the first draft is this truncation. `energy` (range 0-1) also gives
    identical output for every value from 0 to 0.5 in all six drum strategies. A post hoc level map on the pinned
    binary (`posthoc_x3_levels.py`, offline, seeds 1-3, 8 bars) is reported as exploratory.
14. **X5 procedure and messages.**
    - The preregistered MIDI export and re-import roundtrip, and the comparison of tempo and metre maps, were not run.
      Only canonical note events of compile, decompile and compile were compared.
    - The decompiler messages were stored as 300-character tails and never categorised, although "categories of
      reported unsupported semantics" was a preregistered secondary. The tails cut off the first message line. Post
      hoc, `posthoc_x5_losses.py` re-ran `mgl decompile` on the 44 inputs with the pinned binary (outputs byte-identical
      to the run's `.mgl` files in 44 of 44) and kept the full messages. Every non-identical roundtrip (23 of 23) has a
      warning `mgl.decompile.overlap` ("same-pitch overlapping note(s) were dropped"); its counts sum to 2,521, exactly
      the number of lost note events. All 2,521 lost events overlap another note of the same pitch on the same track;
      no event was added. The first draft attributed the losses to metadata, chord splits and recorded engine tracks,
      which was wrong.
15. **X4 interval unit.** The preregistered unit is the brief, but the Wilson intervals of Table 4 treat the 80 cases
    per class as independent. Cases are sequential within 8 workspaces and the lock set accumulates. The
    cluster-level bound (8 of 8 workspaces with every case refused) is Wilson 0.68-1.00. Also, 56 of the 80 invalid
    edits are out-of-range field values refused by the score reader (exit 4), that is schema or range checks rather
    than semantic faults.
16. **X7 interpretation corrected (no procedure change).** The composite score in `analyze` uses a fixed genre weight
    profile chosen from the project's preset, and its weights were never varied. The τ endpoint compares that fixed
    composite with random weightings of five other objectives, so it does not measure dependence on the composite's
    own weights. The 0.68 endpoint has a random-ranking expectation of 0.70. Reference values are in
    `posthoc_x7_null.py`.
17. **RQ18 blocking reason superseded (no procedure change).** `preregistration.json` gives RQ18's blocking reason as
    "no album layer in product". That held for the pinned build f30c9b8d. Since then an album layer (`midigenesis_ws
    album`, MG-629/630) was merged on `main`; it is not yet gated and has not been evaluated. RQ18 has not been run; its
    offline arm no longer needs a product change. The frozen preregistration is left as written.
    *Note 2026-12-03 (later):* "not yet gated" is superseded: MG-629/630 are pass at the batch gate on main ef73eb90,
    2026-12-03 (28 of 32 Round 5 features pass; MG-638, MG-639, MG-642, MG-643 not). Passing a gate is not an
    evaluation; the album layer is still not evaluated and RQ18 is still not run.
18. **Compiler version not recorded.** `preregistration.json` promised the compiler version in the artifact manifest,
    but `artifact-manifest.json` records only "MSVC (CMake CXX compiler id MSVC)". CI builds with Visual Studio 2022
    and local builds with Visual Studio 2026; both run the same pinned-hash tests, and this implicit cross-compiler
    agreement (valid for green runs only) is not reported as a result.
19. **2026-12-03, keyless OpenAlex calls in the C09 and C11 red teams (disclosure; nothing re-run).** The owner rule
    allows OpenAlex only with the bearer key and forbids a keyless fallback after a 429. Both red teams broke it after
    the authenticated quota returned 429. RP-146 (C09) ran its OpenAlex share of every preregistered query anonymously:
    39 logged calls with source `openalex` in `lit/search-log-redteam-C09.jsonl`, page 1 only, per-page 10. RP-148
    (C11) made two anonymous identity calls, logged with reason `verify` in `lit/search-log-redteam-C11.jsonl`: one
    DOI-filter call covering 22 included DOIs and one title lookup. Its base rates come from Crossref and DataCite. The
    results are disclosed in the `search_note` of `lit/redteam-C09.json` and `lit/redteam-C11.json`. The queries will
    be re-run with the bearer key when OpenAlex is available, and the base rates (and the C11 identity results) will be
    replaced if they differ. Update 2026-12-04 (UTC): with the bearer key the 36 unique C09 queries (covering the 39
    logged calls) returned identical totals and no unscreened work, so the C09 base rates stand; the C11 identity
    calls were redone with the key (DOI filter now over all 25 DOIs) and every recorded ID matched.
20. **2026-12-03, Europe PMC re-rendered two cached full-text XML files (version change; content unchanged).** Europe
    PMC now serves the full-text XML of PMC2714692 (Sterne et al. 2009, doi:10.1136/bmj.b2393, counted for C13-R4 and
    C14-R4) and PMC10281186 (Agres et al. 2023, doi:10.3389/fpsyg.2023.1158172, counted for C03-R2) in the JATS
    Journal Archiving DTD v1.4 (2024-10-31), so the recorded `cache_sha256` values (0cf7a169... and aa17d368...) no
    longer matched any cached file. Both XML files were fetched again (sha256 58689e02... and ecbe3947...), cached in
    `docs/pdf/` and re-read; identity (pmcid, doi, title, authors) and every locator and finding of the three links
    are unchanged. The link records carry the new hash, with the old one kept as `cache_sha256_previous`; verdicts and
    directness are unchanged (`lit/review-round6-C13.json`, `lit/review-round8-C14.json`,
    `lit/review-round10-C03.json`).
    *Note 2026-12-04 (UTC):* the cache folder `docs/pdf/` moved to `docs/lab/pdf/` with the repository cleanup
    (99452318); the files and their hashes are unchanged.
21. **2026-12-03, latency statement narrowed (wording correction; no result changed).** Section 3.4 said per-call
    latency was not recorded. That held for the product audit of the pinned build (f30c9b8d; `AuditRecord`,
    `AttemptRecord` in `include/midigenesis/ai/audit.h`), but the validation tool's developer wire log
    (`tests/tools/real_validation.cpp`) already recorded `wall_ms` and `stop_reason` per call. Section 3.4 now names
    both, and adds that audit format 2 records `latency_ms` and `stop_reason_raw` since 791e516d. No latency figure is
    reported or used in any claim, so no verdict or count changes.
    *Note 2026-12-04 (UTC):* Section 3.4 now describes the pinned build only; the audit format 2 change (791e516d) is
    listed in Appendix A, Table A1.
22. **2026-12-04 (UTC), X8 departures from its analysis plan (disclosure; no planned measure, verdict or evidence count
    changed).** X8 (RP-164) replays the 183 recorded MG-286 plans on the pinned build f30c9b8d.
    - Script timing: `exp/x8-plan.md` was committed before any measurement (0f939fec, 2026-12-03 23:53:39 UTC), but the
      analysis script `exp/x8_analyze.py` was written after the run and first committed with the results (826ebb78,
      about 3 minutes after the last command at 23:55:14 UTC; commit 23:58:21 UTC). The scoring rules were fixed by the plan; a later
      edit (6d4ae1f1) only added a duplicate-key guard and changed no number.
    - Post hoc items, not in the plan: the per-arm satisfied-count table; the P-text key-miss list and bare-tonic
      analysis; the single exploratory key p per pairing (replacing the 128 uncorrected p values of the first version);
      the declared-scale note share; the counts of plans with `mgl.compile.unrealized`; the `multiple_METER` and
      `multiple_HARMONY` construct counters; the overlap notes dropped; and the median preserved fraction in the table
      (a planned statistic that was in the JSON only). Tempo p values against P-text were removed, because that
      contrast is decided by design (the hint is withheld from P-text).
    - Added in manuscript pass 3 (RP-165), also post hoc: the repair-turn counts of the recorded cells (`repairs` in
      the MG-286 `cells.jsonl` counts further attempts after a plan the compiler rejected, at most 2 in the benchmark
      harness, `src/evolution/comparative_benchmark.cpp` at d1a4b24a; the product allows 1,
      `kMaxLlmPlanRepairTurns` at f30c9b8d): 48 / 77 / 58 accepted plans after 0 / 1 / 2 repair turns; and the code
      distance from the generation build (d1a4b24a) to the pin (10 files, +164/-19, in the plan-language, engine,
      analysis, core, MIDI, export and evolution paths). The key p values moved from the manuscript's main text to
      Appendix G.8.
    - The pre-plan look disclosed in the plan (one plan compiled once to learn the hash convention; keyword frequencies
      over the plans) stands. The manuscript summarises this entry in Section 4.5 and Appendix F.2 and lists the items
      in Appendix G.8.

23. **2026-12-07, the recorded corpus is regenerated after the original files were lost (X38; owner-approved).**
   - *What happened.* Thirteen of the fourteen recorded-corpus sources in `scripts/experiments/corpus_sources.json`
     were found missing on disk on 2026-12-07: the MG-286 real arms (Claude and Qwen runs, comparative report and run
     metadata), the eight MG-375 runs and comparisons, and the MG-642 real song. `.autonomy/evidence/` is gitignored and
     was never tracked; the folder was recreated on 2026-12-05. No backup, git object, Recycle Bin copy or shadow copy
     was found. The fourteenth source (MG-201 client session) was restored byte-identically from its committed copy and
     verified against the census `files_sha256`. The files were last read on 2026-12-03 (X8) and 2026-12-04 (census).
   - *Historical record.* The census of 2026-12-04 (`docs/lab/engineering/rounds/round6/results/corpus-census.json`,
     a77af7308) stays the description of the original corpus, and so do the analyses that read it: X8
     (`docs/lab/paper/exp/x8-results.json`) and the MGL error taxonomy (`results/mgl-error-taxonomy.json`). Their
     figures are not changed or recomputed. Figures that came only from the raw files (X8's repair-turn split and the
     in-loop tool-call counts) stay as reported and are marked "not re-verifiable after the 2026-12-07 loss".
   - *Owner decisions (2026-12-07).* Option (c), regenerate. Spend: up to 80 USD from the 100 USD buffer of the
     2026-12-07 key budget, hard stop at the cap, same prompts and parameters. This entry was approved by the owner,
     append-only, before any rerun.
   - *Replacement.* New runs reproduce the same cell grid, prompts (the 30 tuning prompts, no holdout), models and
     settings, seeds and harness turn structure (two repair turns with full diagnostics; read-only tools in the tool
     arms), as listed in the regeneration specification. The new sources get new names and paths and a new census.
     Old names and hashes are never reused for new bytes.
   - *Effect on entries.* E56 (MG-811), E57 (MG-812), E58 (MG-813) and E13 (MG-778) run on the regenerated corpus in
     place of "the MG-286 record" (E13 also on the regenerated MG-375 runs and the restored MG-201 session). E48 stage 2
     runs on regenerated MG-642 critique items with a rebuilt stored manifest. The recorded-plan strata of E02 (S1/S2),
     E04 (one negative source), E07 (secondary), E29, E44 and E59 use the regenerated accepted plans. No question,
     unit, measure, threshold, test, multiplicity family or decision rule changes. The new corpus is a new sample from
     a later build and possibly a later model snapshot (model ids as returned are recorded); results are reported as on
     the regenerated corpus and are not presented as the original record.
   - *Effect on the paper.* X8's cross-build findings stay as reported on the original corpus. Re-measured X8 figures
     on the regenerated corpus are reported beside the originals and labelled as a new sample.
   - *Prevention.* Each run folder gets a sha256 manifest at the end of the run and an immediate copy outside the
     working tree, and its census is committed the same day.

24. **2026-12-08, X38 funding source corrected (owner-approved).** The up-to-80 USD X38 Claude reruns are charged to research's Evidence 500 USD share (`--share research`), not the key-budget buffer named in item 23 (owner, 2026-12-08, choice 4A). Nothing else in item 23 changes.
   - *Approval.* The owner approved this item in the research session on 2026-12-08 ("Yes, add it to deviations.md too") and told the lead to append it in the engineering session ("Yes, append both").

25. **2026-12-08, X38 Phase B: an accidental partial MG-375 run, and the MG-286 Claude tools arm limited to seed 7 under a raised cap (owner-approved).**
   - *Accidental run.* At 13:23 EST the lead ran `real_validation fullsong` (the MG-375 Claude arm) with `--dry-run yes` on build 17c4a82bd to price it. That command has no dry-run mode and sent real requests: plan_only 40 results and 1 uncertain request, tool_use 2 results and 1 uncertain request, before the lead stopped both. Charged 1.314660 USD by the wire logs; the key-ring ledger shows 1.451910 USD on the research share, including the reservations of the 2 uncertain requests. Nothing was resent. The files are kept in `out/x38-tools/dry2/` and are not part of the regenerated corpus; no result from them is used. The owner chose to count the spend against the X38 cap and continue ("Count it, continue").
   - *Tools arm.* The worst-case guard refuses the MG-286 `claude-tools` arm under the 80 USD cap (dry-run worst case 319.883670 USD for seed 7 with 25 prompts, 383.859630 USD for seed 2026 with 30 prompts), so the subset rule fixed earlier gives k = 0. The owner raised the X38 cap to 415 USD (cumulative, from research's Evidence 500 USD share, `--share research`) for the seed 7 `claude-tools` sub-run only, all 25 prompts in the registered order. Seed 2026 of `claude-tools` is not regenerated. Every other X38 arm keeps the order and settings of item 23; the cap stays a hard stop. Money not spent returns to the paid supplement's stage 2.
   - *Effect.* The regenerated MG-286 tools arm covers seed 7 only and is reported as such; entries that read the tools arm use the seed 7 cells of the regenerated corpus. No question, unit, measure, threshold, test, multiplicity family or decision rule changes.
   - *Approval.* The owner approved counting the accidental spend ("Count it, continue") and the cap raise for seed 7 ("approve recommended", the project manager's recommendation of about 415 USD for seed 7 only) in the engineering session on 2026-12-08.

26. **2026-12-08, Track C equivalence: open items of the MG-962 report (owner-approved).** The Round 7 move of the experiment analyses from Python to C++ (MG-930..MG-949, consolidated in docs/lab/engineering/rounds/round7/equivalence-report.md) was compared old against new on development, synthetic, planted and intermediate inputs only; no log reports a field that differs. Where a comparison could not be completed, the entry carries the item below as a deviation under condition 8 ("unproven means deviation"); none changes a registered entry, constant, method, family or grade rule. E04 (D2): the full development run over every song, transform and level was not run by the tests; bounded runs and planted cases cover every branch. E07 (D3): the studio's MIDI reader refuses two malformed-file faults that the old reader counted or accepted; files of record are studio-written and never have them. E13 (D5), E56 (D20), E58 (D22): the comparison on the recorded corpus waits for its regeneration (item 23). E15 (D7): the C22 key reading is not ported, and a stack overflow of the tool-safety fuzz seen on a development build is to be rechecked on the release build before E15 runs. E17 (D8): the per-unit record is not compared with `studio lab seam-table`; the result fields are identical. E32 (D10): the release catalog lacks three routes E32 needs, so the development run ended `not_run route_missing` on both sides. E44 (D14): the 480-row, 24-cluster count is checked on the new side by its constants only. E49 (D16): the development and dry runs used fuzz seeds that are on the registered seed list for the arms that take no document, so they generated some of the cases the run of record will generate; no statistic of them is recorded. E50 (D17): the full synthetic run was compared once by hand, not in the tests. E51 (D18): two planted agreement cases and a test naming the two known label defects are missing. E57 (D21): research declined a comparison on realised files of recorded cells before the freeze. Closed in the logs and checked by research, so not deviations: D1, D4, D6, D9, D11, D12, D13, D15, D19, D23, D24, D25, D26 (and D27 once the E06 log cites its planted not_run case).
   - *Approval.* The owner approved this item in the research session on 2026-12-08 ("approve", section 6 of docs/lab/round7/equivalence-review-2026-12-08.md, research/paper 7528259ff); appended verbatim by the lead.

27. **2026-12-08, E32: pre-run look at one registered song (owner-approved).** While checking the C57 routes, engineering once ran the album near-duplicate guard by hand on the registered R6-004 song main-01. It planted the five copy types at level 1 with seed 20261203, added each copy and the original to one album, and `album duplicates` flagged every original-copy pair. The guard used its default threshold, not a threshold frozen on a calibration fold, and no statistic, screen or metric was computed; the outputs stayed in a session scratchpad. These pairs may coincide with some of E32's 240 registered positives (one of the 24 songs). E32 runs as registered, and the paper names this look beside the E32 result. A committed route test that used main-01 was moved to development songs before it was pushed to the repository (origin/main).
   - *Approval.* The owner approved this item in the research session on 2026-12-08 at about 18:10 EST ("approved", relayed verbatim by research); appended verbatim by the lead.

28. **2026-12-08, E04: one registered positive checked by a product test before the run (owner-approved).** From 2026-12-06 a command-line test (cli.r6_studio_lab_plant_detect_rank, MG-720) planted a transposed copy, size 2, into the registered R6-004 song main-01 with E04's registered planting seed for that song and transform (20262204), and required the all-voices motif finder to find it at the shipped threshold; the test also ran the development detector on it. That is one of E04's 672 primary positives, checked as pass or fail on every test run; no statistic was kept. No commit after the test was added changed the motif finder, the development detector, the shipped threshold or the planting code, and no change was made to make the test pass. The test also ranked three registered songs; those rankings are not units of any registered entry. E04 runs as registered, and the paper names this check beside the E04 result. The test was moved to development songs and an unregistered seed before the freeze.
   - *Approval.* The owner approved this item in the research session on 2026-12-08 at about 18:35 EST ("approved", relayed verbatim by research); appended verbatim by the lead.

29. **2026-12-08, E32 part 2 declared not run (owner-approved).** E32's part 2 (near-duplicate pairs per autonomous album, guard on vs off, and vs arm C; 6 units) cannot be measured on the evidence build: the offline `auto album` loop writes draft song branches only and no album revision, and `album duplicates` reads only an album revision, so no part 2 unit can be scored. This was found during development testing before the freeze, first on the runs disclosed in the next entry and then confirmed on development songs; apart from those runs, where only exit codes were seen, no part 2 unit was run on registered inputs. Part 2 is declared not run before the freeze, and its secondaries are reported as not estimable for this reason; they are not counted as technical exclusions. Part 1 (calibration and test of the guard, the primary, its comparison detectors) runs as registered, and the primary, its family and the support predicate are unchanged. A product change was judged too risky this close to the freeze.
   - *Approval.* The owner approved this item in the research session on 2026-12-08 at about 19:18 EST ("approve", relayed verbatim by research); appended verbatim by the lead.

30. **2026-12-08, E31 and E32: the album loop run on a registered brief during development (owner-approved).** While building chore C58 (E32's project import), engineering ran the offline `auto album` loop 30 times in temporary folders on the brief clean-4, an E31 arm-A album brief whose plans are R6-004 song texts, with the guard off and on and seeds 20261203 to 20261205; 15 of the runs used the loop's own near-duplicate guard (MG-746). Only exit codes were seen: every `auto album` call exited 0 and every following `album duplicates` call was refused because no album revision exists. No outcome, repair, guard check, fault or statistic was read, and nothing was copied into the repository or the results store. The temporary outputs were removed automatically by the test harness when each run ended, unread; none remained to list. These calls match the units of E32 part 2, which is declared not run, and use the album loop that E31's arm A measures; E31 and E32 run as registered, and the paper names this beside their results. The test was switched to a development brief before it reached main.
   - *Approval.* The owner approved this item in the research session on 2026-12-08 at about 19:18 EST ("approve", relayed verbatim by research); appended verbatim by the lead.

31. **2026-12-08, E47: two registered pairs scored and printed by a product test before the run (owner-approved).** From 2026-12-06 a core test (core.r6_critique_counterfactual, MG-748) ran the counterfactual harness on the registered R6-004 song main-01 at E47's registered seed (20261203), with two fault classes at size 2 (leap_insertion and register_collision). These are 2 of main-01's 12 registered pairs and 2 of E47's 288. The test checked only structure (each pair scored, offline arms, zero cost, byte-identical reruns). It also printed each arm's tally for the two pairs to the test output, which goes to the local test logs. No one read those logs; they were left unread, none of their contents was copied, and the gate logs checked hold no such line. No commit after the test started printing changed the harness, the fault planting or the frozen mapping, apart from one line-ending fix with no effect on output, and no change was made to make the test pass. Before the freeze the test was moved to a development song at an off-list seed, without the printout. E47 runs as registered, and the paper names this beside its result.
   - *Approval.* The owner approved this item in the PM session on 2026-12-09 at about 08:55 EST ("all recommended", relayed verbatim by the PM); appended verbatim by the lead.

32. **2026-12-09, paid supplement and RP-031: per-request timeout set to 600 s before any paid call (owner-approved).** The registered command lines in `paid-supplement-draft.md` and `rp031-protocol.md` set no `--timeout`, so `real_validation`'s `bench` and `aisong` would use their default of 300 s per request, non-streamed, with max_tokens 8192 and thinking tokens counted inside it. A long answer could then be cut off after it has been charged. Every paid `bench` and `aisong` command of stage 1 and stage 2 therefore adds `--timeout 600`, the route's maximum. Nothing else changes: model, effort, max_tokens, arms, units, order, caps and analysis stay as registered. A request still unanswered at 600 s is recorded as failed and is never resent. This was decided before the freeze and before any paid call, with no outcome seen.
   - *Approval.* The owner approved this item in the PM session on 2026-12-09 at about 14:05 EST ("Approve the row", relayed verbatim by the PM); appended verbatim by the lead.

33. **2026-12-09, paid supplement: a 1.00 USD budget margin for stage 2's n, before any paid call (owner-approved).** Stage 2's n is set by the registered rule from the research share's remaining balance less a 1.00 USD margin, and is capped at the registered 30. The margin keeps the last request from being refused by the share cap and can only lower n. Nothing else changes. This was decided before the freeze and before any paid call, with no outcome seen.
   - *Approval.* The owner approved this item in the PM session on 2026-12-09 at about 14:09 EST ("Approve", relayed verbatim by the PM); appended verbatim by the lead.

34. **2026-12-09, paid supplement and RP-031: arm C admitted on measured cost instead of the per-cell worst case (owner-approved).** The no-send dry run on the frozen build (16:27 EST) priced one arm C (`aisong`) brief at a worst case of 46.70 USD: all 32 role requests returning 8192 output tokens. Recorded aisong songs cost 0.53-1.57 USD. Under the registered worst-case rule, arm C would be dropped from stage 1 (rp031-protocol.md §7 item 2) and would fit only about 4 stage-2 briefs. Stage 1 therefore runs A+B and D as registered (n = 6, k = 10), and then runs arm C on P001-P006 under the same 40 USD cap. A C brief starts only while the remaining room is at least twice the largest C cost measured so far (5.00 USD before the first), and the route's request guard refuses, before sending, any request whose worst case would pass the cap. A brief stopped by the cap counts as failed and is never resent. Stage 2's n is the largest n, in the fixed brief order, whose cost at twice the measured per-cell maximum fits the remaining balance less 1.00 USD, capped at 30. Model, effort, timeout, arms, order and analysis are unchanged. This was decided after the no-send dry run and before any paid call, with no outcome seen, and the results are exploratory.
   - *Approval.* The the owner approved this item in the PM session on 2026-12-09 at about 16:29 EST ("Option 2: measured cost (Recommended)", relayed verbatim by the PM) and confirmed it in the research session at about 16:31 EST ("approved", in answer to "Do you choose option 2, admitting arm C on measured cost?"); appended verbatim by the lead.

35. **2026-12-09, RP-031 and the paid supplement: the model pinned without a live `connect` selection (owner-approved).** rp031-protocol.md §Model says the model is "selected through `connect`" from the official model list at run time. On the frozen build (3190b5597), `connect` without `--preflight` reads only `--key-file` (real_validation.cpp:2540-2543), so with the key ring and no key file it refused (rc 3, `keyfile.path_empty`, 0 requests sent, 17:3x EST). No key file was created. The model was pinned instead by: (1) step 0's `connect --pin-model claude-opus-5-5 --share research --preflight yes`, ready and nothing sent; (2) `--model claude-opus-5-5` on every bench and aisong line; (3) the key ring's refusal of an unknown or unpriced model before dispatch (:1238-1240); and (4) a per-line check that every requested and served model id equals the pin, otherwise not_run / provenance_mismatch. `claude-opus-5-5` is the newest Opus in the official model list on 2026-12-09. Model, effort, timeout, arms, order and analysis are unchanged. This was decided before any paid call (research ruling 17a498cd8, 17:34:08 EST), and the results are exploratory.
   - *Approval.* The owner approved this item directly in the research session on 2026-12-09 at about 19:00 EST ("approve the model-pinning deviation entry"); research's ruling, committed before the first paid call, is 17a498cd8; appended verbatim by the lead.

36. **2026-12-09.** RC1 exploratory supplement (research share): owner-approved additional paid cells beyond the registered RP-031 and paid-supplement plans (extra arm B samples seeds 2-4, effort low/high on arms A and C, a third and partial fourth arm C sample, a second arm D draw seeds 11-20), protocol rc1-supplement-spend-plan.md at 943095e2f (sha256 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205), recorded before any call. All supplement results are exploratory, reported apart from the registered cells, and never pooled into a registered estimate.
   - *Approval.* The owner approved this item in the PM session on 2026-12-09 at about 20:10 EST ("Approve the entry (Recommended)", relayed verbatim by the PM); the protocol sha256 is recorded in rp031-stage1-commands.md at fe52db931; appended verbatim by the lead.

37. **2026-12-09, MIDI lane: leftover research share and the 100 USD reserve on an unfrozen build, not evidence (owner-directed).** Research-share room left after the RC1 exploratory supplement goes to MIDI-lane batches under `--share research`, labelled "MIDI lane, owner reallocation of research share 2026-12-09, not evidence"; they run only after research releases the room and never above the 499.00 USD research line. The 100 USD reserve, which the frozen build cannot select (real_validation.h:21-23, real_validation.cpp:35-41), is spent on MIDI-lane batches only, through a separate unfrozen build: branch chore/reserve-share-midi from 3190b5597 with one change, `--share reserve` selectable and capped at 100 USD, built into its own folder outside the frozen bin-root with its own sha256 manifest, and outputs labelled "unfrozen build <sha>, MIDI lane". Neither is an RC1 entry or evidence; no RC1 stage, supplement block or offline entry uses the unfrozen build, and every RC1 operator line records a binary sha256 that matches the frozen bin-root manifest cddd8b152. The unfrozen build's spend runs only after research's last evidence line has ended, unless a mock or dry run first shows that its spend records leave the frozen guard's totals and replay checks unchanged, and the one-stream process lock applies to it.
   - *Approval.* The owner directed this in the PM session on 2026-12-09 ("yes, increase the midi batches to use the leftover, its fine, spend the extra 100 on an unfrozen build if required", relayed verbatim by the PM); appended verbatim by the lead.

38. **2026-12-09, Track A redefined (reproduction):** Track A is a Linux reproduction on the evidence PC under WSL2. A build of the frozen commit 3190b5597 with the Linux GCC or Clang preset, with no patch of any kind, re-derives the RC1 offline results from the saved inputs and stored outputs, with zero paid calls. It is compared with the Windows records under the tolerances of rev13-reproduction-plan.md section 4, fixed before any output. It runs on the same host but a different operating system, compiler, standard library and Qt build, so it is a recomputation and re-execution across platforms. It is NOT an independent-host reproduction. The independent second-computer track (A-ind) stays not done and is reported as such. The distribution, kernel, compiler, standard library and Qt versions are named in the report.
   - *Approval.* Owner in the PM session, 2026-12-09 about 20:28 EST ('reproduce the results with linux on wsl on this machine for track a'), relayed verbatim.

39. **2026-12-09, Track A-ind (macOS arm64):** the owner's Mac, a separate physical computer, builds the frozen commit 3190b5597 with the macos-appleclang-release preset, with no patch of any kind, and re-derives the RC1 offline results from the saved inputs and stored outputs with zero paid calls. It is labelled 'A-ind (macOS arm64): independent host, cross-platform, same project team'. It is the first independent-host leg; it is not an independent-group reproduction. It differs from the Windows record in OS, CPU architecture (arm64), compiler (Apple clang) and standard library (libc++), so floating-point values are compared under the cross-architecture tolerances frozen before any output, and counts, ids, labels, categories, signs and decisions must match exactly. A build that needs any patch makes the leg 'not reproduced (platform patch needed)'; no patched build is run. The macOS, Xcode/clang and Qt versions are named in the report.
   - *Approval.* Owner in the PM session, 2026-12-09 about 20:31 EST ('we can also do the track a to reporduce the results on the macos system') and about 20:33 EST ('Yes, A-ind (Recommended)'), relayed verbatim.

40. **2026-12-09, reproduction order and Windows step:** reproduction runs in the order Windows, then Linux, then macOS. Step W, 'same-host recomputation (Windows, same frozen binaries)', recomputes every reported RC1 number from the stored outputs on the evidence PC with the frozen bin-root binaries (cddd8b152), with zero paid calls, and requires exact equality. It replaces the 'Windows recompute check (diagnostic)' label approved earlier the same evening. It is reported as the first reproduction step, a same-host repeatability check, and never called an independent reproduction. No Linux leg (item 38) runs before step W is complete and reviewed by research. The macOS leg runs after Linux, under its own row.
   - *Approval.* Owner in the PM session, 2026-12-09 about 20:31 EST ('ok first reporduce on windows, then on linux, then on macos') and 20:34 EST ('Approve the entry (Recommended)'), relayed verbatim.

41. **2026-12-09, Round 8 merge into main after the evidence lane:** Round 8 may merge into main, and gating may resume, once the experiments are done: RP-031 stage 2, supplement blocks R-1 to R-6 and all 40 RC1 offline entries recorded (the quiet-window entries included), with research's written verdict that the last evidence line has ended and that the custody and evidence-spend snapshots are clean. This may be before Sat Dec 12 23:59 EST, while the MIDI lane (not evidence, item 37) still runs. MIDI lines run only on the frozen bin-root binaries (cddd8b152) or the separately labelled unfrozen reserve build. No Round 8 build or gate writes into the bin-root. No merge, gate or build runs inside the quiet window. Reproduction steps W, Linux and macOS (items 38-40) use only the frozen commit 3190b5597, the bin-root and the stored outputs, never main. The paid lane runs in the order stage 2, R-1 to R-6 back to back, the quiet window, then MIDI M0-M5, leftover and reserve.
   - *Approval.* Owner in the PM session, 2026-12-09 about 20:39 EST ('round8 can merge into main after the experiments are done, while the midi run is happening. so focus on finishing the epxeriments plan and completing those runs first, so we can merge ronud8 into main and start gating again') and 20:47 EST ('Approve the entry (Recommended)'), relayed verbatim.

42. **2026-12-09, corpus entries run without the regenerated corpus (owner-approved).** The frozen build 3190b5597 reads recorded sources only through scripts/experiments/corpus_sources.json, which names the originals lost on 2026-12-07 (item 23); no route to the X38 regenerated corpus was built before the freeze, and the runner has none. E02, E04, E07, E13, E29, E44, E48, E56, E57, E58 and E59 therefore run as frozen: their recorded-corpus parts are not_estimable with the coverage table (E13, E56, E57 and E58 entirely), and their other parts are reported as registered. E48's stored arm is also not runnable at 3190b5597 (moved import; the rebuilt stored manifest was never made). Item 23's sentence 'The listed entries run on the regenerated corpus' is not met in RC1; a run on the regenerated corpus needs a later build and is labelled as such. No question, unit, measure, threshold, test, family or decision rule changes.
   - *Approval.* Owner in the PM session, 2026-12-09 21:44 EST ('Run as frozen (Recommended)'), relayed verbatim, and in the lead session ('Yes, append it (Recommended)').

44. **2026-12-10, MIDI lane T1b, exploratory (owner-approved).** Not evidence, not RC1, not pooled. On the frozen bench 3190b5597 (binary sha256 379ee27670b00a1c5a4f3a5a7b975aa7100b87c2ead18271a77935de61eeb741), claude-tools at `--tool-iterations` 6 vs 12, `--repairs 1`, 30 prompts, `--a4 no`; six lines in fixed order: L1 @6 s4 medium, L2 @12 s4 medium, L3 @12 s5 medium, L4 @6 s5 medium, L5 @6 s4 high, L6 @12 s4 high; MIDI batches may run between lines, never inside one. Engineering share, inside the 800 USD on keys 2-5; study hard cap 120.00 USD from the engineering spent value before L1; per line C = S + min(W, 120.00 - study spend); a cap stop ends the study, any other non-zero rc stops it (no resend); no line starts after Sat 2026-12-12 22:30 EST; a cell over 6.00 pauses the study after its line until research's GO. Enforced by wrapper mw5.2 (sha256 fa944a6c8f01447047db954daed743351083b6c2f6e8706c728be8c7d9f7ce09) and driver t1brun.sh (sha256 f41514a80e17b021f41266a5bd6eb197b84a792528e9197201aa4567e01bc5e8). Research protocol t1b-protocol.md with amendments B1/B2, research/paper cc00354b1, sha256 d63e947c6dd370d4641f4b7af51435263329e42c8294d67155620a71cf1d4b41; decision rules (a)-(c) and the 9 rule as frozen there; no default change follows from T1b alone. Item number 43 is reserved for the T2 entry.
   - *Approval.* Owner in the PM session, 2026-12-10 ('Yes, run T1b'; cap '$120'), relayed verbatim, and in the lead session ('Yes, append deviation item 44 (T1b) as drafted, with research protocol cc00354b1 (sha256 d63e947c…4b41). I approve T1b with a hard cap of $120.').

45. **2026-12-10, RR post-RC1 replication supplement, exploratory (owner-approved).** Not RC1 entries, not pooled into any registered analysis, not quiet-window entries; no evidence line is reopened. On the frozen bench 3190b5597 (binary sha256 379ee27670b00a1c5a4f3a5a7b975aa7100b87c2ead18271a77935de61eeb741, bin-root re-hashed 46/46 against manifest cddd8b152 before each line), claude-opus-5-5, research share, `--timeout 600`, tuning briefs P001-P030 only; five lines in fixed order: RR-1 bench claude-direct-mgl + claude-tools at `--tool-iterations 6`, `--repairs 1`, seeds 31,32, medium (T1 replication, also A samples); RR-2 bench claude-tools at `--tool-iterations 2`, `--repairs 1`, seeds 31,32 (B samples); RR-3 aisong medium, hints yes, seed 1, one process per brief (C sample 4); RR-4 bench claude-direct-mgl, `--repairs 0`, seeds 21-30 (D draw 3), then the offline rank as in R-5 D1; RR-5 as RR-3 (C sample 5). Seeds are labels only; 31, 32 and 21-30 are unused by every earlier line (lead check of the run records, 2026-12-10). RR-3/RR-5 briefs run P001..P030 in order, each once per line. MIDI, T1b and T2 lines run between RR lines, never inside one. Study cap 150.00 USD from the research spent value before RR-1; per line or brief C = S + min(W, 150.00 - RR spend); a cap stop ends RR, any other non-zero rc stops it (no resend), except rc 3 under the rule of 1386e257b; R-block end checks with amended K07 and the automatic key switch apply; RR-3/RR-5 use the S1 per-brief room rule; a cell or brief over 6.00 USD pauses RR after its line until research's GO file; no line starts after Sat 2026-12-12 22:30 EST. This reverses T4's release of the research share's unused room to the MIDI lane by the amount RR spends, at most 150.00 USD of the 279.491272 USD research room, so at least 129.49 USD stays released to the MIDI lane. Enforced by wrapper rvr.sh (sha256 52e6ed341e7eab7b5f178f26c15622b07d11712275cb88cfaf13df49569a701f) and driver rr.sh (sha256 15ac1331fe105e3a33021080ebd32302268e5aeab9bca06822d18ee7704aa216). Research protocol rr-replication-protocol.md, research/paper c255a3fc2 (amendments C1, C2), sha256 262284573a3d2e335c743b432a34d7d57c9c02065fd7f619473846d16c4972bd; analysis as frozen there (RR-1 replication criterion: 90% paired Newcombe lower bound > 0; all arm samples descriptive sensitivity rows only, no tests, nothing joins the Holm family).
   - *Approval.* Owner in the research session, 2026-12-10 08:46 EST ('Yes, cap 150'), and in the PM session ('Run, cap $150 (Recommended)'), relayed verbatim, and in the lead session, 2026-12-10 ('Yes, append item 45 (Recommended)', in answer to 'Deviation item 45 (research's five repeat runs RR-1..RR-5, up to $150 from research's unused $279, at least $129 left for MIDI) is final. Do you approve appending it to the deviation files as drafted?').

43. **2026-12-10, MIDI lane T2, exploratory (owner-approved; number reserved in item 44).** Not evidence, not RC1, not pooled. On the unfrozen reserve build chore/reserve-share-midi 8555d5e46 (binary mg_qt_tests.exe sha256 44d35cd11ead4e056012c36d917cb5b61024876f9459899afb34dc9b90653ffb; 35 files match bin-manifest daf66d19b4bd8de5742e80f395f3361ef7403e1f1f26ffd4a854af20379fdbed; defaults IDENTICAL to the frozen build when its options are absent, defaults-identity/report.txt), label "unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence". aisong, claude-opus-5-5, effort high, duration 180, timeout 600, `--session-output-tokens 32768` on every song (A4-b); a 2 x 2 design of `--role-max-tokens` {400, 1500} x `--role-tool-turns` {4, 8}, the (400, 4) cell the study baseline; the first 12 MIDI-lane briefs (t2-briefs-12.txt sha256 ac89bd404e830e014d9e8d339d0849ea5bc759946cede63f79865125f34c1466) x seeds 1, 2 = 24 blocks, 96 songs, in t2-order.txt (sha256 7438a6cc8cdb2e293355d937fff78be914dda3b68165ba90aa46314733d46fe7). One stream: whole 4-cell blocks back to back, alternating with frozen-build MIDI batches only at block boundaries; per-song start and end logged with the preceding MIDI batch. Reserve share, hard cap 100.00 USD enforced by the binary; per song C = min(S + W, 100.00); a key refusal ends the song in flight (logged, not rerun), the key switches under the owner's automatic rule and T2 resumes at the next row; rc 3 is logged, not rerun; any other non-zero rc stops T2 (no resend); a song over 6.00 USD pauses the lane until research's GO; the reserve reaching 100.00 ends the study, reported with its number of complete blocks; no new song after Sat 2026-12-12 22:30 EST; inside the 800 USD on keys 2-5 under the credit gate. Enforced by wrapper v6 mwt2.sh (sha256 759b4d30f94523b74bea371624a10e15b50f13a59fa5454fda4b332edf939d3d) and block driver t2run.sh (sha256 068667a9789b4b7b422c7c7c96a407e162826334bbfd52b9be4156c8fa88e059). Research protocol midi-lane-studies-protocol.md with amendments A3-A8, research/paper ec5c4bf0a, sha256 9c4900dd6ee236739f3c92391cf28d96c96c69369e1b3051eb0f4ac7170cb24f; primary outcome, estimands and decision rules as frozen there; no product default changes from T2 alone.
   - *Approval.* Owner in the research session, 2026-12-09 23:09 EST ('yes i approve the two studies'), relayed verbatim; in the PM session, 2026-12-10 ~08:20 EST ('Add the setting (Recommended)') and ~09:00 EST ('Stay one at a time (Recommended)'), relayed verbatim; and in the lead session (2026-12-10, 'Yes, append item 43 (Recommended)', in answer to 'May I append deviation item 43 (the T2 study) to the deviation log as drafted? T2: 96 MIDI songs on the unfrozen reserve build (8555d5e46), testing role answer length (400 vs 1500 tokens) and tool turns (4 vs 8), $100 hard cap on the reserve share, research protocol 9c4900dd (A3-A8), research's GO given on the driver. The entry quotes your earlier approvals and this answer.').

46. **2026-12-10, E32: re-analysis on a corrected analysis build (owner-approved).** E32's run of record on the frozen build 3190b5597 ended not_run (analysis_error: RuntimeError, folder E32-r2): fold A's cross-fit threshold was k = +inf, a registered candidate meaning "flag nothing", and the analysis wrote it raw to /result/primary/thresholds/A, which the canonical writer refuses as a non-finite number. A Round 8 fix (round8/e32-nonfinite c268946b9d91493e51ffee4e3b9d47300112f480, on adee69769) writes non-finite values as null with a status and reason (k_status "infinite" for ±inf, "not_a_number" for NaN) and changes nothing else: the analysis still computes with k = +inf as registered, output on a fixture with no non-finite value is byte-identical to the frozen build (five finite planted cases, ten calls, identical bytes against a frozen-equivalent build of 3190b5597's evidence sources), and the planted test evidence.r8_e32_nonfinite covers the null cases. The analysis step alone is re-run on E32-r2's recorded results (hash-checked) with mg_evidence sha256 57769b49097545a526a99e7e357d3d9168abd766ba5825ff64b8262e48f9aa65, with no studio call and no spend, into E32-r3-analysis. The primary is graded under the registered rule. The result is reported beside the frozen not_run as a corrected-build re-analysis, not as a frozen-build result. Owner: 'Yes, append and run (Recommended)', in answer to 'May I append the E32 re-analysis deviation entry and then run E32's analysis step alone on its recorded results with the corrected tool? …' (10:28 EST, lead session); earlier in the PM session, 09:22 EST: "for e32 go with whats receommneded". Research rulings: rulings-2026-12-10.md §22, §25 and §28 at 2c37ae4dd.

47. **2026-12-10, RR post-RC1 replication supplement: RR-1 split by seed (owner-approved).** Amends item 45. The RR-1 gap test (11:50:11 EST, rc1-supp/RR-gap-tests.log, nothing sent) found that the registered whole-bench line (--arms claude-direct-mgl,claude-tools --prompts 30 --seeds 31,32 --repairs 1 --tool-iterations 6 --a4 no) has a dry-run worst case of 405.225980 USD against a research share room of 280.628522 (cap 500.00, committed 219.371478), so the frozen build's dry-run gate refuses it (at 3190b5597 the dry-run check refuses whenever committed plus run worst exceeds the share cap, with or without --cap). RR-1 therefore runs as two lines in order: RR-1a = --seeds 31, then RR-1b = --seeds 32, every other option as registered; each line is dry-run against the share room and sent under --cap C with C = S + min(W, 150.00 - supplement spend so far); the same cells, pairs, estimand, analysis and 150.00 USD cap; a cap stop inside either line ends the supplement (protocol §3). The protocol file is not edited. Driver rr.sh sha256 508048a97dcb42b16fb77502d942e458b6ab70c820f9db076d1e971fbc0a8cf3 (was 15ac1331) and wrapper rvr.sh sha256 6e8930ac842fd8947f302f0d43ec5580abd42b108c0a7694dfde7da08d4277ab (was 52e6ed34): bare RR-1 is refused, RR-1b needs RR-1a clean, RR-2 needs RR-1b clean, and each split line accepts only its own seed; no-send refusal tests 6/6 (exit 97 or 5, no binary started). Order unchanged: M6b, T1b L2, then RR-1a, RR-1b. Research rulings §52 (research/paper 4fd7d28ac); research GO on the two diffs, §58. Owner: 'Yes, append 47', in answer to 'May I append deviation item 47 for the RR-1 seed split?' (12:00 EST, lead session); earlier in the research session, 11:57 EST: "yes, approve the RR-1 seed split".
