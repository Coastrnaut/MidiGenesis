# Steer 12.2: OPP-19 to OPP-27 and the 12.2.4 sources (research review)

2026-12-09 EST, research. Snapshot: round8/integ 463505914, backlog 2df1d91f6 (round8-plan.md there).
Reviewed copy of steer.md: round8/integ ee41ad5c1. Advice to the PM for 12.3. It authorizes nothing and allocates no IDs.
Written early on a coordinator deadline. Items marked PARTIAL were not fully checked.
Owner context applied: RC1 exploratory; musician-first DAW value; no manual Ableton step (REAPER scripts instead);
no participant study; metrics are guards.

## 1. Summary table

| OPP | Evidence check | Already covered by | User value (DAW musician) | Research rank / size |
|---|---|---|---|---|
| 19 reproduction ladder | Partly accurate | deviations.md items 38-40; rev13-reproduction-plan.md | Low | 6 / M (mostly done) |
| 20 recovery, progress, keyboard | Accurate | MG-1074..1077, MG-1092, MG-1093 | High | 1 / S (fold into existing) |
| 21 renderer acoustic checks | Partly accurate | metric_audio.cpp audio.* metrics; OPP-06 | Low | 8 / S |
| 22 retire Python glue | Accurate | MG-1028..1035, MG-1042..1048, MG-1082..1087 | Low | 7 / none new (already planned) |
| 23 preview latency, cache, cancel | Partly accurate; one citation wrong | MG-518/519 (done), MG-1073, MG-1096 | Medium-low | 5 / S |
| 24 400 USD study | Accurate | MG-1109, MG-1110, MG-1102..1106; study400 design rev c | Medium | 3 / none new |
| 25 cross-platform packaging | Partly accurate | C55/C56 packages, MG-989, MG-1093, MG-1094 | Low (Windows users) | 9 / M |
| 26 album compression | Partly accurate | MG-1079 (AB 4096 truncation) | Low | 4 / S (cheaper variant) |
| 27 seed and control sensitivity | Accurate | RC1 E09, E41, E59; MG-1103, MG-1108 | Medium | 2 / S |

Ranking reason: OPP-20 and OPP-27 touch what a musician sees (trustworthy saving, controls that actually change the
notes). OPP-24 already holds the S-vs-W question that decides whether scoped edits help. The rest is mostly done or
infrastructure.

## 2. Per OPP

### OPP-19 Reproduction ladder
1. Evidence. `docs/lab/paper/v2/reproduction-rules.md:5-31,44-54` holds the units, tolerances and closed cause list:
   accurate. But Track A in that file (line 7) is "independent Windows host"; it was redefined on 2026-12-09 by
   `docs/lab/paper/deviations.md:245` (item 38, WSL Linux, same host), `:248` (item 39, A-ind macOS) and `:251`
   (item 40, step W first). OPP-19 cites the superseded table. `docs/lab/macos.md:14` (macOS reproduces committed
   Windows sample MIDIs byte for byte) supports it; `:15` is about security, not reproduction. Wrong detail: OPP-19 says
   "same authorized source and DEV inputs"; items 38-40 re-derive RC1 results from saved RC1 inputs and stored
   outputs, not DEV inputs.
2. Value: low. A musician does not see it; it supports the paper.
3. Missed risks: E43/E63 are not_run (holdout sealed), so every track must report them as not reproduced, never as
   reproduced. A Windows update can change ucrtbase during the ladder (reproduction-rules.md:42). A WSL leg on the
   same host is not independent (item 38 says so; the paper must keep that label).
4. Cheaper variant: none needed. Already designed and ordered by the owner; only execution remains.

### OPP-20 Recovery, progress, keyboard and refusal
1. Evidence. `src/gui/document.cpp:69-87` sets up save, checkpoint and journal timers; `:132-157` commitEdit with
   stale refresh; `:159-183` flushPending; `:187-260` async store on a writer thread. Accurate.
   `.specify/memory/constitution.md:72-73` requires lock/stale checks before mutation and "acknowledge saved only after
   durable transaction commit": accurate.
   Covered by MG-1074 (first-song path), MG-1075 (stale-revision message), MG-1076 (keyboard, focus, small window,
   large font), MG-1077 (recovery messages), MG-1092 (disk full, crash save), MG-1093 (paths).
2. Value: high. Losing an edit or a silent hang breaks trust before any MIDI reaches the DAW.
3. Missed risk: `document.cpp:162-166` blocks the UI thread on purpose while a store is in flight (undo, export, close
   wait for it). Under a slow or full disk this is the hang ChatGPT warns about. A fault test should bound that wait
   and show progress. Also: "keyboard-only" checks must be automated (Qt offscreen), not a person.
4. Variant: no new feature. Add two acceptance lines to MG-1092 and MG-1077 (bounded wait on a stalled store;
   saved/pending/error label checked against the store result).

### OPP-21 Renderer-controlled acoustic evaluation
1. Evidence. `include/midigenesis/export/fluidsynth.h:2-5` (user-installed, never bundled, oscillator default) and
   `tests/fluidsynth/CMakeLists.txt:5-39` (substitute libraries, "never real evidence"): accurate. Not mentioned:
   the objective checks already exist as metrics, `src/analysis/metric_audio.cpp:93-107` (rms, peak, clipping_ratio,
   crest factor, silence_fraction, transient density, spectral centroid).
2. Value: low. A musician bringing MIDI into a DAW uses their own instruments; the preview renderer is not delivered.
3. Missed risks: needs a lawful real FluidSynth and bank on the test host (owner Q4); reproduction rules exclude audio
   from Track B (reproduction-rules.md:29), so acoustic results can never join the reproduced claims.
4. Variant: engineering QA only (as research said before): one real-backend smoke test that reuses the audio.* metrics,
   after the OPP-06 rights decision. Not an experiment.

### OPP-22 Retire Python glue with proof
1. Evidence. `scripts/experiments/README.md:24-45` (what stays Python, thin wrappers, equivalence logs) and
   `docs/lab/engineering/rounds/post-experiments-sweep.md:24-33` (items 6 and 16) are accurate.
   Covered by MG-1082..1087 and MG-1035 (fixture shrink).
2. Value: low for musicians.
3. Missed risk: MG-1084's exception list ("only .specify/ and the Ableton path") predates the 2026-12-09 docs-Python
   amendment (Sphinx environment) and the ReaScript Lua exception; the policy test would refuse the docs environment.
   Also the stats parity oracle must stay until `governance.r6_stats_parity` covers every method.
4. Variant: no new work; one amendment to MG-1084's exception list.

### OPP-23 Preview latency, cache identity, cancel
1. Evidence. `include/midigenesis/export/render_cache.h:2-6,25-52` already keys the cache by composition SHA-256,
   instrument identity, region and settings, bounded at 256 MiB with LRU. `src/export/fluidsynth.cpp:157-159` puts
   backend version and the bank sha prefix in that identity. `src/export/streaming.cpp:18-30` cancels and joins;
   `:80-82` records first-chunk time. So most of the proposed acceptance already exists (MG-518/519).
   Wrong citation: `src/orchestration/variant_jobs.cpp:268-276` is variant-spec limit validation (model label,
   profile, request/token/time limits), not preview latency or caching.
2. Value: medium-low. Fast audition helps choosing variants, but the DAW is where the musician listens.
3. Missed risk: the bank identity uses a 12-hex sha prefix only (fluidsynth.cpp:159); fine in practice, but name it.
   Stuck notes matter for live MIDI out (Winmm), not for offline render; test all-notes-off there (MG-1073).
4. Variant: fold the warm/cold p50 measurement into MG-1096; no new feature.

### OPP-24 Exploratory S / W / S-nolock study
1. Evidence. MG-1109 (scoped paid builder), MG-1110 (overlap audit, blocks sealing), MG-1102..1106 exist in
   round8-plan.md at 2df1d91f6. Accurate. Research design is study400-exploratory-design.md rev c (coded arms, B'
   control); funding only by route (i) or (ii) (study400-brief-source-options.md:431-449).
2. Value: medium. It tests whether scoped edits keep the rest of the song intact, which is the musician's case.
3. Missed risks: briefs are research-written, so the author knows the arms (keep coded labels until analysis freeze);
   the current API keys expire Dec 13, so the money needs a new dated cap and key route; no reuse of RC1 briefs.
4. Variant: none. Keep as is.

### OPP-25 Cross-platform packaging and offline readiness
1. Evidence. `src/qt/CMakeLists.txt:16-17` (Secret Service, no plaintext fallback) and `:29-31` (dlopen for FluidSynth
   and projectM): accurate. Not mentioned: packaging already exists, `cmake/MidiGenesisInstall.cmake:29-63,85-122`
   (chores C55/C56 Linux and macOS packages, licence texts, VC++ runtime), and rc.1 packages were approved.
   MG-1094 holds the platform matrix and license rerun.
2. Value: low for the owner's Windows + DAW workflow.
3. Missed risks: macOS has no offline-probe observer yet (macos.md:15); macOS packages unsigned; the old macOS branch
   carries licence texts the owner's term scan forbids (post-experiments-sweep.md:28).
4. Variant: fold the clean-install launch check into MG-1094; no new feature.

### OPP-26 Album-stage output compression
1. Evidence. The AB 4096 limit is real: `tests/tools/real_validation.cpp:3304` (AB, Claude, 4096 tokens, 0 repairs);
   post-experiments-sweep.md:26 (item 7). Covered by MG-1079 (truncation). Not mentioned: this is the paid test
   harness (MG-1081 moves it to mg_real_run), not the product album path; `src/composer/album*.cpp` has no 4096 limit.
2. Value: low for the product today.
3. Missed risks: a compressed AB changes a registered stage table (needs a dated deviation and a new stage version);
   shorter output can hide dropped fields.
4. Cheaper variant: use the provider's output limit for AB (as the plan request now does, 4096 only as fallback) and
   refuse on `stop_reason max_tokens`; replay the RC1 truncated responses offline. Compression study only if that fails.

### OPP-27 Constraint sensitivity and seed robustness
1. Evidence. `src/generators/edit.cpp:140` (root RandomStream from the seed) and `:157` (per-track substream):
   accurate. Line 139 also copies key and chords from metadata (`ctx.key = c.key`), which is where the metadata vs
   actual-note gap can enter (FB-028 / MG-1108: D minor declared, F# sounded). MG-1010, MG-1054, MG-1058, MG-1107,
   MG-1108 exist.
2. Value: medium. A control that does not change the notes is a direct musician complaint.
3. Missed risk: large overlap with RC1 E09 (seed variance), E41 (metamorphic census) and E59 (trivial-generator
   controls), and with MG-1103 controls. Running it before those report repeats them.
4. Variant: merge into R-A with OPP-08; run only the constraint contrasts E09/E41/E59 do not cover, after they report.

## 3. Sources in 12.2.4

| Source | Reachable | Says what 12.2.4 claims? |
|---|---|---|
| Louie et al., CHI 2020, doi 10.1145/3313831.3376739 | Crossref yes | Yes (metadata). Title "Novice-AI Music Co-Creation via AI-Steering Tools for Deep Generative Models", CHI 2020. Full text PARTIAL: not reviewed. |
| Huang et al., AI Song Contest, arXiv 2010.05388 and Google page | yes | Yes. Abstract: "more decomposable, steerable, interpretable, and adaptive". |
| ComposerX, arXiv 2404.18081 | yes | Yes. Multi-agent symbolic composition with LLMs (GPT-4 agents). |
| Can LLMs understand LilyPond?, arXiv 2606.08722 | yes | Yes. "executable LilyPond generation is achievable in zero-shot settings"; reports descriptor vs embedding disagreement. |
| MusPy docs and metrics page | yes | Partly. Metrics are pitch/rhythm/other descriptors; "Return NaN if no note is found" supports "undefined for empty inputs". The metrics page does not cite the Dong et al. ISMIR 2020 paper itself; the attribution is right for the toolkit but not shown on that page. |
| Survey on Evaluation Metrics, arXiv 2509.00051 | yes | Partly. Covers audio and symbolic metrics; it does not state "no single measure covers all aspects" outright. |
| 2026 review, doi 10.1007/s10462-026-11582-x | Crossref yes | Partly. Real title: "Recent advances in music generation: methods, evaluation, and challenges" (Duan, Yu, Briot, AI Review 2026). A general generation review, not an evaluation-metrics review. Full text PARTIAL: not reviewed. |
| Ableton "Understanding MIDI files" | yes (blocks some bots, 403) | Yes. Live imports "SMF0, SMF1 and SMF2"; exports SMF0 only, one clip at a time, at 96 ppq; consolidate to export a track. |
| Ableton "Importing a tempo map" | yes (403 to some bots) | Yes, with a condition 12.2.4 omits: the file must include notes spanning the whole tempo change; Live cannot export a tempo map. |
| Ableton "Using Live Clips" | yes (403 to some bots) | Yes. .alc stores clips "along with their respective device chains and settings". |
| Ableton manual "Editing MIDI" | yes | Partly. Covers note editing; export and consolidation are in other chapters, not this one. |
| Ableton Live Set Export docs | yes | Partly. It is an iOS Objective-C library (libALSExportKit.a) that "allows an application to write Ableton Live project files"; licence by request form. Not usable on Windows desktop; supports keeping it out of scope. |
| MIDI Association, Standard MIDI Files | yes | Yes. Lists SMF and the separate MIDI Clip File "using the Universal MIDI Packet data format". |
| MIDI 2.0 core specification collection | yes | Yes. Six documents, including UMP v1.1.2 and the MIDI Clip File v1.0. |
| UMP and MIDI 2.0 protocol page | yes | Yes. Translation to and from MIDI 1.0 "is given high priority"; no MIDI-file claim on that page. |
| CTest manual (CMake 4.5.1 at fetch) | yes | Mostly yes. json-v1 (`--show-only=json-v1`), resource allocation and -R/-L/-E selection are in it; the fixture properties (FIXTURES_SETUP/REQUIRED) are in the property docs, the manual only has -FA/-FS/-FC. |
| Rothermel and Harrold, IEEE 689399 | yes (202) | Yes (metadata). "Empirical studies of a safe regression test selection technique", IEEE TSE 1998. Full text PARTIAL: not reviewed. |
| Regression selection review, doi 10.1145/3057269 | Crossref yes | Yes (metadata). Kazmi et al., "Effective Regression Test Case Selection", ACM Computing Surveys 2017. Full text PARTIAL: not reviewed. |
| FluidSynth site, Licensing FAQ, LGPL-2.1 text | all return 200 | PARTIAL: not reviewed for content. |

Dead links: none. Three Ableton help pages return 403 to some automated clients but load with a browser user agent.

## 4. Wrong or outdated claims in 12.2 (OPP-19..27 and 12.2.4)
1. OPP-23 cites `variant_jobs.cpp:268-276` for preview latency and cache; those lines validate variant-job limits.
2. OPP-23's proposed cache key (revision, backend/bank version, gain, rate) already exists (render_cache.h:42-52,
   fluidsynth.cpp:157-159).
3. OPP-19 cites the superseded Track A table and says "DEV inputs"; items 38-40 (2026-12-09) re-derive RC1 results.
4. OPP-21 omits the existing audio.* metrics (metric_audio.cpp:93-107).
5. OPP-25 omits the existing Linux/macOS packages (MidiGenesisInstall.cmake, C55/C56).
6. OPP-26 treats the AB 4096 stage as album product behaviour; it is in the paid test harness only.
7. 12.2.4: the 2026 "review" is a general music-generation review; the Live Set Export API is iOS-only; the tempo-map
   import needs spanning notes.
