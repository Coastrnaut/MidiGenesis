# RP-165 manuscript v2: status after pass 2 (2026-12-03)

Source: independent re-evaluation `reeval-paper.md` (23 findings). Scope of pass 1: findings 4-23 except the
reframing, title, thesis wording and length cut (findings 1-3 and the thesis part of 14), which wait for X8.
Files changed: `docs/lab/paper/manuscript.md` only. Argument nodes and `argument-map.md` unchanged (all 20 nodes
still six fields, at most 275 words; the map still matches the nodes). No claim verdict or evidence count changed.
Abstract: 655 words before, 651 after (finding 3 cut to 200 words deferred).

| # | Status | Where / why |
|---|---|---|
| 1 | fixed (pass 2) | Retitled "MidiGenesis: A Deterministic Symbolic-Composition System and an Offline Audit, with a Replay of 183 Recorded LLM-Written Plans"; one thesis sentence in Section 1 limited to X8's "supports" list (183/183 valid and compiled, byte-identical rerun and identical to the earlier build's hashes, 8 overlap notes lost in roundtrip, 176 scored plans declare stated key/metre and hinted tempo; quality and plan advantage out of scope). X8 added as Section 5.8 (inputs, plan 582394f2 committed before the run, pre-plan look, Tables 6-8, one exploratory key p per pairing with the parser-coverage reading, 79/183 unrealised-construct plans, deviations and post hoc items, a "What X8 supports" paragraph) and to the abstract, contributions, Sections 3.2/3.9 Table 2, 4.2-4.6, 6-10 and a reproducibility statement; detail in Appendix G.8. |
| 2 | fixed in text (pass 2); reruns not run | Section 5 opens with "Reading the confirmatory set" (X1/X4 generic; X2/X3/X7 ceiling or floor by design; post hoc findings carry no confirmatory claim); new Section 5.9 Table 9 gives per experiment the design limit, the post hoc finding and the Round 6 proposed rerun (E01, E42, E03, E06, E07, E43, E11), stated as not run. No new confirmatory claim. |
| 3 | fixed (pass 2) | Abstract 246 words, one paragraph, ending with the takeaway. Main body (abstract to AI statement) 9,062 words including headings and tables (7,786 without table rows), from about 16,400; references 3,085; appendices 19,348. Detail moved, not deleted: Appendix D (related work in full, Table D1), E (system details with code locations and inventory provenance), F (method detail, all 21 deviations), G (X1-X7 result detail, G.8 X8 detail, G.9 earlier negative results, G.10 audit list, G.11 first-revision provider text), H (blocked arms table), I (first-revision threats, limitations, claims, future work, conclusion), J (verification notes: lab status header, node tags per passage with new location, the two citation/verification comments). All 49 HTML comments removed from the whole file (content in Appendix J); no file:line references in the main text. |
| 4 | fixed | Sections 3.2-3.9 and Table 2 now describe only the pinned build; one pointer sentence after the status words in Section 3; new Appendix A "Changes after the pinned build" (Table A1: 926478c7, 71c309d2, 01326a11, 26fa60e6, 82c27ea5/a7b6f391, b17e7f04/a7b6f391, ebe068d8/a7b6f391, 5133b933, 115ed397, album MG-629/630 at a3408665). Post-pin sentences also removed from 5.2, 5.8 and 7.1 (pointers to Appendix A). |
| 5 | fixed | Section 4.5: "21 entries", entries 17-21 summarised; Section 4.2 states the version was unrecorded (deviation 18) and gives the version recovered post hoc from the build tree's CMake files (MSVC 19.51.36260.0, Visual Studio 2026 v18 Community; binaries in that tree still match the manifest hashes); Section 7.3 and Limitation 1 updated; implicit VS 2022 vs VS 2026 agreement mentioned as not a result. |
| 6 | fixed (manuscript); citation-count rerun deferred | Section 2.1 adds verified C01 links Liu and Tang 2026 (MusicConstraintBench; C01-R1, C01-R4 counted), Fernandes et al. 2026 (C01-R2 counted) and Dai et al. 2026 (C01-R1, C01-R4 counted), preprint status stated; "two preprints" corrected to three (MuseCoco, twelve-tone harness, Text2Score) in Section 3.2 and Appendix C.1; three reference entries added. Re-running the final-audit citation counts is the lead's (`final-audit.md`, integrate.py) and was not done here. |
| 7 | fixed | Section 5.9: the bare clause "a small model calling tools itself has also given more wrong answers" and its comment deleted. The Section 2.2 comment (Tran and Kiela, OneFlow) sits next to a cited sentence (Khatua et al. 2026), so no bare claim remains; the comment goes with the pass-2 comment strip. |
| 8 | text fixed (pass 2); runs not run | Section 5.6 states the re-serialisation confound and narrow material; Section 7 notes X8's plans are outside material but X8 ran no metric on them; Table 9 names E43 (graded levels, untouched baseline, constant and random control metrics) as the planned rerun; future work 2 extends X6/X7 to X8 plans and a random floor. |
| 9 | text fixed (pass 2); reference groups not run | Section 7 construct validity: no outside reference group; per-pass narrow reading kept (full list in Appendix I.1); X8 plans named as available outside material with no metric run; future work 2. |
| 10 | fixed | Abstract: the 0.68 bound removed, X4 given as enumerated counts; Section 4.4: Wilson intervals only for sampled units; Section 5.1: X1 intervals removed with a counts note; Table 4 replaces the Wilson column with fault types and refusal paths (12 fault types, 4 refusal paths); Section 5.4 and 7.2 reworded; deviation summary 15 updated. Wilson intervals kept for briefs, seeds and strategies (X2, X3, X5). |
| 11 | text fixed (pass 2); X4b not run | X4 is no longer a contribution of its own (contribution 3 lists it as confirming a generic property); Section 5.4 says X4 does not separate the design from a simpler whole-score check and persistent locks across actors stay design only; Table 9 names E06 (X4b) as the planned rerun; C07 unchanged (design only). |
| 12 | fixed (with verified citations only) | Contribution 4: metric tests and the system combination moved out of the "not found" list into a "not novelty claims" sentence; the remaining difference stated precisely. Section 2.6: a paragraph placing MGL against pre-LLM rule, grammar and constraint formalisms, citing only counted C03-R1 links (Fernández and Vico 2013; Herremans et al. 2017). Not cited (no verified link in lit/; candidates for a later verified pass): OpenMusic (Assayag et al., IRCAM, 1999 CMJ), PWConstraints / Patchwork (Laurson), Strasheela (Anders 2007 thesis; Anders and Miranda 2011 ACM Computing Surveys "Constraint programming systems for modeling music theories and composition"), Impro-Visor grammars (Keller and Morrison 2007), Haskore (Hudak et al. 1996) and Euterpea (Hudak, Haskell School of Music), Common Music (Taube), Steedman's jazz chord grammar (1984), GTTM-based generators (Lerdahl and Jackendoff), Cope's EMI, SuperCollider patterns and Csound score languages. |
| 13 | fixed | New Section 5.10 "Claims-versus-code audit": method, 23 items in four categories (10 contradicted, 7 scope, 4 from review rounds, 2 from code verification; 20 distinct), 12 fixed on main (8 behaviour, 4 documentation; two partly), 11 open, none changed an X1-X7 number; the method lesson stated. Sections 1 and 3 point to it. To make "every item is stated" true, clauses were added for items 5 (Section 3.3), 8 (Section 9), 11 (Section 7.1), 13 and 14 (Sections 3.7, 3.2). |
| 14 | fixed (pass 2) | Thesis sentence in Section 1 (no separate thesis in the abstract, which states the same evidence); argument-map "Combined thesis" replaced to match (velocity removed and listed as untested, cost and network boundaries marked design only, X8 added); map header and C16/C20 table rows updated. Node edits: C01 Experiments (X8 limit), C20 Experiments/Response (X8, one machine), C16 Claim "(velocity via MGL, untested)". `assertionoutline.md` has no thesis line (generated by integrate.py from lit/*.json), so it was not edited. Appendix J.2 replaces the scattered node comments with a passage-to-node table. |
| 15 | fixed (per-engine breakdown deferred) | Section 5.5 leads with the engine defect: 22 of 24 generated projects, 2,505 of 57,529 events (4.4%), 24-302 per affected piece, median 84.5 over 24, 1.8-6.2% of a piece; fixture row labelled "serialisation only"; abstract X5 bullet reframed and the fixture rate dropped from it. Per-engine counts need a new script over the decompile outputs (not computed). |
| 16 | fixed | Abstract, Section 4.3, 4.5 entry 12, 5.2 text and Table 3, Limitation 2: "5 of 23 non-default genres (6 of 24 including the default)"; B12 named as the default-preset brief. |
| 17 | fixed | Abstract, contribution 2 and Section 4.1 heading/definition use "analysis plan committed before the runs"; "our preregistration" in Sections 5.6, 5.8, 6, 7.1 and Limitation 3 changed to "analysis plan"; "preregistered" kept as "fixed in that plan" (defined in 4.1); the file name `preregistration.json` unchanged. Title has no such word (title is pass 2). |
| 18 | fixed | Abstract: inventory detail (110 vs 39 metrics, unpinned binary) removed (it stays in Sections 3 and 3.7); X6 bullet adds that leap recovery and phrase development failed the same test in MG-287. |
| 19 | fixed | Section 5.9 rewritten as a five-item failure-mode catalogue (plans refused; brief attributes lost; output cut off by reasoning; settings-dependent tool use; misleading diagnosis tool); all counts moved to Appendix B, Table B1, with a no-comparison caption; build difference from the pin stated first. |
| 20 | fixed | Item 14: Section 3.2 states `section.tension` is counted as compiled but read by no engine (verified at 6e97dd06: no generator reads `sec.tension`; `mgl coverage` marks it Compiled), and that cadence goals are validated only (the CADENCE no-effect warning is post-pin MG-637, so not stated). Item 1: Table 7 RQ18 row adds palette and harmonic signature unchecked, one fixed arc template, off-pin. Item 13: Section 3.7 adds that CLI `campaign` evolves on the composite alone (`campaign.cpp:160` at the pin) and that unknown values are handled by different rules (diversity search imputes 0.5 at the pin; four rules per the audit). |
| 21 | fixed (pass 2) | Main text keeps one rationale sentence with one or two citations per component; node-level warrants and counterarguments remain only in Appendix C (and the argument nodes); long hedge chains of Sections 2.2, 3.4 and 7 rewritten as short sentences; first-revision text kept in Appendices D-I. |
| 22 | fixed | Every SeraEdit number now attributed in the text to the R1 manuscript: Section 2.3 (with "not checked against the version of record"), contribution 4, Limitation 6; Section 2 intro and future work 10 already said so. Checking the SoftwareX version of record remains future work 10 (not reachable). |
| 23 | fixed | Conclusion: "should make them cheaper to run cleanly" replaced by "replay removes engine variance from those comparisons". |

Checks run: `node_words.py docs/lab/paper/argument-nodes` (20 nodes, six fields, max 275 words, unchanged); no
forbidden terms in the manuscript, nodes or map; post-pin commit hashes now appear only in Appendix A.

## Pass 2 (2026-12-03)

Scope: findings 1, 2, 3, 14 and the text-only remainder of 8, 9, 11 and 21, after X8 (RP-164, verified). Files
changed: `docs/lab/paper/manuscript.md`, `docs/lab/paper/argument-map.md`, nodes C01, C16 and C20, this file. Not
edited: `assertionoutline.md` (no thesis line; it is generated), C08, C13, C18 (now owned by the OpenAlex rerun
agents), lit/, ledger, deviations.md, exp/, round6.

- Title: MidiGenesis: A Deterministic Symbolic-Composition System and an Offline Audit, with a Replay of 183 Recorded
  LLM-Written Plans.
- Thesis (Section 1): On one machine and the pinned build, MidiGenesis's deterministic substrate turns recorded
  LLM-written plans into reproducible artefacts: all 183 plans that Claude and Qwen wrote in an earlier benchmark
  validated and compiled, realised byte-identically on rerun and identically to the output recorded on the earlier
  build, survived decompilation and recompilation except for 8 same-pitch overlapping notes, and, in all 176 plans
  scored for stated attributes, declared the stated key, the stated metre where there was one, and the hinted tempo;
  musical quality, and any advantage of plans over other designs, lie outside what we test.
- Word counts: abstract 246; main body 9,062 with headings and tables (7,786 without table rows); references 3,085;
  appendices 19,348.
- X8 claims checked against `exp/x8-results.md` "What X8 supports": no quality, no model variability, no Claude-Qwen
  or recorded-arm comparison, no tempo advantage (tempo only against P-hint, b = c = 0), key contrast read as parser
  coverage, unrealised constructs counted (79/183), deterministic measures as counts, the single exploratory key p
  per pairing labelled post hoc and uncorrected, analysis script written after the run disclosed.
- Correction found while integrating X8: Appendix B Table B1 said Qwen with 2 MGL tools had 30 failed cells;
  `cells.jsonl` has 31 (28 ok); corrected in B1 with a note.
- Main-table numbering is now 1-9 (X6 is Table 5; X8 Tables 6-8; design limits Table 9); appendix tables G2, G4-G6,
  G8a-c, D1, H1.
- Node word counts after edits (node_words.py): C01 271, C16 269, C20 275; all 20 nodes six fields, max 275. No
  verdict or evidence count changed.

Wanted node edits for the coordinator (C08 is owned by another agent; not applied here):
- C08 Experiments, append after the X1 sentence: "X8 (for, limit): 181/183 recorded LLM plans roundtrip identical; 8
  same-pitch overlaps dropped, none added." (adds 16 words; C08 was 259, so 275.) No change to C13 or C18 is needed
  for the thesis or X8.

Checks run: node_words.py on all nodes; no forbidden terms in the manuscript, nodes or map; no HTML comment left in
the manuscript; every appendix the main text cites exists; CRLF line endings kept.

## Pass 3 (2026-12-04 UTC)

Source: independent review `review-ms-v2.md` of manuscript v2 (20 findings and three highest-value edits), plus the
engineering fixes merged after the pin (3196e3e5, c7f9ed1c), the engineering-docs move (c9a05d51) and three newly
counted C03-R1 links for Section 2.6. Files changed: `docs/lab/paper/manuscript.md`, `deviations.md` (entry 22 and a
dated path note under entry 20), `argument-map.md` (combined thesis, pillars P1 and P3, one dependency line), nodes
C01, C17 and C20, `docs/lab/round6/paper-code-mismatches.md` (status lines for items 2, 3, 8, 10, 19; path note), this
file. Not edited: C08, C13, C18 (other agents), lit/, exp/, ledger, round6 tools. No claim verdict or evidence count
changed.

Facts established before writing:
- `repairs` in the MG-286 `cells.jsonl` counts further attempts after a plan the compiler rejected (the loop in
  `bench::generateRealArm`, `src/evolution/comparative_benchmark.cpp` at 15ddf6f1, increments it before each new
  attempt and sends the diagnostics back; `maxRepairs = 2`, `real-run-meta.json` `"repairs": 2`; `requests` =
  `repairs` + 1 for direct cells; in-loop `mgl_check` tool calls are not repairs). The product's song-session planner
  allows one repair turn (`kMaxLlmPlanRepairTurns = 1`, `include/midigenesis/orchestration/llm_song_plan.h` at
  6e97dd06). Accepted cells with 0 / 1 / 2 repair turns: Claude direct 0 / 12 / 42, Claude tools 14 / 41 / 0 (6 of
  the 14 with tool calls), Qwen direct 6 / 24 / 16, Qwen tools 28 / 0 / 0 (all with tool calls); total 48 / 77 / 58;
  125 of 183 within the product's limit.
- Generation build: Claude cells on 15ddf6f1 (first request 2026-12-01 21:43:34 UTC, one minute after the commit);
  Qwen cells 2026-12-02 11:37-18:08 UTC while the branch head moved 4bfaadf0 to 2f289c59 (`git diff 15ddf6f1 4bfaadf0
  -- src` empty; to 2f289c59 only `src/orchestration/full_song_workflow.cpp`). `git diff --stat 15ddf6f1..6e97dd06`
  over src and include for mgl, generators, theory, analysis, arrange, core, midi, export, evolution: 10 files, +164/-19
  (core/project.cpp, core/score.cpp, core/validate.cpp, evolution/comparative_benchmark.cpp, export/package.cpp,
  export/production_midi.cpp, midi/smf.cpp and three headers); nothing under src/mgl, src/generators, src/theory,
  src/analysis, src/arrange or src/cli. Non-merge commits: 884a10d5 (SMF export v2; benchmark hash pinned to v1),
  667f9405, 638aedf8 (performance and import bounds, identical results). 315 commits (233 non-merge) in the range.
- Post-pin fixes verified with `git show --stat`: 3196e3e5 (retry_policy.cpp/.h, resilience.cpp, claude_connect.cpp
  with `connect.pinned_unavailable`, audit.h `requested_model`, provider.cpp declared capabilities); c7f9ed1c (schema
  migration 0009 `engine_version`, package.cpp fidelity report, cli/main.cpp `musicxml_not_exported:`); c9a05d51 (docs
  moved to docs/lab/engineering and docs/lab/pdf). No paper file pointed at a moved engineering document; only
  deviation 20's `docs/pdf/` needed a dated note.

| # | Sev. | Status | Where / what |
|---|---|---|---|
| 1 | M | fixed | `repairs` meaning confirmed in code (above). Section 5.8 Inputs gives 48 / 77 / 58 accepted after 0 / 1 / 2 repair turns per arm, says the harness allowed two where the product allows one, and that tool arms could also check inside the loop; G.8 "Repair turns" paragraph with code locations; Table 6 column "Still valid and compile"; headline wording "remained valid" in abstract, thesis, scope box and conclusion; Section 9 adds "or that models write valid MGL unaided". |
| 2 | M | fixed | Denominator (183 of 229 recorded cells, accepted by the earlier build) in abstract, thesis, scope box and conclusion; scope box restores "accepted" and "2 via version-1 re-encoding". |
| 3 | M | fixed | Section 5.8 "The earlier build": commit 15ddf6f1 (Qwen up to 2f289c59), 10 files +164/-19 over the core paths from three commits, plan-language sources, engines and CLI unchanged, same workstation, earlier compiler unrecorded, harness vs CLI entry point, and the reading "cross-build identity is expected from this small code distance"; full file list in G.8; Limitation 1 and the argument map say "10 changed core files apart". |
| 4 | M | fixed | Thesis split into a substrate claim and a separate description of what the models wrote (copied into metadata, unchecked by the compiler); same split in the conclusion and the argument-map combined thesis. |
| 5 | M | fixed | Abstract and conclusion add the ITT clause: Qwen pipelines met the stated key in 23 and 13 of 30 prompts against the parser's 20; Section 5.8 states it too. |
| 6 | M | fixed | Metre dropped from the abstract; thesis, 5.8 and scope box say "the 10 plans whose prompt stated a metre". |
| 7 | M | fixed | "Declared keys are thus largely realised in the notes" replaced: P-text with wrong declared keys also scores 0.98, so the share checks that declaration and notes agree, not the key. |
| 8 | m+ | fixed | Abstract: "makes the realisation of recorded LLM plans reproducible and inspectable"; conclusion: replay lets the engine stage be re-executed exactly for each plan and seed, so engine output can be held fixed or sampled deliberately. |
| 9 | m+ | fixed | Section 4.3: all 20 fixtures written by the research session, an LLM coding agent (Claude Code), so X1 and X5 compile LLM-written plans, not from the product's provider path; Table 1 row, F.4, I.1.3, Section 7 external validity and the AI-assistance statement (facts for the authors' statement) updated. Verified in `docs/lab/songs/TRIAL.md`, `songs2/NOTES.md`, `ep-pilot/BIBLE.md`. |
| 10 | m+ | fixed | "Section 7.1" pointers: 5.6 to Section 7, Table A1 and G.2 to Appendix I.1.1; E.7 pointer to Appendix F.2 deviation 5; appendix preface and J both say Appendices C-I; Section 3.4 now names the developer wire log, matching deviation 21. |
| 11 | m+ | fixed | "But see Tam et al. (2024)" in Section 3.2; "but see Pillai et al. (2014)" in Section 3.6. |
| 12 | m | fixed | Key p values removed from the main text (5.8 and Section 7 conclusion validity); b/c counts and phrasing classes kept; p values stay in G.8; contrast called a deterministic property of parser coverage. |
| 13 | m | fixed | Main text: MG-286 and MG-287 named once each as "repository record" with descriptive names ("earlier plan benchmark", "earlier metric study"); Table 2 row without MG-375/MG-607/P1a; RQ numbers removed from Sections 6, 9 and future work (kept in Appendix H); Table 8 (was 9) without E-codes or "Round 6"; "engineering round" removed; "research session" defined in 4.3. |
| 14 | m | fixed | One "Scope of X8" box ends 5.8; Sections 7 and 8 point to it; Table 8 (constructs) moved out (Table G8c holds all constructs), one sentence left; 5.10 and 5.11 cut to three sentences each; repeated caveats removed from 5.8, 7 and 9. Main body 8,994 words with tables (7,802 without) despite the new repair and build paragraphs. |
| 15 | m | fixed | Abstract 219 words, no experiment labels, "two after a MIDI-export format change", "metrics assigned to the wrong test", "176 scored plans" stated as such. |
| 16 | m | fixed | Orphan S. Dai et al. 2021 removed; reference preamble and "(identity from ...)" / counterarguments notes moved to Appendix J.3; text uses "C. Dai et al. 2026" and "S. Dai et al. 2020/2022" (main and C.1, D.1, E.2). |
| 17 | m | fixed | J.4 corrected (C01, C17, C20 record X8; C08's entry is with its owner); C17 node gains an X8 line (275 words); argument-map pillars P1 (long-form structure untested) and P3 (design only, untested) narrowed. |
| 18 | m | fixed | Deviation 22 appended for X8 (script timing, post hoc items, pass-3 additions, p values moved); Sections 4.5 and F.2 say 22 entries, "19 updated on 2026-12-04", and split 19 experiment entries from 3 process/wording entries (19-21); 5.8's deviations paragraph moved to G.8 and pointed to deviation 22. |
| 19 | m | fixed | Contribution 1: 17 from re-reading design-based statements, 6 from review rounds and code checks; Table A1 marks items 11 and 23 (and the new 8, 10) "in part" and item 1 "not a fix"; MG-286's offline (5.10, G.9) and real-provider (5.8) arms named as one benchmark. |
| 20 | m | fixed | Table 2 row: "observed (exploratory provider runs, Appendix B); tested-X8"; Table 6 All row "181 (the same 2 overlap plans)" and text "in the same two plans". |
| E1 | - | done | Highest-value edit 1 (abstract, thesis, supports paragraph, conclusion rewritten together): findings 1, 2, 4, 5, 6, 8, 15. |
| E2 | - | done | Highest-value edit 2 (earlier build and code distance): finding 3. |
| E3 | - | done | Highest-value edit 3 (mechanical pass): findings 7, 9, 10, 11, 16, 17, 18. |

Also in pass 3:
- Appendix A: rows for items 2, 3, 19 (3196e3e5) and 8, 10 in part (c7f9ed1c; remainder: screen provenance, MODULATE
  key changes, MIDI overlap report); Section 5.12 and G.10 now say 17 fixed (4 in part: 8, 10, 11, 23; 12 behaviour,
  5 documentation or labels), 6 open (1, 13, 14, 15, 16, 17).
- Section 2.6: Anders 2007, Pachet and Roy 2001 (with the Sec 2.3 plan-then-realise precedent, as described there),
  Keller and Morrison 2007 cited as counted C03-R1 links; Hudak 2012 (HSoM draft v2.4) as related work only, disclosed
  in J.3; four reference entries added.
- Word counts: abstract 219 (from 246); main body 8,994 with tables, 7,802 without (from 8,814 / 7,535); references
  3,002; appendices 20,603. Nodes: C01 275, C17 275, C20 275; all 20 six fields, max 275 (node_words.py).

Checks run: node_words.py; ms word counter; every reference entry cited and the four new citations present; no
forbidden terms in edited files; no HTML comment in the manuscript; CRLF kept in CRLF files.

- 2026-12-04 (UTC): the same overstatement was also removed from the generated `exp/x8-results.md` (x8_analyze.py line 590), and the prompts path in x8_analyze.py/x8_run.py now points at docs/lab/engineering/protocol. On regeneration only that sentence and the script hash in the manifest changed.

- 2026-12-04 (UTC), finding #16: provenance notes were removed from 34 of the 95 reference entries; 31 are recorded word for word in lit/*.json, and Poćwiardowski and Yu are recorded in other words. The one note recorded nowhere else: Khatua et al. 2026, "publication venue not verified" (it is still listed as an arXiv preprint). Appendix J.3 now points to lit/*.json; the EMNLP DOI for MusicAgent (from C03.json) was added.

- 2026-12-04 (UTC), RP-168 finding 4: the per-role tool cap is 16 at the pin (`src/orchestration/role_tools.cpp:199`, kMaxRoleTools); 20 is the strict-tool cap per provider request (`src/ai/toolloop.cpp:58`). Sections 3.4 and 5.x corrected. Findings 1-3 (roles 14, metrics 118/47, constructs 129, presets 57 on main) are post-pin changes; the paper values match the pin. Finding 5: determinism is already scoped to one machine and one build.
