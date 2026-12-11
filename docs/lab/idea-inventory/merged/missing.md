## a-round8-round7/missing.md
# Part a-round8-round7: missing and partly-done ideas

Scope: docs/lab/round8/ (2 files) and docs/lab/round7/ (10 files), read at 58868b246. Ids R-IDEA-0001..0074.
Full rows are in ideas.tsv. Only "missing" and "partly done" rows are listed here, grouped by theme.

## Independent C++ oracles (Round 8, F33/F34)

The stats and theory oracles exist on main (tests/oracles/stats_methods, tests/oracles/theory), but their ledger
records (MG-1047..1050) are still pending and several rules are only partly met.

- **R-IDEA-0002 (partly done)**: separate algorithms. The theory key estimator uses the same procedure as the product
  and waits for research's "R2 exception" ruling.
- **R-IDEA-0003 (partly done)**: published-table goldens. The stats oracle was written from the author's memory with
  no paper opened, so the goldens are not yet anchored to published tables, and research has not hand-checked them.
- **R-IDEA-0004 (partly done)**: parity before removal. A three-way parity check and a native parity test exist. The
  Python governance.r6_stats_parity is still registered, and some methods are not in the oracle (TOST, Kendall tau-b,
  rank-biserial, eigen/MTMM).
- **R-IDEA-0005 (partly done)**: no shared tables. The key-profile table is shared with the product, typed from the
  definitions file rather than the publication, and too short for the long-literal guard to see.
- **R-IDEA-0006 (partly done)**: stated tolerances. The tolerances are fixed, but the parity logs do not name the
  ucrtbase or glibc version.
- **R-IDEA-0007 (partly done)**: research review before implement. The protocols leave items for research to check
  or rule on, and no RP id holds that review.
- **R-IDEA-0010 (partly done)**: bootstrap. The Monte Carlo check exists. The exact check against the product's
  resample indices cannot run, because the product exports no indices. That leaves the quantile off-by-one risk
  against the product unchecked.
- **R-IDEA-0011 (missing)**: a different eigenvalue method from the product's Jacobi. jacobiEigenvalues,
  effectiveNumber and MTMM are "not in the oracle, follow-up", with no id.

## Retiring research-owned Python (Round 8, Q4/Q7)

- **R-IDEA-0013 (partly done)**: the rerun-and-compare step before research deletes a docs/lab tool. The engineering
  side is MG-1017. The ledger says the research deletion "is research work, not an MG id", so nothing tracks it.
- **R-IDEA-0014 (partly done)**: retiring the one-off studies. Each file's retire disposition is recorded, but no id
  does the retirement or writes the path/commit/sha256 index.

## Experiment Python to C++ (Round 7 carry-over)

- **R-IDEA-0033 (partly done)**: mg_evidence covers the pipeline, but evidence.py (1868 lines), run_experiment.py,
  studio.py, validity.py (3846) and corpus.py remain. The rest waits on MG-1082 and MG-1084.
- **R-IDEA-0044 (partly done)**: the C++ runner is about 2.5x slower. This is noted in the backlog (W02) only, with no
  MG id.

## Track C equivalence leftovers

- **R-IDEA-0054 (missing)**: the open limitations D2 (full-D E04), D8 (E17 record vs seam-table, T015), D14 (E44
  480-row case), D17 (E50 full-S in CTest) and D18 (E51 planted agreement cases) are disclosed as deviations. No id
  closes them for a later run.
- **R-IDEA-0056 (partly done)**: the E15 stack-overflow recheck relies on the gate build passing, and the C22 key
  reading is not ported. No id covers the port.

## Run provenance and custody

- **R-IDEA-0038 (partly done)**: the call-provenance check (C2/FZ-06) is a manual checklist step. No automated check
  marks a run not_run / provenance_mismatch.
- **R-IDEA-0047 (partly done)**: the private copy of the bin-root release folder could not be verified from this
  repository (the custody repository is out of scope here).
- **R-IDEA-0060 (partly done)**: quiet windows and agent-count logging exist. The 1.5x-gate-time throttle signal does
  not appear anywhere.
- **R-IDEA-0062 (partly done)**: two-figure budgeting (worst-case reservation plus expected spend) appears in the
  400 USD study rule, but no per-arm pre-check exists.

## Records

- **R-IDEA-0043 (missing)**: the MG-965 wording note. Amendment 003 still says studio.py stays byte-unchanged, which
  became untrue after fa57165b3. This is a small, reversible record fix.

## Round 7 study design (not activated)

- **R-IDEA-0064 (missing)**: S2, roles vs a single agent, with per-role matched accounting. It is still a
  precision-only candidate (CS-7) with no id.
- **R-IDEA-0066 (missing)**: S4, plan vs seed sensitivity, with plan-variant generation. It is a cheap candidate
  (CS-4, 0-40 USD) with no id.
- **R-IDEA-0069 (missing)**: S7 section-aware planning, S8 album bible and S10 edit safety. They are candidates only.
- **R-IDEA-0070 (partly done)**: the common study protocol (brief as the unit, ITT, one Holm family, independent
  checker, sealed new briefs, mechanism-first arm pairs). Parts were reused in the 400 USD study and RP-031, but there
  is no activated Round 7 study.

## b1-prompts-1/missing.md
# Part b1-prompts-1: missing and partly done ideas

Scope: docs/lab/round6/prompts.md lines 1-8900 at 58868b246 (preamble, index, sections R6-001 to R6-141). Ids R-IDEA-1000..1131. Full rows are in ideas.tsv.

## Evidence pipeline built but not recorded

- R-IDEA-1064..1071, R-IDEA-1074 (R6-076 run-all, R6-077 journal, R6-078 self-check, R6-079 bundle, R6-080 clean room, R6-081 lineage, R6-082 tables, R6-083 drift check, R6-090 evidence pack). The commands and their tests exist (scripts/experiments/README.md:9 and :19, tools/evidence/tables.h, tools/evidence/release.cpp). Their ledger records MG-786, 789, 790, 791, 795, 796, 821, 824 and 826 are still pending. They wait for the run on the frozen evidence build, not for more code.

## Agent working rules kept only in the prompt

- R-IDEA-1113: build at below-normal priority with 8 jobs, the `call exit` wrapper and the test-count check before the final run. The priority rule is in CLAUDE.md, but nothing checks the test count (`ctest -N` total equal to the named tests). A small check in the gate or premerge step would catch a feature whose regex matches fewer tests than it names.
- R-IDEA-1116: the blocker rule (stop after three failed repairs of the same failure, with resume instructions). CLAUDE.md parks real blockers but does not have the three-attempt limit.
- R-IDEA-1117: the fixed final report format. It is only a template, and no tool reads or checks it.

## Optional extensions outside the Round 6 pass

These were deferred on purpose. Each one needs an owner decision, a download, rights or spend.

- R-IDEA-1125: a cross-toolchain or second-machine arm for the E01 determinism census and the clean-room check. Linux and macOS CI exist now, so a registered cross-platform E01 arm may be cheap to add later.
- R-IDEA-1126: a power-cut arm for E08. Only process kill is simulated.
- R-IDEA-1127: a third-party MIDI reader as a third comparison method for E07.
- R-IDEA-1128: OS packet capture (pktmon or ETW) for the egress checks. This needs elevated rights. Polling the connection table out of process stays the primary method.
- R-IDEA-1129: a detached owner-key signature on the evidence bundle. The bundle is hashed but not signed.
- R-IDEA-1131 (partly done): live Claude or Qwen providers through the studio CLI, and live arms for E29 and E34. The studio CLI still refuses real providers. Paid runs happen only in the separate real_validation lanes.

## b2-prompts-2/missing.md
# Idea inventory b2-prompts-2: missing and partly done

Scope: docs/lab/round6/prompts.md lines 8901-17798 at 58868b246 (Round 6 features R6-141..R6-293). Rows are in ideas.tsv.

## Paid or live model arms

- R-IDEA-2116 (missing): optional paid or live-local arms for the brief robustness harness, E42, the E50 repairer and the operator session. Each needs a new owner cap and was never part of pass; no id exists, so they stay open ideas for a funded round.
- R-IDEA-2117 (partly done): a live LLM critic arm for E47. The mock and deterministic arms are in MG-803; the backlog plans a narrowed local-Qwen critique role reusing the E47 planted pairs, but it has no id yet.

## Measurement scope

- R-IDEA-2118 (missing): a second-host arm for the E46 performance census. It needs owner hardware; the related MG-1097 covers second-host reproduction of the study build, not these timings.
- R-IDEA-2123 (missing): report cross-compiler golden agreement (local MSVC vs CI VS 2022) as evidence. It is noted only as an opportunity in paper-code-mismatches.md item 16.

## Product follow-ups

- R-IDEA-2119 (missing): add the read-only critique-support and MGL grammar MCP tools to the in-app role tool subsets. The tools exist for Claude Code, but the role subset decision was deferred and never taken.
- R-IDEA-2120 (partly done): make boundary-aware melody and transition generation the default once E17 reports. The opt-in engine mode exists; the default switch has no id.
- R-IDEA-2121 (missing): file product defects found by the E41, E49 and E51 censuses as separate bug ids. Those entries are still pending, so no follow-up ids can exist yet; the rule needs a home when they run.

## Process tooling

- R-IDEA-2124 (partly done): conflict-free shared source registers (RP-167 P3). RP-174 specified the layout and validator; no engineering change to the registers was found.

## c-ledger-proposal/missing.md
# c-ledger-proposal: missing and partly done ideas

Scope: docs/lab/round6/ledger-proposal.json and docs/lab/round6/ledger.json at 58868b246.

How the files were read: every one of the 226 proposed features was parsed and matched by name to
.autonomy/ledger.json. All 226 reached the main ledger as MG-644..MG-869 (168 pass, 58 pending), in the
same order as docs/lab/engineering/rounds/round6/id-map.json. Their scope text is byte-identical except
45 entries that differ only by a final full stop or a moved literature path, and their acceptance text is
identical except R6-201 (MG-766), where the main ledger adds one held-out guard test. The remaining text
(header, warning, themes, batch plan, mg_order) and the six side-ledger records were read line by line.

## Process

- R-IDEA-3234 (partly done): shared append-only registries (CMake source lists, ctest registration, MCP
  tool table, CLI command table) are not file areas, and the lead merges their one-line appends. This is
  done in practice, but no rule or tool records it. process-friction.md:83 counts these registers as the
  largest source of merge conflicts.

## Record keeping (flag, not missing work)

- R-IDEA-3226..3231: RP-158..RP-163 (the inventory, plan, ledger proposal, prompts, preregistration and
  expansion) exist only in docs/lab/round6/ledger.json, still marked implemented_awaiting_review. Their
  ids never reached docs/lab/paper/ledger.json, which skips from RP-157 to RP-164. The deliverables exist,
  so the work is done, but the paper ledger has no record of it.

No proposed R6 feature is missing from the main ledger.

## d-round6-docs/missing.md
# Part d-round6-docs: missing and partly-done ideas

Scope: docs/lab/round6 experiments-r6.md, round6-plan.md, inventory.md, paper-code-mismatches.md, power-recheck.md,
experiments-path-map.md and e17-transition-variants/, read at commit 58868b246. Row ids refer to ideas.tsv.

## LLM-arm comparisons with no ledger id (missing)
- R-IDEA-4115 three-arm study (LLM writes MGL vs notes directly vs checked direct notes) and R-IDEA-4122
  training-free realiser vs checked LLM-only route: the core "why a plan language" contrasts. No arm exists in code.
- R-IDEA-4131 single-agent baseline, R-IDEA-4132 uncoordinated roles, R-IDEA-4134 plan-adherence ablation: the
  three controls that would separate the plan from the role split (RQ04). None is an entry or an id.
- R-IDEA-4155 quantisation spread and R-IDEA-4156 locality arm for local Qwen: need live local runs and an owner cap.
- R-IDEA-4128 role-rhythm ablation (shared role context for drums and bass): no code hook or id.

## LLM-arm comparisons with an offline half only (partly done)
- R-IDEA-4116 prose-to-targets (offline parser in E42), R-IDEA-4117 repair vs resample (offline in E29),
  R-IDEA-4136 seeded-fault diagnosis (offline in E47), R-IDEA-4135 concurrent role edits (scripted principals in E06):
  the offline arm is ledgered; the LLM arm is only an optional extension.

## Measurement extensions (missing or partly done)
- R-IDEA-4109 third-party reader for exports and R-IDEA-4145 MusicXML structure audit: E07 dropped MusicXML, so
  export claims rest on in-house readers only.
- R-IDEA-4112 OS packet capture: E15 polls endpoints instead; a capture would back the offline claim at OS level.
- R-IDEA-4110 cross-machine and cross-compiler determinism and R-IDEA-4146 second-machine archive transfer: E01 and
  MG-567 cover one machine; three-platform CI exists but no cross-machine hash census.
- R-IDEA-4111 real power-cut arm: MG-351 covers process kills and simulated I/O only.
- R-IDEA-4148 merge conflict rate on draft branches and R-IDEA-4160 conflicting-objective pools of 64: the commands
  exist; no experiment measures them.
- R-IDEA-4164 screen base-rate audit of LLM-planned outputs: no entry.

## Partial code items
- R-IDEA-4143 rebase-on-stale: candidate rebase exists, but workspace commits still refuse every stale base.
- R-IDEA-4139 style-band diagnosis: MG-661 bands exist, but localization still uses the song median, and no
  homogenisation test exists.
- R-IDEA-4137 supported-diagnosis rule: a critique checker exists, but there is no tool-result-id citation rule or
  uncited count.
- R-IDEA-4158 per-role budget share check: cap-hit counters exist, but the share check is missing.
- R-IDEA-4125 corpus-computed bands: bands come from published sources only.
- R-IDEA-4176 portable math: done for some engines; other generator files still call the C library.
- R-IDEA-4127 soft genre tempo: the code is fixed, but the MG-215 spec wording is not.
- R-IDEA-4130 C18 paper update: the album layer has shipped, but the paper status is not confirmed in this file.

## Plan items still pending in the ledger (partly done)
- R-IDEA-4001, 4070 and the theme rows 4077-4104 are partly done only because their experiment runs or pack features
  (MG-770..MG-827, as listed in each row) are still pending; their instruments have passed.

## dd-s32/missing.md
# dd-s32 missing and partly done

## Generation: sentence lead engine
- R-IDEA-43200 (missing): cross-section theme reuse (opt-in, song-level theme stream). Reuse stops at the section boundary today, so verse 2 never restates verse 1's idea.
- R-IDEA-43204 (partly done): sentence design checked only at unit_bars 2; at unit_bars 4 one sentence fills a 16-bar section, so within-section reuse silently does nothing.

## Analysis and guards
- R-IDEA-43202 (partly done): bar-exact copy and consecutive-copy measures exist only as a test helper; a musician gets no warning when a lead loops one bar.
- R-IDEA-43203 (missing): motif recurrence can be satisfied by wholesale copying; no guard pairs it with a copy-span cap.

## Evidence tooling
- R-IDEA-43205 (partly done): lab-song acceptance for MG-621 lives in external Python; CTest holds synthetic floors only.
- R-IDEA-43206 (missing): no check that flags lab arms with identical outputs.
- R-IDEA-43207 (partly done): lab results record an exe hash but no source commit, commands or per-run project hashes.

## dd-s33/missing.md
# dd-s33 missing and partly-done ideas

Source for every row: docs/lab/research-review-audit/rulings-2026-12-10.md at f91f77541. Status checked against the main ledger copy 69bdf1c16, origin/main code and origin/main docs/lab/engineering/backlog.md.

## Paid runner: accounting, resume and refusals
- R-IDEA-43316 (partly done): the key ring and the shares book differently (truncated answers, worst-case estimators, cumulative per-cell usd). Backlog has only the reservation journal (backlog.md:110); MG-1079 covers the reserve, not the rest.
- R-IDEA-43317 (missing): resume treats a cell refused for spend before any token as done, and drivers kept sending after refusals. The backlog rows (115-116) have no id yet.
- R-IDEA-43318 (missing): dry-run and pre-flight refusals have no reason codes, so drivers match text. One invalid pattern silently stopped a fallback.
- R-IDEA-43334 (missing): resume after a reboot cannot list dispatches that have no result, and cannot tell a cell with output on disk from one that was only billed.
- R-IDEA-43335 (partly done): the wire rows already hold the fields, but spend totals do not split billed from booked.

## aisong observability and honesty
- R-IDEA-43302 (partly done): result.json does not record validator pass or lock violations, and MG-1128's acceptance does not name them.

## Evidence pipeline
- R-IDEA-43304 (implemented for E32 only): the non-finite guard is not applied to other analyzers.
- R-IDEA-43305 (missing): an analysis_error records only the bare reason string (backlog.md:109, no id).
- R-IDEA-43319 (missing): run-all sub-runs a closure that can include sealed or paid entries. There is no guard and no staged-record mode.
- R-IDEA-43320 (missing): there is no profiler to tell a slow analysis step from a hang.

## Album and generation workflows
- R-IDEA-43310 (missing): there is no album links command, the album bible is narrow, and the two E31 arms are identical by construction.
- R-IDEA-43324 (missing): the rock, lofi_hiphop and rnb recipe role-pairing failures have no id.
- R-IDEA-43325 (partly done): MG-678 checks sections, length and tempo. Key, metre, stated ranges and tolerances are not checked.

## Statistics and listening
- R-IDEA-43315 (partly done): the spearman_halfwidth clamp is in the code but not in any contract.
- R-IDEA-43321 (partly done): the reimport_equal split and the native fault judge are not allocated.
- R-IDEA-43327 (partly done): the fade-relative onset check for the oscillator path is not in MG-1140's acceptance.

## Process and research
- R-IDEA-43329 (partly done): the extended test tier has no checklist rows tying it to X06, H2 and rc.2.
- R-IDEA-43330 (partly done): the secret sweep record is not yet made, and the briefs still use pathspec holdout excludes, which leak on this Git build.
- R-IDEA-43331 (partly done): the outcome-blind field rule is followed by hand. There is no reader that only prints allowed fields.
- R-IDEA-43332 (partly done): lane guards still match processes by path pattern instead of their own PIDs.
- R-IDEA-43333 (partly done): driver log fields (key, attempt suffix, planned range, the other lane's line) differ from driver to driver.
- R-IDEA-43336 (partly done): blob-byte hashing and eol=lf are ruled but not verified at this pin.
- R-IDEA-43337 (partly done): some of the six study-design actors (G-1..G-6) may still be unnamed.
- R-IDEA-43338 (missing): there is no redesign of the under-clustered key-estimation entry.

## dd-s34/missing.md
# dd-s34 missing and partly-done ideas

## Generate: musical intent lost between plan and MIDI
- R-IDEA-43402 (missing): MGL has no genre or style field, so the asked-for genre is dropped from the plan and cannot be checked.
- R-IDEA-43406 (partly done): constructs such as THEME under an ENGINE are reported as unrealised but never realised or steered away.
- R-IDEA-43411 (missing): metric bands are calibrated on whole arrangements; single role tracks need role bands.
- R-IDEA-43415 (missing): no gated item makes the better study settings the product default.

## Export and recover: records that later builds can compare and inspect
- R-IDEA-43407 (partly done): export versions exist in code, but stored MIDI hashes do not carry their export version.
- R-IDEA-43410 (partly done): failed or unaccepted model plans are not kept per cell with their stop reason.

## Paid-run tooling
- R-IDEA-43416 (partly done): repair, tool-turn, token and pinned-preset options exist only on the reserve branch.
- R-IDEA-43417 (partly done): the cross-process lock exists; the two-process ledger test is not on main.
- R-IDEA-43418 (missing): songs counter bug and ring-versus-billing reconciliation have no item.

## dd-s35/missing.md
# dd-s35 missing and partly-done ideas

## Role token limits and tool calls (generate)
- R-IDEA-43500 (missing): specialist max_tokens literals (600/400/400/800) override the configured role budget; they should be settings, and the run record should report them.
- R-IDEA-43501 (missing): a tool call cut off at the token limit is reported as response.tool_input, the same code as malformed input; split the code and withhold tools when the allowance is too small.
- R-IDEA-43504 (missing): a billed plan call that ends provider_failed leaves no recorded cause; record and announce it (proposed amendment to MG-1128).

## Failure records and taxonomy (recover, study audit)
- R-IDEA-43505 (partly done): plan cells keep code and position only, not the redacted rejected answer and repair diagnostics; full-song stage files do keep refused turns.
- R-IDEA-43506 (missing): the error taxonomy pools sources; add per-source counts per code.
- R-IDEA-43507 (missing): grammar-constrained MGL decoding for local models; measure on a mock first.

## Melody engines (generate)
- R-IDEA-43510 (partly done): search_cadence_target's half cadence always targets the dominant degree; pick it from the bar's chord (MG-621 fixed only the 3/4 infeasibility).

## Paid-run operation and study tooling
- R-IDEA-43512 (partly done): pause gating lives in untracked driver scripts with mixed markers and wordings; it needs one tracked, tested gate.
- R-IDEA-43514 (missing): outcome classes and "reached the model" are assigned by hand; an evidence-tool step should assign them.
- R-IDEA-43515 (partly done): the response model is recorded, but only local smoke runs flag a mismatch; flag it per cell and per song.
- R-IDEA-43516 (missing): no per-segment settings manifest (binary sha256, model, effort, driver version, key label).
- R-IDEA-43518 (partly done): cells-file integrity checks exist only as lab Python; port them to mg_evidence with the b95 fixtures.

## Discovery lab
- R-IDEA-43519 (missing): promoted presets never reach the product, and promotion has no owner review.
- R-IDEA-43520 (missing): a cycle with no candidate inside all bands has no follow-up and does not name the blocking band.

## dd-s36/missing.md
# dd-s36 missing and partly-done ideas

Source: the 12 files of manifests/dd-s36.tsv, read directly at f91f77541 (every line). No result values copied.

## Generate

- R-IDEA-43600 (missing): calibrate genre bands per role. A band calibrated on whole arrangements is applied to a
  single lead line, so the lab cycle cannot succeed; c06 only dropped the band.
- R-IDEA-43601 (partly done): report parameter and seed insensitivity in lab cycles. The shortlist skips near-duplicates,
  but nothing flags parameters or seeds that give identical output.
- R-IDEA-43618 (partly done): set product defaults for role tokens, role turns, plan tokens and repairs from the T2 and
  O studies. MG-1128 separates the plan limit only.
- R-IDEA-43623 (missing): arm comparisons on fresh briefs with a Qwen stratum (RP-031 used tuning briefs, Claude only).
- R-IDEA-43626 (missing): re-measure the avoid-list and the phrase_bars fix on the freeze build before the guide relies
  on them.
- R-IDEA-43627 (partly done): "best MIDI files" section for the songwriter guide; the draft exists, but the section is not merged.

## Hear

- R-IDEA-43602 (partly done): the key verdict on empty or flat notes. key_estimate marks it undefined, but the verdicts still
  use the legacy C major.

## Recover

- R-IDEA-43605 (partly done): one custody and song-keeping audit across batches. MG-1044 verifies one run folder.
- R-IDEA-43606 (missing): per-cell kept-song record in bench results, and a final block on runs that do not commit.
- R-IDEA-43607 (missing): index.csv layout for offline evidence song folders.
- R-IDEA-43632 (missing): a bounded wait when the store is in flight (document.cpp flushPending has no limit).

## Export

- R-IDEA-43608 (partly done): a MIDI parse check for kept songs (in MG-1044 code, not yet in the audit).

## Spend safety

- R-IDEA-43634 (partly done): tighten the dry-run worst-case cost. MG-1153 only checks E >= billed.

## Evidence checks and research method

- R-IDEA-43609 (missing): synthetic fixtures carry real:true; mark them not real, or make checkers reject them.
- R-IDEA-43612 (missing): round each reported figure once from its full value.
- R-IDEA-43615 (missing): a plain placeholder-count command instead of the awk regex one-liner.
- R-IDEA-43622 (missing): interleave arms in paid comparisons to avoid confounding provider drift with arm.

## Governance

- R-IDEA-43631 (missing): CLAUDE.md does not name the Lua DAW host-script exception.

## dd-s37/missing.md
# dd-s37 missing and partly-done ideas

Slice dd-s37, pin f91f77541. Grouped by theme; one line per idea.

## Key and harmony measurement

- R-IDEA-43701 (missing, b:new): On third-poor material the notes-only key estimate should report tied or undecided mode instead of picking major, so mode misses are not overcounted (FB-029). Gap: All of it.
- R-IDEA-43702 (missing, b:new): Cadence and key checks use one key per song, so a local cadence or passage in another key reads as none; checkers need a local (per-section or windowed) key. Gap: All of it.
- R-IDEA-43710 (missing, b:MG-1054): Adherence reads only the first tempo and first metre of a song, so a later tempo or metre change the brief did not ask for is not seen. Gap: All of it.
- R-IDEA-43711 (partly done, b:new): The seam cadence rate counts a half cadence the same as a perfect authentic cadence, and any section ending on V counts; report subtypes and offer a closing-cadence rate that excludes half cadences. Gap: The rate split.
- R-IDEA-43716 (missing, b:new): Chord fit judges each note only by the chord at its onset in the engine chord map, with an uncalibrated pass line; a located repair can satisfy the map without changing heard harmony. Gap: All of it.
- R-IDEA-43746 (partly done, b:MG-1054): A stated-form guard (section count, length band, key, tempo, metre from the brief text) exists only in protocol wording, with no code; checking a finished song against what the brief said is a product check. Gap: Ranges and realised-notes length.

## Metric validity and composites

- R-IDEA-43705 (missing, b:MG-1105): Other no-input-scored-as-a-value defaults are not covered by MG-1105: leap_recovery scores its maximum when a melody has no leaps, stepwise_ratio scores 0 on repeated notes, and the weight-profile composite returns 0.0 with coverage 0 instead of undefined when no metric is known. Gap: All of it beyond MG-1105.
- R-IDEA-43708 (partly done, b:MG-1058): The metric relation table assumes the key and chord map move with the notes (fails when the key is estimated from notes) and leaves most sub-beat shift and section-reorder cells undeclared, so they are never tested. Gap: Completeness rule and the missing declarations.
- R-IDEA-43714 (missing, c): Metric confidence is a sample-size ramp, not a reliability estimate, yet it reads like one; rename it or add a real reliability estimate. Gap: All of it.
- R-IDEA-43752 (missing, b:new): The lab cycle ranks drum candidates on a single syncopation band, so a tom fill ranks beside full grooves and an energy parameter step leaves the score unchanged; band-only shortlists need a role or density guard and a parameter dead-zone report. Gap: All of it.

## Album building

- R-IDEA-43717 (missing, b:new): No command measures cross-track motif links in an album (studio album links does not exist), so album coherence (E31 primary and link secondaries) cannot be measured. Gap: All of it.
- R-IDEA-43720 (missing, b:MG-1138): Redesign the album-coherence entry: units should be independent albums (neighbouring briefs now share most songs), arms B and C should differ (shared bible vs independent songs), and the within-album diversity check should be estimable. Gap: All design items.

## Evidence runner and records

- R-IDEA-43722 (partly done, b:new): The canonical JSON writer refuses a non-finite number, so an analysis that legitimately produces an infinite threshold crashes; write non-finite values as null with a status field. Gap: Merge and an id.
- R-IDEA-43723 (missing, b:new): An experiment analysis error records only analysis_error: RuntimeError; the runner should record the exception text, the entry step and the input path and line. Gap: All of it.
- R-IDEA-43724 (missing, b:new): mg_evidence exits 0 when it refuses an entry before execution, so an operator log reading exit codes records refusals as success. Gap: Exit code mapping for run --entry refusals.
- R-IDEA-43725 (missing, b:new): A run of record cannot start from a root at the freeze commit itself: the runner reads the untracked evidence-build record from the root and requires a clean tree, and freeze-env refuses any other HEAD; the record should be readable without dirtying the root. Gap: All of it.
- R-IDEA-43726 (partly done, b:MG-1149): Every paid or offline run line should log the sha256 of the executable it ran, per invocation, and the exact command line; the first runner and the D1 rank step logged neither. Gap: Product-side logging for all commands, not only wrappers.
- R-IDEA-43735 (partly done, b:new): A deterministic analysis step hit the runner per-step time bound only because the machine was loaded; the runner needs an analysis-only rerun mode on recorded calls and a bound that is not sensitive to load. Gap: All of it.
- R-IDEA-43736 (partly done, b:MG-1151): Operator log lines repeat one stale concurrency value and print each entry outcome next to the process fields; record the paid lines running at entry start and end, and keep outcome fields out of the operator log. Gap: Concurrency at end in product drivers.
- R-IDEA-43737 (partly done, b:MG-1151): Lane process checks matched by program name (a test binary in a build slot stopped a paid chain; shell processes made wait checks wait); checks must use recorded PIDs or exact paths. Gap: Product drivers.
- R-IDEA-43738 (partly done, c): Run bundles over the hosting file-size limit blocked every automatic backup for hours; the bundle writer or backup should split large files into hashed parts with a whole-file hash sidecar. Gap: Automation.
- R-IDEA-43739 (partly done, c): A batch was reported complete when only the launched block range had run; batch reports must state the planned range beside the count, and readers check the row count against the protocol before reading results. Gap: Driver change.
- R-IDEA-43740 (partly done, c): A scripted rank step read brief names with CR line endings and reran into the same folders, overwriting earlier attempts; each attempt must write its own folder and list inputs must be read line-ending-safe. Gap: Tool guard.
- R-IDEA-43751 (partly done, c): Research run-file checkers refuse a copied segment only by its folder name and accept rows that claim real and not mock with a non-pinned model id; checks should detect duplicate content by hash and require the pinned model id. Gap: Content and model checks.
- R-IDEA-43712 (partly done, c): A tools arm means tools were offered, not used; report the share of cells that called at least one tool beside every tools-arm result. Gap: Product summary field; research column fill.

## Paid generation spending and keys

- R-IDEA-43727 (missing, b:MG-1079): Key-ring and share reservations are kept only as per-key totals, so a held reservation cannot be traced to its request; record each reservation with request id, share, worst case, time and settle outcome. Gap: All of it.
- R-IDEA-43728 (missing, b:MG-1079): The key ring and the share book failed requests under different rules (truncated answers charged to the share but not booked by the ring; different worst-case estimators), so ring spend understates billing; use one booking rule or report both. Gap: All of it.
- R-IDEA-43729 (partly done, b:new): Key switching should cover every definite spend or credit refusal (not one message text), rerun the refused cell once on the next key, charge 0 for refusals that used 0 tokens, stop a driver after consecutive 0-token refusals, allow capping a key at its spent amount, and be tested with a mocked 400. Gap: In-product switching, 0-token booking, driver stop rule.
- R-IDEA-43742 (missing, b:new): The aisong dry run prices every role call at the session token limit times the call count, so the worst case of a song is far above any real charge and blocks larger settings; price roles at their real limit while keeping an upper bound. Gap: All of it.
- R-IDEA-43749 (missing, b:MG-1079): The frozen binary takes a machine-wide key-ring lock, so two paid lanes cannot run at once even with different keys; per-key locks, separate spend files and one combined credit gate would let lanes run in parallel safely. Gap: All of it.

## Study design

- R-IDEA-43734 (missing, c): The key-accuracy entry was under-clustered for its registered cluster bootstrap; a redesigned entry needs enough clusters for the validated minimum of the method. Gap: All of it.
- R-IDEA-43744 (missing, c): Paid study arms ran in sequential blocks, so provider drift and late stops fall on one arm; later studies should interleave arms per brief. Gap: All of it.
- R-IDEA-43748 (partly done, c): An optimised-settings learning loop needs guards: one change per batch with a dated note, a fixed rule or a confirmation batch against the winner curse, one-at-a-time ablations of bundled settings, and songwriter-guide advice tied to records without quality claims. Gap: Rule and ablation plan.

## Privacy and export checks

- R-IDEA-43753 (missing, b:new): The egress check polls endpoints every 100 ms, so a shorter connection can be missed and a zero count bounds only longer connections; add an event-based connection record. Gap: All of it.
- R-IDEA-43757 (missing, b:MG-1037): SMF round trips are checked only by a project-written reader and MusicXML is not measured; add an outside-reader cross-check and a MusicXML round trip. Gap: All of it.

## dd-s38/missing.md
# dd-s38: missing and partly done

## Discovery lab (generate)
- R-IDEA-43800 (partly done): lab calibrated bands are whole-piece style bands; single-track roles need role-scoped calibration.
- R-IDEA-43801 (missing): fingerprint-identical candidates are evaluated and ranked again; no cross-candidate check.
- R-IDEA-43802 (missing): success is any one candidate inside; no per-strategy seed robustness summary.
- R-IDEA-43803 (partly done): MG-622 guards exist for evolve only; the lab ranks degenerate no-leap lines high.

## Study analysis and records
- R-IDEA-43804 (partly done): paired-cell rules (dedupe, refused/cap classes, pairing) live only in research Python; method 10 pending in MG-1129.
- R-IDEA-43805 (partly done): no item records the tool-loop default decision from T1b.
- R-IDEA-43806 (missing): synthetic fixtures say real true; analysis silently classes them refused.
- R-IDEA-43808 (partly done): no listing of held reservations with request ids.
- R-IDEA-43809 (partly done): cells.jsonl rows lack a replayed flag on continued lines.
- R-IDEA-43832 (missing): drivers do not classify not-run rows or print a planned-rows balance.

## AI song flow (generate, edit)
- R-IDEA-43810 (partly done): prose tempo fixed; aisong harness still has no tempo option.
- R-IDEA-43815 (partly done): critics are measured (MG-803) but nothing makes them act on guard failures.
- R-IDEA-43816 (partly done): no check of plan chords against the brief's stated progression.
- R-IDEA-43818 (partly done): cost preview worst case far above measured cost; MG-1153 only reports E vs billed.

## Process, design and docs
- R-IDEA-43819 (missing): no gated item for making study O settings defaults.
- R-IDEA-43820 (missing): no ablation planned for O's bundled settings.
- R-IDEA-43823 (missing): deviation numbers assigned at reservation, not append.
- R-IDEA-43824 (partly done): CLAUDE.md rewrite and a docs-cap CTest not allocated.
- R-IDEA-43825 (missing): arrange-analysis include cycle recorded, not fixed.
- R-IDEA-43826 (partly done): staged merge in place; fresh evidence build record not confirmed.
- R-IDEA-43829 (partly done): fullsong tools are harness readers; study wording and cap check open.
- R-IDEA-43830 (missing): research ledger v2 fields and template wait on owner decisions.
- R-IDEA-43831 (missing): follow-up study primary design open.

## dd-s39/missing.md
# dd-s39: missing and partly done ideas by theme

Slice dd-s39 (10 files at pin f91f77541). Ids R-IDEA-43900..43959. Rows with status missing or partly done only.

## Tool loops and role answers in AI songs

- R-IDEA-43908 (partly done): the tools-withheld final turn exists behind an option but is off for the bench tools arm and the aisong role loops; cells and roles still end with nothing at the limit.
- R-IDEA-43910 (missing): the role output cap is a bare 400-token literal that also cuts tool-call turns; no option reaches it.
- R-IDEA-43911 (partly done): only bench exposes the tool step limit; fullsong waits on MG-1133 and aisong per-role turns have no option or ledger id.
- R-IDEA-43912 (partly done): a role loop-limit fallback is silent in the exit code; MG-1141 covers truncation fallbacks only.
- R-IDEA-43909 (missing): tool results (ok/error, error count) are not recorded, so convergence cannot be audited.
- R-IDEA-43931 (partly done): the album-stage contract (MG-1161) does not yet cover the role cap.
- R-IDEA-43904 (partly done): after a mid-song route failure the song record does not say which parts are model-written, offline or missing, and there is no partial resume.

## Run evidence tooling

- R-IDEA-43902 (partly done): the per-block end check is hand-run awk/find; only index comparison and path-escape checks exist in C++.
- R-IDEA-43906 (partly done): studio lab commands write no binary sha256 or argv.
- R-IDEA-43916 (missing): bench cost per cell makes a failing arm look cheap; no cost per finished plan.
- R-IDEA-43956 (partly done): the cell-coverage check with not-run reasons is docs/lab Python with planted fixtures, not a tested C++ command.
- R-IDEA-43957 (missing): line checkers accept synthetic rows marked real; no model-pin check, no synthetic flag.
- R-IDEA-43958 (missing): exit code 0 does not imply a written .mid outside fullsong.
- R-IDEA-43959 (missing): row classification and no-pooling-across-segments rules are prose only.

## Discovery lab

- R-IDEA-43900 (partly done): no distinct-output count or seed-insensitivity flag in lab reports.
- R-IDEA-43901 (missing): no warning when targets do not separate candidates or when the hypothesis factor is not sampled.

## MGL and product behaviour

- R-IDEA-43939 (missing): MGL has no style or genre declaration, so genre adherence of plans cannot be carried or checked.
- R-IDEA-43915 (missing): src/orchestration/roles/role_tools.cpp:3 still claims a measured MG-375 benefit.
- R-IDEA-43933 (missing): the wrapper that relies on last-value-wins option parsing has no test for MG-1078's strict parser.
- R-IDEA-43928 (missing): no locale and path challenge tests on the development platforms.

## Research design

- R-IDEA-43905 (missing): effort level versus plan refusals is unexamined.
- R-IDEA-43913 (missing): aisong role tool loops staged no proposals; their value is unmeasured.
- R-IDEA-43914, R-IDEA-43951 (partly done): a matched, powered tool-use versus plan-only study on full songs is proposed but not registered.
- R-IDEA-43941 (partly done): local-model acceptance failures dominate; no item targets acceptance as such.
- R-IDEA-43942 (partly done): no repeated model samples per cell in plan studies.
- R-IDEA-43926 (partly done): the Qwen draft plus Claude review cascade has no named ledger home.
- R-IDEA-43952 (partly done): owner-only blind listening rules are agreed; the packet tooling (MG-1140) is pending.
- R-IDEA-43932, R-IDEA-43953 (partly done): manuscript and report wording fixes not yet applied.

## Process and governance

- R-IDEA-43943 (missing): a current-state CLAUDE.md with history in one file.
- R-IDEA-43945 (partly done): log cleanup and other mechanical rules not yet tools; the doc cap is MG-1126.
- R-IDEA-43949 (partly done): the pathspec trap is handled by a brief rule, not a tested helper.
- R-IDEA-43950 (missing): duplicate memory index entries.
- R-IDEA-43955 (missing): no doc-only Spec Kit profile for RP features.

## dd-s40/missing.md
# dd-s40: missing and partly-done ideas by theme

Slice dd-s40 (12 files, direct read at pin f91f77541). Ids R-IDEA-44000..44037. No result values copied.

## Discovery lab (generate)
- R-IDEA-44000 (missing): identical fingerprints across seeds are evaluated, budgeted and ranked separately; collapse them and report seed sensitivity.
- R-IDEA-44001 (partly done): category filter exists, but lab reports do not flag strategies whose category cannot answer the question.
- R-IDEA-44002 (missing): reports show normalised bands only; hypotheses are stated in musical units.
- R-IDEA-44003 (missing): whole-piece calibrated bands applied to one-role tracks; no role-scoped bands or warning.
- R-IDEA-44004 (partly done): shortlist filled by one strategy whose searched parameter the bands cannot see.
- R-IDEA-44005 (partly done): review decisions carry no written promote/reject criterion.

## Role routes and run records (generate, recover)
- R-IDEA-44012 (partly done): protocol O's stated-form guard exists only in prose; MG-678 covers part at plan time.
- R-IDEA-44013 (partly done): --role-tools off lives only on a side branch; merge or retire decision owed.
- R-IDEA-44026 (missing): no published schema for the bench/aisong result.json fields used in analysis.
- R-IDEA-44027 (partly done): fixed per-role output limits do not fit tool inputs; no per-role setting.
- R-IDEA-44028 (partly done): drivers leave no not-run record per unrun row.

## Evidence tooling
- R-IDEA-44007 (partly done): statistics tests should check against independent sources, beyond the one MG-1129 test.
- R-IDEA-44008 (partly done): method preconditions (cluster count) checked only at analysis time, after a long run.
- R-IDEA-44009 (partly done): no automatic split and sidecar for large bundles; songs left only in worktrees.
- R-IDEA-44010 (partly done): stale operator-log concurrency field (MG-1151 covers only the result fields).
- R-IDEA-44029 (missing): no wrapper check for seed-label collisions with earlier run records.
- R-IDEA-44030 (implemented on main for E32 only): shared non-finite vocabulary for other entries still missing.
- R-IDEA-44031 (partly done): ring and share charge truncated answers differently; no per-request reservation journal.
- R-IDEA-44032 (partly done): clock-zone check lives only in a working rule.
- R-IDEA-44035 (missing): no check that a quoted approval time precedes its commit.
- R-IDEA-44036 (partly done): driver test logs are tied to driver bytes by file time only.

## Report shells and research records (process)
- R-IDEA-44015 (partly done): one shared cell-class list, attempt rule and balance line, still in prose.
- R-IDEA-44016 (missing): no rounding table; rules may be judged on rounded values.
- R-IDEA-44017 (partly done): exploratory label missing on some captions; two levels of "exploratory" share one word.
- R-IDEA-44018 (missing): lead facts may be cited by message time.
- R-IDEA-44019 (missing): counting instructions need regex.
- R-IDEA-44020 (missing): result slots lack field, denominator and statistic.
- R-IDEA-44021 (missing): pooled-figure list contradicts itself; no build/key identity to check pooling.
- R-IDEA-44022 (missing): report header does not pin deviations; rule withdrawal without exposure statement.
- R-IDEA-44023 (missing): non-outcome ITT zeros not shown per comparison; no key/stage per cell.
- R-IDEA-44033 (missing): decisions spread over four places; deviation numbers out of order.

## dd-s41/missing.md
# dd-s41: missing and partly-done ideas by theme

## Generation controls
- R-IDEA-44102 (partly done): prose genre words reach few presets; MG-634 announces the fallback, but no test runs every preset name through prose.
- R-IDEA-44103 (missing): `generate` has no duration or metre option (src/cli/main.cpp:59), so a requested length becomes the preset default with no warning.
- R-IDEA-44117 (partly done): the discovery lab scores repeated seeds that give identical candidates; only the shortlist removes near-duplicates.
- R-IDEA-44118 (missing): bass candidates are judged against one genre band set with no role field.

## Albums
- R-IDEA-44111 (partly done): no studio command gives the held-out cross-track motif links that E31 needs (MG-1137/1138 cover only the log).

## Analysis, statistics and oracles
- R-IDEA-44110 (missing): the composite's weights were never varied, and Pareto filtering on small pools is untested.
- R-IDEA-44113 (partly done): multiverse covers only some registered primaries.
- R-IDEA-44124 (missing): the T1b/RR paired verdict logic exists only in research Python.
- R-IDEA-44132 (partly done): interval level and method are defaults, not required tested parameters (hlExactInterval default 0.90).
- R-IDEA-44134 (partly done): the independent oracle lacks BCa, the percentile fallback and Pratt zeros.
- R-IDEA-44135 (partly done): mg_evidence tolerances depend on a research document path.

## Paid-run records
- R-IDEA-44123 (partly done): cells carry error strings rather than an outcome class, and a wrong-model cell is not flagged.
- R-IDEA-44125 (missing): synthetic fixture rows are marked real true; no loader guard refuses this.

## Process and records
- R-IDEA-44108 (partly done): no check that a study harness's repair limit equals the product's.
- R-IDEA-44114 (missing): MG-963's ledger entry does not cite the gate on the freeze commit; the equivalence report hash was not pinned.
- R-IDEA-44130 (missing): no separate research ledger with its own checks (waits for owner D-10).
- R-IDEA-44131 (missing): no RP holds the mapping from failure class to lesson to MG id.
- R-IDEA-44140 (partly done): the lab lessons on register, texture and chords are not traced to prompt text.
- R-IDEA-44141 (partly done): the regrade worksheet's outcome and after-grade columns are empty until T6, and the unmapped reasons have no evidence plan.

## dd-s42/missing.md
# dd-s42 missing and partly-done ideas

Source: the 12 files of manifests/dd-s42.tsv, each read in full at f91f77541 (receipts.tsv). No result values copied.

## Generating music (what a musician gets)

- R-IDEA-44213 (missing): most offline engines ignore the seed, so "another take" gives the same notes. Variation is a core musician need.
- R-IDEA-44200 (partly done): the discovery lab spends budget on identical candidates. The shortlist skips near-duplicates, but evaluation still counts repeats.
- R-IDEA-44202 (missing): strategies have no idiom tag, so style-targeted searches mix idioms.
- R-IDEA-44219 (missing): no plan uses transition engines, so they never run in normal songs.
- R-IDEA-44220 (missing): FOLLOW HARMONY never appears in LLM plans, and the prompt kit does not teach it.
- R-IDEA-44227 (partly done): per-section fallback replaces a chosen engine. MG-636 announces it, but the user view per section is not confirmed.
- R-IDEA-44256 (missing): plan-limit failures cluster by brief style. Plans need a compact form or a stop rule.
- R-IDEA-44257 (missing): the in-app plan step has one repair turn, while a validator tool loop helped on the bench.
- R-IDEA-44258 (partly done): role answer limit and tool-turn options exist only on reserve builds. MG-1141 covers silent fallback.
- R-IDEA-44261 (partly done): MG-750 fix-its exist but are not used in the plan repair path.
- R-IDEA-44230 (missing): the non-streamed default timeout can cut a charged long answer.
- R-IDEA-44231 (missing): connect cannot use the key ring without --preflight.
- R-IDEA-44265 (partly done): lab promotions do not record whether a person approved them.

## Hearing and analysis

- R-IDEA-44216 (missing): many section boundaries have undefined cadence. The generator should emit phrase ends.
- R-IDEA-44217 (partly done): seam windows have no onset tolerance. Unhumanised scoring avoids the problem only for evidence.

## Export

- R-IDEA-44225 (partly done): an SMF round trip keeps section markers and track names but loses the chord map and declared roles.

## Recovering runs (checkpoints, refusals, records)

- R-IDEA-44232 (missing): a credit-refused cell is stored as finished and never retried.
- R-IDEA-44233 (missing): there is no single-cell rerun, and resume stops at one uncertain request.
- R-IDEA-44208 (partly done): figures quoted in prose rested on a raw file that was lost. A committed per-cell summary is needed.
- R-IDEA-44237 (missing): the corpus loader cannot point at a regenerated corpus.
- R-IDEA-44247 (missing): no zip64 bundles, and no custody route for large bundles.
- R-IDEA-44248 (partly done): step time bounds are hit under load, and no load record is kept.
- R-IDEA-44240 (missing): an automatic OS reboot killed live lanes.

## Evidence and reporting tooling

- R-IDEA-44204 (missing): no inventory identity check (planned = attempted + skipped).
- R-IDEA-44205 (partly done): half-even rounding exists. No threshold-adjacent flag.
- R-IDEA-44245 (missing): two rounding rules conflict (half-even vs half away from zero).
- R-IDEA-44206 (partly done): the per-arm tool-call share is not reported.
- R-IDEA-44209 (partly done): the bench repair policy differs from the product's. There is no product-matching mode.
- R-IDEA-44210 (partly done): the taxonomy has no per-arm split.
- R-IDEA-44234 (missing): billed and booked spend are not separated in the reports.
- R-IDEA-44235 (missing): dry-run refusals give no machine-readable reason codes.
- R-IDEA-44236 (partly done): the non-finite JSON fix exists only on a Round 8 branch.
- R-IDEA-44238 (partly done): run-all starts live sub-runs, including sealed entries.
- R-IDEA-44263 (missing): a synthetic fixture is marked real and not mock.
- R-IDEA-44260 (missing): the driver's END counts were wrong because a shell variable was shared.
- R-IDEA-44264 (partly done): the fixing commit of the P1 field list is still a placeholder.
- R-IDEA-44201 (partly done): lab reports have no hypothesis outcome and no nearest miss.

## Engineering process

- R-IDEA-44251 (missing): no uniform converge record is checked at premerge.
- R-IDEA-44252 (partly done): the arrange-analysis include cycle is left open on the integration line.
- R-IDEA-44254 (partly done): the SQLite and fault oracles still have Python copies.
- R-IDEA-44255 (missing): the batch size for the Round 8 merge is undecided.
- R-IDEA-44249 (missing): hold lines cite no committed rule.
- R-IDEA-44250 (missing): a file sha256 is mislabelled as a blob sha256 in reproduction-rules.md:75.
- R-IDEA-44241 (missing): a stack overflow in the tool-safety fuzz has not been rechecked.
- R-IDEA-44259 (missing): an effort-level probe on plan-limit stops has not been run.

## dd-s43/missing.md
# dd-s43 missing and partly-done ideas (R-IDEA-44300..44327)

## Generation and musical intent
- R-IDEA-44301 (partly done): engine-written leads do not restate whole sections when a section repeats; only THEME reuse does. Section-level repetition is the main gap from the reference songs.
- R-IDEA-44323 (partly done): motif transforms are only partly key-aware (FOLLOW and one diatonic inversion); the MGL transpose transform is in semitones and there is no per-key transform table.
- R-IDEA-44324 (missing): no metre transform, so album motifs cannot be reused in a 3/4 track.
- R-IDEA-44325 (partly done): seeds give no selection signal once hooks are written; no product loop varies hooks or engines instead.

## Recovery of model-written plans and songs
- R-IDEA-44305 (partly done): fixits exist, but plan routes refuse fixable plans instead of applying announced fixes.
- R-IDEA-44307 (missing): no single outcome for a committed song whose later call failed after send.

## Discovery lab
- R-IDEA-44302 (missing): style bands are applied to one-role tracks; the lab needs role-level calibration.
- R-IDEA-44303 (partly done): fingerprint-identical candidates use up evaluation budget and fill ranked rows.

## Run records and evidence tooling
- R-IDEA-44308 (missing): the driver does not keep the attempt ledger complete.
- R-IDEA-44311 (partly done): cells lack per-cell segment settings (binary, effort, protocol, key) and a reached_model flag.
- R-IDEA-44312 (partly done): cell USD is an estimate and builds up across resumed runs; no billed cost per cell.
- R-IDEA-44313 (partly done): the paired-binary dedupe and class rules are research Python; only the intervals are in C++.
- R-IDEA-44314 (missing): the bench does not refuse reused seed labels, and the label also sets the compile seed.
- R-IDEA-44315 (partly done): no C++ validation or test for malformed or cut cells records.
- R-IDEA-44310 (partly done): the repository secret sweep is hand-run over hand-written pathspecs; the holdout-safe listing exists but there is no sweep command.

## dr-s01/missing.md
# dr-s01 missing and partly-done ideas

Slice: docs/lab/round6/tools/blocks/a2_autonomous_production.py (direct read at f91f77541, lines 1-700).

## Applying experiment results to the product
- R-IDEA-40107 (partly done): E29 is ledgered (MG-787), but no item applies its result: the autonomous default arm and the fixed 3-round critique bound (kMaxWorkflowCritiqueRounds) stay as they are.

## Autonomous editing
- R-IDEA-40108 (partly done): the loop reports plan faults and stops (plan_faults_only); repair by a consented model is left for later and has no id.

## Album checks
- R-IDEA-40117 (partly done): red-team case RT-C18-1 says album checks cannot separate shared-bible albums from near-duplicate albums; the guard exists (MG-746) but no acceptance names that separation (E32, MG-792, measures recall and false flags only).

## dr-s02/missing.md
# dr-s02 missing and partly-done ideas

Source: docs/lab/round6/ledger-proposal.json at f91f77541 (read in full, lines 1-12147).
No row in this slice has status `missing`. Four rows are `partly done`: each is a ledgered Round 6 id that is still
pending at the pin, while code for it already exists in the Round 7 `mg_evidence` tool or in the repository.

## Evidence pipeline and paper build

- R-IDEA-40224 (MG-786, MG-789, MG-790, MG-791, MG-795): orchestrator, journal, self-check, bundle and clean-room.
  tools/evidence holds journal, bundle and cleanroom code, but the five ids have no pass record. They can be recorded
  once the pipeline has run end to end.
- R-IDEA-40225 (MG-796, MG-821, MG-824, MG-820): lineage, tables, drift check and the claim table with Holm computed
  once per family. The claims and tables code exists. Recording waits on complete claim families from the evidence
  runs.
- R-IDEA-40227 (MG-825, MG-823, MG-826): E26, the reproduce step and the evidence-pack assembly. The release code
  exists. They depend on the evidence runs, so they are deferred.

## Operator documentation

- R-IDEA-40249 (MG-810, MG-814): the r6-* Claude Code skills and the desktop-app walkthrough are in the tree but
  are not recorded. The next gate can record them if their acceptance holds.

## Superseded

- R-IDEA-40261: host CPU-load and GPU sampling in the performance runners was dropped in R6-288 (MG-864) because it
  needs operating-system APIs. The guides record the drop.

## dr-s03/missing.md
# dr-s03 missing and partly-done ideas

Slice: docs/lab/process/cleanup-2026-12/lab-inventory.csv (direct read at f91f77541, lines 1-2662).

## Paper evidence trail
- R-IDEA-40303 (partly done): the counter-evidence scout files for claims C02, C08 and C15 are empty lists and the scout search log has no claim tag, so an empty result cannot be told apart from a skipped search. Per-claim red-team searches exist, so the gap is only the missing note.

No missing rows. The other four ideas are covered by MG-1099 and RP-189 or rejected with a recorded reason.

## dr-s04/missing.md
# dr-s04 missing and partly done ideas

Slice: docs/lab/reference/catalog/strategies.md at pin f91f77541 (one file, read in full).

## Reference accuracy
- R-IDEA-40407 (partly done): the six percussion composition strategies cite a General MIDI key table marked "not document-verified". The mapping was checked against the project's own table; checking it against the GM1 document waits on an owner download (excluded.json:40).

## Catalog page freshness
- R-IDEA-40412 (partly done): strategies.md is generated, but tests compare only the fingerprint column for at least 200 of 292 rows. Names, descriptions, parameters, provenance, counts and missing rows can drift unnoticed; the other generated catalog pages already have whole-page freshness checks.

## dr-s05/missing.md
# dr-s05 missing and partly-done ideas

Source: docs/lab/reference/cli/command-catalog.md at pin f91f77541 (read in full, lines 1-18715).

## Uncalibrated checks (thresholds that are reported but not trusted)

- R-IDEA-40507 (partly done): adherence chord fit is reported with a fixed threshold marked uncalibrated and kept out of the pass/fail outcome, so a melody that clashes with its chords can still pass. No calibration item was found in the ledger.
- R-IDEA-40508 (partly done): the originality screen's 0.35 hit threshold is uncalibrated until E04 (MG-770, pending), and the export package's screen reports not_screened because no reference sources ship.

## Recorded design limits (not missing; listed for reviewers)

- R-IDEA-40502 (rejected or superseded): the headless CLI runs only offline, mock and replay providers. Claude and local Qwen are used from the studio window, by design (docs/cli/provider-state.md:4-7).

## dr-s06/missing.md
# dr-s06 missing and partly-done ideas (pin f91f77541)

## Headless parity gaps (parity map and action audit)
- R-IDEA-40600 (partly done): production MIDI export exists in the GUI and the file-based legacy CLI, not as a studio export format on a revision.
- R-IDEA-40601 (missing): guided export (export assistant) has no headless route.
- R-IDEA-40602 (missing): local, provider-free Make variations and Regenerate selection have no headless command; the audit maps them to the provider-based role run.
- R-IDEA-40603 (missing): the CLI accepts a whole candidate only; the panel accepts a selection.
- R-IDEA-40604 (missing): CLI proposals and panel candidates are different records, so a rejection in one route is not seen in the other.
- R-IDEA-40605 (missing): four new-song routes use different generate steps; the same brief can give different songs.
- R-IDEA-40606 (partly done): headless users can restore a named version but have no step undo/redo.
- R-IDEA-40608 (missing): the GUI saves one API key; the CLI manages a key ring.
- R-IDEA-40609 (missing): the evaluation panel export is its own table, not the registry report.
- R-IDEA-40610 (partly done): lock add/remove are mapped cli_only although the GUI region lock panel calls the same functions, so they get no golden test.
- R-IDEA-40611 (missing): no album view in the studio window; all album commands are CLI-only.
- R-IDEA-40613 (partly done): no plain audio render of a revision in the studio family.

## Audit and documentation upkeep
- R-IDEA-40612 (missing): 34 audit rows still say planned under passed features; the audit should check planned ids against the ledger.
- R-IDEA-40614 (missing): 11 metric scope strings describe the old Lead-track melody rule, not the MG-617 source the code uses.

## Metric behaviour
- R-IDEA-40615 (partly done): strong beats in the melody-fit guards and SNAP are right only for 4/4.
- R-IDEA-40616 (missing): four baseline metrics return placeholder values (0, 0.5, 1.0) instead of unknown when there is no evidence.
- R-IDEA-40617 (partly done): audio descriptors measure the oscillator preview, not the approved SoundFont render.
- R-IDEA-40618 (missing): bar, interval and beat caps truncate long songs without a flag.

## MGL constructs that do not change notes
- R-IDEA-40619 (partly done): VOICING is recorded intent and warns no-effect (MG-637 decision).
- R-IDEA-40620 (missing): FOLLOW TRACK is validated but changes nothing.
- R-IDEA-40621 (partly done): cadence goals are checked only for roman-numeral harmonies.
- R-IDEA-40622 (partly done): ENERGY TO ramps velocity only; engines get the start energy.

## dr-s07/missing.md
# dr-s07 missing and partly done ideas

Slice dr-s07 (RP-176 re-read audit: manifest.json, reread-C01.json, reread-C02.json), read directly at pin f91f77541.

## Generate: plan and brief fidelity
- R-IDEA-40704 (partly done, b:MG-668): studio adherence reports tempo, key, section count and chord per field, but not metre, bar duration or length. The literature shows these are the fields models miss most.
- R-IDEA-40705 (missing, c): nothing shows the musician which brief phrase became which MGL field before notes are written. Translation and planner errors are only caught after the song has been realised.
- R-IDEA-40712 (partly done, c): development forms are detected in analysis, but a plan cannot name an operation on a motif and have it realised (FOLLOW and VARIATION are recorded but not realised). Recurrence is checkable; development is not.

## Edit and recover: repair and failure
- R-IDEA-40710 (partly done, b:new): the MGL repair turn reduces the first error, but it sends no witness or preservation set to the model and does not refuse a repair that breaks a check that was passing before.
- R-IDEA-40706 (missing, c): when the final check fails after repair, there is no explicit failed-delivery outcome with a trace. Unrealised constructs show only as warnings next to a delivered song.

## Hear: boundary diagnostics
- R-IDEA-40711 (partly done, b:new): MG-753 finds cadences at phrase ends, but nothing checks for a long note (at least 1.25 beats, then a shorter note) at the boundary, and no per-phrase report combines both markers.

## Research records
- R-IDEA-40703 (partly done, b:RP-176): the report wording is fixed, but assertionoutline.md:56 and counterarguments.md:4 still say "bar-duration bookkeeping".
- R-IDEA-40701 (missing, c): the manifest's "pdf" field also points to .xml, .md, .html and .docx sources, and no field records the format.

## dr-s08/missing.md
# dr-s08 missing and partly-done ideas (reread-C03..C08, pin f91f77541)

## Constraint reporting during generation
- R-IDEA-40804 (missing): label each engine rule hard or soft and count soft-rule violations per render. Only hard-constraint checking is planned (MG-1148); the hard/soft report sits in OPP-01, never scheduled.
- R-IDEA-40805 (missing): report brief adherence by the number of simultaneous constraints k, so arms are compared at equal k. Merged into OPP-16 and never scheduled.
- R-IDEA-40806 (partly done): MG-667 measures seed variance, but compare reports do not mark differences inside the seed spread as inconclusive (OPP-25).

## Role and critic trust
- R-IDEA-40811 (partly done): re-check gates exist (MG-674, MG-678), but nothing yet accepts a critique-driven revision only when the analyzer confirms the issue (OPP-04).
- R-IDEA-40815 (partly done): role 'done' or diagnostic claims are not tied to a measurement in the same turn, and unmeasured claims are not logged (OPP-04).
- R-IDEA-40816 (partly done): structured fixes (MG-750) and located repair (MG-682) exist, but diagnostics do not always give observed versus expected values at a location, and there are no minimal conflict sets (OPP-01).
- R-IDEA-40803 (missing): no budget-matched single-agent arm that follows the same role partition (RQ04), so the benefit of roles cannot be measured.

## Export fidelity
- R-IDEA-40832 (missing): roundtrip diffs do not split identical, changed and desynchronised notes or re-anchor at each bar. Merged into OPP-18 and never scheduled.

## Paper citation tooling and evidence
- R-IDEA-40801 (missing): reread_audit.py matches any surname near a year, so co-authors in other reference entries and tool names show up as false matches in every audited claim.
- R-IDEA-40819 (missing): the same matcher cannot find mentions by name only (for example 'StruSpec'), so about a dozen C06 sentences had to be found by hand.
- R-IDEA-40828 (missing): SeraEdit's numbers were checked only against the author's R1 manuscript. The manuscript still lists the version-of-record check as future work, and no RP id covers it.

## dr-s09/missing.md
# dr-s09 missing and partly-done ideas

Slice: reread-C09..C15.json (RP-176 re-read audits), read directly at f91f77541. Ideas R-IDEA-40900..40936.

## Agent edits and recovery
- R-IDEA-40905 (partly done): no session-level completion or state-consistency rate for multi-turn agent edit sessions; MG-552 covers studio UX tasks only, E06 (MG-775) is pending.
- R-IDEA-40918 (partly done): MG-678 checks delivered form after a plan, but a distinct claimed-complete-but-incomplete outcome for every role task is OPP-04 only.
- R-IDEA-40908 (partly done): per-role tool subsets exist; narrowing the tool set per task before tool output is read was not located.

## Provider calls and privacy
- R-IDEA-40907 (partly done): local-first rewrite of free-text briefs and a kept-local share log; mandatory routing was rejected, the optional arm sits in OPP-09.
- R-IDEA-40912 (partly done): served model and pin are recorded (MG-657); the effort value actually sent per call is OPP-26 only.
- R-IDEA-40916 (partly done): cap hits are counted (MG-678); no warning when a cap is below a model's typical output length.

## Studies
- R-IDEA-40914 (missing): matched Claude-versus-Qwen study (RQ11) with pinned versions, prompt variants and stated configurations has no RP or MG id.

## Metrics and musical structure
- R-IDEA-40922 (partly done): set-versus-set compare with n per side, interval and an inconclusive flag (OPP-07/OPP-25); seed variance and TOST exist.
- R-IDEA-40934 (partly done): THEME occurrences are not tagged in the realised score, so planned-theme recurrence reads 0; MG-1070 pending is nearest.
- R-IDEA-40935 (partly done): cadence checker exists; the engine does not itself mark phrase ends with cadence and long notes (OPP-11).

## Paper register
- R-IDEA-40903 (partly done): the register has no check that every link carries a boolean music_domain.

## dr-s10/missing.md
# dr-s10: missing and partly-done ideas by theme

Slice dr-s10, pin f91f77541. Sources: the RP-176 re-read audits C16 to C20 and the RP-179 wave-1 reviews (agents, ethics, hci, mir).

## Rhythm, groove and expression (generate)
- R-IDEA-41000 (partly done): swing ratio and downbeat delay depend on tempo. Today swing is a fixed template amount per genre, and R8 F18 (MG-1063) is the nearest open item.
- R-IDEA-41002 (partly done): per-role velocity and per-position microtiming controls. Today there is only one global humanize amount.
- R-IDEA-41001 (partly done): cross-part metrics shown next to a shuffled-pairing baseline. The groove metrics exist but have no chance baseline.

## Form, recurrence and tension (generate)
- R-IDEA-41006 (partly done): a recurrence floor, a late-song predictability flag and a copy-aware count. MG-671 sets only a ceiling.
- R-IDEA-41007 (partly done): bar-level re-ranking of candidates toward the declared tension curve. MG-673 realises and checks the curve but does not re-rank.
- R-IDEA-41043 (partly done): long-range recurrence on realised plans against a human reference. The self-similarity metric exists, but no comparison has been made.
- R-IDEA-41044 (partly done): a chance base rate for song-level motif recurrence. Only the album motif map has one (MG-703).

## Albums
- R-IDEA-41008 (partly done): a cross-album baseline for palette distance (extends MG-695).

## Metric validity and research measures
- R-IDEA-41041 (partly done): key adherence from the notes, stated with key-finder accuracy (waits on E52, MG-809).
- R-IDEA-41042 (partly done): outside reference groups (random floor, human corpus) for E43 (MG-800).
- R-IDEA-41022 (partly done): reviser guards limited to validated checks. Metric guards become advisory.

## AI provider, spend and roles
- R-IDEA-41018 (missing): grammar- or schema-constrained decoding on the local LM Studio path, with its accuracy trade-off measured.
- R-IDEA-41019 (partly done): split the failed local plan cells into syntactic and semantic failures (no spend; could go into E58, MG-813).
- R-IDEA-41020 (missing): check the preflight input estimate against provider-reported usage, and add cache-write pricing to the worst case.
- R-IDEA-41021 (partly done): a requested-versus-served model check on every call. A pinned selection exists (MG-657).
- R-IDEA-41023 (missing): a budget-matched roles arm with a declared resource vector and a sampled single-agent baseline. This needs an owner budget.
- R-IDEA-41024 (partly done): after a convergence stop, spend the remaining budget on fresh samples (extends MG-761).
- R-IDEA-41033 (missing): tokens per accepted plan and per repair turn, taken from recorded audits (no spend).

## Originality and provenance (export, recover)
- R-IDEA-41027 (missing): screen model-written plan motifs against a public melody corpus, as a lower bound on reproduced material.
- R-IDEA-41013 (partly done): a stored origin record (declarer, URL, date) for reference and licence declarations, exported with the song.
- R-IDEA-41034 (partly done): an AI-involvement and licence marking inside exported MIDI or MusicXML. Today this exists only at bundle level.
- R-IDEA-41011 (partly done): a provenance diff that names the first diverging step between two revisions. Engine version, seed and plan hash are already stored.
- R-IDEA-41015 (partly done): the portable archive manifest writes a wall-clock createdAt, so two archives of the same revision are not byte-identical.

## Studio interaction (edit, recover)
- R-IDEA-41037 (partly done): rebase, or keep as draft, after a stale or lock refusal.
- R-IDEA-41031 (partly done): show the active hand-set composite weight profile wherever candidates are ranked.

## Export interchange
- R-IDEA-41036 (partly done): record a DAW and a notation-editor import of a real export against the drop report (MG-774, MG-865 runners).

## Experiment tooling and records
- R-IDEA-41014 (partly done): check the hash of every file an experiment loads before the run (MG-790 is pending).
- R-IDEA-41017 (partly done): the Samuel 2024 evidence record still gives arXiv 2209.04308. The manuscript reference was fixed, but the record was not.

## dr-s11/missing.md
# dr-s11 missing and partly-done ideas (pin f91f77541)

## Generation and musical character
- R-IDEA-41121 (partly done): untypicality diagnostic beside the typicality guards. Novelty search exists only inside evolution; nothing tells a musician how conventional a song is.
- R-IDEA-41126 (missing): plan sensitivity, between-plan vs between-seed distance per preset. Without it nobody knows whether the plan or the engine and preset decide the music.
- R-IDEA-41125 (missing): per-style recurrence upper bounds from a human corpus. A single bound would flag idiomatic dance repetition.
- R-IDEA-41105 (partly done): prompt parser key coverage on unseen paraphrases. Tested only on the 30 tuning prompts.
- R-IDEA-41101 (partly done): ranking report with the independence expectation of the front size. Five independent objectives make most candidates non-dominated anyway.
- R-IDEA-41127 (partly done): source or relabel the classic-v1 album arc.

## Editing and concurrency
- R-IDEA-41112 (partly done): measure wrongful refusals of disjoint concurrent edits under whole-score commits.

## Recovery, determinism and provenance
- R-IDEA-41115 (partly done): reconcile uncertain provider outcomes; the no-resend test exists, the ambiguity stays.
- R-IDEA-41116 (partly done): crash-state replay of reordered or dropped writes; only kill and write-failure tests exist.
- R-IDEA-41118 (partly done): verify command for a tamper-evident workspace history.
- R-IDEA-41109 (partly done): cross-toolchain census table of per-plan hashes.

## Experiment method
- R-IDEA-41104 (partly done): per-metric SD-derived equivalence bounds in invariance checks.
- R-IDEA-41107 (partly done): external registration of reruns with stated MDE.
- R-IDEA-41110 (partly done): resample-only baseline beside validator-guided repair.
- R-IDEA-41106 (partly done): public deposit of run outputs with a persistent identifier.

## Practice evidence
- R-IDEA-41124 (missing): first-person practice account; needs an owner ruling on whether it counts as human evidence.

## dr-s12/missing.md
# dr-s12 missing and partly done (citation-health.json, RP-180 data)

All rows concern the paper's source register, not product behaviour.

## Register correctness
- R-IDEA-41200 (partly done): counted preprints with a found version of record lack a recorded disposition; the paper cites "preprint" where a venue exists.
- R-IDEA-41201 (partly done): two needs_check candidates look like false matches and have no disposition.
- R-IDEA-41203 (partly done): one work under two keys (ComposerX, Yuan) can be double counted; current duplicate count is by key only.
- R-IDEA-41205 (missing): an internal experiment (x7) sits in the literature register.

## Checks and tooling
- R-IDEA-41202 (missing): no lint for year, type, title-format and empty-field problems in the register.
- R-IDEA-41204 (missing): counted works without an index result have no recorded retraction status.
- R-IDEA-41207 (missing): incomplete citing pages are stored without a warning.

## dr-s13/missing.md
# dr-s13 missing and partly-done ideas

Slice dr-s13 (wave-2 referee reviews daw and law, fact audits A-E), pin f91f77541. Grouped by theme; each line gives what is still not done.

## Co-editing, locks and recovery
- R-IDEA-41301 (missing): Measure the stale-refusal rate with a scripted interleaving of human commits and agent proposals on one branch (the co-editing case, not turn-taking). Gap: dup-of R-IDEA-7807 (missing). Merge contract tests exist (tests/core_standalone/workspace_merge_conflicts_check.cpp, MG-385) but no interleaving measurement
- R-IDEA-41348 (partly done): Bind locks to authenticated callers rather than roles, so an agent with shell access cannot act as the person through the command line and clear a lock. Gap: No caller authentication.
- R-IDEA-41343 (partly done): Offer machine-applicable fixes for common plan refusals (seven duplicate names, too many tracks for the MIDI channels) in the in-app repair turn, not only through CLI and MCP. Gap: GUI and in-app repair do not use fix-its.
- R-IDEA-41346 (partly done): Report the cause of each failed AI plan (deterministic plan refusal, output truncation, tool-loop limit, uncertain request) instead of one failure count. Gap: No per-cause summary in product runs.

## Export, interchange and DAW work
- R-IDEA-41302 (partly done): Make articulation (note length, legato, staccato), continuous controllers, pitch bend, sustain pedal and per-note expression (MPE or MIDI 2.0) settable in the plan and written to the exported MIDI, and measure them there. Gap: Per-note expression (MPE/MIDI 2.0) and pedal are not covered; measurement on the exported file is missing.
- R-IDEA-41306 (partly done): Bridge MidiGenesis into a DAW (plug-in or project-format export) and bring DAW-side MIDI edits back into the workspace history, since history, branches, locks and provenance end at export. Gap: No plug-in or project export; no re-import of DAW edits into history.
- R-IDEA-41323 (partly done): Keep percussion, every tempo and key change, duplicate pitches and per-note chord durations in MusicXML export where the format allows, instead of dropping them. Gap: Percussion, per-note chord durations and duplicate pitches.
- R-IDEA-41308 (missing): Write an AI-involvement mark into exports (SMF copyright and text meta-events, MusicXML encoding/identification fields) and test that it survives DAW import. State whether EU AI Act Art. 50(2) machine-readable marking applies to symbolic output. Gap: dup-of R-IDEA-7787, R-IDEA-30349 (missing). git grep at f91f77541 for a copyright meta-event or MusicXML rights/creator writer in src: none (src/midi/smf.cpp writes title, key text and markers).
- R-IDEA-41332 (partly done): Make seeded output independent of the C math library (log, cos, sin, exp, pow in samplers and engines) so a song is byte-identical across math-library versions and platforms. Gap: Remaining std:: calls in some engines; no cross-platform hash check.

## Generation from a brief
- R-IDEA-41314 (partly done): Let every specialist role profile act in the AI song flow (the harmony, percussion, counterpoint and expression specialists were never dispatched by the coordinator), or say which profiles never run. Gap: Harmony, percussion, counterpoint and expression specialists are not dispatched.
- R-IDEA-41321 (partly done): Tag THEME and MOTIF occurrences from MGL into the compiled song so theme recurrence is measured for MGL songs instead of reported unknown. Gap: Compiler-side motif tagging is pending in MG-1070.
- R-IDEA-41326 (partly done): Warn on fractional values given to integer parameters instead of truncating silently, and make lead engines follow the chord under each note. Gap: Chord-following is opt-in; defaults stay chord-blind.
- R-IDEA-41339 (missing): Let structured generation take the requested duration (and metre) of the brief instead of falling back to the preset default length (77.8 s for a 180 s request). Gap: dup-of R-IDEA-30949 (missing): src/cli/main.cpp at f91f77541 has no --metre or --duration option
- R-IDEA-41340 (partly done): Never let a default "Tempo: 120 BPM" (or metre) line override or masquerade as the tempo the person stated; send defaults only as marked defaults. Gap: Unstated tempo and metre still sent as plain lines.
- R-IDEA-41341 (partly done): Keep the brief duration through to the plan so an AI song for a 60-second brief is not 20 bars long, and fit or warn on length. Gap: No automatic fit.
- R-IDEA-41342 (partly done): Stop local-model reasoning from consuming the output budget and cutting off plans (about 95% of output tokens were reasoning). Gap: No budget rule or measurement.
- R-IDEA-41349 (missing): Add a tuning table or microtonal engine and say plainly that the 52 genre profiles cover Western popular, art and jazz idioms in 12-TET. Gap: dup-of R-IDEA-20307, R-IDEA-30922 (missing): git grep microton, tuning table, scala in src and include: no hits
- R-IDEA-41359 (partly done): Never use a similarity screen as a revision target, since revising until a weak detector passes selects edits that evade it. Gap: No explicit exclusion or test.

## Arrangement and evaluation measures
- R-IDEA-41305 (missing): Treat per-section track activity (MUTE, per-section IN, DENSITY: which layers play, kick withheld before a drop) as arrangement targets, confirm the compiler realises them, and compare section activity with a human reference. Gap: dup-of R-IDEA-7816 (missing), R-IDEA-30364 (partly done: riser engine and automation lane exist). No MG/RP id or backlog row for a per-section activity check against a reference.
- R-IDEA-41310 (missing): Check low-end and pitched-drum collisions between parts (a pitched 808 kick against the bass; octave and harmonic overlap), not only score pitch-range overlap of pitched tracks. Gap: dup-of R-IDEA-30367 (missing). git grep masking and collision in src/analysis at f91f77541 finds no rendered-masking or pitched-drum check.
- R-IDEA-41311 (partly done): Define multitrack coordination by measures a test can use: onset alignment between generated parts against a shuffled-pairing reference, plus pitch-range overlap. Gap: Shuffled-pairing reference is missing.
- R-IDEA-41337 (partly done): Take gameable metrics (leap recovery, accent alignment) out of the critique fitness and fix the energy-arc objective that was unknown on every piece. Gap: Gameable metrics still in default critic lists.

## Provenance, rights and screening
- R-IDEA-41307 (missing): Record which notes or tracks the person and which a model wrote (per-note or per-track attribution), not only per revision. Gap: dup-of R-IDEA-7789, R-IDEA-30373 (missing). Provenance is per revision (provenance badges)
- R-IDEA-41354 (partly done): Rename originality screening to reference-overlap screening, weight n-grams by how common they are, and evaluate the screen on adjudicated real cases with a stated (precision-weighted) operating point, not only on synthetic planted copies. Gap: Commonness weighting, adjudicated evaluation and the rename.
- R-IDEA-41355 (missing): Screen the model-written THEME and MOTIF sequences offline against public-domain tune collections (cutoff fixed in advance) as a lower bound on memorised melodies. Gap: dup-of R-IDEA-30347, R-IDEA-30426, R-IDEA-30514, R-IDEA-21900 (missing): the shipped screen compares only with caller-given references
- R-IDEA-41356 (partly done): Link a revision compiled from a model-written MGL plan to the model request, so the record says which material a model wrote (the model label is accepted only on agent patches and approvals). Gap: No model label on mgl_compile revisions.
- R-IDEA-41357 (missing): Ask the person, before sending imported or third-party tracks to a provider, to confirm they may send that material; consent to send is not a licence check. Gap: dup-of R-IDEA-7443, R-IDEA-30548, R-IDEA-20818 (missing): git grep rights in src/ai/consent at f91f77541: none
- R-IDEA-41358 (partly done): State a licence per artifact class before release (MIT code; provider output terms for model-written plans and MIDI; SoundFont licences) and note that model-written motifs were not screened. Gap: Model-output terms not stated.

## Research records and paper tooling
- R-IDEA-41312 (missing): Check the paper for in-text citation keys that resolve to more than one reference (two "Gao et al. 2023", two "Yang et al. 2026") and require a/b suffixes. Gap: git grep at f91f77541 in scripts and tools for citation-key disambiguation (disambig, 2023a, ambiguous key): none
- R-IDEA-41335 (partly done): Commit every experiment harness and analysis script before its run and log every command it issues (the X4 harness and the X8 analysis were committed after the run, and 360 analyze runs were not logged). Gap: No enforced check that every spawned command is logged.
- R-IDEA-41336 (missing): Keep independent verification reports in the repository with the record they verify, not in a session scratchpad. Gap: docs/lab/paper/ledger.json:3265 at f91f77541 cites "scratchpad x8-verify.md" as the independent verification evidence for RP-164
- R-IDEA-41353 (partly done): Check every bibliography entry automatically against Crossref, arXiv and DataCite (author list and order, title wording, venue, version) instead of by hand. Gap: No automated author-order or title comparison.

## dr-s14/missing.md
# dr-s14 missing and partly-done ideas (pin f91f77541)

## Plan writing and repair (generate)
- R-IDEA-41400 (partly done): lint probes register span, but not every engine precondition is guaranteed before compile; a validated plan can still fail with mgl.compile.engine_failed.
- R-IDEA-41402 (missing): engine parameters have no integer or enumerated types; non-integer values are truncated silently and two "density" constructs share a name.
- R-IDEA-41405 (missing): the plan model is given examples but not the MGL grammar, which the cited DSL work found more helpful than constrained decoding.
- R-IDEA-41406 (partly done): the drum energy dead zone is fixed (MG-653), but plan authors are still not told which parameter values give distinct output, and no lint flags contrasts that realise identically.
- R-IDEA-41410 (partly done): the repair turn now sends messages, hints and a lint report, but not the rejected plan; the codes-only prompt version is still selectable.
- R-IDEA-41412 (partly done): unreported structured-output and tool support is assumed, not probed or shown as unverified.

## Editing and locality (edit)
- R-IDEA-41407 (partly done): decompilation returns harmony and exact-note PATCHes, not the engines or themes a musician would want to keep editing.
- R-IDEA-41409 (missing): no test that an edit to one track-section cell leaves the others unchanged; renaming a track or section changes its notes without warning.
- R-IDEA-41411 (partly done): MG-364 marks work stale by declared reads, but commit-time acceptance of an older proposal whose reads are untouched is not shown.

## Determinism across machines (hear, recover)
- R-IDEA-41414 (partly done): the Gaussian sampler is portable, but humanisation's sine arc and several engines still call the platform maths library.
- R-IDEA-41415 (partly done): the X1 census runs in CI; X8 replay and pinned hashes for chaotic engines do not.
- R-IDEA-41418 (missing): no test that LF and CRLF copies of a plan compile to identical MIDI.

## Records and archives (recover, export)
- R-IDEA-41403 (partly done): per-attempt reasons are stored, but no failure class per cell and no rejected-attempt text outside opt-in transcripts.
- R-IDEA-41421 (missing): call records lack sampling settings, local model file checksum and runtime version.
- R-IDEA-41416 (partly done): a release-folder manifest exists (MG-1012), but no committed generator of the paper's all-experiment manifest; an archival deposit is an owner decision.
- R-IDEA-41423 (partly done): archives carry a schema version, but there is no cross-machine round-trip test and no schema description inside the package.

## Research
- R-IDEA-41404 (missing): no schema-constrained JSON-plan arm and no check that the MGL schema fits providers' schema subsets.

## dr-s15/missing.md
# dr-s15 missing and partly-done ideas

Both files are literature outputs generated by docs/lab/paper/tools/integrate.py. They hold no product run results and give no musician-facing product ideas; the findings are about the paper evidence tooling.

## Paper bibliography tooling
- R-IDEA-41500 (missing): the same paper recorded under an arXiv id and a DOI becomes two works with two bibkeys (four pairs at the pin). integrate.py dedups only by exact work key, so a paper could in principle count twice for one reason.
- R-IDEA-41501 (missing): author lists joined by commas become one BibTeX author, and some entries give surnames only or "et al."; there is no author-format check.

## Paper evidence review
- R-IDEA-41502 (partly done): ten matrix links have no reviewer or verdict. They already do not count, but they still sit in the matrix with no planned review or separate candidate list.

## dr-s16/missing.md
# dr-s16 missing and partly-done ideas

Slice: docs/lab/paper/evidence-register.json at f91f77541 (19048 lines, read in full). The ideas come from the literature register only; no run results were read or copied.

## Brief adherence and plan checks
- R-IDEA-41600 (partly done): adherence is not reported per brief target, and there is no all-targets-met rate by number of targets. MG-784 and MG-783 are pending.
- R-IDEA-41604 (partly done): the plan is not checked against the brief before realisation, so a dropped key or instrument is not shown at plan time.
- R-IDEA-41616 (partly done): changing one control can move other properties, and that off-target effect is not a product report. It waits on MG-784.
- R-IDEA-41617 (missing): there is no report when the realiser changes a pitch the person wrote.
- R-IDEA-41614 (partly done): when rules conflict, nothing reports which rule was relaxed.
- R-IDEA-41603 (partly done): the local model does not get grammar- or schema-constrained decoding.

## Editing scope and safety
- R-IDEA-41628 (partly done): a role can claim an edit is done without citing a measurement.
- R-IDEA-41634 (partly done): refused AI proposals are not counted as false refusals or as starved.
- R-IDEA-41637 (partly done): no test measures drift outside the targets over a long multi-turn editing session. MG-1059 is pending.
- R-IDEA-41679 (partly done): the person cannot draw a per-bar tension curve, and candidate bars are not re-ranked toward one.

## Export, archive and reproducibility
- R-IDEA-41640 (partly done): there is no MusicXML round-trip diff and no overfull-measure check on export.
- R-IDEA-41644 (partly done): the portable archive does not carry open-format copies (MIDI, MusicXML) or a schema note.
- R-IDEA-41688 (partly done): byte-identical export is not yet an acceptance check. MG-1012 is pending.
- R-IDEA-41689 (partly done): releases are not deposited in a durable archive. This needs an owner decision because it is publication.
- R-IDEA-41685 (partly done): there is no run-level derivation diff, and no lookup from a bar back to the request that made it.

## Providers, privacy and budget
- R-IDEA-41646 (partly done): only listed personal terms are redacted. Other personal details in a free-text brief are not flagged.
- R-IDEA-41650 (partly done): unsupported settings are not refused before send. MG-1155 is pending.
- R-IDEA-41651 (partly done): there is no consented local-first cascade that offers the cloud after a failed local check.
- R-IDEA-41655 (missing): the model is not told its remaining budget. This conflicts with R-IDEA-42711 (dr-s27), so the owner must choose.
- R-IDEA-41656 (partly done): a role's unused budget share does not pass to other roles.

## Musical descriptors and generation
- R-IDEA-41665 (missing): there is no quality-diversity sweep report over temperature or seed.
- R-IDEA-41669 (partly done): there are no named phrase templates (sentence, period).
- R-IDEA-41673 (partly done): humanise is only on or off, with no profile by metrical position, and swing is a fixed ratio. MG-1063 is pending.
- R-IDEA-41674 (partly done): the default swing ratio does not depend on tempo.
- R-IDEA-41676 (partly done): there is no descriptor for late-song predictability or for depth of hierarchical structure.
- R-IDEA-41678 (partly done): there is no seam check, and no transition regeneration that uses both neighbouring sections. MG-785 is pending.
- R-IDEA-41684 (partly done): the copy screen's miss rate on planted mode-changed copies is not reported.

## Research and paper tooling
- R-IDEA-41621 (partly done): no study compares roles with a single prompt given the same budget.
- R-IDEA-41692 (missing): the evidence register has no duplicate-work check. Same as R-IDEA-42200 (dr-s22).

## dr-s17/missing.md
# dr-s17 missing and partly-done ideas

Slice dr-s17 (pin f91f77541, direct read): docs/lab/paper/exp/briefs.json (lines 1-247) and docs/lab/paper/ledger.json (lines 1-5435). One missing row; five partly-done rows.

## Research evidence and paper honesty
- R-IDEA-41706: several claim reasons were closed as done below the 3-link target (for example C09-R4, C12-R2, C14-R1, C16-R2, C19-R1 at 2 links). The shortfall should be one visible disclosure list with its null searches, not hidden behind "done".
- R-IDEA-41707: the novelty audit (RP-025) still notes four unread sources (SeraEdit, ComposerX camera-ready, M6(GPT)3, MusicAgent) and model licences; close them or stop citing their details.

## Test coverage
- R-IDEA-41722: requirement-to-test mapping exists only as a one-off Round 5 report (RP-173); the living mapping file (RP-229, MG-1174) is parked until after rc.2.
- R-IDEA-41727: the end-user audit (RP-178) found 15 partially covered and 4 uncovered flows out of 118; no later re-map against current tests was found in this slice.

## Research tooling
- R-IDEA-41723: the source-register validator spec (RP-174) is only partly in code: duplicate DOIs are caught (tools/repo_check/checks/research_register.cpp:177), but no arXiv-id or normalised-title duplicate rule or layout change was found.

## Research ledger hygiene
- R-IDEA-41760 (missing): done records in docs/lab/paper/ledger.json still carry open-work text (RP-130 'merges awaiting re-review', RP-150 'T014 OpenAlex rerun open', progress.open on RP-038..117), progress counts that disagree with the closing review (RP-070), and titles that read 'same' or end mid-word (RP-120, RP-135..137). No check over the paper ledger was found; propose one.

## dr-s18/missing.md
# dr-s18 missing and partly-done ideas

Slice: docs/lab/paper/redteam-register.json (direct read at f91f77541, lines 1-6757). The file is a generated, report-only literature register for the paper; it holds no run results and names no musician-facing product behaviour, so every row below concerns paper evidence bookkeeping.

## Review status of contrary sources
- R-IDEA-41801 (partly done): reviewers flagged stale 'awaiting re-review' strings in round 5, but 55 entries (C06, C09, C11, C20) still carry them and 13 lit-sweep entries stay 'unreviewed'; most stances are null.

## Register hygiene checks
- R-IDEA-41802 (missing): the same source can appear two or three times under one scope (C07-R3, C07 displaced, C16-R1, C16-R2, C16-R3) and the builder does not flag it.
- R-IDEA-41803 (partly done): work keys are only lowercased, so one work can sit under an arXiv key and an arXiv DOI (or venue DOI, ACL id, Zenodo version) at once.

## Literature versus own evidence
- R-IDEA-41804 (missing): the project's own X7 experiment is listed as a contrary "work" in C14-R1 with no marker separating it from published literature.

## dr-s19/missing.md
# dr-s19 missing and partly-done ideas

Slice: docs/lab/paper/screening.csv (direct read at f91f77541, lines 1-1209). These are literature screening decisions, not run results.

## Paper evidence record
- R-IDEA-41900 (partly done): contrary entries are still marked "awaiting re-review" in redteam-register.md. Counted links do have independent reviews.
- R-IDEA-41901 (partly done): about a dozen candidate links handed to the lead (not merged, pending lead decision) have no single place that records the decision.
- R-IDEA-41903 (missing): screening rows that replace earlier rows say so only in free text. Whether a supersedes column is worth adding depends on whether RP-189 keeps the file.
- R-IDEA-41904 (partly done): the Theme Transformer label mismatch is fixed, but integrate.py does not flag worker and review directness labels that differ.
- R-IDEA-41905 (partly done): the date-id mismatch of arXiv 2609.04217 is still unexplained, so the work is kept as supplementary only.

## Paper method and limits
- R-IDEA-41902 (partly done): SOURCES.md records open-access status for cited works, but no count or list of unread, paywalled or bot-blocked leads is reported. Some of those leads are possible contrary evidence.

## Export
- R-IDEA-41906 (partly done): MusicXML export reports what it skips (MG-102), but with no reader there is no round trip, so losses on re-import (grace-note dynamics, repeats, notation objects) are not measured. MG-774 dropped its MusicXML secondary for the same reason.

## Generate
- R-IDEA-41909 (partly done): swing is a fixed offbeat ratio plus a laid-back profile. Downbeat delay and swing that changes with tempo, which the screened jazz study links to rated swing, are not offered.
- R-IDEA-41910 (missing): no study compares how often local Qwen and the hosted API give byte-identical output for identical requests.

## dr-s20/missing.md
# dr-s20 missing and partly-done ideas

Source: docs/lab/paper/search-log.jsonl at f91f77541 (read in full, 1398 lines).

## Recover

- R-IDEA-42009 (partly done): power-cut test of the workspace store. MG-351 covers process kills and simulated
  write failures only, and its acceptance keeps hardware power-cut evidence separate.

## Export

- R-IDEA-42013 (missing): MusicXML import or a test reader. Without one, MusicXML export loss cannot be measured
  (MG-774 dropped its MusicXML secondary).
- R-IDEA-42035 (missing): a tool that writes the paper's artifact manifest and reports how many outputs a recorded
  command can regenerate. Today the manifest is hand-written and one command was pending.

## Hear (metrics)

- R-IDEA-42023 (partly done): genre bands are calibrated on engine output. Label each band's calibration source, and
  calibrate on admissible reference music where rights allow.
- R-IDEA-42024 (partly done): a metric of how often each planned motif is realised, by development type. The current
  metrics count generic interval patterns or theme presence only.
- R-IDEA-42025 (partly done): chord_tone_ratio mixes all pitched tracks. Add a per-role value so a wrong-note melody
  is not hidden by a correct bass.

## dr-s21/missing.md
# dr-s21 missing and partly-done ideas

Slice: docs/lab/paper/sources.csv at f91f77541 (one file, 716 lines, read directly in full).

## Register identity and duplicates
- R-IDEA-42101 (partly done, b:MG-1017): at least 22 works appear twice under different key forms (arxiv: vs doi:10.48550, DOI vs arXiv record), some with different cached files or cache status. The native keys check maps identifier forms but never reports two records sharing one.
- R-IDEA-42102 (partly done, c): 24 works are cached by name only with no hash recorded at read time, including seven compared systems; a swapped file under the same name would pass.
- R-IDEA-42103 (partly done, c): 20 recorded hashes match no cached file; SOURCES.md lists them but none has a disposition.

## Register field honesty and vocabulary
- R-IDEA-42104 (missing, c): access says full_text for 22 works with no cached copy, because access is inferred from having uses rather than from a reading record.
- R-IDEA-42105 (missing, b:MG-1017): 158 uses have an empty directness and one has free text in that slot; no closed-vocabulary check exists.
- R-IDEA-42107 (partly done, c): repository experiment X7 is listed as a literature source; only its key text marks it as not literature.
- R-IDEA-42108 (missing, c): about 21 records have empty authors and year (folded into the title), plus a few field disagreements.

## Review coverage (edit workflow)
- R-IDEA-42106 (missing, c): nine claim links were never reviewed and are not cached; six are music-editing systems or editing benchmarks that could give an outside yardstick for MidiGenesis edit preservation.

## dr-s22/missing.md
# dr-s22 missing and partly-done ideas

Slice: docs/lab/paper/sources.json (the paper's bibliography register, 54,492 lines), read directly at f91f77541, every line. Not outcome-bearing. Rows R-IDEA-42200..42253; dup-of marks against earlier inventory rows are not made here.

## Export
- R-IDEA-42241 (missing): lint notation before MusicXML export. Schema validation (MG-860) passes files with overfull bars or odd spellings; a musician only finds them in the notation program.
- R-IDEA-42242 (missing): LilyPond (and ABC) export. MusicXML is the only notation export; engraving users need LilyPond.
- R-IDEA-42243 (missing): dynamics from velocities in MusicXML. src/export/package.cpp:319-320 says velocities are dropped with no dynamics markings, so the score loses loud/soft.
- R-IDEA-42244 (missing): played MIDI to clean score. No quantize-and-voice step exists for a musician's own played take.
- R-IDEA-42247 (partly done): copy-check calibration. The screen ships (MG-669); its calibration run MG-770 is pending, so the musician gets a threshold without stated limits.

## Edit
- R-IDEA-42206 (partly done): show out-of-scope changes after an AI edit. Diffs and locks exist, but nothing flags changes outside the bars and tracks the musician asked about.
- R-IDEA-42213 (partly done): restyle the musician's own song in one step while keeping melody and form.

## Generate
- R-IDEA-42211 (partly done): per-bar density, polyphony and range targets inside bar-range regeneration.
- R-IDEA-42214 (partly done): a target closeness for variations (MG-1071 reports closeness but does not take a target).
- R-IDEA-42215 (missing): a chord-tone share (harmonicity) target for melodies.
- R-IDEA-42216 (partly done): chords for a melody the musician wrote (only thirds and reharmonization over existing chords exist).
- R-IDEA-42217 (missing): lyric-aware melody placement (syllables and stress).
- R-IDEA-42220 (partly done): a repetition target per section; repetition is measured, not steered.
- R-IDEA-42224 (partly done): drums that take the bass as rhythm context, plus a kick-bass alignment check.
- R-IDEA-42226 (partly done): valence/arousal mapped to mode, tempo, register and density; today mood is free text for the AI only.
- R-IDEA-42236 (partly done): a clip shelf feeding the arrangement plan.
- R-IDEA-42239 (partly done): planned motif recall across album tracks (the duplicate guard already exempts intended reuse, MG-746).

## Hear
- R-IDEA-42225 (missing): warn when two parts share register and rhythm long enough to fuse or mask each other.
- R-IDEA-42235 (missing): live accompaniment that follows the player; the studio only generates offline.

## Research questions (no product change until measured)
- R-IDEA-42205 (missing): review the seven unreviewed or uncached music-editing works before citing them for edit claims.
- R-IDEA-42230 (missing): revise vs resample after a failed check.
- R-IDEA-42231 (missing): draft freely then convert to MGL vs direct MGL.
- R-IDEA-42232 (missing): split long briefs into stages.
- R-IDEA-42252 (missing): measure whether the 20 role texts help.

## Research register tooling
- R-IDEA-42200 (missing): duplicate-work check; ten duplicate pairs found by reading (RP-174 covers a different register).
- R-IDEA-42201 (missing): field lint (venue_type, author format, empty authors/year, work_key scheme, DOI case, directness enum).
- R-IDEA-42202 (partly done): access/cache consistency rules beyond MG-663's hash check.
- R-IDEA-42203 (missing): compared systems with no claim use and a repository experiment stored as literature.
- R-IDEA-42204 (missing): rebuild the resolution cache with one entry per work in one pass.

## dr-s23/missing.md
# dr-s23 missing and partly-done ideas

Slice: six docs/lab/research-review-audit files, read directly at f91f77541, all now read in full. The four RC1 files
were finished after the closeout fill (bd38525d0): midi-tooluse-evidence.md from 69, midi-tooluse-traces.md from 19,
rc1-disclosure-register.md from 474 and rc1-supplement-block-checks.md from 434. No result value was copied. The
REV-04 files hold paper v1 X8 counts, not RC1 results.

## Tool use and generation routes
- R-IDEA-42300 (partly done): fullsong takes `--tool-turns` only on the GEN route. MG-1133 adds a bound on every arm.
- R-IDEA-42303 (partly done): non-GEN tool-loop runs do not record the list of tools offered.
- R-IDEA-42321 (partly done): a "tools" arm means tools were offered. No report yet gives the share of cells that
  called a tool (FB-037, research closeout).
- R-IDEA-42346 (partly done): the bench harness repair content (full hints, two turns) does not match the product's
  (codes only, one turn). There is no product-matched repair mode.
- R-IDEA-42347 (missing): grammar-constrained decoding for MGL plans. Constrained decoding is used only for JSON.
- R-IDEA-42329 (partly done): prose briefs naming a genre fall back silently. The genre part waits on E65 (FB-032).
- R-IDEA-42328 (partly done): MG-1111 adds the album record. The album motif-link measure is not placed in Round 8.

## Measurement validity (what the metrics hear)
- R-IDEA-42307 (missing): one key per song, so local cadences in another key read as none.
- R-IDEA-42314 (missing): four metrics read the plan or chord map, not the notes, so note edits cannot move them.
- R-IDEA-42315 (missing): chord fit uses the onset chord only, and its 0.5 line is uncalibrated.
- R-IDEA-42320 (missing): the seam cadence rate counts HC like PAC. There are no subtype counts.
- R-IDEA-42324 (missing): metric "confidence" is a sample-size ramp, not reliability. It needs a name or a note.
- R-IDEA-42311 (partly done): MG-1105 fixes the energy_arc_fit and role_separation defaults. The leap_recovery 1.0
  and stepwise_ratio 0.0 defaults are not named.
- R-IDEA-42331 (partly done): E60 needs a workspace-level bound beside the case-level one.

## Export
- R-IDEA-42317 (partly done): SMF export drops the mode, chord map, motifs and planned energy, and changes overlaps and
  velocities. Only the metric side (not_estimable) is placed.
- R-IDEA-42326 (partly done): round trips are checked by project-written readers only. There is no third-party reader
  and no MusicXML check.

## Run provenance and runner tooling
- R-IDEA-42333 (partly done): the per-invocation binary hash exists only in shell wrappers outside the repository.
- R-IDEA-42334 (missing): registered runs cannot start at the freeze commit itself, because of where the record lives
  and the relative bin_root.
- R-IDEA-42335 (partly done): the refusal exit code is 7 for preflight refusals. The entry-check refusal path is not
  confirmed.
- R-IDEA-42336 (missing): there is no LF rule for evidence-build.json, so a CRLF checkout changes its bytes.
- R-IDEA-42327 (missing): the 100 ms outbound poll can miss short connections. There is no event-based trace.

## Paper evidence trail
- R-IDEA-42343 (partly done): counts quoted from raw files have no committed machine-generated source, and no checker
  enforces one.
- R-IDEA-42344 (missing): the taxonomy code table has no per-source or per-arm counts.
- R-IDEA-42350 (missing): if the lost record is ever restored, check it against the committed hashes first. This step
  is conditional.
- R-IDEA-42351 (partly done): the manuscript has M1-M5. The REV-04 rows in rev18-reconciliation.md are still open.

## Code documentation
- R-IDEA-42301 (missing): the role_tools.cpp:3 comment still claims an MG-375 benefit. It is a backlog chore with no id.

## Added after the fill (R-IDEA-42352..42381)
- R-IDEA-42353 (missing): cost comparisons per finished song, not per attempt (add to the RP-190 analysis plan).
- R-IDEA-42354 (missing): aisong per-role tool-turn option on main (backlog.md:108, no id).
- R-IDEA-42355 (missing): role output limit is a code literal; make it an option (backlog.md:107, no id).
- R-IDEA-42357 (partly done): role tools cannot change notes in aisong; read the tool arm as commentary-level.
- R-IDEA-42359 (missing): protocol command files should name run ids and folders per stage.
- R-IDEA-42360 (missing): per-request reservation journal and one worst-case estimator (backlog.md:110, no id).
- R-IDEA-42361 (missing): driver liveness by own PID or image path, never by process name.
- R-IDEA-42362 (missing): each offline attempt into its own new folder.
- R-IDEA-42363 (missing): operator log records real concurrency and prints no outcomes.
- R-IDEA-42364 (missing): split large run bundles into hashed parts with a sidecar.
- R-IDEA-42368 (missing): refuse under-clustered designs at registration.
- R-IDEA-42369 (missing): analysis errors carry message and input line (backlog.md:109, no id).
- R-IDEA-42373 (partly done): song-level form check against a brief table (MG-678 checks plans only).
- R-IDEA-42374 (missing): merge the aisong tools-off option from the reserve branch into main.
- R-IDEA-42375 (missing): long-path failure in the archive writer's parity test; no id.
- R-IDEA-42376 (missing): driver end lines print planned and launched counts.
- R-IDEA-42377 (missing): a status reader that never prints outcome fields.
- R-IDEA-42378 (partly done): per-role offline-fallback flag and an all-model-written flag (MG-1141 counts only).
- R-IDEA-42379 (partly done): analysis-only rerun mode on recorded calls into a new folder.
- R-IDEA-42380 (partly done): a block-check command (tallies from logs, delta equals wire).
- R-IDEA-42381 (missing): spend-total prints the reserve share on every build.

## dr-s24/missing.md
# dr-s24 missing and partly-done ideas

Slice: five agents-1210b files, read directly at f91f77541 (b1 merge map, b100 minors log, b104 coverage rows, b105
design v6.2 and v6.3). Spend and funding rows were left out on purpose.

## Full-song generation route
- R-IDEA-42427 (partly done): the GEN census and serialized caps exist (gen_census.h, tests/qt/gen); MG-1145..1147 are
  still pending, so the curated per-role tool set is not yet offered on the study route.
- R-IDEA-42430 (missing): no check that every 8-bar span of a 32-bar song starts a note; the owner has not decided the
  rule, and neither the product nor the NE5 oracle checks silent spans.

## Recovering and tracing a song
- R-IDEA-42425 (partly done): the NE5 lineage checker reads a per-note sidecar, but no product code writes one, so a
  musician cannot see which notes came from the model, a tool or an offline fallback.
- R-IDEA-42426 (partly done): NE6 test driver and order fixtures exist; isolated per-cell workspaces are not ledgered
  as passed (MG-1150/1151 pending).

## Keeping and exporting songs
- R-IDEA-42419 (partly done): MG-1134 keeps every song as .mid with sha256; keeping the .mgproj project beside it is in
  no acceptance.
- R-IDEA-42404 (partly done): song keeping already runs inside mg_evidence; keep_songs.py is not retired and no
  keep-songs command exists.

## Checking and scoring
- R-IDEA-42424 (partly done): the independent NE5 harness exists; the Q1-Q8 edge rules (tail silence, end-of-track,
  role mapping without track names) are in no acceptance.
- R-IDEA-42410 (partly done): mg_evidence runs are journaled; studio analyze calls outside the runner leave no record,
  which is how 360 analyze runs behind X6/X7 went unlogged.

## Reproducing a build
- R-IDEA-42405 (partly done): the release manifest can carry the Qt version, but the freeze environment record has no
  Qt field.
- R-IDEA-42406 (partly done): /Brepro is on and repro_manifest can compare folders; a same-commit rebuild check in CI
  is still pending (MG-1012).

## Research records and process
- R-IDEA-42412 (partly done): the integrator prints not-counted reasons; whether the C01-R2 empty-bibkey row gets one is
  unconfirmed.
- R-IDEA-42413 (missing): the interval-width numbers in manuscript Section 10.3 have no located calculation.
- R-IDEA-42437 (partly done): the two ledgers exist and read-only views are planned (MG-1175); the compact Spec Kit
  skill-profile pilot has no id.
- R-IDEA-42439 (missing): no research item owns the songwriter-guide evidence patch.

## dr-s25/missing.md
# dr-s25 missing and partly-done ideas

Slice: docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.4.md, v6.5.md, v6.6.md and v6.7.md (direct read at f91f77541, every line). All four are versions of the 400 USD GEN vs P+ study design; every row below is a dup-of an earlier inventory row, noted after this slice's reading was sealed.

## Song checks a musician's file must pass
- R-IDEA-42505 (missing): silent 8-bar span check (each aligned span needs a fresh note-on). The owner chose yes (2026-12-10 17:50 EST) and the design makes it part of Q5 and an issue the validator reports, but no validator rule or ledger id was found.
- R-IDEA-42507 (partly done): one Q1-Q11 endpoint per song. The SMF and NE5 oracle pieces exist; a single checker with a positive and negative fixture per row waits on MG-1148.
- R-IDEA-42508 (partly done): per-note lineage sidecar. The checker side exists (tests/oracles/ne5/q10.h); the product sidecar writer does not.

## Generation loop behaviour
- R-IDEA-42501 (partly done): validator issue text returned as a plain turn after each draft, identically in both routes. Only the window_check_draft tool exists; MG-1144 is pending.
- R-IDEA-42512 (partly done): a content refusal is only the API's refusal stop reason; refusal-like text goes to repair. provider.cpp maps the stop reason; the study handling and the two fixtures are not built.

## Recovering from provider trouble
- R-IDEA-42514 (partly done): one shared stop-class list (ceiling, deadline, defect, driver fault, provider-side, held, block and study halts) with no resend of uncertain requests. MG-1079, MG-1134 and MG-1151 cover pieces; no per-cell stop-class field exists.
- R-IDEA-42523 (partly done): pace from rate-limit headers before sending; 429 on a sent request is a stop with no resend and no key switch. Local pacing exists in budget.cpp; header reading does not.
- R-IDEA-42524 (missing): outage decided by script (status feed or 3 consecutive transport/5xx failures) with a 24-hour restart rule. No code and no id.
- R-IDEA-42530 (partly done): crash-safe spend journal with stale-lock takeover after replay and fault fixtures (disk full, corrupt journal, killed holder, counter overflow). Project locks record the holder pid; the journal fixtures sit under RP-202 and MG-1079, not built.

## Study checks and governance
- R-IDEA-42519 (partly done): zero-send G1 synthetic path check. The profile extraction scripts exist; the mock runner is MG-1152, pending.
- R-IDEA-42526 (missing): Exploratory label and public timestamped posting of the H1 and H2 hashes before the first paid pilot send. The owner accepted it (18:19 and 18:40 EST); posting needs its own approval and nothing is built.
- R-IDEA-42528 (partly done): .gitattributes LF rule for the b105 design files. Only agents-1210b/h1-record/** has one.

## dr-s26/missing.md
# dr-s26 missing and partly-done ideas (b105 study design v6.8 and v7.0, pin f91f77541)

## Song generation loop (generate)
- R-IDEA-42602 (partly done): per-window N = 3 accounting, defect-only repairs and a repair turn that carries the previous draft verbatim are not in the fullsong loop; only the tool-loop iteration cap exists.
- R-IDEA-42611 (partly done): the refusal stop reason is parsed, but the no-repair stop and the "refusal-like text goes to repair" fixture are missing.
- R-IDEA-42612 (missing): no check that requests never carry elapsed or remaining time or remaining allowance, and no rule booking an in-flight request at the deadline as a deadline stop.
- R-IDEA-42626 (partly done): models-page script and capability fingerprint exist; no check that every request of both arms carries effort medium and the same thinking field.

## Musical checks on the exported MIDI (generate, export)
- R-IDEA-42604 (partly done): no silent-span rule (at least one note-on in every aligned 8-bar span) in the validator or the independent endpoint check.

## Provider reliability and recovery (recover)
- R-IDEA-42613 (partly done): deadlines are ledgered (MG-1079), but a per-request latency-timeout stop with no resend is not.
- R-IDEA-42614 (partly done): an Outage connection cause exists; the script-decided outage counter (3 consecutive transport or 5xx failures), status-feed branch and restart rule are missing.
- R-IDEA-42615 (partly done): retry-after is honoured; pacing from remaining-capacity rate-limit headers before each send is missing.

## Study method and registration (research, process)
- R-IDEA-42619 (missing): no brief grammar, isolated writer sessions or pre-seal copying and artist-imitation checks.
- R-IDEA-42620 (missing): no dev-round log and pass checker (one complete round on one binary, bug fixes only).
- R-IDEA-42622 (partly done): method 10 and the G3 and bounds report are not built (MG-1129 pending).
- R-IDEA-42631 (missing): no prefix-equivalence mock comparing capped and uncapped request prefixes.
- R-IDEA-42632 (missing): no dev-seed commit and reveal check.
- R-IDEA-42629 (partly done): limitation list and title rule exist only in the design; paper text not written.

## Repository hygiene (tooling)
- R-IDEA-42624 (partly done): .gitattributes keeps the h1-record folder LF but not agents-1210b/b105, so a Windows checkout of the design may not hash like its blob.

## dr-s27/missing.md
# dr-s27 missing and partly-done ideas

Slice: the b105 study design v7.1, six b130 listening-draw fixture keys and five H1 registration drafts (b141, b143,
b151, b160, b191), all read directly at f91f77541, every line.

## Song validation and export checks
- R-IDEA-42701 (missing): no validator flags an 8-bar span with no new note-on; only album duplicate checks and section-contrast metrics measure onsets per span.
- R-IDEA-42732 (partly done): brief role ranges (MG-1054) and GM drum names exist, but no frozen, hashed song-form requirement table or GM drum table is shared by the prompt text, the validator and the checker.
- R-IDEA-42705 (partly done): the reference-leak rule (empty start, no injected reference, overlap alarm, tool screen) exists only as research rule files; no checker and no id.

## Drafting and repair loop
- R-IDEA-42706 (partly done): the refusal stop signal is mapped (MG-168), but no test shows that refusal-like text without the signal goes to the repair path.
- R-IDEA-42712 (partly done): two repairs per window exist; the 'previous answer verbatim' repair payload and the listed defect classes are not checked.
- R-IDEA-42711 (missing): no scan proves that no prompt, fact block or issue text carries elapsed or remaining time or budget.
- R-IDEA-42717 (partly done): model metadata knows whether effort is supported (MG-588), but nothing enforces an explicit effort value on every request or compares it across routes.

## Provider robustness and recovery
- R-IDEA-42707 (partly done): fixed pacing and retry-after exist; pacing from remaining-capacity rate-limit headers does not.
- R-IDEA-42708 (partly done): an 'outage' connection cause exists (MG-590); a k = 3 consecutive-failure counter and a 24-hour restart rule do not.
- R-IDEA-42709 (partly done): kill and restart keep the hold (MG-1151 pending); disk-full, corrupt-journal and counter-overflow halts have no id.

## Listening tests
- R-IDEA-42730 (partly done): studio listen accepts the published default seeds and only flags them as defaulted; the fixture keys in the repository already show the side pattern a real draw with those seeds and the same pair count would get.

## Study method and records
- R-IDEA-42716 (partly done): only Newcombe method 10 is ledgered (MG-1129); exact McNemar and the missing-pair bound tables are not.
- R-IDEA-42720 (missing): no prefix-equivalence replay test for capped runs.
- R-IDEA-42722 (missing): no append-only, per-entry-hashed deviation log format or writer.
- R-IDEA-42724 (missing): .gitattributes has no eol=lf rule for the b105 design files.
- R-IDEA-42728 (missing): the optional owner-only listening appendix is not authorised and has no id.

## dr-s28/missing.md
# dr-s28 missing and partly-done ideas (direct read at f91f77541)

Slice: b195 H1 registration draft v8 and the b70 research input (assembled copy plus its five part files). Ideas R-IDEA-42800..42857.

## Making and editing songs
- R-IDEA-42830 (missing): deterministic native repair of hard violations (range, onset outside the window, meter overflow) before any model repair, lock-safe, off by default. No code and no id; MG-682 re-realises with a new seed and MG-1057 only refuses repair inside protected scope.
- R-IDEA-42811 (partly done): study songs must start empty from the brief's fields; the fullsong route still writes windows into the MG-060 reference frame. MG-1133 gives brief input but no planted reference-loaded failure.
- R-IDEA-42801 (partly done): the F16 hard-requirement table and GM drum table are not written yet; only the mock F16 completeness check exists (MG-1147).
- R-IDEA-42839 (partly done): realised-form audit from notes (same-label sections more alike); MG-920 form-score segments from notes but gives no predeclared same-vs-different verdict.
- R-IDEA-42840 (partly done): motif recurrence measured from exported notes alone; recurrence metrics exist on plan data only.

## Recovering from failures and seeing what happened
- R-IDEA-42815 (missing): per-window accepted-at-repair counts and a frozen post-exhaustion rule; repair count one vs two still open (D10).
- R-IDEA-42816 (partly done): study driver outage rule, rate-limit pacing receipt and frozen provider-side classifier; NE6' code covers order and kill/restart only.
- R-IDEA-42817 (partly done): four planted journal faults (disk full, corrupt journal, killed child, counter overflow) each halting with nothing sent.
- R-IDEA-42827 (partly done): role output limit derived from the session budget (backlog row, no id) and a stated limit flag for the fixed AB stage.
- R-IDEA-42831 (partly done): per-window tool-call summary and visible refusal of a fifth staged proposal; only raw receipts exist.
- R-IDEA-42832 (missing): local model identity (quantisation, file hash, LM Studio version) and declared_not_applied settings.
- R-IDEA-42846 (partly done): per-invocation binary hash in result.json and a bundle split route; today only an informational hash in the Python runner.

## Exporting and checking MIDI
- R-IDEA-42843 (partly done): an export loss list with counts (chord map, motifs, planned energy, roles, clamped velocities, resolved overlaps); MG-830 prints rewrite lines only.
- R-IDEA-42824 (missing): oracle-versus-product-validator agreement table, thresholds frozen blind to the tool list.

## Study design and research process
- R-IDEA-42810 (partly done): one check that both arms match on all 19 resource rows; today only matched prompts and fresh workspaces are ledgered.
- R-IDEA-42821 (partly done): the brief grammar and writer-session receipts do not exist yet.
- R-IDEA-42822 (missing): hashed latency/output-token profile extraction scripts that set deadlines and timeouts.
- R-IDEA-42823 (missing): failed-component count sensitivity was proposed in b70 part 4 but is absent from b195's sensitivities.
- R-IDEA-42819 (partly done): a pre-seal minimum-n check; only the run-time guard exists.
- R-IDEA-42849 (partly done): several experiment entries (E11, E39, E47, E51, E04) need redesign before reuse and have no id.
- R-IDEA-42851 (partly done): closeout secret sweep script with an independent scanned count; hash tool ready but not run.
- R-IDEA-42853 (missing): routing of listening findings into backlog entries and planted oracle cases.
- R-IDEA-42854 (missing): research ledger option C with a read-only check; waits on the owner's D-10 choice.

## dr-s29/missing.md
# dr-s29: missing and partly-done ideas

Slice dr-s29, pin f91f77541, 19 of 19 files read in full. Spend and funding proposals in b85 were left out by rule.

## Generate: the full-song route
- R-IDEA-42910 (partly done, MG-1133): the fullsong start state still comes from the MG-060 reference, and windows not sent to the model are filled with reference notes.
- R-IDEA-42930 (partly done, MG-1144): repair turns send only issue codes, and a tool-loop failure ends the window without a repair.
- R-IDEA-42931 (missing): result.json has one repair total, not a repair state for each window.
- R-IDEA-42939 (partly done, MG-1152): no sentinel or prefix test proves the cost ceiling never reaches the model.
- R-IDEA-42937 (partly done, MG-1155): local model runs do not record identity fields or mark --effort as not applied.
- R-IDEA-42922 (partly done, MG-1105): no table of what each brief control is meant to change; empty input still gets a default key verdict.
- R-IDEA-42926 (partly done, MG-1063): kick and bass alignment has no declared relation and no syncopation fixture.
- R-IDEA-42950 (partly done, MG-1148): a brief cannot require roles per section, and no check catches a silent 8-bar hole.
- R-IDEA-42949 (missing): role pitch ranges are set in four places with nothing checking that they agree.
- R-IDEA-42945 (partly done): nothing tests that editing one cell leaves the other seeded cells unchanged.
- R-IDEA-42913 (partly done, new): the originality screen has no filter for trivial common patterns and no transposition-invariant runs.

## Edit, locks and repair
- R-IDEA-42920 and R-IDEA-42928 (partly done, MG-1102): lock tests skip export changes such as overlap resolution, and nothing tests that undo restores the exact revision.
- R-IDEA-42929 (partly done, MG-1057): MG-1057 does not say native repair is off by default or that ties are refused.
- R-IDEA-42924 (partly done): there is no advisory form audit that works from the notes actually played.

## Hear and analyse
- R-IDEA-42925 (partly done): motif recurrence relies on MGL tags, which are lost after an SMF round trip.

## Export
- R-IDEA-42919 (partly done, MG-1041): export does not list lost metadata (chord map, motifs, energy) and does not refuse to lose a locked note.
- R-IDEA-42916 (partly done, MG-1092): export does not compare its notes with the score, and a crash mid-export can leave a short file that looks finished.
- R-IDEA-42918 (partly done, MG-1055): stuck notes are not reported apart from same-pitch overlaps.

## Recover and records
- R-IDEA-42911 (partly done, MG-1134): raw answers are logged only when a checkpoint is on.
- R-IDEA-42902 (partly done, MG-1044): result.json of a resumed run shows only its last process.
- R-IDEA-42908 (partly done, MG-1149): runs hash the binary file on disk, not the program that actually ran.
- R-IDEA-42935 (partly done): no planted-response tests check which provider failures switch keys.
- R-IDEA-42903 (partly done): bundles over 100 MB are split by hand; there is no split or rejoin tool.

## Research process
- R-IDEA-42901 (partly done, RP-192): the fallback-exposure table is a template until T6.
- R-IDEA-42904 (missing): the two deviation logs are kept equal by hand with nothing checking them.
- R-IDEA-42941 (partly done, RP-190): no zero-cost feasibility receipt exists yet.
- R-IDEA-42948 and R-IDEA-42951 (partly done, RP-203): H1 dry-run items still wait on engineering fixes, and no tool checks the brief grammar.

## dr-s30/missing.md
# dr-s30 missing and partly done ideas

Slice: the Q9 rule and case files (v1, v2), the RP-209 research-rows delta, the RP-225 Python census, the RP-227 regex inventories and the RP-237 move table, read at pin f91f77541. No row is "partly done"; the open work is listed below, then ledgered rows whose item does not yet cover the finding (crosswalk b).

## Copy check for generated MIDI (Q9)
- R-IDEA-43001 (missing): no code compares a song's tracks with listed reference MIDI (exact and near runs, triviality filter, coverage). The rule is fully specified but no MG item owns the oracle; it could also give musicians a "does my song copy this reference?" report.
- R-IDEA-43004 (missing): no check that a study song starts from an empty state built from the brief alone (no leftover notes, no hidden chord or motif snapshot).
- R-IDEA-43005 (missing): no scanner for reference material injected into requests or tool results, with replay confirmation for tool output.

## Tooling ownership
- R-IDEA-43036 (missing): the 15 engineering-owned Python tools in docs/lab/eng-support/tools have no recorded keep, port or retire decision; their regex route ("MG-1166 if it reads docs/lab, else the MG-1099 map") is undecided, and MG-1166 counts only C++ and CMake regex.

## History-area move safety
- R-IDEA-43045 (missing): six READMEs that hash-pin sibling scripts are marked "can move" alone; a pinning README and its pinned files should move as one unit.
- R-IDEA-43046 (missing): the move table comes from an older walk and omits later records (for example the q9-q11 v2 and v3 files); it needs a refresh at the move commit.

## Ledgered, but the named item does not cover the finding (crosswalk b)
- R-IDEA-43002 (RP-197): the allowed result wording and the known-limits list are not in RP-197's acceptance.
- R-IDEA-43003, 43006 (new): the reference-list writer and the tool-domain screen are engineering work with no MG item.
- R-IDEA-43008 (MG-1145): MG-1145's census lists tools, not the reference MIDI and MGL files the census check needs.
- R-IDEA-43011 (RP-197): the two-stage reference-list hash and the final-binary screen are not in RP-197's acceptance.
- R-IDEA-43016 (RP-196): a planted prior-cell candidate test (no state leaks between songs) exists only as a red-team line, with no fixture.
- R-IDEA-43037 (MG-1017): retiring the research-side R8F36 Python group has no item; MG-1017's scope says it is research work.
- R-IDEA-43041 (RP-223): the order for replacing regex in round6/prompts.md (after MG-1164, reader moves and sha256 references) exists only in the inventory.
- R-IDEA-43042 (MG-1166): the 121 Python regex sites in scripts/experiments are outside MG-1166's C++ and CMake baseline, and MG-1170 has no regex criterion.
- R-IDEA-43044 (MG-1195): six records are blocked by engineering doc readers, which MG-1195's scope does not name explicitly.
- Stale note in R-IDEA-43031 and 43043: RP-237's predecessor text says B26 and B27 have "no MG home yet", but MG-1195 and MG-1185 exist.

## dr-s31/missing.md
# dr-s31 missing and partly-done ideas

Slice: docs/lab/paper/evidence/literature/review-round17-rev02.json (direct read at f91f77541, lines 1-4376). The file is a literature-link audit; every idea below is a product inference from the narrowed literature, not an observed MidiGenesis result.

## Recovery
- R-IDEA-43105 (partly done): a retry_failed action and a fault locator exist, but a failed full-song run cannot be resumed from the located failing stage while reusing finished stages.

## Export
- R-IDEA-43107 (partly done): MusicXML export is schema-valid with key, metre and parts, but every note goes to voice 1 and no key-aware pitch spelling was found.
- R-IDEA-43108 (partly done): a note-level project diff exists; there is no encoding-independent diff of exported scores for round-trip checks.

## Run reports
- R-IDEA-43113 (partly done): the taxonomy has a process family and stored attempts count unreadable records, but no per-run report separates infrastructure failures and unreadable replies from musical faults.

## Copy screening
- R-IDEA-43117 (partly done): the originality screen and album guard catch exact and transposed copies; time-scaled copies and a corpus-relative baseline for the screen score are missing.

## e-round6-tools/missing.md
# Missing and partly-done ideas: docs/lab/round6/tools (part e-round6-tools)

Read at commit 58868b246. All 226 feature definitions (F calls) match a ledger record by exact name
(MG-644..MG-869: 168 pass, 58 pending), so none of them is missing. Only the items below have no
ledger id or are only partly done (R-IDEA-5307..5326 were added by the full read).

Reading method: every file was read in full. For each feature definition (F call) a script compared the
generator's scope and acceptance text with the ledger record of the same name. The acceptance text is a
byte-identical part of the ledger acceptance for all 226 features, and the scope text is a byte-identical
part of the ledger scope for 181 features. Those identical passages count as read (coverage.tsv says
"yes (byte-identical to ledger, machine-compared)"). Every other line was read by eye: docstrings,
constants, themes, experiment entries, the clarify questions and answers, plan notes, comments, and the
scopes of the 45 features whose text differs from the ledger (MG-836..MG-869, MG-786, MG-789, MG-790,
MG-791, MG-795, MG-796, MG-824, MG-663, MG-826, MG-757 and the amended MG-661). build_proposal.py,
validate_round6.py, power_recheck.py, r6_experiments.py, r6_themes.py and the empty __init__.py were read
by eye in full. power_recheck.py holds effect inputs from earlier results; only its ideas are listed, no values.

Feature scopes compared by machine and found byte-identical to the ledger (181):
MG-644, MG-645, MG-646, MG-647, MG-648, MG-649, MG-650, MG-651, MG-652, MG-653, MG-654, MG-655, MG-656,
MG-657, MG-658, MG-659, MG-660, MG-662, MG-664, MG-665, MG-666, MG-667, MG-668, MG-669, MG-670, MG-671,
MG-672, MG-673, MG-674, MG-675, MG-676, MG-677, MG-678, MG-679, MG-680, MG-681, MG-682, MG-683, MG-684,
MG-685, MG-686, MG-687, MG-688, MG-689, MG-690, MG-691, MG-692, MG-693, MG-694, MG-695, MG-696, MG-697,
MG-698, MG-699, MG-700, MG-701, MG-702, MG-703, MG-704, MG-705, MG-706, MG-707, MG-708, MG-709, MG-710,
MG-711, MG-712, MG-713, MG-714, MG-715, MG-716, MG-717, MG-718, MG-719, MG-720, MG-721, MG-722, MG-723,
MG-724, MG-725, MG-726, MG-727, MG-728, MG-729, MG-730, MG-731, MG-732, MG-733, MG-734, MG-735, MG-736,
MG-737, MG-738, MG-739, MG-740, MG-741, MG-742, MG-743, MG-744, MG-745, MG-746, MG-747, MG-748, MG-749,
MG-750, MG-751, MG-752, MG-753, MG-754, MG-755, MG-756, MG-758, MG-759, MG-760, MG-761, MG-762, MG-763,
MG-764, MG-765, MG-766, MG-767, MG-768, MG-769, MG-770, MG-771, MG-772, MG-773, MG-774, MG-775, MG-776,
MG-777, MG-778, MG-779, MG-780, MG-781, MG-782, MG-783, MG-784, MG-785, MG-787, MG-788, MG-792, MG-793,
MG-794, MG-797, MG-798, MG-799, MG-800, MG-801, MG-802, MG-803, MG-804, MG-805, MG-806, MG-807, MG-808,
MG-809, MG-810, MG-811, MG-812, MG-813, MG-814, MG-815, MG-816, MG-817, MG-818, MG-819, MG-820, MG-821,
MG-822, MG-823, MG-825, MG-827, MG-828, MG-829, MG-830, MG-831, MG-832, MG-833, MG-834, MG-835

## Experiment extensions left outside Round 6

- R-IDEA-5283 (missing): a second toolchain or machine for the E01 determinism census, i.e. a cross-compiler
  hash comparison. E01 (MG-772, pending) uses one machine plus the /fp ablation. Linux and macOS now exist as
  development platforms, so a cross-toolchain arm would be cheap to add when someone next plans E01 work.
- R-IDEA-5284 (missing): a power-cut arm for the E08 kill-and-recover study. Round 6 marks it optional and says
  it needs a separate owner decision. Only the process-kill arm is planned (MG-773, pending).
- R-IDEA-5286 (missing): operator-authored plans compared with direct note lists (former R6-227 and E61, D3 M12).
  It needs new model output from a desktop operator session, so it was kept out of every batch and count.
  It only becomes possible once paid or operator runs are approved for it.

## Plan generator tooling

- R-IDEA-5306 (partly done): retiring the Round 6 plan generator. The Round 8 Python inventory
  (F35-python-inventory.tsv:51-68) marks every file here "retire", and the Python census marks them
  historical. The files are still in the tree, though, and no MG or RP id owns the deletion (MG-1017 says this
  retirement is research work). It belongs with the research docs/lab clean-up (RP-189 or a new RP).

## Defaults and thresholds left for after the experiments (added by the full read)

New modes stay opt-in until their experiment reports (golden principle 7). No ledger, backlog or Round 8 item
yet owns the follow-up decision for any of these:

- R-IDEA-5307 (missing): make the boundary-aware melody and transition engines (MG-760, MG-766) the default
  once E17 reports.
- R-IDEA-5308 (missing): calibrate the originality-screen threshold (MG-669, 0.35 marked uncalibrated) and
  record the near-duplicate guard threshold that E32 freezes (MG-746) as a versioned change.
- R-IDEA-5309 (missing): choose the default ranker once E11 reports.
- R-IDEA-5310 (missing): after E29, replace the fixed 3-round critique bound (kMaxWorkflowCritiqueRounds) with
  the measured round curve, and switch the autonomous default to best-of-N if best-of-N wins.
- R-IDEA-5311 (missing): make the critique commentary guard (MG-747) the default if stored LLM critiques turn
  out mostly unsupported.

## Product follow-ups named in feature notes

- R-IDEA-5312 (partly done): fix the export drops other than the same-pitch overlap. MG-648 reports them,
  MG-665 fixes the overlap and MG-830 reports on every MIDI path; the other drops are still only reported.
- R-IDEA-5313 (missing): let the studio GUI offer the plan-vs-brief accept choice. The acceptPlanValue field
  exists only in src/orchestration/llm_song_plan.cpp (MG-674).
- R-IDEA-5324 (partly done): BCa and Newcombe intervals are in the stats package (MG-710) but not on the
  validated method list, so no entry may use them; MG-1129 (pending) fixes the Newcombe paired interval.
- R-IDEA-5325 (missing): offer the critique-check MCP tool inside the in-app role tool subsets (MG-747 ships it
  for Claude Code only); the generator calls this a separate decision under the 20-tool cap.

## Evidence pack and paper side

- R-IDEA-5318 (partly done): the paper-text versus code drift list (G13) went to the research lead;
  docs/lab/round6/paper-code-mismatches.md tracks it, and it is not closed.
- R-IDEA-5320 (missing): a detached owner-key signature of the evidence bundle (Round 6 uses hashes only).
- R-IDEA-5322 (missing): the manuscript has no r6:table or r6:num markers yet, so the drift check (MG-824,
  pending) has nothing to compare. The research lead adds them.

## overlap-001/missing.md
# Overlap slice 001: missing and partly done ideas

Independent second read of 28 paths at pin f91f77541 (receipts in receipts.tsv, sealed before any earlier inventory row
was looked at). Ids R-IDEA-12000..12046. The dup-of notes in ideas.tsv were added afterwards from a grep of
parts/*/ideas.tsv.

## Writing music in MGL (generate, edit)

- **R-IDEA-12005 Re-meter transform (missing).** No MGL transform moves a 4/4 motif into 3/4, so the EP pilot dropped
  a planned 3/4 closer. Same finding as R-IDEA-6640.
- **R-IDEA-12004 Diatonic transforms (partly done).** TRANSPOSE and INVERT are chromatic. Only FOLLOW HARMONY moves
  notes by scale steps, so a planner has to pick intervals and axes by hand to keep a motif in key.
- **R-IDEA-12002 Engine span check at plan time (partly done).** Engine minimum spans are measured (MG-636) and a
  section that fails falls back to another engine with a note. Nothing warns when the plan is written, so a narrow pad
  band quietly rules out the piano engines.
- **R-IDEA-12039 No genre field in MGL (missing).** A plan cannot state a genre, so the genre a plan was meant to have
  cannot be checked.

## Export and similarity (export)

- **R-IDEA-12017 MusicXML drops (partly done).** MG-648 now reports dropped tempo changes, key changes, duplicate
  pitches and unequal chord durations. The export still loses them.
- **R-IDEA-12034 Wider similarity screen (partly done).** The near-literal screen now ships in the CLI and MCP
  (MG-669). It is not verified that the reference screen uses the wider re-rhythmed and inner-voice representations
  of MG-743.

## Study arms with no id (research)

- **R-IDEA-12008 Direct note-writing arm (missing).** Plan-then-compile has never been compared with an LLM writing
  notes directly. This is the main untested part of claim C01.
- **R-IDEA-12012 Single agent vs separate role agents at a matched budget (missing).** This is C04's own named test.
- **R-IDEA-12023 Same open weights, local vs hosted (missing).** Without this arm, locality cannot be separated from
  configuration (C11).
- **R-IDEA-12037 Local Qwen repeatability (missing).** E01 covers the engines only, not the local model.
- **R-IDEA-12025 Cap-hit rate (partly done).** The counters exist (MG-678). Measuring the rate is left to E13.

## Build and records (other)

- **R-IDEA-12045 Byte-reproducible build (partly done).** /Brepro is set, but path trimming is off by default and a
  rebuild changed most binary hashes.
- **R-IDEA-12046 Paper record upkeep (partly done).** Stale RP-104/105 baselines are still open (R-IDEA-7711). Not
  re-verified here.

## Status disagreements with the earlier rows (for the merge)

- R-IDEA-12009 is implemented because `studio adherence` reports plan_vs_brief. R-IDEA-7686 says partly done, since
  compile still accepts a plan that does not match the brief.
- R-IDEA-12033 is implemented (MG-695, MG-743 and MG-746 all passed). R-IDEA-7713 says partly done.
- R-IDEA-12021 is ledgered (MG-779 E15) and R-IDEA-7699 says partly done. Both agree that no payload is captured.
- R-IDEA-12017 is partly done and R-IDEA-7697 says implemented. The drops are reported now, but not preserved.

## Deferred, outcome-bearing content (noted, values not used)

- C05.md:5-6: an own-run observation about the diagnosis tool, and P1a tool-call counts per provider. This is paid
  exploratory material that counts tool calls only. It records no applied edit and no audible change.
- C12.md:20: §4 exploratory cost and the local model's share of reasoning output (paid exploratory).
- C18.md:6: pointers to the RC1 E31/E32 rulings (§42, §53). The rulings file was not opened.
- The offline X1-X8 counts quoted in the argument nodes come from earlier paper experiments. They were read in context
  and are not copied into any idea row.
- paid-supplement-row-draft.md: the budget lines (lines 43-44) are a spend plan and get no row.

## rr-s01/missing.md
# RR slice 01: missing and partly done ideas, by theme

Pin f91f77541. 64 of 64 files read in full (data files record by record; see receipts.tsv). No file in this slice held
result values, so none was deferred. 50 ideas: 20 missing, 13 partly done, 12 implemented, 5 ledgered. Spend proposals
were read but given no idea row.

## MGL motifs and album writing

- R-IDEA-30100 (missing): diatonic motif transforms. MGL transforms are chromatic only, so album motifs stay in key
  only through hand-picked intervals.
- R-IDEA-30101 (missing): re-meter transform. The lab EP dropped a 3/4 closer because a 4/4 motif cannot be re-fitted.
- R-IDEA-30102 (partly done): songs reference album motifs from the bible. MG-629 stores them, but each song file
  still pastes the THEME text; MG-1071 (pending) is the nearest id.
- R-IDEA-30110 (partly done): plan lint. The theme-loop warning exists; bar-line crossing and short-section notes do not.
- R-IDEA-30138 (partly done): album create without a separate import step. The experiment works around it; the
  product neither creates the project nor names the import step.

## Analysis and guards

- R-IDEA-30107 (missing): motif recurrence per section, not only over the whole song.
- R-IDEA-30108 (partly done): bar-copy share and longest copied-bar run beside the existing longest-repeat metric.
- R-IDEA-30126 (missing): role-level style bands, or a warning when an arrangement-level band is applied to one track.

## Specialists, critique and revision

- R-IDEA-30103 (partly done): located finding for two harmony parts in one register band (only a whole-song
  collision share exists).
- R-IDEA-30104 (partly done): plan-time warning and fitting alternatives when a register or missing harmony makes an
  engine refuse.
- R-IDEA-30111 (partly done): cause-targeted note edits instead of seeded re-rolls of the located range.
- R-IDEA-30112 (partly done): critic and reviser measured against intent constraints, not the song's own median.
- R-IDEA-30113 (missing): transactions that set strategy parameters (multi-bar transition windows).
- R-IDEA-30114 (missing): detectors for thinning, sweep and ramp transitions.
- R-IDEA-30115 (partly done): pedal, controller and tempo shaping proposals. PATCH can write CC; no specialist proposes it.
- R-IDEA-30116 (partly done): fold score edits into the plan so plan revisions are not dropped with "regenerate first".
- R-IDEA-30117 (missing): form return for polyphonic reference parts.
- R-IDEA-30118 (missing): counterpoint review for three or more voices.
- R-IDEA-30119 (missing): section-scoped engine changes. Several specialists change the whole track's engine for a
  one-section proposal.
- R-IDEA-30120 (missing): rewrite the plan's INSTRUMENT name after a recolouring.

## Strategy catalog and genre profiles

- R-IDEA-30121 (missing): the techno drum strategy sounds closed and open hi-hat together; the test accepts it being dropped.
- R-IDEA-30122 (missing): GM percussion table never verified against the official source.
- R-IDEA-30123 (missing): brass, guitar and winds each declare one strategy; profiles borrow others.
- R-IDEA-30125 (missing): review the closest strategy pairs (voice-leading and pad) to merge or differentiate them.

## Listening and owner checks

- R-IDEA-30130 (partly done): listening-sheet import exists as a core API only; there is no CLI or studio route.
- R-IDEA-30145 (missing): Windows installer beside the ZIP.
- R-IDEA-30146 (missing): MIDI timing under full studio load and power-loss with physical drive caches are unproven.
- R-IDEA-30147 (missing): stale link to docs/guides/daw-compatibility.md in the owner validation guide.

## Research method

- R-IDEA-30140 (partly done): cross-host and cross-OS reproduction comparing canonical events; CI exists, no
  comparison record.
- R-IDEA-30141 (partly done): ten mechanism-first follow-up studies are designed but not run.

## Wording and build tooling

- R-IDEA-30133 (missing): ADR rewordings handed to engineering have no ledger id.
- R-IDEA-30134 (missing): round-wording check should catch allow-list rows that the rename map moves and reasons not
  in the README.
- R-IDEA-30135 (missing): shared compiler cache across slots once tests take paths at run time.

## rr-s02/missing.md
# RR slice 02: missing and partly-done ideas

Pin f91f77541. 26 of 26 files read in full with receipts (receipts.tsv). Statuses checked against .autonomy/ledger.json, docs/lab/paper/ledger.json, the manuscript and code at the pin. Almost every idea here duplicates an earlier row (w2-paper-prose); each row names the earlier id. Details are in ideas.tsv.

## Edit, recover and test

- R-IDEA-30207 (ledgered, gap noted): E06 and E60 cover several principals, stale-but-non-conflicting edits and randomised order, but clearing a lock and editing in one request, and a lock change by a non-person actor, are not named in their scope.
- R-IDEA-30212 (partly done): the determinism census (MG-772) covers build configurations and a floating-point ablation; another working folder, environment variables and thread count are not named.
- R-IDEA-30208 (partly done): the deviation report flags commands that bypass the logged wrapper, but the old X6 and X7 values still rest on 360 unlogged runs.

## Performance

- R-IDEA-30211 (partly done): wall time is reported; peak memory, project size and build time are not.

## Paper and literature tooling

- R-IDEA-30214 (partly done): the paper was retitled as an internal report and SeraEdit was read; the per-citation fixes and the MusicAgent full read were not verified here.
- R-IDEA-30218 (partly done): two fixer follow-ups (C15-R2 "transcribed by ear", C07-R3 uncached SeraEdit report locator) still appear in the claim files; whether in live fields or log entries was not checked.
- R-IDEA-30219 (missing): the citation matcher still reports co-author hits in other works' reference entries as matches to be cleared by hand.
- R-IDEA-30220 (missing): no check compares reference-list entries with the register records.
- R-IDEA-30221 (missing): the register lists one work under different first authors or two DOIs, has malformed author fields and lists a repository experiment as literature.
- R-IDEA-30222 (missing): 20 recorded hashes are missing from the cache, 52 works are not cached, and licences are unknown for about half the works.

## rr-s03/missing.md
# rr-s03 missing and partly done ideas

Slice 03 (RP-176 re-read summary, RP-179 and RP-180 referee waves) read at pin f91f77541, 37 of 37 files in full.
Rows below are product gaps a musician would meet; full evidence is in ideas.tsv.

## Missing

- R-IDEA-30302 (generate): Brief-to-plan fidelity check reporting adherence by the number of simultaneous constraints (constraint load), with exposed sub-translations (dup-of R-IDEA-7749). Remaining: Constraint-load reporting
- R-IDEA-30315 (edit): Per-category canonical diff counts, promoted to RP-177 OPP-18: re-import an externally edited MIDI file as a candidate against its origin revision. Remaining: DAW round trip as a candidate
- R-IDEA-30330 (other: evaluate): Cross-part metrics with a shuffled-pairing baseline (dup-of R-IDEA-7775). Remaining: Shuffled-pairing baseline
- R-IDEA-30336 (export): Datasheet-style origin record for reference and licence labels, merged into the OPP-08 authorship ledger (dup-of R-IDEA-7782). Remaining: Origin record and authorship ledger
- R-IDEA-30338 (generate): Grammar- or JSON-schema-constrained decoding for the local model path, compared with validate-after-generate (dup-of R-IDEA-7803, R-IDEA-7835, R-IDEA-30408). Remaining: Constrained decoding arm
- R-IDEA-30347 (generate): Screen model-written THEME and MOTIF sequences offline against public-domain melody corpora as a memorisation lower bound (dup-of R-IDEA-7854, R-IDEA-7785, R-IDEA-30426). Remaining: Motif memorisation screen
- R-IDEA-30349 (export): Write AI-involvement and provenance marks into exported MIDI and MusicXML and test that they survive a DAW (dup-of R-IDEA-7853, R-IDEA-7787, R-IDEA-30422). Remaining: Export marks and survival test
- R-IDEA-30360 (recover): Tamper-evident revision history (parent hash chain or signature) and W3C PROV export (dup-of R-IDEA-7850). Remaining: Hash chain and PROV export
- R-IDEA-30367 (hear): Check rendered masking and pitched-drum collisions between parts. Remaining: Collision check
- R-IDEA-30370 (generate): Plan-sensitivity analysis: distance between plans at one seed versus between seeds of one plan (dup-of R-IDEA-7784, R-IDEA-30431). Remaining: Plan-sensitivity study
- R-IDEA-30371 (generate): Set the recurrence upper bound per style from a human corpus (dup-of R-IDEA-7813, R-IDEA-30432). Remaining: Per-style bound
- R-IDEA-30373 (edit): Note- or track-level attribution of which notes the person and which a model wrote (dup-of R-IDEA-7789, R-IDEA-30424). Remaining: Note-level attribution
- R-IDEA-30377 (other: evaluate): Chance base rate for motif recurrence in unplanned output (dup-of R-IDEA-7863). Remaining: Base rate

## Partly done

- R-IDEA-30303 (generate): Measure-then-claim role results: a role abstains with a trace instead of returning an unchecked result, and critic feedback is gated on a deterministic verifier (dup-of R-IDEA-7748). Remaining: Role-result claim contract with abstain
- R-IDEA-30304 (recover): Typed, localised, preservation-aware counterexamples in plan repair turns, minimal conflict sets, and each constraint labelled hard or soft (dup-of R-IDEA-7750). Remaining: Minimal conflict sets and hard/soft labels
- R-IDEA-30305 (generate): Phrase-end marking diagnostic and an optional style-relative section-boundary cadence check (dup-of R-IDEA-7752). Remaining: Engine-side phrase-end option
- R-IDEA-30306 (generate): Named motif-development operations per occurrence in plans, and theme recurrence measured on tagged themes (dup-of R-IDEA-7753). Remaining: Per-occurrence operations
- R-IDEA-30307 (other: compare candidates): Report seed spread and sample budget with interval estimates for every engine or metric comparison, including set-versus-set comparison (dup-of R-IDEA-7754). Remaining: Set-versus-set compare
- R-IDEA-30320 (generate): Route requests carrying the person's free text to the local model first (dup-of R-IDEA-7765). Remaining: Brief minimisation (OPP-09)
- R-IDEA-30321 (generate): Fix each role's tool set before untrusted tool results are read (dup-of R-IDEA-7766). Remaining: Per-task tool narrowing
- R-IDEA-30323 (other: provider audit): Record the provider-native effort parameter and the served model per call (dup-of R-IDEA-7768). Remaining: Effort column
- R-IDEA-30331 (generate): Bounded recurrence target with a late-song predictability guard (dup-of R-IDEA-7777). Remaining: Predictability guard
- R-IDEA-30332 (generate): Bar-level re-ranking of candidates toward a declared tension curve (dup-of R-IDEA-7778). Remaining: Bar-level re-ranking
- R-IDEA-30340 (edit): The reviser must not gate on gameable or unsound metrics, and a similarity screen is never a revision target (dup-of R-IDEA-7843, R-IDEA-7821, R-IDEA-30429). Remaining: Gameable-metric exclusion and a guard test
- R-IDEA-30342 (other: provider spend control): Validate the preflight token estimate against reported usage and report how often and by how much reservations are overrun (dup-of R-IDEA-7839, R-IDEA-7841). Remaining: Overrun rate report
- R-IDEA-30346 (generate): State which parameter levels give distinct output (energy dead zone, truncated density) and warn on no-effect values (dup-of R-IDEA-7802, R-IDEA-30403). Remaining: Distinct-level table
- R-IDEA-30348 (generate): State the cultural and tuning scope and warn when a genre or style is outside it, with an announced fallback for unknown genres (dup-of R-IDEA-7855, R-IDEA-7856). Remaining: Scope tags and out-of-scope warning
- R-IDEA-30350 (other: consent): Consent states provider retention and training terms, and says consent covers sending, not rights to the material (dup-of R-IDEA-7857, R-IDEA-30427). Remaining: Rights sentence in consent
- R-IDEA-30351 (other: cost view): Report input and output tokens per accepted plan and per repair turn (dup-of R-IDEA-7859). Remaining: Per-plan token report
- R-IDEA-30352 (generate): Show the hand-set genre weight profiles to the person whose candidates they rank (dup-of R-IDEA-7860). Remaining: Profile display
- R-IDEA-30355 (edit): Make locks agent-proof: the CLI can still clear a lock with an override flag, so a script can unlock and then edit (dup-of R-IDEA-7844). Remaining: Authenticated unlock
- R-IDEA-30361 (export): Read exported MIDI and MusicXML back with named outside tools and DAWs and list the differences (dup-of R-IDEA-7851, R-IDEA-13117). Remaining: Outside-reader test
- R-IDEA-30363 (generate): Plan articulation, controllers and per-note expression (MPE, MIDI 2.0) as settable, measured parameters (dup-of R-IDEA-7810, R-IDEA-30433). Remaining: Per-note expression
- R-IDEA-30364 (generate): Arrangement automation (risers, filter sweeps) and per-section track activity checked against a reference (dup-of R-IDEA-7816, R-IDEA-30434). Remaining: Automation lanes and activity check
- R-IDEA-30365 (export): Bridge to a DAW through a plug-in or project-format export (dup-of R-IDEA-7824, R-IDEA-30436). Remaining: DAW bridge
- R-IDEA-30368 (other: evaluate): Report an untypicality or novelty diagnostic beside the typicality guards (dup-of R-IDEA-7812, R-IDEA-30430). Remaining: Untypicality diagnostic
- R-IDEA-30372 (export): Mark a song compiled from a model-written MGL plan as model-written (dup-of R-IDEA-7788, R-IDEA-30423). Remaining: Compile-revision model label
- R-IDEA-30374 (other: evaluate): Rename originality screening to reference-overlap screening and add commonness weighting, adjudicated cases and an operating point (dup-of R-IDEA-7820, R-IDEA-7786, R-IDEA-30425). Remaining: Rename and weighting
- R-IDEA-30375 (export): Per-class licence statement and an artifact deposit with a manifest (dup-of R-IDEA-7819, R-IDEA-7793, R-IDEA-30428). Remaining: Output licence statement
- R-IDEA-30378 (other: evaluate): Long-range structure measure (SI16+, SSM) on realised plans against a human reference (dup-of R-IDEA-7862). Remaining: Reference comparison
- R-IDEA-30381 (other: provider audit): Record sampling parameters, a weights checksum and the runtime version per call (dup-of R-IDEA-7796, R-IDEA-30419). Remaining: Sampling and checksum columns
- R-IDEA-30382 (other: evaluate): Theme recurrence is unknown (not measured) for MGL songs without tagged motifs and is left out of the composite. Remaining: Theme tagging in MGL compile

Status counts: implemented 30, ledgered 7, missing 13, partly done 29, rejected or superseded 7.

## rr-s04/missing.md
# RR slice 04: missing and partly-done ideas

Pin f91f77541. Re-read of the second referee wave (objections, pl, rse), the argument map, the 20 argument nodes and the
paper artifact manifest. Statuses were checked against .autonomy/ledger.json, docs/lab/paper/ledger.json,
docs/lab/engineering/backlog.md and the code at the pin. Every row here repeats an earlier row: each one names it in a
dup-of note. One idea is new: R-IDEA-30414. Details are in ideas.tsv.

## Generate

- R-IDEA-30400 (partly done): a validated plan can still hit an engine precondition (bass span). Since MG-636 the
  compiler falls back to another engine with a warning, so the person hears a different engine than the one planned.
  The validator does not check the precondition.
- R-IDEA-30401 (partly done): integer parameters are still reals. Truncation now raises a warning, not a type error.
- R-IDEA-30403 (partly done): plan authors are not told which parameter levels give distinct output. MG-653 fixed the
  drum energy dead zone, but there is no general warning for values that give equal output.
- R-IDEA-30405 (partly done): the repair turn now sends the message, the hint and a lint report, but not the rejected
  plan.
- R-IDEA-30410 (partly done): the model reference promises the same MIDI for the same plan and seed, but that holds
  only on one build or platform.
- R-IDEA-30413 (partly done): structured-output and tool support that a provider does not report is assumed, not
  checked.
- R-IDEA-30415 (partly done): contour_wave and the humanise phrase arc still call std::sin, so seeded output depends on
  the runtime library.
- R-IDEA-30433 (partly done): articulation, controllers and per-note expression are patch events, not plan
  parameters. There is no MPE or MIDI 2.0.
- R-IDEA-30440 (partly done): the plan's key, tempo and metre are not checked against the brief everywhere.
- Research gaps (missing): a schema-constrained decoding arm (R-IDEA-30408), plan-sensitivity analysis
  (R-IDEA-30431), a direct-notes arm (R-IDEA-30441), a budget-matched single agent (R-IDEA-30443), the same weights run
  locally and hosted (R-IDEA-30449), and local Qwen repeatability (R-IDEA-30453).

## Edit

- R-IDEA-30414 (missing, new): decompile turns engines, themes and harmony references into literal PATCH notes. A
  decompiled LLM plan therefore cannot be edited at plan level, even when the project still holds the source plan.
- R-IDEA-30409 (missing): there is no test that editing one cell leaves the other cells' notes unchanged. That renaming
  a track or section changes its notes is not documented.
- R-IDEA-30411 (partly done): there is no dependency-based conflict check, for example a part written against
  harmony that has since changed.
- R-IDEA-30429 (partly done): no test guards that a similarity screen is never used as a revision target.

## Hear

- R-IDEA-30425 (partly done): the reference-overlap screen is not fully shipped, matches only top-line 6-grams and
  has no measured error rate.
- R-IDEA-30430 (partly done): no untypicality diagnostic sits beside the typicality guards.
- R-IDEA-30432, R-IDEA-30434 (missing): there is no per-style recurrence bound and no track-activity reference taken
  from human corpora.
- R-IDEA-30435 (partly done): onset alignment has no shuffled-pairing reference.
- R-IDEA-30426 (missing): model-written motifs have not been screened offline against public-domain tunes.

## Recover and provenance

- R-IDEA-30406 (partly done): the default trail has no failure class per attempt and no diagnostic codes for each
  turn.
- R-IDEA-30419 (partly done): local runs record no weights checksum, no runtime version and no sampling settings.
- R-IDEA-30420 (missing): no second-machine archive transfer test.
- R-IDEA-30423 (partly done), R-IDEA-30424 (missing): a song compiled from a model-written plan carries no model
  label, and there is no note-level attribution.

## Export

- R-IDEA-30422 (missing): exported MIDI and MusicXML carry no AI-involvement mark.
- R-IDEA-30428 (partly done): there is no licence statement for model-written outputs.
- R-IDEA-30436 (partly done): there is no DAW plug-in or project-format bridge.

## Reproducibility, privacy and paper record

- R-IDEA-30416 (partly done): the X8 measures do not run as a CI hash check.
- R-IDEA-30417 (missing): the artifact manifest has no generator, no X8 entry, a pending X4 command and no toolchain
  versions, and no archival deposit exists.
- R-IDEA-30421 (partly done): the manifest's "network: none" is a declaration, not backed by an egress capture.
- R-IDEA-30427 (missing): consent does not say that agreeing to send is not a statement about rights to the material.
- R-IDEA-30448 (partly done): no check yet that allowlisted hosts expose no relay or redirect endpoints.
- R-IDEA-30455 (partly done): the RP-104 and RP-105 ledger baselines are stale.

## rr-s05/missing.md
# rr-s05 missing and partly-done ideas (docs/lab/paper/assertionoutline.md, pin f91f77541)

Re-read of the whole file (1091 lines). 85 of 86 rows repeat earlier rows (dup-of noted in each row's evidence); only R-IDEA-30585 is new.

## Plan writing and checking (generate)
- R-IDEA-30500 (partly done): brief constraints are re-checked after realisation, but an LLM plan's targets are not scored against the brief before notes exist.
- R-IDEA-30502 (missing): grammar-constrained MGL decoding for local Qwen is not compared with post-hoc validation.
- R-IDEA-30504 (partly done): no independent oracle checks at note level that the compiler sets the fields it encodes.
- R-IDEA-30505 (missing): validation does not check engine preconditions or patch overlaps, so a validated plan can still fail at compile.
- R-IDEA-30507 (missing): a tempo written in another beat unit is not converted and shown.
- R-IDEA-30509 (partly done): engine output is not measured for position response (tonic and long notes at phrase ends).
- R-IDEA-30513 (partly done): plan and seed effects on output are not separated.
- R-IDEA-30520 (missing): the musician is not told which engine rules are hard and which are optimised, nor given soft-rule violation counts.

## Scope and repertoire
- R-IDEA-30518, R-IDEA-30566 (partly done): the Western, 12-TET and functional-tonality scope is not stated or warned about for unrepresented traditions.
- R-IDEA-30519 (missing): no tuning table or microtonal engine.
- R-IDEA-30574 (partly done): tempo ranges are now soft, but they are not validated against tempo corpora.

## Editing, locks and branches (edit, recover)
- R-IDEA-30527 (partly done): the stale check compares the whole branch head; no check over declared dependencies catches semantic cross-track clashes.
- R-IDEA-30530 (partly done): AI roles still commit whole-score replacements; typed scoped edits are not available to roles.
- R-IDEA-30534 (partly done): the reviser gates on critic metrics, not on the brief's constraints.
- R-IDEA-30537 (partly done): locks bind agents only; the person on the command line is not authenticated.
- R-IDEA-30539 (missing): draft-branch three-way merge under interleaved editing is untested.
- R-IDEA-30541 (partly done): no power-cut or failed-fsync test of the save path.
- R-IDEA-30542 (missing): per-cell random substreams are not tested for independence; renames and earlier bar inserts change notes.
- R-IDEA-30545 (partly done): archive transfer to a second machine or app version is untested.

## Metrics and ranking
- R-IDEA-30510 (partly done): motif recurrence has no loop-inflation guard.
- R-IDEA-30533 (partly done): no novelty term balances the typicality pull of bands and gates.
- R-IDEA-30536 (partly done): metric guards are not validated per piece against musical judgement.
- R-IDEA-30568 (partly done): no experiment measures how often objective values are unknown or whether ranking changes.
- R-IDEA-30571 (missing): cross-part metrics are not reported against shuffled-pairing and real-music references.
- R-IDEA-30576 (missing): no long-range recurrence measure on MidiGenesis output.

## Expression and arrangement
- R-IDEA-30572 (partly done): pressure is not expressible in MGL; articulation, controllers and MPE are not measured.
- R-IDEA-30575 (partly done): risers, filter sweeps and controller curves are outside the note plan.
- R-IDEA-30577 (partly done): there is no cross-track link command, so the shared-bible album contrast (E31) has no measure.

## Roles and agents
- R-IDEA-30524 (missing): there is no budget-matched single-agent baseline for role teams and no coordination measure between generated parts.
- R-IDEA-30525 (missing): nothing lists which roles can withhold proposals.
- R-IDEA-30532 (partly done): failed attempts keep only an error string unless transcripts are on.
- R-IDEA-30559 (missing): fixed role shares are not compared with adaptive allocation.

## Privacy and provider records
- R-IDEA-30548 (missing): consent does not record whether the person has the right to send imported or third-party material.
- R-IDEA-30549 (missing): the personal content of plan payloads and transcripts is not measured.
- R-IDEA-30551 (partly done): sampling values, a weights checksum and the runtime version are not recorded per call.
- R-IDEA-30554 (missing): no crossed model-by-harness design, and no run of the same weights local and hosted.

## Provenance, originality and export
- R-IDEA-30514 (missing): melodies written by the LLM are not screened against public-domain tune corpora.
- R-IDEA-30578 (missing): exports carry no AI-involvement mark.
- R-IDEA-30579 (partly done): no tamper-evidence or per-note authorship; a song compiled from a model-written plan is not marked model-written.
- R-IDEA-30580 (partly done): the originality screen's error rate is not measured against adjudicated cases.
- R-IDEA-30581 (partly done): no per-class licence statement before release.

## Reproducibility and paper tooling
- R-IDEA-30582 (partly done): the X1 census and portable math exist; there is no X8 census in CI.
- R-IDEA-30583 (partly done): the study artifact still lacks a deposit id, a committed manifest script and a local Qwen repeatability test.
- R-IDEA-30585 (missing, new): integrate.py prints structured no-direct-search records as raw Python dicts (assertionoutline.md:133, 145, 155, 167). It should render them as sentences.

## rr-s06/missing.md
# rr-s06 missing and partly-done ideas (docs/lab/paper/baseline.md, docs/lab/paper/candidate-studies.md, pin f91f77541)

baseline.md is a one-line pointer and has no ideas. Funding, cap and trigger proposals in candidate-studies.md got no rows.

## Edit checks
- R-IDEA-30603 (partly done): the key scope check in the oracle uses the same Krumhansl-Kessler procedure as the product (an accepted exception), so agreement shows the code matches but not that the key is right. There is no third independent method, and no independent chord labeller for chord-at-bar.
- R-IDEA-30607 (partly done): control P1 (scoped regeneration with locks, no model) is not run until MG-1059 registers its operation in the kit.
- R-IDEA-30614 (missing): no continuity measure (pitch-class overlap, seam jump, copy guard) for an edited span. It is held until the A5 pilot. The MG-756 seam metrics only cover section boundaries.
- R-IDEA-30615 (missing): no groove-similarity companion for drum-only edits.
- R-IDEA-30617 (partly done): the edit study must report wrong refusals and preservation over all briefs. There is no no-repair replay of first responses, even though the kit's replay mode exists.

## AI edit routes
- R-IDEA-30613 (missing): there is no arm-D path where the AI plans a scoped edit with the same declared context the native contextual arm gets. It is held with no id until A5.

## Metrics and export
- R-IDEA-30625 (partly done): metrics that need chords, motifs, roles or planned energy can change or lose their input in exported MIDI. No metric declares what survives export, so the same metric can give a different value in the app and on the .mid.
- R-IDEA-30628 (missing): metric confidence is a sample-size ramp, not a reliability estimate.

## Studies
- R-IDEA-30622 (partly done): only the deterministic planted-fault critic is ledgered. The live-model tool-grounding arms have not been run.
- R-IDEA-30633 (missing): no flat vs hierarchical plan comparison.
- R-IDEA-30634 (missing): no comparison of AI hooks against engine leads and a hybrid.
- R-IDEA-30639 (partly done): local and remote comparisons still confound the model with where it runs. Serving the same weights both locally and hosted has not been run.

## rr-s07/missing.md
# rr-s07 missing and partly-done ideas (docs/lab/paper/counterarguments.md at f91f77541)

One file, read in full (688 lines). 70 rows: 10 implemented, 13 ledgered, 11 missing, 34 partly done, 2 rejected or superseded. 66 rows are dup-of earlier rows, mostly from w2-paper-prose. Two rows are new: R-IDEA-30753 and R-IDEA-30763.

## Generating from a brief
- R-IDEA-30700 (partly done): plans can be reviewed and brief constraints are re-checked, but nobody measures how faithfully real briefs become plan targets.
- R-IDEA-30701 (partly done): only tempo and unknown genre names are announced. Other open fields in a brief still fall back to defaults silently.
- R-IDEA-30702 (missing): a candidate that passes every rule but is musically degenerate (for example one repeated pitch) is not flagged.
- R-IDEA-30705 (partly done): sections with the same label share material only when the plan names a theme.
- R-IDEA-30707 (partly done): the boundary-aware transitions are opt-in, and there is no evidence that region regeneration uses the neighbouring sections.
- R-IDEA-30708 (partly done): there is no scope note for 12-TET, the Western profiles and the Global North skew of the measures.
- R-IDEA-30733 (missing): at a token cap the reply is cut off. Nothing forces an answer, and no stopping rule is stated.
- R-IDEA-30734 (partly done): role budgets are fixed shares. A multi-call step is not checked against the budget before it starts.
- R-IDEA-30736 (partly done): a reply that ends normally but leaves out planned parts is not reported as incomplete.
- R-IDEA-30739 (partly done): there is no limit on pool size and no pessimistic selection in evolve search.
- R-IDEA-30744 (missing): there is no upper limit on recurrence, and loops are not told apart from planned returns.
- R-IDEA-30751 (partly done): energy cannot be planned as per-section automation curves (risers, filter sweeps).
- R-IDEA-30753 (partly done, new): diversity search calls analyzeBatchDiversity with an empty reference list (src/evolution/diversity_search.cpp:219), so the project's references are never checked there.

## Editing and recovering
- R-IDEA-30711 (partly done): key and chord estimates come back without a confidence or the nearest alternative reading. Models follow wrong tool verdicts.
- R-IDEA-30713 (partly done): after an edit, only the brief constraints are re-checked, not other properties of the whole song.
- R-IDEA-30714 (partly done): regeneration accepts text instructions but has no named musical controls.
- R-IDEA-30717 (missing): merges compare items only. A part written against chords that have since changed merges without a warning.
- R-IDEA-30719 (partly done): there is no test for a failed fsync with retry, and no real power-cut test.
- R-IDEA-30721 (partly done): drafts cannot be played and compared side by side.
- R-IDEA-30735 (partly done): there is no keyed resend. Providers offer no way to check the state of an uncertain call.
- R-IDEA-30756 (partly done): provenance does not record, per note or per track, whether the person or a model wrote it.
- R-IDEA-30762 (partly done): this pass did not check how import handles key meta-events and zero-length notes.

## Hearing and exporting
- R-IDEA-30747 (partly done): velocity and palette measures do not name the renderer they assume.
- R-IDEA-30748 (partly done): pedalling and microtiming cannot be planned.
- R-IDEA-30755 (missing): exported MIDI does not say that AI was involved and carries no licence marking.
- R-IDEA-30761 (partly done): MusicXML export writes no dynamics.

## Privacy, providers and cost
- R-IDEA-30723 (partly done): network traffic has not been captured at the operating-system level.
- R-IDEA-30725 (partly done): each role's payload does not leave out the content classes it does not need, and the quality cost of minimising it is unmeasured.
- R-IDEA-30726 (partly done): the consent text does not say a provider might use the song for training.
- R-IDEA-30727 (partly done): there is no data-flow policy against side channels.
- R-IDEA-30729 (partly done): local runtime, quantisation and hardware are not recorded, and no task capability probe runs.
- R-IDEA-30730 (partly done): there is no multi-prompt comparison of local and remote LLMs and no crossed design.
- R-IDEA-30731 (missing): usage is not reported per task, and token counts are not labelled as provider-reported.

## Research design and study records
- R-IDEA-30709 (partly done): local repeatability and cross-machine hashes are still pending.
- R-IDEA-30715 (partly done): no rule stops a judge from the author's own model family running inside the loop.
- R-IDEA-30741 (partly done): no test checks whether diversity filtering drops the top candidate.
- R-IDEA-30745 (missing): cross-part metrics have no shuffled-pairing or real-music anchors.
- R-IDEA-30754 (missing): MOTIF and THEME literals written by the model are not screened for memorised melodies.
- R-IDEA-30757 (partly done): the study artefact has no persistent identifier and no RO-Crate packaging.
- R-IDEA-30766 (partly done): the CS-7 comparison of one agent against role agents exists only as a design.
- R-IDEA-30768 (missing): there is no omitted-target baseline for defaults such as 4/4.
- R-IDEA-30769 (partly done): no test shows that the compiler gets bar-duration bookkeeping right by construction.

## Paper record tooling
- R-IDEA-30763 (missing, new): integrate.py:427 cuts Missed-by-worker entries at 400 characters (23 of 41 end mid-sentence), and :425 prints empty Bearing fields (7 entries).
- R-IDEA-30764 (missing): the same contrary entries appear more than once (for example NotaGen, SWE-Bench+ and Characterizing the Failure Modes).
- R-IDEA-30765 (partly done): this pass did not check whether each claim's reviewer fix lists have been applied.

## rr-s08/missing.md
# rr-s08: missing and partly done ideas, by theme

Slice rr-s08 (re-read with receipts at pin f91f77541): 20 of 20 files read in full; 60 ideas
(23 implemented, 15 ledgered, 14 partly done, 8 missing). Most rows are dup-of earlier rows (w2 and later parts);
each row keeps both citations.

## Editing a song (edit)
- R-IDEA-30801 (missing): edits that name one note or track by id, instead of sending a whole replacement score.
  A musician or agent changing one note today has to send the whole song, and a bad reference comes back as a
  generic score-reader error.

## Generating a song (generate)
- R-IDEA-30827 (missing): structured generate has no metre or duration option (src/cli/main.cpp:59), so a brief's
  metre and length can only be given in prose.
- R-IDEA-30831 (missing): MGL has no genre or style statement, so a plan cannot say its genre and analyze has to
  guess the weight profile.
- R-IDEA-30835 (partly done): plan targets are checked against the brief and the key is judged from the notes in the
  studio adherence path, but the older prompt-adherence path still scores the declared key.
- R-IDEA-30838 (partly done): the undecided key verdict exists; the third key profile is still not recorded as
  verified.
- R-IDEA-30808 (partly done): the product and the benchmark allowed different numbers of plan repair turns; results
  should state the limit in force.

## Recovering work after a failure (recover)
- R-IDEA-30820 (missing): a cell ended by a provider credit refusal is written to the done list, so resume skips it
  and the song is lost unless someone copies skip lists by hand.
- R-IDEA-30819 (missing): bench has no single-cell selector, so one uncertain or refused cell cannot be rerun on
  its own.
- R-IDEA-30809 (partly done): run folders get a manifest, but the copy outside the working tree is still a manual
  step (the recorded corpus was lost once).
- R-IDEA-30816 (partly done): connect without --preflight still needs a key file and ignores the key ring
  (src/qt/keyfile.cpp:12).
- R-IDEA-30840 (partly done): attempt records still need a typed refusal code (the MCP path renames
  ws.service.locked), an enforced arm order and an index re-check command.
- R-IDEA-30842 (partly done): builds are not yet byte-reproducible across folders, and the evidence record does not
  hash every release-folder file.

## Metrics a musician reads (hear)
- R-IDEA-30846 (partly done): relation declarations still need a full review against each formula.

## Experiment and test tooling (other)
- R-IDEA-30806 (partly done): there is no check that catches an unlogged command run whose output is used.
- R-IDEA-30811 (missing): the tool-safety fuzz stack overflow from a development build was never rechecked on the
  release build.
- R-IDEA-30812 (missing): no governance check keeps product tests off registered songs and seeds.
- R-IDEA-30818 (missing): the analysis-step time bound is fixed and was hit under machine load.
- R-IDEA-30845 (partly done): runner speed and the MG-965 wording note are still open.
- R-IDEA-30841 (partly done): the owner has not yet decided whether oracle or product values are primary.

## Research, release and owner items
- R-IDEA-30851 (partly done): the xml.xsd licence line and the qt-docs note are not in yet.
- R-IDEA-30852 (partly done): owner decisions (empty private PDF, narrowed audit scope) and two disclosures are
  still open.
- R-IDEA-30859 (partly done): the blocked LLM comparisons have not all been run.

Not inventoried (funding exclusion): spend, cap, key and lane-driver items in deviations.md items 24, 25 (cap),
33-37, 43-45, 47, 48, 50, 51, 53, 55-64, and findings FB-067, FB-072, FB-074 and FB-078.

## rr-s09/missing.md
# rr-s09 missing and partly done ideas (pin f91f77541)

Slice: manuscript.md, novelty-matrix.md, preregistration.json, protocol.md, redteam-register.md, researchquestions.md.
Most rows repeat earlier inventory rows (dup-of notes in ideas.tsv); the status was re-checked against the ledgers and code at the pin.

## Generate (what the plan and engines produce)

- R-IDEA-30902 (partly done): engines still emit same-pitch overlapping notes on one track. Export counts them and decompile keeps them in overflow lanes, but nothing stops them at the source.
- R-IDEA-30905 (partly done): lead engines follow the chords only when asked (FOLLOW HARMONY). By default they stay chord-blind.
- R-IDEA-30918 (partly done): the product's repair turn sends codes and locations without the rejected plan or hints, and allows one turn where the benchmark allowed two. No id aligns the two or records which applied.
- R-IDEA-30919 (missing): no grammar-constrained decoding of MGL, which could prevent syntax and unknown-name failures, mainly for local Qwen.
- R-IDEA-30922 (missing): no tuning table or microtonal engine. Everything is twelve-tone equal temperament.
- R-IDEA-30923 (partly done): novelty metrics exist, but no rule balances the pull of guards and ranking toward typical output, and nothing measures that pull.
- R-IDEA-30940 (missing): MGL has no genre field, so a plan's genre cannot be checked or used by analyze.
- R-IDEA-30941 (partly done): the validator does not check engine preconditions, so a validated plan can still fail at compile.
- R-IDEA-30949 (missing): structured `generate` has no `--metre` or `--duration`, so a brief's metre and length can be given only in prose.
- R-IDEA-30933 (missing): nobody has tested whether the local Qwen path repeats under fixed settings.

## Edit and recover (workspace, locks, provenance)

- R-IDEA-30906 (partly done): locks bind roles, not authenticated callers. Any CLI or GUI caller acts as the person and can unlock.
- R-IDEA-30953 (partly done): declared scope refuses edits outside the target, but no edit-locality number is reported per edit.
- R-IDEA-30957 (partly done): provenance is per revision. Notes carry no author, and the history is not tamper-evident.

## Export (what leaves the program)

- R-IDEA-30909 (partly done): MusicXML losses (percussion, later tempos and keys, duplicate pitches, chord durations) are reported, not fixed.
- R-IDEA-30910 (partly done): MIDI export keeps the exact key (mg:key) but drops the chord map, motif tags, section energy and tension, so re-import uses defaults.
- R-IDEA-30911 (missing): exported MIDI and MusicXML carry no provenance, AI-involvement or licence mark.

## Hear and measure (metrics, adherence)

- R-IDEA-30936 (partly done): the key is now judged from the notes, but the sections and chords a brief requests are not scored on the notes.
- R-IDEA-30952 (partly done): tokens and spend are recorded, but there is no per-song, per-stage resource summary and no energy estimate.

## Study tooling and process

- R-IDEA-30929 (partly done): operator logs repeated a stale concurrency field, and nothing refuses a write into an existing run folder.
- R-IDEA-30931 (partly done): no general readiness check runs every arm end to end or proves that registered arms differ before sealing. E31's arms B and C were equal by construction.
- R-IDEA-30950 (partly done): of the blocked provider arms, only arm C against arm D ran. Direct notes was rejected for the 400 USD study. A matched Claude-Qwen comparison and tool-grounded diagnosis have no id.

## Literature

- R-IDEA-30948 (missing): the SeraEdit and M6(GPT)3 numbers have not been checked against their versions of record.
- R-IDEA-30956 (partly done): 13 contrary entries are still "unreviewed" and 55 are "awaiting re-review" in the red-team register.

## rr-s10/missing.md
# rr-s10: missing and partly-done ideas

Slice rr-s10 (re-read of docs/lab/paper/reviews.md, scope.md, search-design.md, seed-literature.md,
technical-report.md at pin f91f77541). Rows are in ideas.tsv; most are dup-of earlier rows, cited there.

## Generation (what the musician gets from a brief)

- R-IDEA-31001 (partly done): 14 of 20 role profiles can run; harmony, percussion, counterpoint, expression and genre
  specialists never run. Either run them or retire them so the role list matches what runs.
- R-IDEA-31015 (partly done): a 60-second brief gave 20 bars. A plan-duration warning exists; no auto-fit and no
  duration report on the finished song.
- R-IDEA-31016 (partly done): the repair turn now sends hints and a lint report, but not the rejected plan, and the
  product's own acceptance rate is unmeasured (E50 pending).
- R-IDEA-31017 (partly done): local plans cut off by reasoning; only an off switch exists, no budget rule or
  announcement.
- R-IDEA-31020 (partly done): truncation now warns, but the drum energy dead zone remains and effective levels are not
  told to the plan author.
- R-IDEA-31021 (partly done): chord awareness for lead engines is opt-in only.
- R-IDEA-31023 (missing): cross-section theme reuse (theme_reuse) and measurement at other unit_bars values.
- R-IDEA-31033 (partly done): album palette and signature unchecked, one arc template, no cross-song link command.
- R-IDEA-31034 (partly done): other generator files still use runtime-library maths, so bytes can differ by runtime.
- R-IDEA-31045 (partly done): no section-level controller automation; articulation not measured.
- R-IDEA-31009 (missing): model-written THEME/MOTIF literals are not screened for memorised melodies.
- R-IDEA-31036 (missing): local Qwen repeatability is untested.

## Editing and recovery

- R-IDEA-31003 (partly done): named MCP edit operations exist; reference-based commits on the workspace CLI and
  studio were not confirmed.
- R-IDEA-31010 (partly done): engine version is stored per revision, but there is no per-note authorship and no
  tamper evidence.
- R-IDEA-31026 (partly done): revision rounds run in compose, but the reviser still reseeds toward the song's own
  median instead of fixing a sound check.

## Export

- R-IDEA-31005 (partly done): overlaps are now reported and kept on decompile, but engines still emit same-pitch
  overlaps.
- R-IDEA-31008 (missing): no AI-involvement mark in MIDI or MusicXML exports.
- R-IDEA-31046 (partly done): no scripted DAW import check of exports; section markers and history do not reach a DAW.

## Provider and records

- R-IDEA-31029 (partly done): capabilities are declared, not probed.
- R-IDEA-31030 (partly done): sampling parameters, weights checksum and runtime version are not recorded per call.

## Evaluation and research

- R-IDEA-31047 (partly done): no long-range structure or novelty measure.
- R-IDEA-31049 (partly done): notes-only key estimate exists; its accuracy is unmeasured.
- R-IDEA-31053 (partly done): RQ01 partly run; RQ04 and matched RQ11 not run.
- R-IDEA-31054 (missing): constrained decoding and pre-LLM language comparisons not done.
- R-IDEA-31056 (partly done): artifact gaps (identifier, manifest generator, timeout field, unlogged analyze runs).
- R-IDEA-31060 (partly done): CLEAN-05 navigation and CLEAN-12 link checks remain.

## rr-s11/missing.md
# rr-s11: missing and partly done ideas

Slice rr-s11 (docs/lab/paper/tools and docs/lab/paper/v2, 17 files at pin f91f77541). One file (deviation-log.md) is
deferred as outcome-bearing; R-IDEA-31109 comes from its first 30 lines only.

## Generating and hearing music

- R-IDEA-31116 (missing): most engines ignore the seed, so "another take" gives the same notes. A musician needs
  seed-sensitive engines or a clear note that a part is fixed.
- R-IDEA-31117 (missing): no option realises a song without the boundary-aware transition material, so the same plan
  cannot be heard with and without transitions.
- R-IDEA-31119 (partly done): ranking candidate plans exists in `studio lab rank` and offline best-of-n in
  `studio auto`. The AI route has no way to ask for k plans and keep the ranked best as a candidate.

## Study design

- R-IDEA-31118 (partly done): roles against a single agent at matched spend is designed (paid supplement, CS-7), but
  the RC1 runs are exploratory, so no claim-grade answer exists yet.
- R-IDEA-31120 (missing): bench runs its arms in blocks, so provider drift is mixed with the arm. It needs a seeded
  interleaved order per brief.

## Reporting and research tooling

- R-IDEA-31113 (partly done): the seven row classes and the balance line are written rules applied by hand. No tool
  assigns classes from result files and attempt logs.
- R-IDEA-31115 (partly done): the "no pooling across segments" rule is written and applied by hand. No report tool
  refuses an average that crosses the five settings.
- R-IDEA-31108 (missing): the frozen Paper v2 grading rules are applied by filling a worksheet by hand. A small
  command could compute every grade from the pack and diff it against the worksheet.
- R-IDEA-31106 (missing): integrate.py prints "Duplicate study within a reason: 0" from a constant it never computes.

## rr-s12/missing.md
# rr-s12 missing and partly-done ideas (pin f91f77541; paper v2 RC1 drafts, reproduction and RP-031 files, validation report, lab parameter sweep)

All rows are dup-of earlier inventory rows; this slice re-read the files and re-checked status at the pin.

## Generating songs with Claude
- R-IDEA-31203 (partly done): the final tools-off turn at the loop limit (MG-1101) is in code, but the frozen RC1 build lacks it and no decision on the default limit exists until the T1b verdict.
- R-IDEA-31204 (partly done): role answer length, role tool turns and a session output total exist only on the reserve build; main has one per-role output budget.
- R-IDEA-31221 (partly done): the studio command line still refuses cloud providers, so scripted Claude songs go through the test tool only.
- R-IDEA-31229 (partly done): chord-aware lead engines exist, but no preset tuned to the sweep's target band (chord tones on strong beats with a balanced step and leap mix).

## Recovering and trusting what ran
- R-IDEA-31205 (partly done): the served model is recorded per call, but a remote reply from a model other than the pin is not flagged in the song record.
- R-IDEA-31210 (partly done): plan replay exists, but nothing tells the person that the seed fixes only realisation and not the model's answer.
- R-IDEA-31211 (partly done): resume refuses uncertain requests, but has no done check on output already on disk and no person-started whole-song rerun that keeps attempt 1.
- R-IDEA-31217 (partly done): Linux and macOS builds pass, but no cross-platform notes golden or guard against unordered output order.
- R-IDEA-31226 (partly done): songs are kept with a sha256 index, but no command re-checks an index.
- R-IDEA-31227 (partly done): only the research driver hashes the executable per invocation; product tools do not record it.

## Cost and time records
- R-IDEA-31207 (partly done): latency per call exists; time to first token, server timing and connection reuse are not recorded.
- R-IDEA-31212 (partly done): no person-facing split of billed and booked spend.

## Run tooling
- R-IDEA-31222 (partly done): bench has a fixed arm loop, no seeded per-brief order.
- R-IDEA-31223 (missing): connect without --preflight ignores the key ring (keyfile.path_empty).
- R-IDEA-31224 (missing): aisong dry run does not apply the real run's required --work check.

## Paper and research tooling
- R-IDEA-31200 (missing): no tool fills the 486 paper tokens or reports unresolved ones.
- R-IDEA-31201 (partly done): repo_check has forbidden-wording checks, but none bound to the RC1 list and label rule.
- R-IDEA-31220 (missing): the sections 5-7 draft names the retired Python reproduce command instead of mg_evidence reproduce.
- R-IDEA-31228 (partly done): ten counted literature links still lack a review.
- R-IDEA-31231 (partly done): the lab sweep scripts are still Python; the compared retirement step has no id.

## Research questions
- R-IDEA-31215 (missing): findings of the single-agent versus multi-agent contrary sources are not recorded.
- R-IDEA-31216 (missing): adherence is not reported by the number of constraints a brief stacks.

## rr-s13/missing.md
# Slice rr-s13: missing and partly done ideas

Pin f91f77541. Grouped by the workflow each idea affects. One line of rationale each.

## Generation and AI requests

- R-IDEA-31329 (partly done): Offline album-bible guards with one repair turn. Still needed: motif chord-tone and bar-sum checks, palette role and register width checks and a name deny list on the bible.
- R-IDEA-31333 (partly done): Song-spec guards before plan compile. Still needed: a 32-bar total floor, chorus energy above verse energy and a texture change per section; plan lint covers section and loop lengths only.
- R-IDEA-31337 (missing): Spec conformance diff between the MGL plan and the approved song spec (key, tempo, meter, sections, engines, registers). No code or ledger id found.
- R-IDEA-31339 (partly done): Trimmed model reference for small-context local models. Still needed: context-size-aware trimming; only a reasoning budget or no-think mode exists (MG-625).
- R-IDEA-31341 (partly done): Theme checker with per-theme repair. Still needed: step share, interval entropy, chorus peak above verse and a long-copy check as theme findings; bar, loop and strong-beat rules already exist.
- R-IDEA-31353 (missing): Isolation backends for experimental generators and extensions on macOS and Linux. Today they fail closed outside Windows.
- R-IDEA-31356 (partly done): Probe engine limits in the song's own context before compile. Still needed: section-length probing on the plan's chords; the register is already probed.
- R-IDEA-31319 (partly done): The full-song and album guide and the restore pages are lab-only after the RP-186 trim. Still needed: public pages, or a recorded decision that the lab copies are the user reference.

## Editing and critique

- R-IDEA-31345 (partly done): Accept a critique revision only if a failing fact improves and no other fact leaves its band, keeping the best of at most 3 rounds. Evolve has guard bands (MG-622); the S6 rule is not found.
- R-IDEA-31346 (missing): evaluate.diagnose still flags deviation from the song's typical value, so it flags well-behaved parts. Band-relative facts are needed.

## Hearing and judging

- R-IDEA-31348 (partly done): Pairwise judge guards. Still needed: drop evidence that cites facts not in the input, and report judge-owner agreement after blind A/B.

## Export

- R-IDEA-31305 (missing): Nothing checks that documentation paths named in product messages (DAW checklist, engine-limit errors, exit-code help) still resolve after doc moves.
- R-IDEA-31307 (partly done): The DAW import checklist in every production export still says "pending human validation". Still needed: a dated line naming the observed hosts.

## Other: reading guides, contributing and developer docs

- R-IDEA-31301 (partly done): Standard project files are still missing: CHANGELOG, SECURITY, CODE_OF_CONDUCT, issue and PR templates and CODEOWNERS.
- R-IDEA-31302 (partly done): Stale statements remain in the kept user docs, including the quickstart screenshot placeholders and the export checklist status.
- R-IDEA-31303 (missing): Two ADRs are numbered 0001. The Round 3 workspace ADR should be renumbered as 0009.
- R-IDEA-31304 (partly done): The per-role orchestration design records are not yet merged into one roles page.
- R-IDEA-31313 (partly done): The user manual does not yet label each capability as implemented, experimental, planned or unavailable from the ledger state.
- R-IDEA-31320 (partly done): Prose fact checks read the lab copies, not the public trimmed pages.

## rr-s14/missing.md
# rr-s14 missing and partly-done ideas (docs/lab/reference cli, evolution and guides, pin f91f77541)

## Generate: what the engines and prompts can express
- R-IDEA-31446 (missing): prompts ignore tempo words and a stated metre such as "in 7/8"; a musician's metre request is lost unless a preset carries it.
- R-IDEA-31430 (partly done): generate --preset applies a profile's metre, but there is no explicit --metre option and the guide still says 4/4 only.
- R-IDEA-31413 (partly done): templates cannot encode key changes, so a "lift" chorus or a sonata key plan stays a name only.
- R-IDEA-31432 (missing): the jazz blues profile has twelve-bar form but no twelve-bar blues harmony.
- R-IDEA-31468 (missing): engines write about 280 same-key overlaps in the reference song that export must rewrite; fixing them at the source keeps score and file equal.
- R-IDEA-31429 (partly done): pipelines stop at 64 bars and do not commit to a workspace song directly.
- R-IDEA-31465 (partly done): batch campaigns, the album bible request and similar core pieces have no user command.

## Edit: variation tools and the piano roll
- R-IDEA-31404 (missing): mutation operators use quarter-note grids and the main key, so compound-metre accents and post-modulation snapping are wrong.
- R-IDEA-31405 (missing): diversity search turns unknown descriptors into 0.5, which silently biases novelty and grid placement.
- R-IDEA-31428 (missing): browser A/B compares previews out of context, ignoring clashes with the song's chords and tracks.
- R-IDEA-31442 (partly done): no scope selector or snap toggle in the roll, and three roll keys are missing from the keyboard map.
- R-IDEA-31443 (partly done): naming a version, creating a branch and comparing two versions by id exist only as services.
- R-IDEA-31406 (partly done): critic-guided search did not beat random mutation on most seeds; no real-model arm and no test.

## Hear and judge
- R-IDEA-31434 (missing): FluidSynth refuses some non-ASCII SoundFont paths and the CLI cannot render with it.
- R-IDEA-31436 (missing): no real judge flip rate exists, so the judge's position bias on music is unknown.
- R-IDEA-31403 (missing): adherence chord fit uses an uncalibrated 0.5 threshold and stays out of the outcome.
- R-IDEA-31463, R-IDEA-31467 (partly done): preview audibility and EP or album cost rest on no or one observation.

## Recover and keep work
- R-IDEA-31411 (partly done): the older composer panel stages in memory, outside the single durable workspace service.
- R-IDEA-31456 (missing): File > Open cannot open a song folder.
- R-IDEA-31452 (missing): two transcript and audit stores coexist (app-data files and the project).
- R-IDEA-31439 (missing): audit rows are append-only by convention; edits to the project file go undetected.
- R-IDEA-31408 (missing): the lost-proposal resume path was never exercised by a real model.

## Export
- R-IDEA-31466 (missing): midi-export does not create its output folder.
- R-IDEA-31460 (partly done): export, import, export is not byte-identical; lost score-only fields are not listed.
- R-IDEA-31416 (partly done): no clean-VM launch of the package.

## Providers, privacy and security
- R-IDEA-31448 (partly done): a test-only local-fallback helper and its guide text contradict the no-automatic-switch rule.
- R-IDEA-31401 (partly done): the studio CLI cannot reach a loopback local model with the same consent and budget path.
- R-IDEA-31449 (partly done): capabilities are never probed, so a bad declaration fails mid-run.
- R-IDEA-31450 (partly done): no studio editor for the role routing table.
- R-IDEA-31451 (partly done): the injection screen is a fixed English phrase list with no measured miss rate.
- R-IDEA-31454 (missing): LM Studio MCP settings that can expose files are not reported.
- R-IDEA-31437 (partly done): the offline probe polls and could miss very short connections.
- R-IDEA-31440 (missing): the second-account transcript check is owner-only and unrecorded.
- R-IDEA-31410 (partly done): the preflight token estimate is not an upper bound.
- R-IDEA-31409 (partly done): tool-use versus plan-only effect is unmeasured.
- R-IDEA-31455 (partly done): provider statements were checked once, on 2026-11-30.

## Documentation and tooling drift
- R-IDEA-31415 (missing): lab copies of seven guides differ from the public guides (the lab build guide is still Windows-only); one home per guide.
- R-IDEA-31400 (partly done): the studio action audit still marks passed features as planned.
- R-IDEA-31438 (partly done): the threat register lists passed mitigations as planned, so the threat model shows T01 and T20 open.
- R-IDEA-31461 (missing): troubleshooting says governance tests need Python.
- R-IDEA-31412 (missing): the AI composer guide omits per-edit undo.
- R-IDEA-31444, R-IDEA-31457 (partly done): guide status lines lag MG-540 and MG-609.
- R-IDEA-31417, R-IDEA-31418 (partly done): runners lost resource sampling; no long campaign has been run.
- R-IDEA-31423 (missing): no Qt-free SQLite adapter; ADR R3-0001 still Proposed.

## rr-s15/missing.md
# rr-s15 missing and partly done ideas (pin f91f77541)

Slice rr-s15: 47 files (docs/lab/reference guides, MCP, metrics, MGL, production, root, samples; E17 transition variants; experiments path map). New rows are marked "new"; the rest repeat an earlier row (dup-of in ideas.tsv).

## Recover and keep work
- R-IDEA-31502 (missing, dup 6333): no backup or restore command on `midigenesis_ws`; restoring a damaged song needs the studio.
- R-IDEA-31505 (missing, dup 6354): restoring a pre-upgrade safety copy is neither offered nor tested.
- R-IDEA-31506 (missing, dup 6352): portable archive has no compression or encryption and stops at 4 GiB.
- R-IDEA-31507 (partly done, dup 6349): crash recovery is tested by simulation only, never by a real power cut.

## Generate from the command line and MGL
- R-IDEA-31503 (missing, dup 6339): `compose` on a non-workspace folder leaves files behind.
- R-IDEA-31504 (missing, dup 6340): `compose` without `--title` uses the reference study's title.
- R-IDEA-31519 (missing, dup 6425/6611/11841): VOICING and FOLLOW TRACK are accepted but change no notes.
- R-IDEA-31521 (partly done, new): drum energy 0..0.5 gives one pattern, and section ENERGY reaches drums only as a threshold unless the plan opts in.
- R-IDEA-31522 (partly done, new): a theme cannot carry its own pickup; upbeats need PATCH on bar 0.

## Edit with metrics and ranking
- R-IDEA-31512 (missing, dup 6418): many calibrated bands are degenerate, so the fit falls back to advisory ranges.
- R-IDEA-31513 (missing, new): 25 section and arc metrics have no band because the reference pieces are 8 bars long.
- R-IDEA-31516 (partly done, new): under the exclude rule Chebyshev can favour candidates with fewer known objectives; this is reported but not corrected.

## Hear
- R-IDEA-31515 (missing, new): the Evaluation dock has no view of the rendered sound, only score proxies.
- R-IDEA-31528 (partly done, dups 6459/6460/6457): only one DAW checked, release blocked on clean-machine checks, performance measured on one host.

## Export
- R-IDEA-31523 (partly done, dup 6441): no human or scripted Ableton (second DAW) import recorded.
- R-IDEA-31524 (missing, dup 6442): muted tracks always stay in the full song file.
- R-IDEA-31525 (partly done, dup 6442): keyswitch maps are generic; library-specific maps must be written by hand.

## Assistant access over MCP
- R-IDEA-31508 (missing, dup 6390): Claude Desktop never observed.
- R-IDEA-31509 (partly done, new): the pinned real-client session used only read-only tools and did not record the negotiated protocol revision.
- R-IDEA-31510 (partly done, new): exit on a closed stdout is handled in code but has no automated test.
- R-IDEA-31511 (missing, dup 6411): discover and tools/list lack the 2026-07-28 caching hints.

## Visual companion
- R-IDEA-31500 (missing, dup 6328): VisualCore adapter not built.
- R-IDEA-31501 (missing, dup 6330): fractal-animation bridge is a design note only.

## Documentation
- R-IDEA-31520 (missing, new): the MGL README still calls an IN-block VARIATION "recorded only", which the generated coverage matrix contradicts.
- R-IDEA-31526 (missing, dups 6447/6448/6463): the contributor guide and README describe a Windows-only, Python-checked project.
- R-IDEA-31527 (missing, dup 6456): the README status block names Round 6 instead of Round 8.

## Experiment tooling
- R-IDEA-31540 (missing, new): two generators regenerate the E06/E60 lock case sets (`lab lock-cases` used, `check-set --regenerate-from` unused); one should go.

## rr-s16/missing.md
# rr-s16: missing and partly-done ideas

Slice rr-s16 (pin f91f77541): docs/lab/round6/experiments-r6.md and docs/lab/round6/inventory.md, both read in full.
Rows are in ideas.tsv. Most rows from these two files are now implemented or ledgered as Round 6 features. The rows below are what is still open.

## Generate (plan and model path)

- R-IDEA-31648 (missing): MGL has no genre statement, so an LLM-written plan cannot carry the brief's genre. The plan route and the parser route treat genre differently.
- R-IDEA-31661 (missing): plan requests are free text that is checked after the reply. The MGL grammar exists (MG-724) but is never sent as a decoding constraint.
- R-IDEA-31665 (partly done): brief and recurrence checks exist outside plan lint (MG-668, MG-671, MG-674). The lint and repair turn still pass a plan that cannot meet the brief's form.
- R-IDEA-31625 (partly done): autonomous runs use measured stop rules, but the full-song workflow still stops critique at a fixed 0..3 rounds.
- R-IDEA-31696 (missing): evolve.search caps (population 16, evaluations 64) keep pools too small for Pareto retention to matter.
- R-IDEA-31695 (partly done): QD search is reachable (`studio lab qd`), but the similarity measure is not yet validated (E32 pending).

## Hear (checks a musician reads)

- R-IDEA-31645 (missing): the realised-key check has no low-confidence marker for short or ambiguous passages.
- R-IDEA-31673 (missing): there is no upper "too much" alarm for chord-tone fit, although snap steering pushes towards 1.0.
- R-IDEA-31672 (partly done): bands come from listed literature numbers. Musicians cannot derive bands from their own lawful MIDI folder (MG-1117 pending).

## Edit (workspace contracts)

- R-IDEA-31652 (partly done): candidates are rebased, but a stale disjoint direct edit is still refused and has to be prepared again.
- R-IDEA-31608 (partly done): a part written against an older harmony commits on the same branch without a warning. Only the merge/promote semantic list flags it.
- R-IDEA-31685 (partly done): replaceRegion drops overlapping same-pitch notes without listing them in the edit result.
- R-IDEA-31679 (partly done): role proposals are checked for scope and locks, not for adherence to the plan. No plan-perturbation ablation exists.
- R-IDEA-31681 (partly done): critique statements are checked against facts (MG-747). Role findings need not cite a tool-result id.
- R-IDEA-31688 (partly done): promote and merge are scriptable (MG-654, MG-690). No experiment measures the merge conflict rate.

## Export and recover

- R-IDEA-31610 (partly done): no product MusicXML import. The only reader is in the evidence audit tool.
- R-IDEA-31612 (missing): no independent third-party reader checks the exported MIDI.
- R-IDEA-31698 (partly done): history search and provenance badges exist, but no diff of two revisions' provenance.

## Provider and privacy

- R-IDEA-31691 (partly done): a served-model mismatch is recorded but not refused. Capability probes are always `not_probed`.
- R-IDEA-31690 (missing): no relay or user-content audit of the allowlisted hosts.

## Research arms and accounting (no product change implied)

- R-IDEA-31658 (partly done), R-IDEA-31660 (missing), R-IDEA-31678 (missing): there are no live model arms, no direct-notes arm and no single-agent or uncoordinated-roles arm. Only recorded-data reanalysis is registered.
- R-IDEA-31680 (partly done): the seeded-fault set exists (MG-681), but the three-arm LLM diagnosis study does not.
- R-IDEA-31683 (partly done): failures in tool-loop traces are not classified with coded categories.
- R-IDEA-31692 (missing): no spread over prompt wordings, repeats or local runtime and quantisation settings is reported.
- R-IDEA-31666 (missing): nobody has counted how many constraints hold by construction and how many only by checks.
- R-IDEA-31699 (missing): there is no base-rate overlap audit of LLM-planned outputs against the project's own fixtures.
- R-IDEA-31677 (partly done): the paper-side wording fixes are owned by research and were not checked here.

## rr-s17/missing.md
# rr-s17 missing and partly done

Slice: docs/lab/round6/ledger-proposal.json (1 file, read in full at f91f77541). Every feature of the proposal is in the ledger as MG-644..869 (168 pass, 58 pending at the pin); no idea in the file lacks an id.

## Process
- R-IDEA-31734 (partly done, dup-of R-IDEA-3234): shared append-only registries (CMake source lists, CTest registration, MCP tool table, CLI command table) are treated as non-areas only in practice; no written rule tells agents planning disjoint-file groups.

## Open ledger work (ledgered, not missing)
- 58 pending features are mostly registered experiment runs and evidence-pack steps (E01-E65 entries, pipeline T16, paper provenance T17, recorded-plan re-analyses T31) that wait on runs of record on the evidence build; listed per theme in the remaining_behaviour column of R-IDEA-31700..31731.
- Planned file paths in the proposal often differ from where the code landed (for example src/cli/studio_*.cpp became src/cli/studio/studio_*.cpp, src/ai/*.cpp moved under src/ai/provider/); not an idea, noted for readers who follow the proposal's `files` lists.

## rr-s18/missing.md
# rr-s18 missing and partly-done ideas

Slice rr-s18 (pin f91f77541): docs/lab/round6/ledger.json, paper-code-mismatches.md, power-recheck.md.
No idea in this slice is fully missing. 6 are partly done.

## Edit and critique loop
- R-IDEA-31815: the critic gets the brief's constraints but does not check them (src/orchestration/independent_critic.cpp:60, 92). Located repair exists (MG-682). Still missing: a critic finding for each brief constraint that fails.

## Generation controls
- R-IDEA-31818: drum energy from 0 to 0.5 has no effect. This is documented, but the behaviour has not changed and there is no warning. A musician can turn the control and hear nothing.
- R-IDEA-31827: portable maths functions cover the Gaussian sampler and four engines. 17 calls to the C maths library remain in five generator files, so their output can still depend on the platform.

## Reproducibility evidence
- R-IDEA-31819: the compiler version is now recorded (MG-645), and CI runs on three platforms. No report compares pinned or compiled-MIDI hashes across compilers or platforms.

## Measurement
- R-IDEA-31822: a key estimate from the notes alone now exists. Its accuracy study, MG-809 (E52), is still pending, and the 'as' profile, MG-876, is deferred.
- R-IDEA-31836: in the E31 album entry, diversity is now a secondary check. The entry still names no representation that is independent of the motif-link fingerprint.

## rr-s19/missing.md
# rr-s19 missing and partly done ideas (docs/lab/round6/prompts.md at f91f77541)

## Import and export
- R-IDEA-31988 (missing): MusicXML re-import. Export exists, but no reader does, so a score cannot round-trip through notation software.

## Generation and AI providers
- R-IDEA-31990 (missing): real Claude or loopback Qwen from the scriptable studio CLI. The CLI still refuses with studio.provider.unavailable_in_cli.
- R-IDEA-31993 (partly done): model repair of plan faults inside the autonomous loop. Plan-repair prompt turns exist for AI plan writing, but the loop only reports plan faults.
- R-IDEA-31996 (partly done): boundary-aware melody and transition modes on by default. The modes exist as opt-in; no default decision is recorded.

## Editing and collaboration
- R-IDEA-31997 (missing): rebase stale but non-conflicting edits. Today every stale base is refused, even when the edit touches nothing that changed.

## Research and evidence
- R-IDEA-31994 (missing): FOLLOW HARMONY engine-dependency ablation. The E02 ablation kinds keep the clause, so its effect on the notes is unmeasured.
- R-IDEA-31989 (partly done): cross-platform realisation and power-cut recovery arms. Linux and macOS builds exist, but no registered comparison or power-loss arm does.
- R-IDEA-31992 (missing): a detached owner-key signature on the evidence bundle. Bundles are hashed, not signed.

## rr-s20/missing.md
# rr-s20: missing and partly done ideas

Slice rr-s20 (pin f91f77541): docs/lab/round6/round6-plan.md and the plan-generator blocks __init__, a0, a10, a11, a12, a13, a1 and a2. Most ideas in these files are Round 6 features with MG ids (MG-644..869). The rows below are the ones with no id, or with an id that covers only part of the idea.

## AI providers in scripted and autonomous work

- R-IDEA-32027 (partly done): the studio CLI offers only offline, mock and replay providers. Claude and local Qwen are refused with `studio.provider.unavailable_in_cli`, so a musician who scripts the studio cannot use their consented model under the same consent and budget rules as the GUI.
- R-IDEA-32073 (partly done): the check-driven autonomous loop (studio auto) runs offline or on the mock only. Plan-level faults are reported but not repaired by a model, and `orch.auto.provider_refused` blocks any other provider.
- R-IDEA-32037 (partly done): the corpus census counts how many recorded outputs the default output caps would cut off (red-team RT-C12-1 upheld). No default cap change was found, and no plain notice tells the musician that an answer was cut off.

## Autonomous loop in the studio

- R-IDEA-32074 (missing): the new loop and the album loop can only be reached through `studio auto` commands. No GUI panel starts them or shows their anytime curve, decision log or stop reason (AutonomyLoop is not referenced under src/gui or src/qt).

## Import and plan language

- R-IDEA-32042 (partly done): MIDI markers now become sections (MG-830). On import there is still no chord-map estimate, and files without markers get no proposed sections, so imported MIDI cannot be edited or scored by harmony.
- R-IDEA-32040 (missing): MGL has no genre or style statement, so an LLM-written plan cannot record the requested genre, and genre adherence cannot be scored for model plans.

## Editing

- R-IDEA-32044 (partly done): a stale-base edit is refused even when it touches nothing that changed. Orchestration candidates can be rebased, but direct edits cannot, so the person has to prepare the edit again.

## Evidence and release reproducibility

- R-IDEA-32025 (missing): optional evidence arms. These are a third-party MIDI reader for the export roundtrip, a second toolchain or machine for determinism, a real power-cut arm and OS packet capture. None has an id.
- R-IDEA-32070 (partly done): /Brepro is on, but no path mapping is set, so binaries built in different folders can still differ. Downloads cannot be checked against a rebuild.
- R-IDEA-32071 (missing): the evidence bundle is hashed but not signed (an optional extension that needs an owner key and decision).

## rr-s21/missing.md
# rr-s21 missing and partly-done ideas (docs/lab/round6/tools/blocks/a3..a9, build_proposal.py, power_recheck.py; pin f91f77541)

## Editing MGL in the studio
- R-IDEA-32157 (partly done): machine-applicable fixes exist in the CLI and MCP validate output (MG-750), but no use was found in the GUI MGL editor or in the in-app AI repair turn, so a musician cannot apply a fix in one step inside the studio.

## Brief wording and the plan path
- R-IDEA-32136 (partly done): brief forms that need inference ("waltz time", "about three minutes", bars vs minutes) are handled by some parser rules but excluded from E42 by design, so their robustness is never measured.
- R-IDEA-32199 is ledgered (E63), not missing; it is the related tempo-hint vs prompt-text mismatch.

## Live model arms (all outside the Round 6 pass, need a new owner cap)
- R-IDEA-32109 (partly done): model-side obedience to planted instructions in musical text fields is unmeasured; only scripted mocks run.
- R-IDEA-32137 (partly done): whether rewording a brief changes the plan Claude or Qwen writes is unmeasured; only the offline parser runs.
- R-IDEA-32152 (partly done): whether an AI critic points at a planted fault and stops after the fix is unmeasured; only the mock commentary arm runs.
- R-IDEA-32171 (partly done): whether a real model repairs broken MGL better with hints and fixes is unmeasured; only the mechanical mock repairer runs.
- R-IDEA-32195 (partly done): the Round 6 pass used recorded cells only; later paid lanes were not assessed in this slice (outcome-blind).
- R-IDEA-32196 (missing): no design samples each prompt and model more than once, so a musician cannot be told how much an AI result changes on a simple re-ask.
- R-IDEA-32194 (missing): plan-first versus direct-notes songs from an operator session (former R6-227, E61) were never compared.

## Recovery, reproducibility and privacy
- R-IDEA-32192 (missing): only process kills are tested; a real power cut during autosave is not.
- R-IDEA-32191 (partly done): determinism is checked on one toolchain and machine; a cross-platform or cross-toolchain byte-identity comparison is not a recorded entry, although Linux and macOS are now development platforms.
- R-IDEA-32193 (missing): offline mode is checked by endpoint polling, not by a packet capture.

## Experiment design fixes
- R-IDEA-32198 (partly done): the recheck's fixes are registered and notes-only form segmentation exists in the studio CLI, but the affected entries have not run; a note-level way to pick among seeds of one plan is not proposed.

## Research operation records
- R-IDEA-32176 (partly done): the r6 skills are committed but MG-810 is still pending and unbound.
- R-IDEA-32178 (partly done): the desktop-app walkthrough is committed but MG-814 is still pending and unbound.

## rr-s22/missing.md
# rr-s22 missing and partly-done ideas

## Musician-facing product gaps
- R-IDEA-32207 (partly done): a part written against a harmony that later changes still commits; no warning that it is now out of date with the chords.
- R-IDEA-32254 (partly done): melody and transition engines only partly respect section boundaries (closing tones, longer final notes, fills); not the default everywhere.
- R-IDEA-32267 (partly done): MIDI import is strict; a slightly malformed file from another tool is refused instead of recovered with a warning.
- R-IDEA-32302 (partly done): compiled lab songs are kept by the Python keep_songs helper; the C++ keep-songs command (backlog R8-50) is not built.

## Run safety and evidence checks
- R-IDEA-32258 (partly done): per-run call-provenance check (every call names the frozen build) exists only in parts.
- R-IDEA-32265 (partly done): no automatic audit that committed tests never print or assert an outcome before release.
- R-IDEA-32283 (partly done): quiet windows for timing-sensitive entries are a rule, not an enforced machine lock.
- R-IDEA-32270 (partly done): open Track C equivalence limits (manual full-D E04 run, E15 stack depth) remain.

## Python to C++ move and oracles
- R-IDEA-32278 (partly done): large shared experiment Python modules not yet moved to C++.
- R-IDEA-32297 (partly done): research Python deleted only after a C++ rerun; reruns not all done.
- R-IDEA-32295, R-IDEA-32296, R-IDEA-32298 (partly done): independent C++ oracles, bootstrap recomputation checks and cross-machine rounding rules are specified but not complete.
- R-IDEA-32263 (missing): MG-965 needs a wording note correcting its claim that studio.py stays byte-unchanged (no note found in the ledger).

## Future studies (no ledger entry found)
- R-IDEA-32285 (missing): study S2, roles versus a single agent at matched budget.
- R-IDEA-32287 (missing): study S4, how much of the variation comes from the plan versus the seed.
- R-IDEA-32290 (missing): studies S7 section-aware planning, S8 album bible, S10 edit safety.
- R-IDEA-32291 (partly done): common rules for new studies are drafted but not adopted for every study.

## w1-small-folders/missing.md
# Missing and partly done ideas: part w1-small-folders

Read at commit 456df5f31. Status evidence is in ideas.tsv; this list groups the missing and partly done rows by theme.

## Product features

- R-IDEA-6114 (missing): Per-platform extension manifests (executable without .exe) for the sample extension. plugins/sample_extension/extension.json:9 still names sample_extension.exe; no ledger id (searched mg.txt for "extension manifest")
- R-IDEA-6115 (missing): iOS/iPadOS front end (Qt Quick over mg_core, in-process workers). not in scope; no ledger id or code (searched mg.txt for iOS); platforms are Windows, Linux and macOS only (CLAUDE.md)
- R-IDEA-6135 (partly done): Preflight input estimate (one token per two characters) can undercount by about 20 percent, so a limit can be passed; only labelled, not fixed. estimate labelled (include/midigenesis/ai/budget.h kPreflightEstimateLabel, test core.budget_estimate_vs_recorded); no provider token-count preflight found (searched mg.txt for token count)
- R-IDEA-6147 (partly done): Key change (lifted final chorus) is not encoded in templates; left as a performance choice. modulation exists elsewhere (MG-027 pass Modulation, MG-830 pass key-change export) but templates carry no key-change field; no template modulation id found in mg.txt or backlog.md
- R-IDEA-6197 (partly done): The command-line generate has no metre option and composes in 4/4; only the profile API applies a profile's metre. profileRequest applies metre in include/midigenesis/generators/genre_profiles.h; no --meter option in src/cli (git grep); related odd-meter work MG-1039 pending, MG-1067 pending; no id for a CLI metre option found
- R-IDEA-6200 (missing): Non-ASCII SoundFont paths may be refused by FluidSynth's loader on Windows. stated limitation only; no id or backlog row found (grep mg.txt, backlog.md for 'non-ascii', 'soundfont')
- R-IDEA-6224 (partly done): Studio control to choose focus mode versus the multi-track edit scope (the editor supports both, but the studio has no control yet). src/gui/pianoroll_edit.cpp:85-93 (setFocusMode, setMultiTrack) exist; no menu or toolbar action found (git grep for focus mode in src/gui/mainwindow.cpp); no ledger id found
- R-IDEA-6225 (missing): Separate snap on/off switch in the piano roll (today only Alt bypasses snapping per gesture). only setSnapOverride on Alt at src/gui/pianoroll_raster.cpp:818; no toggle action found; no MG id or backlog entry found (searched snap switch/toggle)
- R-IDEA-6232 (partly done): Studio entries for naming a version, creating a branch directly and comparing two versions by id (service exists, no studio entry). service tests core.workspace_named_versions_standalone, core.workspace_branch_creation_standalone, core.workspace_version_diff_standalone exist; no studio entry per panel reference; no ledger id found
- R-IDEA-6239 (missing): Word-to-BPM mapping for tempo words such as slow, fast or upbeat (stated as not done; preset default tempo is used instead). guide states no mapping exists; no MG id or backlog entry found (searched backlog.md for slow/fast/upbeat/word-to-bpm)
- R-IDEA-6243 (partly done): Pattern-based redaction filter can miss unusual formats, mitigated by advising the payload preview. redaction implemented (src/ai/consent/privacy.cpp); stated limitation, no fix planned or ledgered
- R-IDEA-6251 (missing): Editing the role routing table in the studio, promised with the provider routing workspace (MG-485+). src/gui/mainwindow.cpp:411 only loads the persisted table; no routing editor panel or dialog found (git grep for routing panels in src/gui); MG-485 pass is the budget ledger, not an editor
- R-IDEA-6284 (partly done): First export and re-export after import are not byte-identical because import does not reconstruct every score-only field (worked around by pinning note preservation and re-export stability). workaround implemented in the library; no id found for full score-field round trip (searched backlog.md for re-export byte identity)
- R-IDEA-6298 (missing): midi-export does not create the output folder (unlike export), so users must create it first. stated inconsistency only; no id found (searched backlog.md for midi-export folder)
- R-IDEA-6302 (partly done): Command or studio action to run provider batch campaigns (S3 variants for several briefs in one budgeted, resumable run); core exists and is tested with test providers only. MG-633 pass (core); include/midigenesis/orchestration/batch_campaign.h:187; no include of batch_campaign.h in src/cli, src/gui or src/mcp (git grep)
- R-IDEA-6303 (partly done): Commands to run the prompt-kit album bible and track list requests (core exists, no user command). MG-625 pass; src/orchestration/prompt_kit.cpp:640 and :649; used only by tests/tools/real_validation.cpp:4449 developer tool, no user-facing command found
- R-IDEA-6309 (partly done): Built-in oscillator preview playback with a nothing-to-preview status, and a CLI WAV render alternative; audibility on real speakers not yet confirmed by a person. MG-099 pass (Qt audio playback); human audibility check still pending per guide; no id for it found in backlog.md
- R-IDEA-6328 (missing): VisualCore adapter mapping onsets, sections and energy to VisualCore channels and scenes (not performed: VisualCore unavailable on the development host). MG-130 pass and MG-296 pass record VisualCore as not performed; no adapter code found (git grep visualcore in src shows only the manifest field); no open id
- R-IDEA-6333 (missing): Backup and restore commands on the workspace command line (validate never repairs; backups and archive import exist only in the studio). guide says the command line has no backup or restore command; no backup or restore entry in src/cli_ws/ws_cli.cpp option table (git grep); no id found in backlog.md
- R-IDEA-6339 (missing): compose on a folder without a workspace stops with ws.service.no_workspace but leaves workspace.sqlite and workspace.lock behind, so the user must delete the folder (stated defect). src/workspace/service.cpp:438 (no_workspace); no fix id found (searched backlog.md for no_workspace)
- R-IDEA-6340 (missing): Without --title, compose keeps the reference study title, so users must always pass one (stated usability gap). stated in guide only; no id found
- R-IDEA-6352 (missing): Portable archive limits: below 4 GiB, no compression and no encryption. stated limitation; no id found for compression, encryption or large archives (searched backlog.md for mgarchive)
- R-IDEA-6354 (missing): Restoring a pre-upgrade safety copy is not offered in the studio and has no automated test. stated gap; no id found (searched backlog.md for migration-backup and safety copy)
- R-IDEA-6381 (missing): Guided export assistant has no CLI counterpart. parity-report.md:42 reason; exporter::runAssistantExport only in src/gui/export_assistant_dialog.cpp; no MG id found
- R-IDEA-6382 (partly done): Production MIDI export format for studio export (GUI and legacy midigenesis midi-export have it, studio export does not). exporter::exportProductionMidi used at src/cli/main.cpp:642 (legacy CLI) and src/gui/mainwindow.cpp; studio export lacks the format per parity-report.md:43
- R-IDEA-6411 (missing): Add the 2026-07-28 caching hints (ttlMs, cacheScope) to server/discover and tools/list results (open item; changes golden lines). src/mcp/protocol/server.cpp:52 adds hints to resources and prompts results only; no MG id found in mg.txt or backlog.md
- R-IDEA-6425 (missing): Realize the recorded-only MGL constructs: VOICING CLOSE/OPEN/DROP2/DROP3/SPREAD, FOLLOW TRACK and FOLLOW on engine tracks change no notes today (validation warns no_effect). coverage-matrix.md lists 6 recorded constructs; grammar.md:136 VOICING recorded, grammar.md:231-232 FOLLOW TRACK recorded only; no MG id or backlog row found (searched voicing, FOLLOW)
- R-IDEA-6442 (partly done): Known export limitations: keyswitch profiles are generic (real libraries need a user map), the song file always includes muted tracks, and the oracle proves file structure not DAW interpretation. limitations stated; user map files supported (midi-production-export.md:33-39); no fix planned for muted tracks in the song file (no id found)
- R-IDEA-6465 (missing): Make mutation operators meter- and key-aware: beat and sixteenth grids are quarter-note grids (not metrical accents in compound meters) and scale operators ignore later key changes. stated limitations at mutation-catalog.md:65-67; no MG id or backlog row found (searched compound meter, key change in mg.txt and backlog.md)
- R-IDEA-6475 (partly done): Tonal modulation engines (tm_*) need 8 bars and a 21-22 semitone register, and five engines fail below 8 bars on the fixture. engine-limits.md:217-222 (tonal.infeasible); covered by the fallback chain; no id found to lower the limits
- R-IDEA-6477 (partly done): Sonata-inspired form engine is a simplified exposition-development-recapitulation. af_sonata row (strategies.md:529) labelled simplified; no id found for a fuller form engine
- R-IDEA-6500 (partly done): E32 routes: add the missing release-catalog routes (chore C57), add an import step before album create/auto album (chore C58) as a declared difference with a D case and a planted case, and decide between a reviewed seeded generator for the missing registered album fixtures or declaring E32 not_run route_missing. C57 merged (e6d8978df per engineering-lead.md:55-57); MG-980 (e32 fixture-fed test) pass; fixture-generator vs not_run owner decision was still pending in the prompts, outcome not verified (run results not read)
- R-IDEA-6566 (missing): Limitation: only two voices are covered; tracks with three or more simultaneous notes are not split into voices. stated limit; no MG id for three-or-more-voice counterpoint found in mg.txt (searched counterpoint: MG-029, MG-210, MG-229 all pass)
- R-IDEA-6571 (missing): Limitations: plan-revision shaping drops candidates when earlier changes are not in the plan ("regenerate first"); catalog ex_* strategies are not used to shape existing notes; no tempo maps, pedalling or controller curves. stated limits; no MG id for expression tempo-map, pedal or CC shaping found in mg.txt (grep pedal/controller); MG-1039 odd-meter tempo map is a different feature
- R-IDEA-6581 (missing): Gap: the critic lists intent constraints among its inputs but does not evaluate them; findings come from registered metrics only. stated limitation; no MG id for constraint-aware critique found in mg.txt (grep "intent constraint", "critic")
- R-IDEA-6590 (missing): Gap: the plan's INSTRUMENT name is not rewritten after a recolouring because transactions cannot rewrite it; the review falls back to resolving by program. stated limitation; no MG id for an INSTRUMENT-rewriting transaction found in mg.txt (grep INSTRUMENT)
- R-IDEA-6593 (missing): Defect noted: the techno genre profile's drum strategy sounds a closed and an open hi-hat together, so it is never kept. stated in the design doc; no MG id for the techno hi-hat strategy fix found in mg.txt or backlog.md (grep techno, hi-hat)
- R-IDEA-6601 (missing): Gaps: the transition window is fixed at one bar because a transaction cannot set strategy parameters, and thinning, sweep and ramp devices have no detector. stated limitations; no MG id for transaction strategy parameters or the missing detectors found in mg.txt (grep transition)
- R-IDEA-6604 (partly done): Text scan of AI plans for artist, band or song names with an owner-maintained deny list and "in the style of" phrases. imitation phrases are scanned (src/orchestration/specialists/genre_specialist.cpp:238, lead_composer.cpp:217); gap: no owner-maintained deny list of artist, band or song names (git grep "deny list" in src finds none)
- R-IDEA-6608 (partly done): Map a brief to a genre preset offline instead of relying on generate --prompt, which maps most text to one default. the lead composer takes a genre named in the brief, else a default profile (src/orchestration/specialists/lead_composer.cpp:408-411); gap: no mapping of a free-text mood brief to the nearest preset
- R-IDEA-6611 (partly done): MGL constructs recorded but not realised (FOLLOW, VARIATION, DEVELOPMENT, VOICING, ENERGY ... TO) should either work or be refused. plans are told to avoid them; reference/mgl/coverage-matrix still lists VOICING and FOLLOW TRACK as recorded only (gC row); no fix id found
- R-IDEA-6640 (missing): Transform a 4/4 motif into another meter (no MGL transform changes meter). no meter-change transform in src/mgl (searched transform and meter); no ledger id

## Tests and checks

- R-IDEA-6039 (partly done): Thirty documentation acceptance criteria (zero protected byte changes, no invented status, zero broken links, planted-failure fixtures) with command, exit code and log hash per record. link and count checks ledgered as MG-1053 and MG-1126 (pending); loss audit kept as parked handle DV-12 (docs/lab/engineering/backlog.md:676); the other criteria have no id
- R-IDEA-6138 (missing): Lost-proposal resume path (propose tool result lost) never exercised by a real model, since neither model called propose in the MG-494 real run. MG-494 pass covers it only with test providers; no MG/RP id or backlog row for a real-model lost-proposal test found (grep backlog.md for 'lost proposal', 'propose tool')
- R-IDEA-6155 (partly done): Launch of the package on a clean Windows VM without Qt or Visual Studio has not been done (owner-only check); publication on hold (OD-4). MG-123 pass for the host install; clean-VM real validation still pending per build.md:219-220; no separate id found in mg.txt or backlog.md for 'clean VM'
- R-IDEA-6160 (partly done): An actual overnight campaign has never been run; the only recorded campaign was 8 jobs, about 48 s. MG-129 pass on a short real campaign only (campaigns.md:7-9); no id for an overnight run found (grep mg.txt, backlog.md for 'overnight campaign')
- R-IDEA-6181 (missing): Rule checker matches source text only and cannot prove absence of every indirect dependency. stated limitation; no id for a semantic or compiler-based dependency check found (grep mg.txt for 'architecture', 'dependency')
- R-IDEA-6209 (partly done): Offline probe uses a polling observer that could miss a connection opened and closed between two 5 ms samples outside the proxy path (stated gap, no fix planned). probe exists (release.offline_pre_acceptance); the sampling gap is only documented; no ledger id found for a fix (searched mg.txt and backlog.md for offline-probe sampling)
- R-IDEA-6219 (missing): Real check with a second Windows account that transcripts cannot be opened by another account is owner-only; automated tests stand in. no ledger id or backlog entry found (searched mg.txt and backlog.md for second Windows account); stand-in test tests/qt/test_transcript_dpapi.cpp::dpapiRoundTripAndForeignContexts
- R-IDEA-6234 (partly done): Guide checker docs.round3_guide_mg574: every workflow cites a registered test, menu paths match the command map, keys match the keyboard map; screen-reader and usability reviews by a person still owner-pending. CTest docs.round3_guide_mg574 implemented; MG-540 pass (manual accessibility review) in mg.txt although the guide says owner-pending
- R-IDEA-6267 (missing): Real second-Windows-account check of transcript encryption is owner-only (automated stand-ins only). same gap as privacy-security.md:199-200; no ledger id found
- R-IDEA-6308 (missing): Run the installed package on a clean VM to verify the shipped VC++ runtime (not verified yet). MG-123 pass covers deployment but the guide says no clean-VM run was made; no id for the run found (searched backlog.md for clean VM)
- R-IDEA-6319 (partly done): DAW import observed automatically for REAPER only; other DAWs (Ableton and others) not observed. MG-104 pass (REAPER automated check); MG-1088 pending (DAW report schema 2, Ableton profile per docs/lab/engineering/backlog.md:139); other hosts unverified per docs/lab/engineering/backlog.md:795
- R-IDEA-6349 (partly done): Crash recovery check before any write (Recover, Open read-only, Export), tested by killed processes and simulated abrupt stop at every commit step; a real power cut is not claimed. tests test_workspace_crash and test_workspace_powerloss (simulation); real power-loss test not done and no id found (searched backlog.md for power cut)
- R-IDEA-6474 (partly done): Engine limits are measured in one harmonic context only; plan lint probes the plan's own register instead (lint.register.engine_minimum). src/mgl/diagnostic_census.cpp:223; other chords and contexts are not measured (stated limitation, no follow-up id found)
- R-IDEA-6513 (partly done): E49 D16: the equivalence D run uses a test-mode-only seed off the registered run_seeds (all recorded D and dry-run seeds at least 10000000) with a refused case E49-D16-refused. ruling applied per research-lead.md:62-65 (db2abc087); post-gate check "still owed" at :66-67; MG-979 (e49 fixture-fed test) pass; check result not verified
- R-IDEA-6521 (partly done): RP-031 no-send real-path probe: take the key from CredentialKeyVault, open the studio ledger, stop before dispatch, because a --mock run never touches the real ledger or vault. kit runner no-send modes through a transport spy at tools/evidence/kit/run/run.cpp:110 (MG-1043); a dedicated stop-before-dispatch vault probe not found (git grep no-send in src/cli, tools)
- R-IDEA-6550 (partly done): Round 7 study 10: controlled stale, conflicting, locked and partial edit faults measuring false refusals, atomicity and crash recovery with an independent fault oracle. listed as S10 in docs/lab/round7/study-draft.md:28 (not activated); related MG-1057 "Repair inside protected scope refused" pending

## Tooling

- R-IDEA-6152 (partly done): Build timing script measuring configure, clean, no-op and incremental builds, test listing and run; it no longer records host CPU load or concurrent compiler count after the CMake port. cmake/build_timing.cmake exists (MG-864 pass); CPU-load and compiler-process sampling dropped in the port; no id restoring it found (grep backlog.md, mg.txt for 'cpu load')
- R-IDEA-6162 (partly done): Campaign measurement: engine wall and CPU time in the report plus a portable CMake runner; the port dropped sampling of CPU percent, working set and GPU utilization. cmake/campaign.cmake (MG-864 pass); engine CPU times remain; sampling not restored, no id found (grep backlog.md for 'working set', 'nvidia')
- R-IDEA-6488 (missing): Let slots share sccache entries with SCCACHE_BASEDIRS once tests take their file paths at run time instead of compiling absolute paths in (/D defines, __FILE__). cmake/msvc_env.cmake:72 leaves SCCACHE_BASEDIRS off on purpose; no MG id or backlog row for run-time test paths found (grepped mg.txt and backlog.md for SCCACHE_BASEDIRS)
- R-IDEA-6509 (partly done): Research check scripts kept outside the repo in out/research-tools: song census, polyphony check, a1check, variant maker and the nopeek4 no-peek tool-log scanner used for certificate B. kept gitignored outside the repo by design (CLAUDE.md: research Python stays out of the repo); not inspected; no repo code
- R-IDEA-6626 (missing): Behaviours lost in the PowerShell-to-CMake move (Remote Desktop system call, OS GPU query, interactive MIDI prompts, REAPER minimise and import answer, Live running check). documented as accepted losses in MG-865; no id restores them (searched mg.txt for "owner" and "REAPER")

## Refactors

- R-IDEA-6183 (missing): Qt-free SQLite adapter so the workspace CLI and tool-server targets drop Qt Core and Qt Sql (ADR R3-0001 alternative A), awaiting approval. only the Qt SQLite adapter exists (MG-323 pass); no id or backlog row for a Qt-free SQLite adapter found (grep mg.txt, backlog.md for 'sqlite')
- R-IDEA-6379 (missing): Close the divergent CLI-GUI pairs listed as known gaps and engineering follow-ups (keys add, proposals accept/list/reject/show, provider send, role run, song create). parity-report.md:24 calls them engineering follow-ups; no MG id found for the remaining pairs in mg.txt (only consent via MG-896)
- R-IDEA-6380 (partly done): One consent store shared by the studio CLI and the studio window (map already classes consent record/show as seam; the generated report still lists them as divergent). MG-896 pending; map entry at parity-map.json:136-165 says seam via src/workspace/consent_store.cpp, report rows parity-report.md:28-29 still divergent

## Simplifications

- R-IDEA-6005 (partly done): Set build job limits through CMAKE_BUILD_PARALLEL_LEVEL or a job pool instead of hand-typed cmd start /belownormal lines. MG-841 pass (job limits in presets); gap: CLAUDE.md slot rules still prescribe the cmd //c "start /belownormal ..." wrapper for agent builds
- R-IDEA-6019 (missing): One mg_ledger after-update command that runs validate, evidence and owner-review --write in one step instead of three. no such subcommand in tools/ledger/main.cpp or commands.cpp (searched "after-update", "refresh"); CLAUDE.md still lists three commands

## Research and experiments

- R-IDEA-6139 (partly done): Plan-only versus tool-use comparison: reduced run (7 of 140 windows) could not isolate a tool-use effect; full measurement still open. MG-375 pass (reduced run); follow-on tools-vs-direct feasibility study T1 noted at docs/lab/engineering/backlog.md:162 (OPP-16 DONE-BY T1)
- R-IDEA-6206 (missing): Measure a real judge flip rate on the fixed set (local Qwen for every pair, Claude tie-break) under an owner-approved cap; never done. MG-631 pass states no real flip rate measured; no MG/RP id or backlog row for a real flip-rate run found (grep mg.txt, rp.txt, backlog.md for 'flip', 'judge')
- R-IDEA-6246 (missing): LM Studio prompt-log measurement covered one Ubuntu install only; Windows not measured. stated limitation of the cited measurement; no RP or MG id found for a Windows measurement (searched rp.txt and backlog.md for logSensitiveData)
- R-IDEA-6330 (missing): Fractal-animation bridge design: section to fractal family, beat phase to zoom, energy to depth, lead pitch to Julia constant, seeded deterministic frames rendered by an external tool; open questions on 4K frame budget, colour space and zoom precision. design-only note; no MG or RP id found (searched mg.txt, rp.txt and backlog.md for fractal; MG-052 Fractal phrases is a different, musical feature)
- R-IDEA-6359 (partly done): Originality screen hit threshold 0.35 is uncalibrated until experiment E04 calibrates it. studio screen shipped (MG-669 pass, src/cli/studio/studio_screen.cpp:141); default threshold labelled uncalibrated; E04 calibration run is MG-770 pending
- R-IDEA-6366 (missing): Run the provider fault grid against a real provider (needs consent, budget and the studio); explicitly out of pass and never automatic. stated optional extension only; no command or ledger id found (searched mg.txt for fault grid real provider; lab retry is mock-only)
- R-IDEA-6390 (missing): Observe a real Claude Desktop handshake and tool session and record it as evidence (documented only so far; no Desktop claim until then). end-to-end.md:66-67 says no Desktop claim until new evidence; no MG/RP id found in mg.txt or rp.txt
- R-IDEA-6418 (missing): Build a richer metric calibration set: 35 of 94 pop_rock, 43 of 95 common_practice and 25 of 95 electronic calibrated bands are degenerate (follow-up for its owner). stated follow-up only; band_degenerate flag at src/mcp/tools/evaluation_tools.cpp:317; no MG id found in mg.txt or backlog.md
- R-IDEA-6441 (partly done): Human DAW import check of production exports (Ableton Live 12 procedure and record form); the owner record is still pending_human_validation, with a REAPER import observed and an automated Ableton attempt that imported nothing. MG-295 pass but .autonomy/evidence/MG-295/daw-import-record.json status pending_human_validation (daw-import-checklist.md:8); scripted REAPER host qualification ledgered as MG-1088..MG-1091 pending
- R-IDEA-6459 (partly done): DAW import checked only in REAPER 7.86; other DAWs not checked. MG-104 pass, MG-295 pass (REAPER import observed); scripted DAW qualification MG-1088..MG-1091 pending
- R-IDEA-6460 (partly done): Several performance design targets missed, measured on one development host only. MG-289 pass (profiling); misses listed in docs/lab/engineering/release/release-readiness.md; no follow-up id found
- R-IDEA-6470 (partly done): Guided arm does not beat random mutation on most seeds of the synthetic reference fixture; no significance test claimed (open question whether critic guidance helps). MG-281 run log; test asserts only the mean ordering (TestCriticGuided::guidedBeatsRandomOnReferenceFixture); critic ablation is now a studio lab command for later experiments
- R-IDEA-6514 (partly done): Resume paused research review items REV-03, REV-12, REV-15, REV-16 and the post-run REV items after REV-17. REV work paused by owner (research-lead.md:81); REV items not found as RP ids in rp.txt; REV10 handoff feeds MG-1103 pending (docs/lab/engineering/backlog.md:466)
- R-IDEA-6522 (partly done): During and after the runs: keep counts by support, null, contrary, not_estimable, not_run, census and by_construction, record effect/CI/MDE and raw and adjusted p, all missing arms and deviations, reproduce the pack and report mismatches rather than overwrite, keep exploratory results separate. frozen v2 decision rules docs/lab/paper/v2/decision-rules.md and deviation log in place; runs of record still in progress (RP-031 in_progress); results not read per brief
- R-IDEA-6523 (partly done): Steering 1C: frame the paper as a hybrid AI/procedural symbolic architecture (LLM plan, deterministic realisation, validation, tool grounding, controlled revision), claiming only measured benefits and citing prior art for plan-first and deterministic generation. narrative direction recorded; Paper v2 waits on the evidence pack (runs in progress); readiness report row at docs/lab/agents/readiness/mg-769-readiness.md:56
- R-IDEA-6526 (partly done): Steering 4B: matched-budget LLM comparisons belong to Round 7 as a separately registered powered study; RP-031 is feasibility only. study sketch S2 with one resource-matching policy in docs/lab/round7/study-draft.md:7-28 (NOT ACTIVATED); no id
- R-IDEA-6528 (partly done): Steering 6B: keep all 20 claims and 80 reasons but fix a 4-6 claim core narrative (C01/C02/C05/C06/C13/C20) before results, with C04 kept as an open question and full appendix traceability. fixed subset recorded before results (docs/lab/agents/readiness/mg-769-readiness.md:56, docs/lab/paper/v2/README.md); manuscript not yet written from results
- R-IDEA-6530 (partly done): Steering 8C: reproduce the frozen baseline on an independent physical host, then on a supported alternate toolchain/OS as separately labelled portability work, comparing canonical events and manifests under a prospective comparison. Linux and macOS CI exist (.github/workflows/linux-ci.yml, macos-ci.yml); the reproduction ladder W, WSL, then independent host is backlog row 28 OPP-19 "after evidence" (docs/lab/engineering/backlog.md:163)
- R-IDEA-6532 (partly done): Steering 10B: album-level composition is a secondary contribution, reported only as registered computational structural results, never subjective album coherence. direction recorded; Round 7 album study S8 drafted in docs/lab/round7/study-draft.md:26-28 (not activated); results pending
- R-IDEA-6534 (partly done): Steering 12B / Phase E: a mechanism-first Round 7 design (causal ablations, budget-matched comparisons, evaluator independence, reproducibility) drafted by research, with engineering seams and PM cost options, activation and funding left to the owner. docs/lab/round7/study-draft.md (research 2026-12-06, updated 12-08, NOT ACTIVATED) with sample-size and cost alternatives and engineering items; no ids; Round 8 plan took over the active round
- R-IDEA-6539 (partly done): Per-entry readiness priorities: E02 tied/zero counts, E03 ENERGY on non-R6-004 fixtures, E17 scope and planted refusal, E29 seed-sensitivity census, E43 power limits, E47/48 independent fault labels, E51/52 excluded arm, E59 composite parity, E64 format-loss rule locked first, E26/E39 grading modifiers. blockers MG-894, MG-895, MG-897, MG-890, MG-891 pass; rows answered in docs/lab/agents/readiness/mg-769-readiness.md:46-57; run-time items depend on runs in progress
- R-IDEA-6542 (partly done): Round 7 study 1: plan-first vs direct notes (direct notes, MGL plus deterministic engines, engines only) on independently specified constraint adherence, with equal repair allowance. sketch S1 in docs/lab/round7/study-draft.md:17-28 (NOT ACTIVATED); direct-notes arm with its own validator listed as an engineering need at :74; no id
- R-IDEA-6543 (partly done): Round 7 study 2: single generalist vs role-based coordinated agents vs equal-budget independent roles, matched on model, context, tokens and tools. sketch S2 in docs/lab/round7/study-draft.md:17-28 (NOT ACTIVATED); matched-budget accounting per role listed at :75; no id
- R-IDEA-6544 (partly done): Round 7 study 3: tool grounding (no tools, supplied facts, interactive tools) on blinded planted fault localization and repair. sketch S3 in docs/lab/round7/study-draft.md (NOT ACTIVATED); fault-planting harness listed at :76; role tool sets exist (MG-611 pass)
- R-IDEA-6545 (partly done): Round 7 study 4: how much plans versus seeds control output (variance share by plan, seed, interaction, with engine-family strata). sketch S4 in docs/lab/round7/study-draft.md (NOT ACTIVATED); E44 engine-family factor MG-897 pass
- R-IDEA-6546 (partly done): Round 7 study 5: located repair vs equal-budget best-of-N resampling on prospectively selected seed-sensitive briefs (E29 follow-up). sketch S5 in docs/lab/round7/study-draft.md (NOT ACTIVATED); located repair and resample strategies MG-682 pass; E29 matched-compute entry MG-787 pending
- R-IDEA-6548 (partly done): Round 7 study 7: flat vs hierarchical vs explicit-arrangement planning for full-song structure, without structural leakage via section tags. listed as S7 in docs/lab/round7/study-draft.md:28, scheduled after S1-S6, not activated; no id
- R-IDEA-6549 (partly done): Round 7 study 8: shared album plans (independent plans vs shared bible vs bible minus motif/arc) controlling cross-track properties. listed as S8 in docs/lab/round7/study-draft.md:28, not activated; no id
- R-IDEA-6551 (partly done): Round 7 design rules: small justified primary set with a frozen multiplicity registry, one predeclared resource-matching policy, simulated power from pilot data, intention-to-treat with failed cells, brief/album as the independent unit, strong deterministic baselines, objective fixture selection before sealed evaluation. adopted as "Common rules for every study" in docs/lab/round7/study-draft.md:7-15; not activated
- R-IDEA-6552 (missing): Publication strategy: Paper v2 on architecture and transparent offline evaluation; later separate papers on matched-budget multi-agent composition, independent symbolic evaluation and hierarchical song/album planning only if results justify. no later-paper plan beyond this proposal found (Paper v2 in progress; follow-up papers not planned in rp.txt)
- R-IDEA-6594 (missing): Gap: the GM percussion key table was never verified against the official General MIDI page (S086); no verification is claimed. stated limitation; no RP or MG id for verifying the GM table found (grep rp.txt, mg.txt)
- R-IDEA-6650 (missing): Calibrate metric bands for single tracks or roles, since whole-arrangement bands do not fit a lone lead, bass or drum line. calibration is per style only (include/midigenesis/analysis/calibration.h has no role or track split); no ledger id (searched mg.txt "calibrat")

## Documentation

- R-IDEA-6027 (partly done): Add the missing standard project files: CHANGELOG.md, SECURITY.md, CODE_OF_CONDUCT, issue/PR templates and CODEOWNERS (CONTRIBUTING.md already proposed). CONTRIBUTING.md exists; CHANGELOG.md, SECURITY.md, CODE_OF_CONDUCT.md, .github/CODEOWNERS and PR templates absent at 456df5f31; no ledger id or backlog row (searched backlog.md and ledger titles)
- R-IDEA-6028 (missing): Renumber the Round 3 workspace ADR (round3/adr/0001) as ADR 0009 beside the product ADRs to end the duplicate ADR 0001. no 0009 ADR; product ADRs now under docs/lab/reference/architecture/adr (0001..0008); no ledger id (searched "ADR" in ledger titles: only MG-317)
- R-IDEA-6029 (partly done): Fix the ten stale or contradictory statements found in kept docs (round status, build.md test counts, MG-609 screenshot, daw import pending text, role tool cap 20 vs 16). pages trimmed or moved by RP-186; still open at 456df5f31: src/export/production_midi.cpp:602,620 write "pending human validation"; role_tools.h:26 kMaxRoleTools = 16 while CLAUDE.md says at most 20
- R-IDEA-6033 (missing): Unified documentation library of 11 volumes rendered with Sphinx, MyST and Sphinx-Needs (arc42, ADRs, Diataxis). parked: CLAUDE.md owner 2026-12-10 parks the docs system until after the next release candidate; docs/lab/engineering/backlog.md:342 and 597 list proposed handles DV-01..DV-12 only (no MG id); Round 8 crosswalk retired Sphinx (docs/lab/engineering/backlog.md:2138-2140)
- R-IDEA-6037 (missing): Optional Doxygen/Breathe evaluation for API reference. no Doxygen config or backlog row (searched backlog.md, ledger titles)
- R-IDEA-6140 (missing): Guide does not cover the per-edit undo changes of the MG-342 amendment. MG-342 pass, MG-379 pass exist but ai-composer.md:264 states they are not covered; no doc-update id found in mg.txt
- R-IDEA-6182 (missing): ADR R3-0001 still marked Proposed though implemented and enforced through ADR 0008. no id or backlog row updating the ADR status found (grep backlog.md for 'R3-0001')
- R-IDEA-6226 (missing): Add the roll keys K, J and Ctrl+Shift+D (scale guide, chord guide, drum-lane view) to the keyboard map, which does not list them yet. docs/lab/engineering/rounds/round3/ux/keyboard.md at 456df5f31 has no Ctrl+Shift+D or guide rows (grep); no ledger id found
- R-IDEA-6273 (partly done): Native screenshot capture run for the Round 4 screens (start screen, Connect Claude dialog, review screens and refreshed composer tabs); the capture tool exists but the run has not been made and waits for the owner. MG-609 pass (tool); only docs/guides/images/native-20261201T215711Z exists at 456df5f31 (git ls-tree), so the run is not done; no separate id for the run found
- R-IDEA-6386 (partly done): Headless coverage for 34 audit rows still marked planned under R6-063 (remote-provider consent, key loading, payload inspector, hand-off, resend) and R6-069 (guided export, production MIDI, MusicXML and audio-preview export, evaluate.metrics, metrics.catalog), which the passed features did not cover. MG-685 pass and MG-691 pass (round6-plan.md:311-315, 351-355) yet rows stay planned; parity-report.md:77-78 says the CLI cannot record remote-provider consent (studio.provider.unavailable_in_cli); no follow-up id found
- R-IDEA-6447 (missing): Update the contributor guide's platform statement: it still says native Windows x64 only and that WSL is refused, while Linux x64 and macOS arm64 were added as development platforms. CLAUDE.md platform amendments 2026-12-06 and 2026-12-07; no MG id found for this page update
- R-IDEA-6448 (partly done): Update the contributor guide's checks section: it says most repository rules are Python checks needing Python 3.10+, while they moved to mg_repo_check C++ subcommands. same paragraph (CONTRIBUTING.md:42-49) already names mg_repo_check and governance.r6_no_python_tooling; lines 28-33 still describe Python checks
- R-IDEA-6456 (missing): Update the README status block and counts: it still says Round 6 is active with 869 records and points to autocreator.md (Round 8 is the active plan), and it states 118 metrics while the registry catalog lists 124. README.md:53-59 status markers; CLAUDE.md authoritative scope names the Round 8 master plan; no MG id found for this update (status markers are checked by docs.check only for counts)
- R-IDEA-6463 (missing): README platform badge and status say native Windows x64 only although Linux x64 and macOS arm64 are development platforms. CLAUDE.md platform amendments 2026-12-06/07; no MG id found

## Process

- R-IDEA-6172 (partly done): Manual per-DAW check procedure: export reference bundle, import, verify tempo/meter/bars/tracks/markers, record evidence and mark the real-validation sub-gate. procedure documented; only REAPER recorded (MG-104 pass); other DAWs await MG-1091 pending
- R-IDEA-6218 (partly done): Threat-model alignment table checked by mg_repo_check threat-model; open threats T01 (prompt widening a plan) and T20 (hostile MGL input) still list planned mitigations owned by MG-150 / MG-159 / MG-166 in the register. MG-144 pass, MG-150 pass, MG-159 pass, MG-166 pass in mg.txt, yet threat-register.json at 456df5f31 lines 19 and 132-133 still mark those mitigations planned; register not updated
- R-IDEA-6242 (missing): Periodic re-check of the provider pages because terms change (sources last checked 2026-11-30). stated as a reader action only; no scheduled re-check id found in mg.txt or backlog.md (searched privacy notice re-check)
- R-IDEA-6498 (partly done): Take Mac work only as cherry-picks; platform/macos-arm64 is never merged into main and a new Mac branch is cut from main after the runs (sweep item 11); deleting the old branch needs a separate owner confirmation. cherry-pick rule in use; branch cut and deletion are post-experiments sweep item 11 (docs/lab/engineering/rounds/post-experiments-sweep.md); project-manager.md:71-72,88 says deletion confirmation still pending
- R-IDEA-6506 (partly done): Evidence backup: robocopy (/E, never /MIR or /PURGE) of .autonomy/evidence into the private MidiGenesis-out repo, refusing secrets, files over 90 MB and holdout or key paths, then commit and push that repo. manual PM procedure only; no repo tool (git grep robocopy at 456df5f31 finds only docs); private repo not inspected per brief
- R-IDEA-6519 (partly done): PM reconciliation and exception register: check both certificates name the same candidate, classify each finding as gate blocker, run-specific blocker, limitation or next-round proposal, record the approved candidate and freeze. section C left empty in the committed report; exception register lives in gitignored .claude/worktrees/pm/exception-register.md (not checked); superseded as a gate by OD-R8-3 (backlog.md:772)
- R-IDEA-6529 (partly done): Steering 7B: publish a transparent evaluation regardless of outcome; the six-newly-backed-reason target is reported, not a publication or pass requirement; no significance hunting. threshold reporting rule in docs/lab/paper/v2/decision-rules.md:117; publication not yet reached

## w2-paper-prose/missing.md
# Missing and partly done ideas: part w2-paper-prose

Read at commit 456df5f31. Scope: docs/lab/paper except evidence/. Status evidence is in ideas.tsv; this list groups the missing and partly done rows by theme.

## 360 analyze" in mg.txt, rp.txt, backlog.md: none

- R-IDEA-7394 (missing): Rerun the 360 unlogged X6/X7 analyze commands with logging and checked return codes grep "unlogged

## 400 USD study

- R-IDEA-7118 (missing): Build the arm-D planner path: a paid contextual scoped plan under the same locks Held until the A5 pilot (candidate-studies.md:832-833); proposed MG-1110 was reassigned to the overlap-audit tool; no id found in mg.txt
- R-IDEA-7119 (missing): Add a continuity oracle for edits: pitch-class overlap with the context, seam jump and a copy guard Held until A5 (candidate-studies.md:229-231); proposed MG-1111 now names an album route feature; MG-756 seam metrics pass are product-side
- R-IDEA-7120 (missing): Add a groove-similarity companion to the continuity oracle for drum-only scopes Not settled (candidate-studies.md:229-230); searched mg.txt for groove similarity: none
- R-IDEA-7144 (partly done): Answer the open owner readiness questions before the protocol freeze (O02-O12, O15-O17: W route, custodian, listening, registration, reviewer, scope kinds, budget activation) O01, O13, O14 decided (candidate-studies.md:868-893); rest open; RP-190 pending

## Adherence and claims

- R-IDEA-7748 (partly done): Measure-then-claim: abstain with a trace instead of unchecked output, gate critic feedback on a deterministic verifier, verify completion against workspace state rather than the model's claim MG-678 completion check and MG-674 re-check gate pass; role-result claim contract is OPP-04 only in docs/lab/engineering/rounds/round7/backlog.md:18, no MG id
- R-IDEA-7749 (missing): Brief-to-plan fidelity check with exposed sub-translations and an adherence report by number of simultaneous constraints (constraint load) merged into RP-177 OPP-16 (docs/lab/eng-support/opportunities.md:600); no MG id for constraint load in mg.txt (searched constraint load, obligation, simultaneous constraint)

## Adherence measurement

- R-IDEA-7492 (missing): Use an omitted-target baseline when scoring attainment of common defaults (e.g. 4/4) so default hits are not counted as instruction following No 'omitted'/'omitted_target' in src tools tests scripts cmake or mg.txt; MG-819 pending E65 covers non-default presets only
- R-IDEA-7493 (partly done): Show that the compiler sets bar-duration and length bookkeeping by construction (claimed but untested against LLMs writing notes) MG-668 pass adherence (length, sections); MG-783 pending E02 plan ablation; direct LLM-notes comparison dropped with CS-3 (candidate-studies.md:563)

## Agent design

- R-IDEA-7689 (missing): Test a budget-matched single agent following the same role partition against separate specialised agents searched mg.txt, rp.txt, backlog.md for single agent / multi-agent / role partition: none

## Agent effectiveness

- R-IDEA-7152 (missing): Experiment measuring whether role-based LLM agents compose better than a single agent or the procedural path at matched budget (C04, named Round 7 priority 2) no MG/RP experiment id found (rp.txt C04 rows RP-050..053, RP-121, RP-141 are literature or red team only; backlog.md has no matched-budget agent study)

## Agent roles study

- R-IDEA-7836 (missing): Blocked-roles arm with a declared resource vector (thinking and total tokens, cost, latency, samples, tool calls) against a sampled single-agent baseline; check reviewer-role gatekeeping no id; searched resource vector, single-agent, blocked roles; MG-286 matched budgets is a different comparison

## ai_disclosure" src/midi src/export: none; no id in mg.txt or backlog.md

- R-IDEA-7399 (missing): Write AI-involvement marks into the MIDI and MusicXML exports, which have fields for them git grep "involvement

## Album evaluation

- R-IDEA-7359 (partly done): Check the album palette and harmonic signature (stored but never checked) and allow user-chosen arc templates instead of one fixed template Palette check status written in src/cli/studio/studio_album_export.cpp:629; arc template named per album (ws_cli.cpp:1043); no evidence of a harmonic-signature check or user-defined templates

## Album layer

- R-IDEA-7713 (partly done): Album layer should check palette and near-duplicates, not only motif recurrence, arc, tempo and keys near-duplicates MG-746 (pass); palette check: none found in mg.txt

## Album planning

- R-IDEA-7475 (partly done): Album: a cross-track link command and a held-out cross-track link primary so the shared-bible vs independent-songs contrast is estimable; measure motif-link false positives on independent tracks MG-788 pending (E31 album coherence); MG-702 pass (album arc and order profiles); docs/lab/paper/assertionoutline.md:938 records no link command in RC1

## Archive transfer

- R-IDEA-7439 (partly done): Archive transfer test: CI export, local import and hash comparison of the restored score, then a second machine and another app version MG-567 pass archive portability (clean path/machine), MG-356 pass archive roundtrip; second app version and CI hash test not found

## Artifact packaging

- R-IDEA-7591 (partly done): Packaging fixes before any paper package: clean 1,412 C:/GIT path lines, add the W3C notice for xml.xsd, optional note that Qt doc stubs are project-written W3C notice and Qt-stub note placed in MG-1094 (backlog.md:2385, FB-034); no id for the path clean-up
- R-IDEA-7604 (partly done): Full licence and privacy review: missing licence fields (items 1-4), MIDI Association documents (7), provider terms per key (8) quick public-artifact scan done (reviews.md:885-890, 45e8b3f1d) and REV-15 manifest; no id for items 1-4, 7, 8 (searched backlog.md for licence field, MIDI Association)

## Artifact readiness

- R-IDEA-7395 (partly done): Make the artifact ready: persistent identifier, outputs under version control, X8 in the manifest with relative paths, X4 command line filled, compiler version recorded, a manifest generator and a per-class licence statement Compiler version recorded per build (MG-645 pass); evidence bundle MG-910 pass, MG-791 pending; no persistent identifier or licence statement id found

## Bibliography accuracy

- R-IDEA-7577 (partly done): Verify venues and versions of record for preprints and proceedings still marked "venue not verified", "not resolved here" or "not cross-checked" in the bibliography RP-180 done (citation-health versions of record via docs/lab/paper/tools/citation_health.py); the bib notes at these lines remain open
- R-IDEA-7578 (missing): Check the cited ablation numbers against the paywalled IEEE eIT 2026 version (numbers were taken from the longer arXiv v1) no item in rp.txt, mg.txt or backlog.md
- R-IDEA-7579 (missing): Read the extended Music & Science 2024 journal article (doi:10.1177/20592043241234758) that a publisher bot check blocked, and update the citation if it supersedes the preprint no item in rp.txt, mg.txt or backlog.md
- R-IDEA-7580 (partly done): Confirm venues taken only from arXiv comments or headers ("per arXiv comment") against the venue proceedings RP-180 citation health covered versions of record; the bib still marks these venues as arXiv-sourced

## Blocked provider arms

- R-IDEA-7311 (missing): CS-3 plan-first vs direct-notes matched comparison (same briefs, models, call budget, same checks incl. rerank/repair); needs a direct-notes arm and validator rejected for inclusion in the 400 USD study (docs/lab/paper/manuscript.md:1674); no MG/RP id found (grep direct.notes in mg.txt, rp.txt, backlog.md: 0)
- R-IDEA-7314 (partly done): CS-6 tool grounding: do read-only tools help locate planted musical faults vs no tools or pasted facts; blindly labelled analyzer-grounded critiques as falsifier offline planted-fault recall MG-803 pending (E47); paid tool-grounded diagnosis arm has no id
- R-IDEA-7315 (partly done): CS-7 roles vs a budget-matched single agent following the same role partition RC1 paid supplement arm C vs D is the only registered matched contrast; confirmatory roles study rejected over cap (docs/lab/paper/manuscript.md:1678); no further id
- R-IDEA-7338 (partly done): Pin model snapshots rather than aliases; matched Claude-Qwen comparison with pinned versions and several runs per cell; test local Qwen repeatability under fixed settings MG-657 pass (pinned model id); no id for matched model comparison or Qwen repeatability (grep qwen.*determin: 0 in mg.txt)

## Boundary realisation

- R-IDEA-7412 (partly done): Check that engine content responds to section position (cadences, long notes, tonic at phrase ends) in the plan-plus-engines system MG-621 pass fixes cadence target placement; MG-784 E03 X3b parameter adherence pending; no position-response measurement of phrase-end tonic or long-note placement found

## Brief adherence

- R-IDEA-7353 (partly done): Score realised (not declared) attributes and requested sections and chords; check SeraEdit and M6(GPT)3 against their versions of record MG-923 pass (studio lab attributes); RP-215 pending (declared vs realised structure); versions-of-record check has no id

## Budget and spend safety

- R-IDEA-7453 (missing): Compare fixed per-role shares with adaptive per-turn allocation no MG/backlog hit for adaptive allocation; MG-678 checks plans against fixed shares only

## Budget bounds

- R-IDEA-7839 (missing): Acceptance test: ratio of provider-reported input tokens to the preflight input estimate over recorded calls (pass if none exceeds 1.0) estimateInputTokensUpperBound src/ai/keys/budget.cpp:79-90; MG-463 shows reported vs estimated usage but no ratio test; no id found
- R-IDEA-7840 (partly done): Price worst-case preflight at the cache-write rate when caching can occur cacheWritePerMTok used in charging src/ai/keys/budget.cpp:57-66; preflight worst case uses input/output only (budget.cpp:97-100)
- R-IDEA-7841 (missing): Report how often and by how much the overrun flag fires, and recheck the cap including in-flight overruns no id; searched overrun in mg.txt/backlog; MG-485 records actual vs estimated usage only

## Budget control

- R-IDEA-7535 (missing): Force an answer at the token cap (budget forcing) or state the reservation's stopping rule, instead of plain truncation that charges unfinished work git grep budget.forc: none; no MG/RP id (searched mg.txt: budget forcing, stopping rule)
- R-IDEA-7536 (missing): Estimate reply length before dispatch to narrow the worst-case reservation, which over-reserves and may refuse work that would fit no length-prediction id or code (mg.txt: length predict; git grep estimate length)
- R-IDEA-7537 (partly done): Make per-role budgets interaction-aware and work-conserving: check before a multi-call step starts and bound waiting, not only fixed per-role shares MG-485 pass per-role reservations; tests/core/CMakeLists.txt:571 role share check; gap: no interaction-aware or work-conserving sharing (git grep work.conserving: none)

## budget-matched

- R-IDEA-7355 (missing): Run RQ04: role agents vs a budget-matched single agent following the same role partition, plus uncoordinated-role baselines, measuring coordination between parts, ideally with more than 9 of the 20 roles running grep "single agent

## budget-matched|role partition|multi-agent" in mg.txt finds none (MG-788 E31 compares album routes only)|Multi-agent evaluation

- R-IDEA-7421 (missing): Test separate role agents against a budget-matched single agent following the same role partition, measuring cross-part coordination (onset alignment against shuffled pairing, pitch-range overlap) and whether validation plus lock/revision checks make a plan coordinate parallel tracks no MG/RP id; grep "single agent

## Candidate ranking

- R-IDEA-7461 (partly done): Experiment: how often objective values are unknown per pool and whether ranking changes when unknowns are treated explicitly rather than averaged over known objectives MG-647 pass adds an unknown policy; no experiment id found measuring unknown frequency or ranking change

## Check soundness

- R-IDEA-7486 (partly done): Keep loop checks sound and out of the reviser's reach (hidden or uneditable), and never use a same-model in-loop LLM judge as the check Checks are deterministic code outside agent reach; MG-631 pass two-order judge; gap: no rule or test forbidding a same-family judge in a loop; fault-planting harness outside agent reach listed only as CS-6/CS-8 engineering (candidate-studies.md:584)
- R-IDEA-7496 (partly done): Check global musical invariants after a local revision, since locally valid edits can break piece-wide properties MG-674 pass re-checks every previously satisfied brief constraint before commit; gap: no general piece-wide invariant checker beyond brief constraints
- R-IDEA-7497 (partly done): Claim soundness only for MGL validation and lock checks; metric guards can drive a loop toward their own defect Scoping wording in the paper; MG-622 pass anti-gaming guards; no explicit guard-soundness test found

## Citation audit

- R-IDEA-7737 (partly done): Next audit: the 2026-12-07 full-text audit plan supersedes this re-read plan written at docs/lab/research-review.md:459 with completion gates at :563; research-review.md:34 says it remains unfinished; no RP id found in rp.txt

## Citation checks

- R-IDEA-7642 (partly done): Check SeraEdit numbers against the SoftwareX version of record and M6(GPT)3 against its IEEE version reference now names SoftwareX but says read from the R1 deposit (manuscript.md:1816); numbers not re-checked
- R-IDEA-7649 (missing): Rename the bibliography key jr2016further for Hajic et al. 2016 still at docs/lab/paper/bibliography.bib:3197
- R-IDEA-7651 (partly done): Re-check the Jaques et al. 2017 citation for "a proxy can rise while the target falls" once C13 closes C13 closed (RP-130 done); manuscript.md:898 now cites Gao et al. with Jaques; no recorded re-check
- R-IDEA-7652 (partly done): Add counted links for uncited concessions (Llama-3.1-8B GSM8K tool study; CooperBench, Tran and Kiela, OneFlow) to the bibliography CooperBench in bibliography.bib:1422; others not checked

## Citation register checks

- R-IDEA-7874 (partly done): Enforce an explicit boolean music_domain label on every source-register link (75 audit defects were null labels or the string 'symbolic') RP-176 fixer set booleans per link (FIXER-BRIEF.md:34) and reread_audit.py:217-222 checks the audit file's recorded value is a bool; no register-side check found (git grep music_domain over docs/lab/paper/tools build_sources.py/integrate.py/citation_health.py and src tools tests scripts: none)
- R-IDEA-7877 (partly done): Record the version actually read (arXiv vN, author manuscript, proceedings copy) separately from the version of record, and check it against the cached file (23 identity defects: version, title, author order, venue) RP-176 applied the per-link fixes; RP-180 citation_health.py:233-243 and :316 match records to OpenAlex versions of record by surname+title; no automatic check that the version label matches the cached file

## Citation tooling

- R-IDEA-7006 (partly done): Replace the Python generators integrate.py and build_sources.py with a native C++ tool that also renders assertionoutline.md after the cut Checks already native (MG-663, MG-854 pass); generators still Python; R8F36 handle in backlog.md:1325-1331 and MG-1116 pending (citations check sources); no id names the port
- R-IDEA-7576 (missing): Clean register metadata: 35 works show "Anon ()" with authors folded into the title, SeraEdit appears as two works, and the repository experiment X7 is listed as a literature work; parse authors and merge or separate such records in the generator build_sources.py:401,499,607 builds authors from bib/OpenAlex only; no item in rp.txt, mg.txt or backlog.md
- R-IDEA-7675 (missing): Close PDF cache gaps (52 not cached, 20 hash not found, 24 name only) and stop recording a worktree-specific cache root (.claude/worktrees/research-paper/out/paper-cache) no RP or MG id for cache completion or a portable cache root (searched rp.txt, mg.txt for cache)
- R-IDEA-7677 (missing): Get a Semantic Scholar API key for citation chaining (unauthenticated pool returns 429) fallback to OpenAlex was used; key creation needs owner approval; no id found
- R-IDEA-7678 (partly done): Citation-health follow-ups: resolve the 2 version-of-record needs-check works, look up the 21 works not looked up, and cite versions of record where found docs/lab/paper/tools/citation_health.py and RP-180 (done) produced the data; open items remain in the summary
- R-IDEA-7680 (missing): Automated independence check that flags counted links for one reason sharing authors (a shared senior author was found by hand) docs/lab/paper/tools/integrate.py and build_sources.py merge independent review verdicts but have no author-overlap check (searched for independen/author overlap)
- R-IDEA-7695 (partly done): Confirm the OpenAlex identity of three C05 contrary works RP-180 (done) gathered OpenAlex citation-health data for every cited work; the node still lists it pending
- R-IDEA-7831 (partly done): Fix oa.py console output so billed calls are not lost to cp1252 UnicodeEncodeError under python -I (force UTF-8 output or save before printing) workaround python -I -X utf8 documented; git grep finds no stdout reconfigure in docs/lab/paper/tools/oa.py at 456df5f31
- R-IDEA-7876 (missing): Make the manuscript citation matcher skip co-author surname hits inside other works' reference entries and table cells (61 false_match verdicts from surname+year matching) docs/lab/paper/tools/reread_audit.py:11 and :102-123 still match any surname within 40 characters of the year; no reference-section or first-author-position filter; no RP/MG id found in rp.txt/mg.txt/backlog.md
- R-IDEA-7878 (missing): Cross-check each manuscript reference-list entry against its register record (title version, author order and given names, arXiv id, venue) no tool parses the manuscript reference list against the register (git grep 'reference entr|## references' over docs/lab/paper/tools: none); the 7 reference defects were fixed by hand under RP-176

## CLI controls

- R-IDEA-7670 (missing): Add metre and duration flags to structured generate so every brief constraint can be stated explicitly (X2 could only score them in the prose arm) src/cli/main.cpp:90 generate usage has --tempo and --key but no metre or duration option; no mg.txt row found for a generate metre/duration flag

## Compiler correctness

- R-IDEA-7408 (partly done): Independently check that the compiler sets the fields it encodes (key, metre, tempo, chords, bar bookkeeping) at note level, not only in headers MG-798 E41 pending metamorphic census of engines and analyzers; MG-783 E02 pending; no dedicated compiler-correctness oracle found

## Completion checking

- R-IDEA-7540 (partly done): Check completion against state or the trajectory (evidence-linked status) rather than trusting a normal stop reason or the model's own completion claim tools/evidence/entries/e14.cpp:326 requested-form completion check (form_check); structural validation and approval; gap: no evidence-linked check of normally ended but incomplete replies

## Compute accounting

- R-IDEA-7859 (partly done): Report input and output tokens per accepted plan and per repair turn from recorded runs, and state that energy was not measured MG-463 cost and token view pass (per attempt); no per-plan/per-repair token report or id found

## Confirmatory study design

- R-IDEA-7228 (missing): Name model and effort as fixed scope in titles and claims, or add a second model or effort level as a pre-registered factor crossed within briefs with its own power estimate no RP or MG id; searched rp.txt, mg.txt and backlog.md for second model / effort factor
- R-IDEA-7232 (missing): One frozen build for every arm; one key with enough funds checked before the first send, or keys assigned at random to rows; any unavoidable switch only at a pre-set block boundary recorded as a planned stratum no id; searched backlog.md and rp.txt for key at random / planned stratum
- R-IDEA-7234 (partly done): Fund every planned row in advance with a per-arm margin at worst-case booking rather than measured cost worst-case W from --dry-run and C = S + min(W, room) per send exist (rc1-methods-draft.md:299-305); no up-front per-arm funding check
- R-IDEA-7235 (missing): Pre-register the missing-data rule and a bounds analysis (all missing rows as failures, then as successes) beside the primary no id; searched rp.txt, mg.txt, backlog.md for bounds analysis
- R-IDEA-7236 (partly done): Register separately how model failures and operational losses are scored (instead of ITT zero for both) RP-031 tables T2b and T4b disclose non-model zeros (rc1-methods-draft.md:268-270); no separate scoring rule registered for a future study
- R-IDEA-7238 (partly done): Pre-register a rerun rule and a cap on reruns per arm, keep reruns in the same block as the original, report attempt counts per arm beside the outcome rerun rules written once in rc1-operational-rules.md (sections 2-5) and attempt lists required; no per-arm rerun cap or same-block rule

## Consent

- R-IDEA-7443 (missing): Consent should record whether the person holds rights to send the material (imported or third-party tracks), not only agreement to send no id found (grep "rights" in mg.txt: only SoundFont/XSD/MIDI starter rights)

## constrained decoding" in mg.txt/rp.txt finds only MGL grammar publication (MG-724) and fuzzing (MG-726)|Plan language validation

- R-IDEA-7406 (missing): Compare grammar-constrained decoding with post-hoc MGL validation (how many failed cells it would prevent) no MG/RP id; grep "grammar

## Copyright and provenance

- R-IDEA-7785 (missing): Offline memorisation screen of the 137 model-written THEME/MOTIF sequences against public-domain tune corpora, collection and cutoff fixed in advance (lower bound only) No memoris/regurgit hit in mg.txt, rp.txt or backlog.md; no screen code beyond screenOriginality (src/analysis/analysis.cpp:621)
- R-IDEA-7786 (missing): Extend the RQ19 reference-overlap evaluation with a commonness-weighted baseline, an adjudicated-case set and a precision-weighted operating point, not only synthetic controls screenOriginality is still an unweighted share (src/analysis/analysis.cpp:621); no commonness hit in ledgers, backlog or code
- R-IDEA-7819 (partly done): Per-class licence statement before release: MIT code, provider output terms for model-written plans and MIDI, SoundFont licences MG-133 License release audit (pass) covers weights, datasets and SoundFonts; no statement for model-written outputs found
- R-IDEA-7820 (partly done): Rename originality screening to reference-overlap screening, including code names and diagnostics Manuscript renamed (answers-H2.md:63-64); code still screenOriginality and originality.* (include/midigenesis/analysis/analysis.h:94; src/analysis/analysis.cpp:616)
- R-IDEA-7821 (partly done): Guard that a similarity screen is never used as a revision-loop target Stated in the C06 claim (answers-H2.md:17); no loop used the screen at the pin; no guard test found

## Cost accounting

- R-IDEA-7348 (partly done): Per-send reconciliation of booked vs billed cost to close the unreconciled gap between shares and the key ring RP-238 pending (RC1 cost-baseline receipt); no item names the per-send list
- R-IDEA-7349 (partly done): Cost and energy accounting for the LLM stage, and a novelty/surprise measure to balance selection toward typical output MG-833 pass (spend records); MG-764 pass (diversity-preserving selection), MG-267 novelty ratio; energy accounting and selection-pressure measure missing
- R-IDEA-7531 (missing): Normalise usage per task, not per token, and label token and hidden-reasoning counts as provider-reported in cost records no per-task usage normalisation or provider-reported label found (git grep per.task usage in src; mg.txt search)

## Crash recovery

- R-IDEA-7435 (partly done): Crash-test the commit path beyond process kills: power loss, failed fsync, kill over real histories MG-351, MG-558..562 pass (process kills, simulated write failure); MG-773 E08 pending; no power-cut or failed-fsync test

## Creativity evaluation

- R-IDEA-7812 (partly done): Report an untypicality or novelty diagnostic (distance from the genre band) beside the typicality guards, labelled as a diagnostic Novelty search exists (include/midigenesis/evolution/diversity_search.h:4-5) and boundary novelty curves (metric_registry.h:282); no untypicality-against-band diagnostic reported beside guards; no id
- R-IDEA-7813 (missing): Set the recurrence upper bound per style from a human corpus (extended repetition is idiomatic in dance styles) No per-style recurrence bound found (git grep recurrence bound/max in src); no id
- R-IDEA-7816 (missing): Check per-section track activity (MUTE, per-section IN, DENSITY) of plans against a human reference as arrangement targets No MG/RP id or backlog row found
- R-IDEA-7817 (partly done): Define multitrack coordination by onset alignment between parts against a shuffled-pairing reference and pitch-range overlap Onset alignment metric src/analysis/metric_groove.cpp:3; shuffled-pairing scoring missing (tools/evidence/entries/e43.cpp:88)
- R-IDEA-7818 (missing): First-person practice account (one composer, one stated brief, the session record) as a computational-creativity evidence form No id; may conflict with the project's no-human-evidence rule (CLAUDE.md Round 3 rules), not decided

## Cultural scope

- R-IDEA-7856 (partly done): State and expose the cultural and tuning scope: which genres and metrics presuppose 12-TET, functional tonality or a regular metre (per-metric flag in the catalogue) scope stated in claim files and manuscript (manuscript.md:1530); no per-metric assumption flag in the metric catalogue (git grep assumption in src/analysis empty)

## Custody tooling

- R-IDEA-7279 (partly done): No studio or mg_evidence command re-checks a kept-songs index.csv against file sha256 on the frozen build; research used cmake -E sha256sum real_validation --keep-copy has a verify pass (tests/tools/real_validation.cpp:75-77); tools/evidence/equiv_compare.cpp:392 compares index.csv between runs; no standalone index verify command
- R-IDEA-7280 (partly done): Hash the executable before each paid or offline invocation and refuse on mismatch (rv2.sh), plus whole bin-root re-hash at each block end done in research wrapper rv2.sh outside the repo (no hit for rv2.sh in scripts tools tests); evidence.py:889 records binary_sha256 for builds

## DAW interchange

- R-IDEA-7810 (partly done): Plan articulation, continuous controllers and per-note expression (MPE, MIDI 2.0) as settable and measured parameters MGL patches compile ARTICULATION, CC and BEND (MG-155 pass; answers-H3.md:31-33); MG-1064 pending (dynamics curve and articulation); no MPE or MIDI 2.0 hit in code or ledgers
- R-IDEA-7824 (partly done): Bridge to a DAW (plug-in or project-format export) since MidiGenesis runs outside any DAW REAPER import runner cmake/owner/reaper_import.cmake:1 (MG-865); MG-104 DAW compatibility; no plug-in or project-format bridge

## Detector calibration

- R-IDEA-7560 (partly done): Report the duplication and originality screen's detector, detection floor and operating point, and measure its error on adjudicated real cases, not synthetic controls only MG-770 pending (E04 calibrates the originality screen on planted cases); MG-746 pass album guard; gap: no adjudicated real-case set or stated operating point

## determinis" for Qwen/LM Studio in mg.txt, rp.txt, backlog.md: only MG-1009 (engine baseline)

- R-IDEA-7392 (missing): Test whether the local Qwen path repeats its outputs under fixed hardware, software and settings grep "repeatab

## Determinism

- R-IDEA-7341 (missing): Test that edits to other track-section cells leave a cell's random substream unchanged MG-019 pass specifies substreams; git grep substream in tests: only tool-result field lists
- R-IDEA-7343 (partly done): Portable math for seeded generation so determinism holds across C runtime versions (no libm transcendental calls in generators) src/CMakeLists.txt:90 (no FMA contraction, portable_math); backlog.md:2383 FB-017 -> MG-1094 pending
- R-IDEA-7436 (missing): Test that per-cell MGL random substreams keep other cells unchanged after a one-cell edit, and document effects of renaming or inserting bars src/mgl/compiler.cpp:415 keys substreams by track and section name; no test found (git grep substream in tests)

## direct-notes

- R-IDEA-7354 (partly done): Run the RQ01 arm: direct-notation LLM vs MGL plan plus engines vs engines only, with matched briefs, budgets, model versions and repair turns, using the existing direct-notes path Only the recorded-plan vs parser-only re-measurement is ledgered (MG-812 E57 pending); no direct-notes arm id found (grep "direct notes

## Durability testing

- R-IDEA-7502 (partly done): Crash-consistency testing beyond process kill: failed fsync and its retry semantics, drive-cache flush, crashes mid-operation MG-351 pass simulated write failure incl. flush step (src/platform/platform_windows.cpp:373; platform_posix.cpp:257); MG-558..562 kill tests; MG-789 pending pipeline journal; gap: fsync-error retry, device cache, mid-op crashes

## Edit contracts

- R-IDEA-7430 (partly done): Locks are bound by host, not an authenticated person: the command line acts as the person and can clear a lock and change the unit; fix after the pin src/cli/studio/studio_edit.cpp:628 command line clears a lock only with --allow-lock-override; no person authentication found
- R-IDEA-7432 (partly done): Finer stale check over declared dependencies (a part against the harmony it was written for) instead of only the whole branch head MG-364 pass invalidates tasks/proposals when upstream harmony/motif/lock changes; no commit-time declared-dependency check found
- R-IDEA-7693 (missing): Test persistent user locks and unlocked-material scope checks searched mg.txt for persistent lock / user lock / scope check: only MG-1130 (paid-run scope checks, unrelated)
- R-IDEA-7844 (partly done): Locks bind roles not authenticated callers: any CLI caller acts as the person and can unlock then edit; make unlock a guarded lock-only commit and separate agent shell use src/workspace/service.cpp:588-593 lock_change may change only locks (RP-179 C07 #6); CLI still hostActor(Host::Cli) as person (src/cli_ws/ws_cli.cpp:1145)

## Engine correctness

- R-IDEA-7328 (partly done): Engines emit same-pitch overlapping notes: stop emitting them at source, count MIDI export rewrites, make decompile lossless MG-665 pass (lossless decompile, src/mgl/decompiler.cpp:44); src/cli/studio/studio_commands.cpp:86 (MG-891 rewrite count); engine-side emission not fixed (backlog.md:903 collision reproduction)

## Engine fidelity

- R-IDEA-7374 (partly done): Stop engines from emitting same-pitch overlapping notes (in 22 of 24 projects) and compute a per-engine breakdown, rather than only reporting or relaning them MG-665 pass (overflow lanes in decompile); MG-648 and MG-830 pass (export reports); backlog.md:1488 R8F11-AC03; git grep "same-pitch overlap" src/generators: no engine-side fix
- R-IDEA-7376 (partly done): Parameter integrity: warn on fractional integer parameters, remove the drum energy dead zone, and state each parameter's effective levels to the plan author MG-653 pass (src/generators/rhythm_arrangement.cpp:105; catalog.cpp:392); no evidence that effective levels are given to the plan prompt

## Evaluation layer

- R-IDEA-7400 (partly done): Add a novelty measure to balance the typicality pull of guard bands, the reviser and ranking, and a long-range structure measure on realised plans against a human reference Novelty metrics exist (MG-267, MG-279 pass) and a form score (MG-920 pass); no balance rule or human-reference comparison id found

## Evaluation statistics

- R-IDEA-7754 (partly done): Report seed spread and sample budget with interval estimates for every engine or metric comparison MG-667 seed variance pass; set-versus-set and noise-aware compare are OPP-07/OPP-25 in round7/backlog.md:21, no MG id
- R-IDEA-7775 (missing): Cross-part metrics with a shuffled-pairing baseline merged into OPP-07 (docs/lab/eng-support/opportunities.md:1185), round7/backlog.md:21 proposal only; no MG id (searched shuffle, pairing)

## Evidence tooling

- R-IDEA-7042 (missing): Size or isolate the analysis-step time bound so analyses do not time out while builds and paid lines load the machine backlog.md:827 records kChildTimeout=900 as a fact only; no row

## Experiment equivalence

- R-IDEA-7032 (partly done): Close the open equivalence items of the Python-to-C++ move: full E04 development run, E50 synthetic run in tests, E51 planted agreement cases and a test naming the known label defects, E17 per-unit compare, E44 count check Known label defects named in scripts/experiments/theory_reference/test_theory_reference.py:547; the other items not found
- R-IDEA-7033 (missing): Recheck the tool-safety fuzz stack overflow seen on a development build on the release build git grep "stack overflow" finds only unrelated comments; no backlog.md row for the fuzz case

## Export fidelity

- R-IDEA-7331 (partly done): Keep plan fields (chord map, motifs, section energy/tension, track roles) through MIDI export via text/sequencer meta events or a sidecar so re-import is not defaulted MG-648 pass (export lists drops); backlog.md:2493 FB-075 (track-name meta only); no chord-map/energy writer in src/midi
- R-IDEA-7333 (partly done): MusicXML export: percussion, later tempos and keys, duplicate pitches and per-note chord durations src/export/package.cpp:251-264 (later tempo and key changes written, drops reported); MG-648 pass; percussion still dropped

## Export interchange

- R-IDEA-7851 (partly done): Read exported MIDI and MusicXML back with named outside tools (music21, Partitura, MuseScore CLI, a DAW) and list differences MG-774 E07 MIDI roundtrip uses MidiGenesis's own reader (pending); no music21/MuseScore readback in tests or tools

## Export provenance

- R-IDEA-7332 (missing): Mark provenance, AI involvement and licence in exported MIDI (copyright/text meta events) and MusicXML identification; test survival through DAW import git grep AI.involvement/provenance in src/midi: none; no MG/RP id or backlog row
- R-IDEA-7787 (missing): Write AI-involvement marks into exports (SMF copyright-notice and text meta-events, MusicXML identification fields) and test whether they survive DAW import git grep for a copyright meta-event writer in src finds none (only xsd and Qt attribution text); no MG/RP id in mg.txt, rp.txt or backlog.md
- R-IDEA-7788 (partly done): Mark revisions compiled from a model-written MGL plan as model-written (link the mgl_compile revision to the model request) MG-471 Provenance badges (pass) shows authorship with model when known; law-04 code check: model label only on agent_patch and approval revisions (service.h:84 at f30c9b8d); no item for mgl_compile labelling
- R-IDEA-7789 (missing): Note- or track-level attribution of which notes the person and which a model wrote (records are per revision of the whole score) No id in mg.txt or backlog.md (MG-655 note-level locks is protection, not attribution); no per-note authorship field found

## Failure records

- R-IDEA-7426 (partly done): Failed attempts keep only an error string; keep the rejected text (opt-in) and a typed refusal code so failures can be classified backlog.md:2474 typed refusal_code field; MG-778 E13 stored-attempt mining pending; MG-491 pass opt-in transcripts

## Form and structure

- R-IDEA-7552 (missing): Separate formal repetition from loops and set a style-relative upper bound on recurrence in plans no recurrence upper bound in code or ledger (mg.txt: recurrence bound, loop)

## Freeze records

- R-IDEA-7587 (partly done): Close the Track C1 record gaps: MG-963 ledger entry cites run 185826Z instead of the gate on the freeze commit; gate logs and 2007/921 counts live only in the ledger v2/reproduction-C.md (32c168faf) checked the MG-963 gate hashes; backlog.md:861 Round 8 step 1A names the actual MG-963 log; the ledger citation itself is not corrected under any id
- R-IDEA-7611 (partly done): Confirm freeze conditions C1-C3 still hold before each paid run window (PM) confirmed once on 3190b5597 (baseline-readiness note aa7c44336); no recurring check found

## Future paid studies

- R-IDEA-7113 (partly done): Test whether read-only tools help a model locate planted musical faults, against no tools and against the same facts pasted in Deterministic critic version ledgered as MG-803 E47 (pending); live-model arm not in the 400 USD study (candidate-studies.md:411-413)
- R-IDEA-7142 (missing): Compare flat against hierarchical plans with matched brief and resources No row found (searched mg.txt for flat, hierarchical; MG-065 hierarchical planner exists but no comparison)
- R-IDEA-7143 (missing): Compare AI-written hooks against engine leads and a hybrid on melody-structure measures No row found (searched mg.txt for hook; MG-205 and MG-623 are product features, not the comparison)

## Holdout custody

- R-IDEA-7168 (partly done): Certificate-B no-peek check also hashes files under out/experiments from an explicit root behind a mode flag, refusing any path resolving into the holdout; development CTest never walks out/ CTest no-peek check exists (tests/r6/runner/recorded_inputs_no_peek.cpp); no out/experiments scan mode found (git grep 'out/experiments' hits only scripts/experiments/run_experiment.py:57 and README)
- R-IDEA-7205 (partly done): Keep product tests off registered songs and seeds (E04, E32, E47 pre-run looks disclosed and tests moved to development songs and off-list seeds) tests moved per the rows; recorded-input no-peek check exists (tests/r6/runner/recorded_inputs_no_peek.cpp:13) but no general check that tests avoid registered song and seed pairs was found

## Holdout hygiene

- R-IDEA-7034 (missing): Keep product tests off registered songs and registered seeds (development songs and off-list seeds only), enforced by a check Tests were moved one by one; no governance check found (git grep of registered seed 20261203 hits only scripts/experiments registered uses)

## Independent oracles

- R-IDEA-7126 (partly done): Write the hand-computed goldens (G01-G21, T1-T8, K1-K5, C1, McNemar cases) with the G10 and G08 fixes, and review the oracle spec Research task, no id (candidate-studies.md:129); goldens consumed by MG-1102 (pending)

## Interoperability checks

- R-IDEA-7510 (partly done): Export dynamics markings in MusicXML (currently velocities are dropped and reported) src/export/package.cpp:319-320 reports 'no dynamics markings exported'; no dynamics export found

## Key estimation

- R-IDEA-7172 (missing): Add the tritone-distance contradiction case to the E52 key-estimation fixtures (frozen text names it; only step, relative, parallel and fifth are built) git grep 'tritone' finds no key-fixture case (only scripts/experiments/validity.py:772 and src/analysis/analysis.cpp:174); no MG/RP id
- R-IDEA-7190 (partly done): E57: classify key misses as parse or realisation, never pooled; hand the P001 mode miss (D minor plan realised as D major) to engineering as a product finding MG-889 pass (lab arm declared-key check per arm, P001 D minor); no MG id found for fixing the realisation mode miss itself

## Lab navigation

- R-IDEA-7627 (partly done): CLEAN-05 engineering and round navigation: current-vs-historical index generated from the ledger, small Round 6 index sent to engineering for a post-freeze window (reviews.md:864); rounds restructure ledgered as RP-233..RP-237 pending
- R-IDEA-7630 (missing): Make generated views (sources.csv, SOURCES.md, assertionoutline.md, the matrix) generated on demand instead of tracked deferred until after Paper v2 (reviews.md:865); no id
- R-IDEA-7636 (missing): Documentation header convention: purpose, owner, status, source commit and next link at the top of each doc no id; RP-224 plain-English pass covers wording only
- R-IDEA-7637 (missing): One examples and experiments index grouping cycles, songs, songs2, ep-pilot, cookbook without moving paths no id; RP-189 merge plan may absorb it
- R-IDEA-7638 (partly done): Navigation separating the public scientific record from agent prompts and process docs, and a reference-doc duplication check RP-189 inventory classes and readers per file (pending); no separate index

## Literature audit

- R-IDEA-7588 (missing): Owner acceptance of the narrowed literature-audit scope (counted and contrary links, not all 807 archive PDFs) (XR-25) no RP/MG id or backlog row found (searched rp.txt, backlog.md for scope/807/XR-25)
- R-IDEA-7592 (missing): Trace the two counted links that have no review (validation report) or disclose them at X06 no RP id names them (searched rp-ledger.json for "no review", "two links")
- R-IDEA-7593 (missing): Replace the empty neto2026.pdf in the private MG-doc archive owner item; no id (searched rp.txt, backlog.md for neto)
- R-IDEA-7605 (partly done): Disposition the 56 literature-sweep works, first the partial contradiction of C05; each needs a REV-02-style read before it counts sweep works entered as uncounted contrary entries marked "unreviewed (lit sweep 2026-12 integration)" (redteam-register.md:20); C05/C20 narrowed in 738e97a45; no RP id for the full reads
- R-IDEA-7606 (missing): Read RP-001 source S085 once the owner adds the PDF and confirm the SMF note-off analysis against it no id (searched rp.txt, backlog.md for S085)

## Literature gaps

- R-IDEA-7301 (missing): Find committed literature sources for reporting norms of registered exploratory studies, HARKing and the garden of forking paths, and for counting refused or interrupted API calls and host interruptions draft says 'no committed source'; grep HARKing|forking in rp.txt and backlog.md empty
- R-IDEA-7302 (missing): Record findings for the single-agent vs multi-agent contrary sources (arxiv:2604.02460, arxiv:2609.04217) in the source register, which lists them without findings draft section (b) names them only; no RP id for recording these findings found

## Literature method

- R-IDEA-7077 (missing): Owner items: replace an empty private PDF copy and accept or reject the narrowed full-text audit scope Owner decisions pending; no RP or MG id found

## Literature review

- R-IDEA-7672 (partly done): Re-review the contrary and scout entries still marked awaiting re-review (55) or unreviewed lit-sweep entries (10) in the red-team register and screening evidence features RP-096..105 done, but the register at 456df5f31 still holds these review_status values; no open RP id for the re-review found in rp.txt
- R-IDEA-7673 (missing): Decide the deferred screening rows and lead-review candidates (cross-claim C17-R1 candidate, C08-R4 follow-up, C03-R1 harmoniser candidate) 6 rows with decision defer and several 'candidate for lead review' rows; no RP id names them
- R-IDEA-7674 (missing): Follow up unread leads by lawful access: bot-blocked or paywalled PDFs (JNMR, ACM DL 403, ScienceDirect), Reed 1978 primary source, IdempotencyBench and other recorded unread leads recorded as not read or not retried; no RP id for an unread-lead follow-up found in rp.txt

## LLM plan repair

- R-IDEA-7797 (partly done): Product plan repair turn sends full diagnostics (message, hint) and the rejected plan, as the benchmark harness does src/orchestration/llm_song_plan.cpp:318-324 (prompt v2 sends code, path, message, hint and a lint report; MG-625); the rejected plan text itself is not re-sent
- R-IDEA-7803 (missing): Schema-constrained decoding arm using the MGL JSON form, after checking which providers accept the schema subset No MG/RP id or backlog row; the plan request sends no output schema (pl-09)

## LLM run records

- R-IDEA-7796 (partly done): Record per call the sampling parameters, a checksum of the local weights file and the LM Studio/llama.cpp version include/midigenesis/ai/audit.h:62-68 LocalModelDeclaration holds runtime, weight format and quantisation; no temperature/top_p, weights checksum or runtime version in src/ai audit (git grep)
- R-IDEA-7798 (partly done): Record the diagnostic codes of every repair turn and enough of failed attempts to classify failures (default trail keeps only an error string) Plan reasons with code, where, message, hint are stored per plan version (src/orchestration/llm_song_plan.cpp:43-63,96); benchmark wire records held token counts only (pl-02); rejected text not kept by default (privacy trade-off, C10-R4)
- R-IDEA-7823 (partly done): Unreported structured-output and tool-use support should be checked rather than defaulting to supported until a server rejection Capability fingerprint records structured_output facts (src/ai/provider/capability_fingerprint.cpp:78,119); telemetry is never probed by design (include/midigenesis/ai/audit.h:55); default-supported rule unchanged

## lmstudio_version

- R-IDEA-7357 (partly done): Run RQ11 matched Claude vs Qwen with pinned model versions, several prompt variants and runs per cell, and record sampling parameters, local weights checksum and LM Studio/llama.cpp version in run records Pinned model and requested_model implemented (MG-657 pass; src/ai/consent/audit.cpp:136); backlog.md:170 "Local Qwen matched DEV arm"; no weights checksum or runtime version field found (git grep "weights_sha

## Local model

- R-IDEA-7671 (partly done): Grammar-constrained decoding of MGL for the local model (verify whether the LM Studio backend supports it) JSON-schema structured output is sent for both providers (src/qt/llm.cpp:497, src/qt/claude.cpp:83); no MGL grammar constraint and no MG id found (searched mg.txt and backlog.md for constrained decoding/grammar)

## Lock authority

- R-IDEA-7325 (partly done): Bind locks to authenticated callers, not roles, so a script or agent with shell access cannot unlock and edit as the person src/workspace/service.cpp:348 (lock override flagged and authored), :499 (non-user callers cannot Lock/Approve); CLI and GUI still act as the person

## Loop vs resampling

- R-IDEA-7179 (partly done): E29: seed-sensitivity census of the 24 briefs before the arms, non-zero pair count, 'not testable' when fewer than 5 non-zero pairs, by_construction ties labelled, and the tie count written to numbers.md by mg_evidence (a result.json field later as its own change) src/analysis/auto_trace.cpp:163 (seed_sensitive flag); MG-933 pass; no tie-count output found (git grep tie_count/non_zero_pairs no hit); MG-787 pending

## Manuscript upkeep

- R-IDEA-7609 (missing): At the next merge of main into research/paper, check for deviation items after 35 and carry them into the manuscript one-off check; no id
- R-IDEA-7610 (missing): Use one name for the new study ("400 USD study" vs "$400 study") no id; RP-224 plain-English pass does not name it

## Melody generation

- R-IDEA-7880 (partly done): Joint fit for sentence material: one per-note semitone change shared by every statement of the cell, so all restatements stay exact while maximising strong-beat chord tones over all of them (variants J, J-sec, J2) MG-621 pass: the engine fits only the first sentence and restates it (include/midigenesis/generators/phrase_architecture.h:46-60); no fit across all statements found (git grep joint in src/generators)

## Melody metrics

- R-IDEA-7879 (partly done): Statement-level design recurrence measure: share of lead notes inside a statement whose interval sequence restates an earlier statement, beside the 4-gram motif recurrence melody.motif_recurrence (src/analysis/analysis.cpp:181) and song-level exact recurrence (MG-671) exist; no statement-level measure in the metric registry (git grep recurrence in src/analysis, include/midigenesis/analysis)

## Memorisation screen

- R-IDEA-7854 (missing): Screen the 137 LLM-written THEME/MOTIF sequences of the X8 plans offline against a public melody corpus (lower bound on memorised melodies) no id; searched memoris, motif screen, public melody in mg.txt/rp.txt/backlog; MG-1110 brief overlap audit is different

## Metric validity

- R-IDEA-7136 (missing): Replace the metric confidence value, a sample-size ramp, with a real reliability estimate Searched mg.txt and backlog.md for confidence ramp, sample-size, reliability: no row
- R-IDEA-7411 (partly done): Recurrence and motif metrics are inflated by looping, so countability needs a diversity guard MG-622 pass anti-gaming guards; MG-764 pass diversity-preserving selection; MG-267 pass development metrics; no explicit loop-inflation guard on motif recurrence found
- R-IDEA-7457 (partly done): Validate any symbolic metric per piece against human judgement (no symbolic per-piece validation found) MG-646 pass (per-metric validity record) records status; no per-piece human validation id found (no human study per owner)
- R-IDEA-7464 (missing): Add a novelty or surprise measure to balance typicality-favouring band guards and measure the selection pressure toward typicality no MG/backlog hit for novelty or surprise balance or typicality pressure
- R-IDEA-7469 (missing): Report each cross-part metric against a shuffled-pairing and a real-music reference in the target style no MG/backlog hit for shuffled-pairing cross-part references (MG-695 shuffle baseline covers album order only)
- R-IDEA-7471 (missing): Validate hand-set genre tempo ranges against tempo corpora and align tolerance across song generation (soft), AI layer (+-10%) and genre specialist (hard 0.01 BPM) no MG/backlog hit for tempo corpus validation or tolerance alignment; MG-661 bands cover metrics only
- R-IDEA-7553 (missing): Report cross-part metrics against shuffled-pairing and real-music references before reading movement as coordination tools/evidence/entries/e43.cpp:88 notes no studio command scores cross-part metrics on shuffled pairings; no MG id
- R-IDEA-7843 (partly done): Audit which deterministic metric guards are unsound (misassigned, gameable) and stop the reviser gating candidates on them; claim soundness only for MGL validation and lock checks paper narrowed (answers-G4.md:11); reviser gating unchanged per answers-G4 note; MG-1104 planted gaming case pending
- R-IDEA-7860 (partly done): Document the hand-set genre weight profiles as developer value choices and show them to the person whose candidates are ranked MG-634 analysis profiles with weights per preset; MG-1105 weight-profile composite pending; paper wording answered
- R-IDEA-7865 (partly done): Outside references for metric experiments: genre-matched human corpus, random-pitch floor and a structure-conditioned learned generator MG-818 E64 X6 null control and graded perturbations pending; no human corpus or learned-generator reference id found

## Metrics

- R-IDEA-7066 (partly done): Declare accent_alignment velocity-dependent or normalise it, add a relation declaration check, and review every relation-table cell against its formula MG-1058 code (src/analysis/analysis.cpp); a full review of the table is not named

## MGL language

- R-IDEA-7800 (partly done): Validator checks engine preconditions (for example bass register span) so a validated plan cannot fail at compile MG-636 (pass) per-section engine fallback: include/midigenesis/mgl/compiler.h:37-39 (engine_fallback default) replaces the failed compile; validator still does not check preconditions
- R-IDEA-7801 (partly done): Integer and enumerated parameter types instead of reals that are silently truncated include/midigenesis/generators/math.h:19 (validation warns mgl.sem.param_truncated instead of truncating silently); parameters still reals with ranges
- R-IDEA-7802 (partly done): Tell plan authors which parameter values give distinct output and report plan values that fall in no-effect ranges (drum ENERGY 0-0.5) src/generators/catalog.cpp:371-392 (drum energy now scales velocities continuously and states its effect); mgl.compile.no_effect warnings (include/midigenesis/mgl/directives.h:25,94-101); count of X8 values in no-effect ranges not reported
- R-IDEA-7805 (missing): Test plan-level locality: editing one track-section cell leaves every other cell's random substream unchanged; document seed derivation and rename and start-bar dependence No locality or frame-property test in tests (git grep substream/locality); no MG/RP id

## Multi-objective ranking

- R-IDEA-7548 (partly done): Base near-duplicate suppression on a valid musical similarity measure and check whether diversity-aware selection drops the top candidate MG-687, MG-743 pass (all-voices fingerprints, near-duplicate representations); gap: no test of whether diversity filtering removes the top candidate

## Musical metrics

- R-IDEA-7752 (partly done): Phrase-end marking diagnostic and optional style-relative section-boundary cadence check MG-753 located cadence checker pass; engine-side telos option is OPP-11 (docs/lab/eng-support/opportunities.md:440), no MG id
- R-IDEA-7753 (partly done): Named motif-development operations per occurrence in plans and theme recurrence measured on tagged themes MG-033 transforms and MG-049 recurrence pass; MG-1070 pending (motif identity); per-occurrence plan ops are OPP-03 in round7/backlog.md:17
- R-IDEA-7777 (partly done): Bounded recurrence target with a late-song predictability guard recurrence bound R6-012 per docs/lab/eng-support/opportunities.md:1188; predictability guard is OPP-12 (docs/lab/eng-support/opportunities.md:486), no MG id

## Musical structure

- R-IDEA-7520 (partly done): Validate structure and motif-development metrics perceptually or for construct validity before relying on them MG-718 pass construct-validity toolkit; MG-801 pending E44; CS-8 metric validity candidate (candidate-studies.md:557); no perceptual validation (no participant study)

## Network boundary

- R-IDEA-7340 (partly done): Network-boundary test: OS-level egress capture of one offline and one declined-consent run; test HTTP/1.1 library resends of uncertain requests MG-779 pending (E15 canary egress, in-process); MG-777 pending (E14 fault grid incl. uncertain delivery); no OS capture id
- R-IDEA-7848 (partly done): OS-level egress capture (pktmon or Windows Filtering Platform audit) of one offline run and one declined-consent run MG-779 E15 canary egress test pending and MG-297 offline no-network verification pass; no OS-level capture found

## New study design

- R-IDEA-7598 (missing): Write the S-9 and S-11 protocol clauses (fidelity pass rules; oracle-versus-product acceptance rule) for the 400 USD study no RP id or backlog row names S-9 or S-11 (grep rp-ledger.json, backlog.md); may fall under RP-190 text

## Novelty and citations

- R-IDEA-7109 (partly done): Before citing: check the SoftwareX version of record against SeraEdit R1, read M6(GPT)3's IEEE version, read EvoLiveDJ and the live-coding companion, check ChatMusician and Text2Score model licences RP-180 done (citation health and versions of record, scope general); no row names these four checks (searched rp.txt and backlog.md for SoftwareX, SeraEdit, IEEE)

## Offline brief parser

- R-IDEA-7375 (partly done): Make the offline prose parser recognise stated genres, keys and written tempi and announce any default it falls back to Key and tempo reading fixed (Table T2 1fe09d72; MG-886 pass); genre coverage measured by MG-819 E65 pending

## Offline parser

- R-IDEA-7073 (partly done): Offline prose briefs follow the requested genre or print a fallback notice naming requested and used presets src/ai/ai.cpp:550 fallback announcement; MG-819 pending (E65 measures silent substitution)

## Originality

- R-IDEA-7562 (missing): Mark AI involvement (and licence) machine-readably in exported MIDI, given EU AI Act Art. 50 marking duties no export marking found (mg.txt/backlog: involvement, AI Act, marking); ethics-09 verified as missing
- R-IDEA-7669 (partly done): Measure originality-screening error rates; needed a CLI entry point to the screen (RQ19) entry point shipped (MG-669 studio screen, MG-893 export screen, both pass); no error-rate study id found in rp.txt or mg.txt

## Originality and provenance

- R-IDEA-7398 (missing): Make provenance tamper-evident and attribute notes to their author (person or model) instead of whole-score revisions MG-645 pass covers per-revision engine version only; MG-564 is database tamper recovery; no note-level attribution id found

## Paid evidence study

- R-IDEA-7270 (missing): Local Qwen (LM Studio loopback) stratum of arms A, B, C at 0 USD, never pooled with Claude rp031-stage1-commands.md:210 says the Qwen stratum is not part of this release; no Rdocs/lab/paper/v2/MG id for a Qwen stratum of the supplement found (RP-219 'Local Qwen and formats' is broader)
- R-IDEA-7271 (partly done): Reduce arm-order drift confounding: bench cannot rotate arms, so run blocks of 6 briefs in order A+B, D, C; a route option to rotate or interleave arms within bench would remove the remaining confound block order adopted (rp031-stage1-commands.md:176); no bench arm-rotation option found by git grep 'rotate' in comparative_benchmark/real_validation

## Paid route fixes

- R-IDEA-7273 (missing): real_validation connect without --preflight reads only --key-file and ignores the key ring (refused keyfile.path_empty); connect should use the ring like bench/aisong src/qt/keyfile.cpp:12 path_empty; no backlog or MG entry found for connect-uses-ring (grep 'connect.*preflight|key.?file.*ring' in mg.txt, backlog.md)
- R-IDEA-7274 (missing): Real aisong requires --work while the dry run does not, so a dry run passed but the real line failed; dry-run and real argument checks should match no backlog or MG id on dry-run/real flag parity (grep '--work|dry-run parity' backlog.md, mg.txt); backlog.md:114 covers only dry-run cost overstatement

## Paid run drivers

- R-IDEA-7212 (partly done): Paid-lane driver safety rules: per-row cap C = S + min(W, room), a 2.00 USD send floor, censored rows never rerun, exact-wording acceptance of dry-run refusals, no-send refusal test suites, PAUSE markers at row boundaries, per-lane key fencing with separate ledgers and lane-process checks shell drivers live outside the repo (MidiGenesis-tmp); RP-202 pending (money-safety independent proof); git grep 'stream-seed|fence-main' finds nothing on main
- R-IDEA-7213 (missing): A bench single-cell rerun selector, so an uncertain (host reboot) or spend-refused cell can be rerun once at the end of a lane as attempt 2 without copied skip lists the deviation row states bench has no single-cell selector; no MG/RP id or backlog line found (searched 'single cell', 'cell selector')
- R-IDEA-7214 (partly done): Cost accounting that separates billed (usage reported) from booked-not-billed amounts and stale reservations, plus a refusal audit over every lane's wire logs; provider usage pages stay the reconciliation source src/ai/keys/key_ring.cpp:408 classifies unbilled failures; the billed-split and refusal-audit scripts are outside the repo; MG-1153 pending (tokenizer bound vs billed) is related

## Paid run safety

- R-IDEA-7269 (partly done): Step 0 mock dry run on the frozen build: each arm completes a mock brief, cap refusal before send, injected uncertain request not resent, scripted rollover announced, wire log fields with no prompt text mock and dry-run paths exist in real_validation (C33); a no-send step 0 ran per rp031-stage1-commands.md:31; no dedicated CTest found for the five-point step 0 list
- R-IDEA-7281 (partly done): One paid stream per machine with a written lock-free hand-over line and a spend-total check of no reserved amount before the next line starts process rule only; no machine-level paid-stream lock in code (git grep 'paid_stream|stream.lock' empty); backlog.md:116 run-level exception handling is related

## Paid studies

- R-IDEA-7252 (partly done): P1 MIDI production lane: complete songs as .mid for the owner, new imitation-checked briefs, a labelled scale reference only, per-segment fields, never used to tune lane designed and its field list fixed (lanes/p1-scale-reference-fields.md cited); no RP or MG id found in rp.txt or mg.txt

## Paid-run budgeting

- R-IDEA-7043 (missing): Run a paid line as fixed segments, each with its own dry run and cap, when the whole-line dry run exceeds the room Done by driver scripts outside the repo; no backlog.md row (search "segment")
- R-IDEA-7045 (partly done): Machine-readable dry-run refusal reasons (cumulative cap, combined cap, key room) so drivers need not match exact wording The frozen dry run prints caps.keys_room_usd (deviations.md:313); reasons are free text; no row found
- R-IDEA-7047 (partly done): Spend accounting that separates billed (usage reported) from booked-not-billed (worst case of unanswered or unreported requests), and reconciles ledgers with provider usage pages backlog.md:110 (per-request reservation journal, no id); the split script is outside the repo
- R-IDEA-7051 (partly done): Configurable study cap counted over every key and process with its own deadline and no balance outside it, a per-request cap from the remaining room with a floor, and a selectable reserve share MG-1079 code (src/ai/budget_profile.cpp:1, MG-1079b); ledger pending

## Paid-run operations

- R-IDEA-7044 (missing): A lane-aware process check that does not count another lane's own binary as a running frozen-lane process ks.sh and ks2.sh live outside the repo; no backlog.md row (search "lane process")
- R-IDEA-7046 (partly done): Several concurrent spend streams, each with its own ledger, run lock, cap file and key fence Patch on branch k4/p1-stream 0a05f7f21 only; git grep fence-main at the reviewed commit: none; related backlog.md:115

## Paid-run safety

- R-IDEA-7039 (partly done): connect works with the key ring (no key file), and every line checks that requested and served model ids equal the pinned model FB-045 closed: optional pinned model and requested_model in audit (dde52f17); connect without preflight still reads only the key file at the frozen build; no row found

## Paper comparison studies

- R-IDEA-7489 (partly done): Budget-matched comparison of one agent following the role split vs separate role agents in symbolic music (CS-7) Design only: candidate-studies.md:566 CS-7 'precision only'; no MG/RP id found (grep CS-7 in mg-ledger.json, backlog.md: 0)

## Paper fill pipeline

- R-IDEA-7216 (partly done): Substitute the 486 paper tokens from the evidence pack (results, family table, claim table, release manifest) into the sections 5-7 draft; no token-substitution tool exists, the tables themselves are rendered by evidence.py tables / mg_evidence tables render scripts/experiments/evidence.py:18 (tables render, family table); git grep for placeholders.md and double-brace E tokens in src tools tests scripts cmake: none

## Paper grading rules

- R-IDEA-7148 (partly done): Round-level statement: Holm across all 17 registered primaries (not_run and not_estimable at p = 1) and the six-reasons-newly-backed threshold stated as met or not met; never changes a reason grade governance.r6_family_holm_once exists (tests/governance/dispositions.json:1249); the round-level count is produced only by the pack (MG-826 pending)

## Paper method

- R-IDEA-7009 (partly done): Evidence labels on every manuscript paragraph (Observed, Product test, Exploratory association, Literature, Post-hoc explanation, Untested hypothesis) with allowed and forbidden verbs Rule written in README.md:24-36; no automated label or verb lint found (git grep "Exploratory association" in src tools tests scripts: none)
- R-IDEA-7011 (partly done): Paper v2 fill procedure: confirm the pack, check placeholder field paths, fill the regrade worksheet, apply the frozen decision rules, two fact checks, a four-lens blind red team, then move sections into the manuscript; conservative rulings R-1..R-11 for ambiguous frozen fields RP-184 done (pre-build and rules frozen); the fill waits for RC1 results (README.md:4-5)
- R-IDEA-7076 (partly done): RC1 disclosures: a descriptive tool-call count per tools cell, and the tools arm's missing seed coverage stated in the fill sheet Research-owned; RC1 fills not yet done (README.md:4-5)
- R-IDEA-7265 (partly done): Optional paid or live-local arms of E08, E29, E50, E01, E07, E15 are reported by run status only and never change a grade rule fixed in the draft (sections-5-7-draft.md:93, 127); whether any optional arm was run is not tracked by a ledger id found in mg.txt/rp.txt
- R-IDEA-7550 (missing): State the repertoire scope (Global North skew) of chord-relative pitch measures no scope statement found in code or ledger (mg.txt: repertoire, Global South)
- R-IDEA-7574 (partly done): Finish independent review of the 10 unreviewed links and settle the 1 not_counted link (failed check) before claim counts are final RP-179 and RP-180 done (review waves); the register summary still shows unreviewed 10, not_counted 1; no open RP for the remainder
- R-IDEA-7667 (partly done): Persistence crash-injection experiment beyond the existing tests (RQ09) product crash tests pass (MG-122, MG-356, MG-558 Crash before dispatch); no paper-level crash-injection experiment or RP id found
- R-IDEA-7679 (partly done): Automated check that code statements in the manuscript (file:line at the pin) still point at the stated code, instead of a manual fact audit manual audit done in RP-180; tests/governance/repo_structure/source_paths.cmake (MG-1029) checks source paths in build and test files only, not manuscript line references
- R-IDEA-7685 (missing): Add a direct-notes arm (LLM writes notes without a plan) to test the plan-then-compile advantage itself searched mg.txt, rp.txt, backlog.md for direct notes / note writing / notes directly: none; MG-286 arms are MGL-plan arms
- R-IDEA-7784 (missing): Plan-sensitivity analysis on the recorded X8 plans: distance between realisations of different plans at one seed and preset against one plan across seeds, to measure how much of the music the plan determines No hit for plan-sensitiv or between-seed in mg.txt, rp.txt, backlog.md or git grep of src tools tests scripts at 456df5f31
- R-IDEA-7868 (partly done): State the minimum detectable effect for each planned rerun and register reruns with a third party before running RP-175 done (power and MDE recheck); MG-899 MDE in studio stats; no third-party registration found
- R-IDEA-7869 (partly done): Preset-clustered bootstrap for X6/X7 inference to address pseudo-replication across one preset MG-710 cluster bootstrap pass; preset clustering not confirmed

## Paper results checks

- R-IDEA-7655 (partly done): Paper v2 fact check: two independent verifiers compare every filled number and branch with the evidence pack brief written under RP-184 (done); run waits on filled sections (RP-192 pending)
- R-IDEA-7656 (partly done): Paper v2 blind four-lens red team (stats, MIR, systems, agents) on the filled results sections, every objection answered brief written under RP-184 (done); run not yet; RP-196 covers study-design red-team lines only

## Paper review process

- R-IDEA-7521 (partly done): Apply each reviewer's listed wording fixes, rerun tools/integrate.py, and close a claim by diff without another review round docs/lab/paper/tools/integrate.py exists; whether each listed fix landed not verified in this scope

## Paper upkeep

- R-IDEA-7711 (missing): Refresh stale ledger baselines and the RP-105 title rp.txt RP-104/RP-105 done; no record of a baseline refresh found

## Paper wording

- R-IDEA-7534 (partly done): Apply the listed reviewer wording and code-fact fixes per claim (C12 Budget Internalization and keyfile failover wording, C13 fixes 1-8, C14 Final wording, C15 stale MG-630 status, C16 gaps anchor r8, C17 fixes 1-3, C18 gating and screen wording, C20 W1-W6) fixes listed as remaining in the reviewer rows; RP-148..157 red teams done; whether each fix landed is not verified from this file

## Plan acceptance

- R-IDEA-7388 (partly done): Measure how often the product itself accepts model plans under its own repair limit and repair content, not the harness's two hinted turns Product repair prompt now carries messages, hints and a lint report (src/orchestration/llm_song_plan.cpp:313-325); repair funnel ledgered as MG-813 E58 pending
- R-IDEA-7389 (partly done): Stop local-model plans being cut off by reasoning tokens (94.8% of output was reasoning) Reasoning setting can be turned off for local servers (src/qt/llm.cpp:494-495); no budget rule or measurement found

## Plan checking

- R-IDEA-7686 (partly done): Check a plan's declared TEMPO and METER against the brief (compiler accepts whatever the plan declares) MG-668 studio adherence and MG-674 brief-constraint re-check gate (pass) check them; the MGL compiler itself still does not

## Plan fidelity

- R-IDEA-7404 (partly done): Check an LLM-written plan against the brief (brief-to-plan fidelity), since output-vs-plan checks cannot catch a wrong plan target MG-674 pass re-checks brief constraints and records tempo/metre conflicts; MG-716 pass and MG-799 E42 pending cover the offline parser; MG-783 E02 pending brief-level adherence; no score of an LLM plan's targets against the brief before realisation
- R-IDEA-7490 (partly done): Measure brief-to-plan translation fidelity with its own check, since output-vs-plan checks cannot catch a wrong plan target MG-668 pass adherence instrument; MG-674 pass brief-constraint re-check gate; MG-716 pass brief-perturbation harness; MG-812 pending E57 LLM plan vs parser route; gap: no fidelity measure against real (non-template) briefs
- R-IDEA-7491 (partly done): Detect underspecified or ambiguous briefs and surface the alternative readings instead of silently collapsing onto one MG-886 pass (tempo parser never defaults silently); no general brief-ambiguity check (searched mg.txt 'ambig', 'clarif'; code 'ambiguity' only in findings tests)

## Plan influence

- R-IDEA-7415 (partly done): Plan-sensitivity analysis: distance between plans at one seed against distance between seeds of one plan, on the recorded LLM plans MG-813 E58 pending (recorded-plan reanalysis incl. seed variance); MG-780 E09 seed variance pending; RP-214 Seed sensitivity pending; plan-vs-seed distance decomposition not named

## Plan language validation

- R-IDEA-7414 (missing): Validated plans can still fail at compile on engine preconditions the validator does not check; extend validation to those preconditions grep "precondition" in src finds no MGL validator precondition check; no MG id found

## Plan validation study

- R-IDEA-7834 (missing): Classify X8 cells without an accepted plan (44 Qwen, 2 Claude) into syntactic versus semantic validator failures from recorded diagnostics, no provider spend no MG/RP id; searched mg.txt/rp.txt/backlog for syntactic, failure classif, failed cells
- R-IDEA-7835 (missing): Grammar- or JSON-schema-constrained decoding arm for the local Qwen (LM Studio) path, compared with validate-after-generation no id; searched constrained decod, grammar-constrained, JSON-schema in mg.txt/rp.txt/backlog

## Plan validity

- R-IDEA-7344 (missing): Grammar-constrained decoding for MGL (with engine, parameter and instrument names enumerated) to prevent syntax and unknown-name failures no hit for grammar-constrained/constrained decoding in mg.txt, rp.txt, backlog.md

## Preregistration practice

- R-IDEA-7097 (partly done): Log every analysis command with its return code checked, with no second unlogged run feeding the results Experiment Python replaced by the mg_evidence runner (MG-951 pass, MG-910 lineage); no check found that every analyze call is logged once (searched mg.txt for unlogged/log every command)

## Privacy boundary

- R-IDEA-7699 (partly done): Measure real network disclosure with traffic capture (preregistered RQ10, deferred) MG-779 E15 canary egress test (pending) covers canaries only, no traffic capture
- R-IDEA-7700 (missing): Verify that allowlisted hosts expose no relay, redirect or user-content endpoints searched mg.txt for relay/allowlist endpoints: MG-139 allowlist only; redirects refused in code per node

## Privacy evidence

- R-IDEA-7668 (partly done): Network-boundary traffic capture to show zero outbound connections (RQ10) offline probe exists (MG-857 pass); OS packet-capture arm still missing (IDEA-3188 in docs/lab/engineering/idea-inventory/parts/round6/ideas.tsv)

## Privacy verification

- R-IDEA-7511 (partly done): Capture real network traffic of the whole application (RQ10) to show declared boundaries match observed traffic, beyond in-process counters MG-292 in-process counters (startup, idle, settings, declined consent); MG-779 pending E15 canary egress; OS-level traffic capture deferred
- R-IDEA-7513 (missing): Measure the output-quality cost of payload minimisation and of local-only models instead of assuming it MG-488 pass minimisation and MG-487 pass payload inspector exist; MG-1080 pending covers leak checks, not utility; no utility measurement found
- R-IDEA-7514 (partly done): Omit whole content classes (e.g. track names, note content for roles that do not need it) rather than redact; song.notes sends notes and track names to 11 of 20 role sets MG-488 pass context minimisation; MG-1031 pending boundary secret scanner; MG-1080 pending payload minimisation; no per-role class omission of track names found
- R-IDEA-7515 (partly done): Disclose that the creator's work itself (and its possible training use) is the sensitive payload, beyond personal data MG-179 pass discloses provider retention terms; training-use of the work not called out
- R-IDEA-7516 (missing): Data-flow policy (CaMeL-style) so content sent to an allowed provider cannot leak through side channels No data-flow/capability policy in mg.txt or backlog.md (searched 'data-flow', 'CaMeL')

## Provenance

- R-IDEA-7030 (partly done): Every run folder gets a sha256 manifest at run end, an immediate copy outside the working tree, and its census committed the same day Run folders carry manifest.json (deviations.md:276); the outside copy is a manual heartbeat step; no tool found
- R-IDEA-7060 (partly done): Byte-reproducible build with a byte-equal release-folder manifest in CI, and an evidence record that hashes every release-folder file and records the Qt version MG-1012 code (cmake/MidiGenesisCompilerFlags.cmake); src/qt/version.cpp:6 runtimeQtVersion; ledger pending
- R-IDEA-7563 (partly done): Record provenance per edit at edit time, down to note or track lineage, rather than reconstructing it from diffs MG-106 pass lineage manifest; per-revision records; gap: no note- or track-level attribution to person or model
- R-IDEA-7850 (missing): Tamper-evident revision history (parent hash chain or signature) and W3C PROV export of the provenance record git grep parent_hash, hash chain, W3C PROV in src/workspace finds nothing; no id
- R-IDEA-7853 (missing): Write AI-involvement, provenance and licence marks into exported MIDI and MusicXML files src/midi/smf.cpp writes title, key text and markers only; no id found for AI-involvement marking

## Provenance and licensing

- R-IDEA-7478 (missing): Write an AI-involvement / provenance mark into exported MIDI (text or copyright meta-events) and MusicXML identification fields src/export/package.cpp:279 writes only software name; no MG/backlog hit for AI mark or meta-event marking
- R-IDEA-7479 (partly done): Make provenance tamper-evident and record per-note or per-track authorship (person vs model) instead of whole-score revisions MG-471 pass (provenance badges, UI); MG-645 pass (per-revision engine version); no tamper-evidence or per-note authorship id found
- R-IDEA-7480 (missing): Screen LLM-written THEME and MOTIF pitch sequences against public-domain tune corpora (lower bound on memorised material) no MG/RP/backlog hit for theme screening, memorisation or public-domain tune corpora
- R-IDEA-7481 (partly done): Measure the originality screen's error with a commonness-weighted baseline and adjudicated cases; put threshold and detector id in the report; store the reference provenance label; expose the screen as a command MG-669 pass (screen as studio command); album_duplicates.cpp:394 writes threshold; MG-770 pending (planted calibration); no adjudicated-case or label-storage id found

## Provider accounting

- R-IDEA-7768 (partly done): Record the provider-native effort parameter and served model per call MG-180 records provider/model id (pass); effort column is OPP-26 only, no MG id

## Provider comparison

- R-IDEA-7526 (partly done): Run empirical per-provider capability probes that test the capability the task needs, instead of trusting declared capabilities RP-002 done (capability probes); MG-588 pass derives parameters from metadata; gap: no task-capability probe run per provider before use
- R-IDEA-7528 (partly done): Vary prompt wording (multi-prompt evaluation) and report spreads when comparing local and remote models, instead of one fixed template MG-713 pass and E42/MG-799 paraphrase the briefs for the offline parser (scripts/experiments/e42/analysis.py:1); gap: no multi-prompt local-vs-remote LLM comparison
- R-IDEA-7529 (missing): Run a crossed design (models by layers or harnesses) before claiming what the provider-neutral layer adds beyond recording configurations no MG/RP id found for a crossed model-by-harness study (searched mg.txt/rp.txt: crossed, harness, provider comparison)
- R-IDEA-7703 (missing): Compare locality properly: run the same open weights locally and hosted searched mg.txt, backlog.md for open weights / locality / hosted vs local: none

## Provider comparison design

- R-IDEA-7447 (missing): Crossed design (two models by two harnesses at matched versions) to separate model from harness effects no MG/RP/backlog hit for crossed, harness effect, two harnesses
- R-IDEA-7448 (missing): Run the same open weights locally and through a hosted provider to isolate local-versus-remote serving no MG/RP/backlog hit for same weights local vs hosted

## Provider layer fixes

- R-IDEA-7364 (partly done): Ship an empirical capability probe instead of relying only on declared provider capabilities Capabilities are labelled not probed (src/ai/provider/model_parameters.cpp:400; src/gui/panels.cpp:558); no probe is implemented

## Provider privacy

- R-IDEA-7766 (partly done): Fix each role's tool set before untrusted tool results are read MG-611 per-role tool sets pass; per-task narrowing not located (docs/lab/eng-support/opportunities.md:1168)

## Provider provenance

- R-IDEA-7444 (partly done): Record the full serving configuration per call (sampling parameters, local weights-file checksum, LM Studio/llama.cpp version) so local and remote arms state what ran audit fields include runtime, weight_format, quantisation, capability_fingerprint (include/midigenesis/ai/audit.h:41-45); no temperature/top-p field, no weights checksum, no runtime version string; searched mg.txt/backlog for sampling param, weights hash, LM Studio version: none

## Provider studies

- R-IDEA-7663 (missing): Blocked arm RQ04: role-based agents vs one generalist agent, matched on budget no generalist/role-arm entry in mg.txt, rp.txt or backlog.md; earlier inventory row R-IDEA-0064 (docs/lab/idea-inventory/parts/a-round8-round7/ideas.tsv) also records it missing
- R-IDEA-7664 (partly done): Blocked arm RQ05: LLM diagnosis grounded in executable musical tools vs ungrounded diagnosis tools exist (MG-192 Evaluation tools, MG-763 Fault locator, both pass); RP-212 Local-Qwen critique calibration pending; no matched grounded-vs-ungrounded LLM diagnosis arm id found

## Provider telemetry

- R-IDEA-7530 (partly done): Record a full configuration per call: sampling parameters, runtime identity, weight format and precision and hardware of the local arm MG-657 pass pins model id; MG-677 pass stop reason and cache tokens; MG-645 build provenance; gap: local runtime, quantisation and hardware not recorded (git grep quantiz/weight format: none in src/ai)

## public-domain

- R-IDEA-7397 (missing): Screen model-written THEME motif pitch sequences against public-domain tune corpora as a lower bound on memorised material grep "memor

## public.domain|melody collection" in mg.txt/rp.txt/backlog: none|Originality screening

- R-IDEA-7416 (missing): Screen LLM-written THEME/MOTIF pitch sequences against public-domain tune corpora for memorised melodies (lower bound only) MG-085/MG-669 screen only against the approved reference library; grep "memor

## Python to C++ migration

- R-IDEA-7204 (partly done): Close the open Track C equivalence items (E04 full development run, E15 C22 key port and a tool-safety fuzz stack-overflow recheck, E44 count check, E50 synthetic run in tests, E51 two planted agreement cases and a label-defect test) MG-962 pass (report); the listed items are carried as deviations; no follow-up id found

## RC1 report drafting

- R-IDEA-7299 (partly done): Apply the consistency-check fixes across RC1 Methods, Limitations, reading guide, Introduction and Discussion rules (names, contradictions, duplicate text, undefined terms like S0, room, rc, latency tables; result-implying wording) re-check verdict FAIL with R-N1..R-N11 open; fixes applied in rc1-introduction-draft.md and rc1-related-work-draft.md (round 2 sections); RP-188 pending (RC1 first draft and review)
- R-IDEA-7300 (missing): Map censored rows to a row class (class 4 if refused before dispatch, class 6 if cut after dispatch) in all RC1 sections consistency check G-4 says no file states the mapping; no id found

## RC1 reporting rules

- R-IDEA-7296 (partly done): Report billed (usage_reported true) and booked-not-billed (no usage plus worst_usd of dispatches without result) totals separately in closeouts real_validation records usage_reported and worst_usd (tests/tools/real_validation.cpp); closeout split is a reporting rule; RP-238 pending (RC1 cost-baseline receipt)
- R-IDEA-7298 (partly done): No imputation; RP-031's ITT line scores classes 3-7 as 0 and is always shown beside the complete-case line; one copy of the ITT sentence with pointers elsewhere single source in rc1-operational-rules.md section 7; consistency check R-N7 found seven copies; introduction and related work now point to it (rc1-introduction-draft.md R-N7 fix)

## Red-team process

- R-IDEA-7623 (missing): Re-review the 55 contrary entries marked "awaiting re-review" and the 177 named in no review file no RP id names them (searched rp-ledger.json for re-review; only RP-153 history note)
- R-IDEA-7657 (missing): Deduplicate repeated contrary entries within one reason (same work listed twice or three times, sometimes under a short and a full title or a DOI and an arXiv id) and normalise work identities in the claim records integrate.py lists contrary entries as recorded with no duplicate check (docs/lab/paper/tools/integrate.py:154, :257-260; its duplicate check at :340-351 covers counted links only); no RP id
- R-IDEA-7658 (missing): Replace free-text review_status values with a fixed set of codes (reviewed, accepted as contrary, awaiting re-review, unreviewed) and stop truncating them at 80 characters in the register integrate.py:260 cuts review_status to 80 characters; statuses use about 40 different free-text forms; no id
- R-IDEA-7659 (missing): Keep repository evidence (MidiGenesis X7 listed under C14-R1) out of the literature contrary entries, or label it as a separate class the register lists 'MidiGenesis X7 (manuscript Sec 5.7)' as a contrary work; no id or fix found

## Release package

- R-IDEA-7075 (partly done): Release package hygiene: anonymise the owner handle only for double-blind review, rewrite machine paths to repository-relative at copy time Copy-time rules in paper-package-manifest.md (c758d0b28); owner decision pending

## Rendering

- R-IDEA-7554 (partly done): Tie velocity and palette consistency to a fixed renderer or SoundFont, since they are renderer-relative MG-097, MG-098, MG-294 pass (renderer interface, FluidSynth, SoundFont preview); gap: palette and velocity measures not tied to a declared renderer

## Repair feedback

- R-IDEA-7750 (partly done): Typed, localized, preservation-aware counterexamples in MGL and plan repair turns, with each constraint labelled hard or soft (minimal conflict sets) MG-750 machine-applicable fixes and MG-682 located repair pass; minimal conflict sets are OPP-01 only in round7/backlog.md:15, no MG id

## Reproducibility

- R-IDEA-7782 (missing): Datasheet-style origin record for reference and licence labels merged into OPP-08 authorship ledger (docs/lab/eng-support/opportunities.md:356; round7/backlog.md:22 proposal only); no MG id (searched datasheet, authorship ledger)

## Reproduction

- R-IDEA-7104 (partly done): Replay LLM-authored MGL plans (not only research-authored fixtures) byte for byte across builds X8 replayed recorded plans across two builds (argument-map.md:17-21); MG-813 E58 recompile drift by cause (pending)
- R-IDEA-7292 (partly done): Release build is not byte-reproducible (rebuild matched version fields but 7 of 8 binary hashes differed); work toward reproducible builds instead of relying on the frozen bytes as the only identity backlog.md:1963 A07 'Baseline reproducible build and test timings' (R8F06); MG-004 pass (reproducible flags) but no byte-reproducible build id found
- R-IDEA-7351 (missing): Same-binary census of X1 and X8 on a second machine with the same runtime library, and an outside build from the pinned instructions not covered by step W, Track A or A-ind (docs/lab/paper/manuscript.md:1270-1272); no id found
- R-IDEA-7352 (partly done): Backlog runs: E26 as a post-release reproduction run, and offline profiling of E44's analysis step on a copy to tell slow from hung MG-825 pending (E26); E44 profiling has no id
- R-IDEA-7391 (partly done): Replace remaining C math library calls (sin, cos, log) in other generator files with the portable implementation so output does not depend on the runtime library Sampler and four chaotic engines moved (Table T2 b9fd5893; portable_math); remaining calls at src/generators/engines/spectral_mappings.cpp:48 and engines/math_engines.cpp:397
- R-IDEA-7482 (partly done): Cross-machine, cross-compiler and runtime-library-varied output hashes for the X1 and X8 censuses in CI, plus portable math for transcendental functions portable math implemented (include/midigenesis/core/portable_math.h, src/CMakeLists.txt:90-93); X1 census CTest (tests/cmake/x1_census.cmake, hashes_v1.tsv); MG-772 pending (E01); MG-1118 pending; no X8 census id found
- R-IDEA-7483 (partly done): Archival-grade study artifact: per-class licence statement (code, model outputs, SoundFonts), persistent deposit identifier, X8 in the manifest with relative paths, a committed manifest-writing script, compiler version, LF-safe fixture hashes, and the local Qwen repeatability test MG-645 pass (compiler version in manifests); MG-791 pending (hashed evidence bundle); .gitattributes marks fixture sets -text; no id for licence statement, deposit, or Qwen repeatability
- R-IDEA-7566 (missing): Package the study artifact with a persistent identifier, per-version ids, licence and provenance (FAIR4RS, RO-Crate) git grep RO-Crate/FAIR: none; no MG/RP id; MG-791 pending hashed evidence bundle is the nearest
- R-IDEA-7646 (missing): X1 environment perturbations (seeded replay under a changed environment) no id (searched mg.txt for environment perturbation; MG-716 perturbs briefs, not the environment)
- R-IDEA-7716 (partly done): Show cross-machine and outsider regeneration of the offline path MG-993 Track B runbook and Linux CI (pass); MG-772 E01 is same-machine only (pending)
- R-IDEA-7717 (missing): Test local Qwen output repeatability searched mg.txt for Qwen repeat / local determinism: E01 (MG-772) covers the offline engine only
- R-IDEA-7792 (partly done): Run the X8 measures as a CI hash check against committed references (same-team repeatability across environments) Corpus census command exists (tests/cli/studio/corpus/corpus_cli.cmake:81, schema midigenesis.r6.corpus_census.v1); MG-1119 pending (corpus census input); X8 measures 1-4 not found as a CI hash check
- R-IDEA-7793 (missing): One paper artifact manifest written by a committed generator, covering X1-X8 with relative paths, exact commands (X4 pending), one path convention, and the unlogged X6/X7 analyze runs as a reproduction step git grep for artifact-manifest in tools scripts cmake tests and docs/lab/paper/tools finds no generator; no MG/RP id
- R-IDEA-7794 (partly done): Record full toolchain provenance of study builds (MSVC, Windows SDK, UCRT, CMake, Qt) in the artifact record MG-002 Native toolchain (pass) pins tools; tools/evidence/reproduce_label.cpp:6,38 labels toolchain changes; paper manifest still lacks versions (rse-03)
- R-IDEA-7795 (missing): Archival deposit with a persistent identifier per version (Zenodo or Software Heritage, BagIt or RO-Crate manifest), anonymised for review No deposit or identifier item in mg.txt, rp.txt or backlog.md; release and tags need separate owner authorization (CLAUDE.md hard rules)
- R-IDEA-7808 (missing): Second-machine archive transfer test: CI export plus local import with a hash comparison of the restored score; archive carries its schema version and description MG-353 Portable archive (pass); no CI export/import round-trip test found (git grep tests)
- R-IDEA-7822 (partly done): Back the manifest network field and X8 provider_calls 0 with an egress capture, or label them as declared from code inspection E15 egress canaries kept (backlog.md:779, OD-R8-10); paper manifest field not relabelled
- R-IDEA-7825 (partly done): Remove the runtime-library dependence of default humanisation, contour_wave and other engines (portable transcendental functions) so plans replay across runtimes include/midigenesis/core/portable_math.h:12-15 and tests/core/CMakeLists.txt:11 (portable_math_check; main b9fd5893); other generator files unchanged (docs/lab/round6/paper-code-mismatches.md:262-266)
- R-IDEA-7870 (missing): Deposit pinned source, executables, briefs and all run outputs with a persistent identifier so outside readers can re-execute no id; searched deposit, persistent identifier, Zenodo in mg.txt/rp.txt/backlog; release held
- R-IDEA-7871 (partly done): Report the pinned-hash tests passing on two toolchains (CI VS 2022, local VS 2026) and run the X8 or X1 census on the CI build claim-strength.md:119 records 21 corpus and 26 humanised hashes passing on CI and study builds; census on CI build not run

## Retry policy

- R-IDEA-7538 (missing): Use keyed idempotent automatic resend where a provider offers idempotency keys, keeping no-resend where it does not git grep idempotency key in src/ai: none; no MG id (mg.txt: idempot finds only formatter idempotence MG-734)
- R-IDEA-7539 (partly done): After an uncertain call, check state instead of resending (verify-only), and add reconciliation where possible MG-341 pass (never sent, dispatched, incomplete, committed outcomes), MG-357 pass uncertain state; gap: no provider-side state check (none offered)

## Revision gate

- R-IDEA-7428 (partly done): The revision gate favours output close to metric bands (typicality pressure); add a novelty or surprise balance and measure the selection pressure MG-764 pass diversity-preserving selection, MG-279 pass novelty archive; pressure toward typicality within the reviser gate unmeasured, no id

## Revision loop

- R-IDEA-7373 (partly done): Replace the reviser that reseeds a window against the song's own median with bounded revision under a sound deterministic check, and give the revision loop a product entry point Product route `midigenesis_ws compose` (Table T2 c6c4fc05); reviser still seeded regeneration; comparison ledgered as MG-787 E29 pending

## Run harness

- R-IDEA-7022 (partly done): Harness logging: keep the full output of every command (no short tails), never run an unlogged second copy of a command, and check every return code MG-1044 attempt lineage and artifact integrity code (tests/evidence/kit); no check against unlogged reruns found

## Run provenance

- R-IDEA-7244 (missing): Record the P1 "p1-stream patch" definition and the patched binary sha256 (and the owner's build pick) in a committed file; today no committed file gives them rc1-methods-draft.md:68-74 states the gap; only field 1 of the lead run record is cited
- R-IDEA-7245 (missing): Name the build sha of the optimised-half MIDI production batches in a committed record (today taken from batch records at fill time) rc1-methods-draft.md:65; rc1-methods-draft-check.md:63-65

## Scope disclosure

- R-IDEA-7517 (partly done): State the cultural scope (12-TET pitch classes, 52 Western profiles, silent genre default) and announce the default instead of applying it silently Ethics premises verified in the paper; MG-819 pending E65 non-default genre presets; no announced genre default found

## Seam and cadence measures

- R-IDEA-7187 (partly done): Exploratory E17 transition-variant secondary: 24 plans with an added TRANSITION track, difference-in-differences per song with bootstrap CIs and a manipulation check variant plans folder docs/lab/round6/e17-transition-variants and tests/r6/e17/test_e17.py:126; the run belongs to MG-785 pending

## Search and ranking

- R-IDEA-7778 (partly done): Bar-level re-ranking of candidates toward a declared tension curve MG-028 tension targets pass; re-ranking is OPP-20 (docs/lab/eng-support/opportunities.md:713), no MG id

## Section plans

- R-IDEA-7473 (missing): Compute a long-range recurrence/structureness measure on MidiGenesis output to place the plan route beside learned generators git grep structureness / long_range in src/analysis at 456df5f31: none; no MG/RP hit

## Selection pressure

- R-IDEA-7544 (partly done): Bound selection pressure in evolutionary and best-of-N search (pool size, pessimistic selection, guards) so large effective pools cannot exploit the metric MG-622 pass anti-gaming target-band guards in evolve_search/refine; gap: no pool-size or pessimistic-selection bound

## Source cache integrity

- R-IDEA-7571 (missing): Resolve the 20 recorded hashes not found in the cache: re-fetch the recorded version or re-record the hash with a note, so every counted or contrary source has a verifiable copy no RP/MG/backlog item; downloads.py --verify reports but nothing tracks the 20 open entries (searched rp.txt, mg.txt, backlog.md for hash-not-found/cache)
- R-IDEA-7572 (partly done): Record sha256 for the 24 name-only cached copies (7 of them compared systems), so the integrity check can verify them instead of listing them as name-only citations.py:258-266 reports name-only copies but does not fail; no item records their hashes (searched rp.txt, mg.txt, backlog.md)
- R-IDEA-7573 (missing): Find lawful copies or record a reason for the 52 not-cached works and 62 works with no resolvable open-access PDF (several cited only as contrary evidence never read in full) no tracked task; R8F38 network utility deferred (OD-R8-13, backlog.md:1335: manual literature lookup only)

## Source licensing

- R-IDEA-7575 (missing): Record licences for cached sources (licence known for only 360 of 715 works) before any redistribution, for example the private MG-doc cache build_sources.py:244,611,652 records the OpenAlex best_oa_license only; no audit item found in rp.txt, mg.txt or backlog.md

## Source tooling

- R-IDEA-7741 (missing): Validation report line 'Duplicate study within a reason (counted twice)' is hard-coded to 0 and never computed docs/lab/paper/tools/integrate.py:473 per_reason_dupes = 0 with no later assignment; git grep per_reason_dupes finds only these two lines

## Spend control

- R-IDEA-7704 (partly done): Measure cap-hit rate and the completion cost of hard spend caps cap-hit counters src/ai/keys/budget.cpp:226 (MG-678 pass); measurement MG-778 E13 (pending)

## Statistics methods

- R-IDEA-7194 (missing): Validated two-sample permutation test of AUC = 0.5 (the E59 secondary is reported as not computed because only a paired sign-flip test is validated) git grep 'two.sample' finds only hodges_lehmann_two_sample (scripts/experiments/stats.py:510); backlog.md:104 lists a mann_whitney_auc oracle, not a permutation test
- R-IDEA-7202 (missing): Threshold-adjacent disclosure: when a p value or BCa quantile position lies within a tiny tolerance of its threshold, report it as threshold-adjacent with a higher-precision value beside it git grep 'threshold-adjacent|threshold_adjacent' finds nothing; no MG/RP id

## Strasheela

- R-IDEA-7403 (missing): Comparisons and checks not yet done: grammar-constrained decoding vs validate-and-repair, a pre-LLM composition language vs MGL, and SeraEdit and M6(GPT)3 numbers against their versions of record grep "grammar-constrained

## Structure evaluation

- R-IDEA-7862 (partly done): Compute a long-range structure measure (SI16+ or SSM section recurrence) on realised plans including X8 output against a human reference MG-266 SSM and recurrence metrics pass; no run on X8 output vs a human reference found
- R-IDEA-7863 (missing): Chance base rate for motif recurrence: measure planned motifs' interval patterns in unplanned output of the same engines no id; searched base rate, chance rate, unplanned in mg.txt/rp.txt/backlog

## Study design

- R-IDEA-7014 (partly done): Run the blocked LLM arms (plan language vs direct notes, roles vs a generalist, matched Claude vs Qwen, LLM album plans) with matched token, cost and time budgets and free-form prose briefs RP-031 in_progress (paid pilots); later study RP-190 pending
- R-IDEA-7015 (partly done): Freeze code SHA, executable hash, prompts, seeds, metric registry and analysis plan before testing, and lodge the preregistration with a third-party registry MG-769 pass (internal freeze); RP-029 done (internal preregistration); no external lodging found in rp.txt or backlog.md
- R-IDEA-7058 (partly done): Use oracle values as the primary analysis values, with product values beside them Recommendation written; owner or P08 reviewer decision pending (findings-backlog.md:584)
- R-IDEA-7070 (partly done): Decide which metric-validity gaps (outside reference, optimiser gaming test, graded construct sensitivity) the later study covers Owner decision pending (study scope); blind listening packet is MG-1045

## Study kit

- R-IDEA-7056 (partly done): Per-arm fidelity fields and checker, seeded interleaved arm order, an index.csv sha256 re-check command, and a typed refusal code in the attempt record MG-1043/1044 code: arm_order_index and lock_table_sha256 in tests/evidence/kit/records/refusal/attempts.jsonl:1; refusal_code in src/orchestration/gen_receipts.cpp:27; index re-check not confirmed

## Study readiness

- R-IDEA-7347 (missing): Readiness step that runs every registered arm end to end, checks arms differ on the build, and compares each method's minimum n with the planned n before sealing backlog.md:141 has typed readiness conditions (OPP-03) but not arm end-to-end or n checks

## themeKey

- R-IDEA-7402 (missing): Follow-ups to the sentence redesign: cross-section theme reuse via a song-level theme stream behind an opt-in theme_reuse parameter, and measurement at unit_bars 1 and 3 and other phrase structures git grep "theme_reuse

## three.way" in mg.txt)|Branching

- R-IDEA-7433 (missing): Test draft-branch three-way merge and promotion under interleaved editing and measure semantic-interference and conflict rates on musical work MG-385 pass is a UI contract only; MG-834 pass promote merges; no measurement id found (grep "merge conflict

## Timing measurement

- R-IDEA-7237 (partly done): Timing fields: server-reported timing, time to first token with streaming as its own field, connection reuse fixed by design, no other lane on the host during timed rows per-call client latency recorded in the audit (src/ai/consent/audit.cpp:126, MG-677); quiet windows used for timed entries; no server timing or time-to-first-token field (git grep ttft/first token in src)

## transcript content" in mg.txt); MG-1080 pending minimisation is a code change, not a measurement|Privacy measurement

- R-IDEA-7442 (missing): Measure the personal content of plan payloads and composition transcripts sent to providers no id (grep "payload

## Unrealised constructs

- R-IDEA-7330 (partly done): Realise or flag constructs that validate but generate nothing (energy-ramp ends, cadence goals, DEVELOPMENT/VARIATION intents, voicing, section.tension) MG-673 pass (TENSION and CADENCE realisation); energy-ramp ends and intents not confirmed

## withh" in mg.txt, "gatesProposal" in src)|Multi-agent evaluation

- R-IDEA-7422 (missing): Check which role profiles gate or withhold proposals (gatekeeping risk measured by Yang et al.) no MG/RP id or code flag found (grep "gatekeep

## Wording checks

- R-IDEA-7222 (partly done): Automated scan of filled RC1 reports and the Discussion for the forbidden word list ("shows", "significant", "better", "caused", "no difference", "musical" etc.); today only a manual wording check (date, checker, result) is required manual wording check in RP-207 spec FR-010; forbidden-wording scanners exist only for other docs (tools/repo_check/checks/evaluation_protocol.cpp:11, tools/repo_check/checks/accessibility_claims.cpp:115); no check over RC1 reports

## Workspace concurrency

- R-IDEA-7499 (missing): Dependency-aware staleness and merge check (a part against the harmony it was written for), or merging (OT/CRDT), to catch semantic interference in item-disjoint merges and cut over-refusal merge_conflicts.cpp checks items only (both_changed etc.); no 'semantic'/'crdt' dependency check in mg.txt or backlog.md
- R-IDEA-7505 (partly done): Keep draft alternatives accessible side by side rather than only promoting one MG-654 pass draft-branch promote and merge; no side-by-side alternative view found in mg.txt
- R-IDEA-7806 (partly done): Dependency-based semantic conflict check (a part depends on the harmony it was written against) as an alternative to refusing every proposal against a moved head MG-655 (pass) declared-scope commits refuse notes outside scope; no harmony-dependency conflict check found
- R-IDEA-7807 (missing): Scripted interleaving of human commits and agent proposals on one branch to measure the stale-refusal rate and three-way promotion behaviour Merge contract tests exist (tests/core_standalone/workspace_merge_conflicts_check.cpp:1, MG-385) but no interleaving measurement; no id

## Workspace editing

- R-IDEA-7021 (missing): A workspace edit operation that addresses a track or note by reference instead of only replacing the whole score, so reference faults can be expressed and tested git grep note_ref, track_ref, noteRef in src: none; no MG row or backlog row found (scoped regeneration MG-1059 is different)

## Workspace integrity

- R-IDEA-7342 (partly done): Test promotion three-way merge under interleaved editing and measure false refusals of valid proposals tests/core_standalone/workspace_merge_conflicts_check.cpp:1 (MG-385 conflict contract); false refusals in MG-775 (E06); interleaved promotion untested

## w3-fix/missing.md
# w3-fix missing and partly-done ideas (rev08-toulmin.json, pin f91f77541)

Scope: rev08-toulmin.json only (coordinator dropped rev02-link-verdicts.csv and rev01-link-ledger.csv; those stay with w3-s14). These rows supersede the w3-s15 rows for this file; most are dup-of earlier ids, cited in the evidence column.

## Checking what the plan and engines produce
- R-IDEA-13103 (partly): every failed plan attempt should carry code and position; budget/protocol failures lack them.
- R-IDEA-13104 (partly): repair turn still sends codes only; no located-vs-bare comparison.
- R-IDEA-13105 (partly): no rule- and lock-level validator soundness census.
- R-IDEA-13109 (partly): region edits are guarded by a whole-head base revision only; a wrong bar range applies silently without a content anchor.
- R-IDEA-13116 (missing): RNG stream stability under renames and bar insertion.

## Recovery and history
- R-IDEA-13119 (partly): power loss and failed fsync untested.
- R-IDEA-13121 (partly): second-machine archive transfer and schema refusal untested.

## Export
- R-IDEA-13117 (partly): no outside reader re-reads exports.
- R-IDEA-13118 (partly): MusicXML still drops some fields.
- R-IDEA-13143 (partly): overlap screen error rate unmeasured.
- R-IDEA-13144 (partly): no provenance/AI marks in exports; record not tamper-evident.

## Privacy and provider layer
- R-IDEA-13124 (partly): live relay/redirect test of allowlisted hosts.
- R-IDEA-13126 (partly): locality arm and full serving configuration per call.
- R-IDEA-13127 (partly): capability-gating benefit unmeasured.
- R-IDEA-13128 (partly): cost per valid output, local compute.
- R-IDEA-13129 (partly): cap-hit and billed-vs-declared checks.
- R-IDEA-13131 (partly): state-based completion check for normal-but-incomplete runs.

## Metrics, selection and measurement studies
- R-IDEA-13107 (missing): two-coder agreement on failure categories.
- R-IDEA-13111 (partly): engine seed spread unmeasured.
- R-IDEA-13112 (missing): budget-matched single agent vs role agents; shared plans and locks in parallel runs.
- R-IDEA-13133 (partly): optimiser-gaming hidden-endpoint test.
- R-IDEA-13134 (partly): genre bands not derived from a human corpus.
- R-IDEA-13136 (missing): diversity of retained alternatives vs random subsets.
- R-IDEA-13137 (missing): chord-tone ratio with independently inferred labels.
- R-IDEA-13139 (missing): range bounds vs unbounded overlap/crossing.
- R-IDEA-13140 (missing): cross-part metrics against shuffled and real references.
- R-IDEA-13142 (ledgered, calibration open): album reuse checker false-positive rate.

## Reproducibility and research reporting
- R-IDEA-13145 (missing): second-machine censuses and outsider trace.
- R-IDEA-13146 (missing): fixed-interface component-swap sign stability.
- R-IDEA-13148 (missing): about 40 contrary sources not in the MG-doc archive and several locator errors.

## w3-fix2/missing.md
# w3-fix2 missing and partly-done ideas (pin f91f77541)

Scope: full reads of rev17-edits.json (all 59 records, old and new text), rev17-findings.csv (all 151 lines) and rp-189/inventory.tsv (all 1422 rows), which w3-s17 and w3-review-audit had read only in part. Almost every request in rev17-findings.csv already has a row from w3-fix (rev08-toulmin.json) or w3-review-audit; those are listed as dup-of in receipts.tsv. rev17-edits.json and inventory.tsv add no new idea.

## Checking timing in exported MIDI
- R-IDEA-13200 (partly): pickup and metre are handled and tested inside the compiler; no independent onset and bar check over exported MIDI for swing and quantization, and no shifted/unshifted pair test.

## Role agents
- R-IDEA-13201 (partly): role locks and register advice exist, but false refusals and out-of-role "semantic escapes" are not counted per role.

## w3-review-audit/missing.md
# Missing and partly done ideas: part w3-review-audit

Pin f91f77541 (byte-identical to 456df5f31 for docs/lab/research-review-audit). Status evidence is in ideas.tsv. Funding and spend proposals are excluded by the receipts addendum.

## 400 USD study

- R-IDEA-8011 (missing): Continuity oracle for scoped edits: pitch-class overlap with the context (PCO), seam jump (SJ) and a copy-guard flag, each paired with requested-edit success and reported as a proxy, with golden cases. no MG id names PCO, seam jump or a continuity oracle for edits (searched mg.txt for continuity, seam: only MG-756/759/921 seam metrics between sections and MG-1062 motif continuity); held until A5
- R-IDEA-8013 (missing): Arm-D planner route: the scoped request plus a declared context payload (mg.region.context/1) given byte-identical to the native arm, replying with an MGL transaction. no MG id names the D planner (mg.txt searched for planner, arm D, region.context); master plan names "optional D planner" with no row (design-gap-routes.md:45-47)
- R-IDEA-8014 (partly done): Confirm at specify that each brief's base song is an MGL plan compiled at the brief seed and stored with its sha256; fix the reply kind per arm at P06. base_sha256 field in tests/evidence/kit/records/refusal/attempts.jsonl:1; confirmation at P06 not recorded (P06 is after X06)
- R-IDEA-8037 (missing): Correct MG-1109's dependencies to MG-1043, MG-1044, MG-1078, MG-1079, MG-1080 and MG-1081 (drop MG-1059). .autonomy/ledger.json at 456df5f31 lists MG-1109 depends on MG-1044 only
- R-IDEA-8038 (partly done): Add a fidelity field for the context given to each arm (a context-payload hash: empty for B, declared for C). context_sha256 field in the kit attempt records (tests/evidence/kit/records/refusal/attempts.jsonl:1); no product route sends a declared context yet
- R-IDEA-8046 (partly done): Check the five public corpora for the brief copy check, approve OpenEWLD and Mutopia with conditions, and fetch and fingerprint them (hashes only, untracked folder, stop rule on licence doubt). owner approved OpenEWLD and Mutopia (r14-corpus-licences.md:89-91); fingerprint command exists (tools/evidence/audit/audit_commands.cpp:1); no record of the fetch in RP ledger (RP-190 pending)

## Candidate studies

- R-IDEA-8091 (missing): Candidate study CS-3: plan-first (MGL plus engines) against an LLM writing notes directly, with a direct-notes arm and validator. not chosen for the 400 USD study (rev14-candidate-studies.md:210-238); no MG or RP id for a direct-notes arm (searched mg.txt for direct notes)
- R-IDEA-8092 (missing): Candidate study CS-4: how much of a song comes from the plan, the seed and the engine (variance decomposition). no MG or RP id (searched mg.txt, rp.txt for seed vs engine contribution)
- R-IDEA-8093 (missing): Candidate study CS-5: located repair against best-of-N resampling at an equal budget (the E29 follow-up). E29 (MG-787) is the registered offline entry; no equal-budget best-of-N id (searched mg.txt for best-of-N, resampl)
- R-IDEA-8094 (missing): Candidate study CS-6: tool grounding (no tools vs supplied facts vs interactive tools) with a fault-planting harness out of the agent's reach. no MG or RP id (searched mg.txt, rp.txt for tool grounding, fault-planting); T1/T2 (RP-210) are exploratory only
- R-IDEA-8095 (missing): Candidate study CS-7: role decomposition against one generalist agent at a matched budget, with per-role accounting. no MG or RP id (searched mg.txt, rp.txt for single agent, matched budget)
- R-IDEA-8096 (partly done): Candidate study CS-9: MIDI interoperability and round trip through named DAW tools. MG-1088..MG-1091 pending (DAW report schema, pack placement, scripted DAW edit and reimport compare, qualification)
- R-IDEA-8097 (partly done): Candidate study CS-10: workspace integrity under injected faults. MG-1092 pending (fault map and reliability tests)

## Citation hygiene

- R-IDEA-8056 (partly done): Back up 22 archive files to the private MG-doc copy, record the 11 missing link hashes and rerun build_sources.py, and resolve the empty neto2026.pdf. listed open in rev01-archive-reconciliation.md:97-100; manuscript says the empty backup file is to be replaced by the owner (manuscript.md:1722)
- R-IDEA-8058 (missing): Make the link-counting tool enforce the "independent review" rule it is described with (any review file counts today, latest wins). rev-tonight-redteam.md:49-52 (integrate.py does not check independence); no MG or RP id found (searched rp.txt, mg.txt for review independence)

## Evidence links

- R-IDEA-8065 (missing): Give the links that have no review a link review under their current reasons (RoCo, AGDebugger and the later additions), the only route to counting them. docs/lab/paper/validation-report.md:8 still reports 10 links without any review; no RP id names it (searched rp.txt)

## Licences

- R-IDEA-8102 (missing): Close the open licence items: record licences for 337 cited works, map 272 cached PDFs, add the FDL notice or a synthetic-stub note for the Qt doc stubs, record the W3C licence of xml.xsd, record the Anthropic terms version per key and review LM Studio terms. listed open in rev15-artifact-manifest.md:148-172; no RP or MG id (searched rp.txt, mg.txt for licence)
- R-IDEA-8104 (partly done): Scan fixtures and recorded data for secrets, local absolute paths and user names before a paper package, then clean paths or leave files out. scan done, no secret found (rev15-fixture-scan.md:196-198); path clean-up and xml.xsd licence line listed open (:186-195); MG-1031 pending (boundary secret scanner)

## Listening

- R-IDEA-8021 (partly done): Owner-only blind listening in one 60-minute session: F vs O first, then a garbage screen, fixed order and answer key outside the folder. listening packet tool ledgered MG-1140 pending; MG-1045 pending (blind listening kit); the owner session itself has no id
- R-IDEA-8100 (missing): Exploratory volunteer and owner blind keep/edit listening sub-study. owner questions O07 open (rev14-new-study-protocol-draft.md:828); no RP id (searched rp.txt for listening sub-study)

## Metric validity

- R-IDEA-8028 (partly done): Doc-versus-code disagreements found by the port (median of even counts, stepwise 0/0, energy-arc fit at zero variance, C_W scoring 0 when nothing is known, key verdict reading the legacy key, drums by role only, last chord in stored order, C_W weights with no source document), each with an acceptance case. recorded as MG-1106 acceptance cases; only the C_W SMF case has its own id (MG-1105 pending); no separate ids for D1-D3 or D5-D8 in mg.txt or backlog.md
- R-IDEA-8079 (partly done): 0 USD construct-check cards for the metrics the RC1 primaries depend on (realised key, chord-tone ratio, the two composites, accent alignment, leap recovery, gap fill and others), each with planted fixtures, expected values and an independent check. cards exist as research design; MG-1106 pending (composite member port), MG-1058 pending (accent_alignment fix), MG-1104 pending (planted gaming case); no id covers the full card set (searched mg.txt for construct check)
- R-IDEA-8081 (missing): Per-metric table of values before and after SMF round trip with role inference fixed, to show which metrics compare across import paths. no MG or RP id (searched mg.txt and rp.txt for round trip, format loss); MG-734 covers MGL format round trip only
- R-IDEA-8082 (partly done): Review the declared invariance relation table against the formulas (accent_alignment velocity tolerance, key-relative invariance, undeclared sub-beat and reorder cells). MG-1058 pending (accent_alignment fix and declaration); the full table review has no id
- R-IDEA-8084 (partly done): Test metrics marked resistant under a strong optimiser, not only weak random mutation. MG-1104 pending (planted gaming case for C_F/C_W); no stronger-optimiser study id (searched mg.txt, rp.txt for gaming, optimiser)
- R-IDEA-8085 (missing): Report per-metric reliability from seed variance and test-retest data across briefs. no MG or RP id (searched mg.txt and rp.txt for reliability, test-retest of metrics)

## Oracles

- R-IDEA-8047 (partly done): Settle the key-profile values of the theory oracle: read Krumhansl 1990 and Temperley's tables at the primary source, pin the three secondary libraries to commit SHAs, and unify the cited section number. values matched three libraries digit by digit (r8-key-profile-sources.md:56-160); primary-source read and SHA pins open; MG-1049 pending

## Paper records

- R-IDEA-8062 (missing): When the X8 re-measurement on the regenerated X38 corpus is committed, report its repair-turn split beside the original as a new sample; if the raw record is ever restored, check it against the committed hashes and re-verify the affected rows. no RP or MG id names an X8 re-measurement on X38 (searched rp.txt, mg.txt for X38, X8)

## Paper wording

- R-IDEA-8023 (partly done): Carry the narrowed C05 and C20 wording into the argument nodes and the manuscript. manuscript edits logged in research-review-audit/c05-c20-manuscript-edits.md; argument-nodes/C05.md and C20.md update not confirmed

## RC1 reporting

- R-IDEA-8051 (missing): Change the labels in technical report section 7.2 to match the fill sheets (not made: file was being edited by another agent). no later log records the 7.2 change (searched research-review-audit for "7.2" label fixes); RP-192 pending

## RC1 runs

- R-IDEA-8054 (missing): Offline realisation-variance row: engine seeds 6-10 as a separate sensitivity row at 0 USD. no RP or MG id names it (searched rp.txt, mg.txt for realisation variance, seeds 6-10)

## Reproduction

- R-IDEA-8089 (missing): Byte-reproducible build: two clean builds of one commit from two folders on one host give identical binaries (today 7 of 8 differ despite /Brepro). rev13-reproduction-plan.md:354 says no MG id yet; mg.txt and backlog.md searched for reproducible build and Brepro: none (MG-1012 is a release-folder manifest only)

## Songwriter guide

- R-IDEA-8030 (missing): Add a short "how to make the best MIDI files" section to the songwriter guide, each recommendation tied to the lane evidence. no RP or MG id names it (searched rp.txt and mg.txt for songwriter); depends on lane O closeout


## w3-s01/missing.md
# W3 slice 01: missing and partly-done ideas

Pin f91f77541. Rows come from ideas.tsv in this folder. Each line says why the idea counts as missing or only partly done.

## Import and export (what a musician can bring in and take out)

- R-IDEA-10103 (missing): a format-0 MIDI file imports as one merged track, so track names and roles are lost and role-based edits cannot work on it.
- R-IDEA-10113 (missing): no import for ABC notation or a plain JSON note list. Musicians with sketches in those forms have no route in.
- R-IDEA-10129 (missing): no format-0 export for hardware and hosts that need a single track.
- R-IDEA-10149 (missing): no SMF-track-to-composition-track import map. Findings on imported files can only give the SMF track number.
- R-IDEA-10132 (partly done): album export writes an export report, but plain `studio export --format mid` does not, so a single-file export gives no loss summary.
- R-IDEA-10101 (partly done): the `export_drop:` lines mix key approximations with real MusicXML drops. The summary does not show what was really lost for each target.
- R-IDEA-10100 (missing): `smf diff --drop-report` matches coverage per track row for any .mid target, so an export-report item can hide unrelated differences.

## Generation and editing controls

- R-IDEA-10114 (partly done): the studio CLI refuses the local provider, so a custom prompt cannot be sent to the loopback LM Studio model through a released command.
- R-IDEA-10116 (partly done): album seams check continuity, but no plan field declares the key relation from a closed list, and no label marks an undeclared relation.
- R-IDEA-10118 (partly done): range, lock and scale fields exist in pieces. There is no single declared plan field for leap limit and scale-only roles.
- R-IDEA-10153 (partly done): recipe texts now name their differences. The gap where three shipped genre presets fail the role-pairing check has no ledger row.
- R-IDEA-10144 and R-IDEA-10145 (partly done): lock and scope scoring still needs the R14 alignment (MG-1132) and the remaining P2 control notes (MG-1103).
- R-IDEA-10150 (missing): repeated CLI options are not handled the same way. `--findings` refuses a repeat, but `--brief` and `--prompt` silently keep the last value.

## Analysis of generated songs

- R-IDEA-10102 (missing): the key estimator returns only major or minor, so modal songs are misread by the key checks.
- R-IDEA-10130 (partly done): the validity metamorphic relations run on built-in cases and not on a song the musician gives.

## Recovery and failure reporting

- R-IDEA-10131 (partly done): failed AI generations have classes, but there is no closed list with a spend-refusal code, so a refused request is not named as such.
- R-IDEA-10146 (partly done): the native SQLite workspace oracle exists, but the Python one has not been retired under the three stated conditions.

## Reproduction and study method

- R-IDEA-10126 (partly done): the reproduction labels have no `failed` outcome (MG-1162 lists three labels).
- R-IDEA-10125 (partly done): selecting inputs by a rule from the closing manifest is described but not enforced by a tool.

## Statistics oracle and product parity

- R-IDEA-10141 (missing): `studio stats paired` reports no rank-biserial effect size, although the product computes it elsewhere.
- R-IDEA-10136 (partly done): the oracle defines the resample-index format, but the product exports no indices, so bootstrap bounds cannot be checked on the product's own draws.
- R-IDEA-10138 (partly done): the TOST conventions are written down, but TOST and the exact HL interval have no oracle coverage yet.
- R-IDEA-10156 (partly done): `hlExactInterval` still defaults to 0.90, and no planted test catches a call left at that default.
- R-IDEA-10137 (partly done): the 1e-6 accuracy limit of the generated t reference values is not confirmed as stated in the oracle protocol.

## w3-s02/missing.md
# Missing and partly done ideas: part w3-s02

Pin f91f77541. Slice 02 of the research-review-audit agents-1210b folder. Status evidence is in ideas.tsv. Funding and spend proposals are excluded by the receipts addendum.

## Workflow: generate

- R-IDEA-10202 (missing): Move the MGL song inputs that tests hash-check (songs/, songs2/ and ep-pilot/ 20 MGL files read by the X1 census, the 27 E17 transition-variant plans with manifest.sha256, and the cycles/ discovery-lab briefs rerun by catalog.discovery_lab) byte-unchanged into tests/fixtures, so the regression inputs no longer live in research prose folders. At f91f77541 tests/fixtures/x1_census holds only hashes_v1.tsv and hashes_v2.tsv (git ls-tree); the MGL inputs still sit under docs/lab/songs*, ep-pilot and round6/e17-transition-variants. MG-1187 renames existing round fixture folders only; no id moves these inputs. Searched .autonomy/ledger.json for x1_census, e17-transition, discovery_lab, cycles/.
- R-IDEA-10206 (partly done): Add a "How to make the best MIDI files (exploratory)" section to the songwriter guide: effort and token settings, how to write the brief, what to do when a song stops at the plan step, tools vs plan only, what a song costs, how to check the result with guards plus listening, and DAW hand-off wording ("notes read back in REAPER", Ableton untested); every row labelled process evidence, design rule or open, and finalised after T1b/T2/RR/O report. Draft exists in b10 (this file); docs/lab/songwriter-guide.md at f91f77541 has no such section (git grep "best MIDI" no hit). No RP id names it; R19-27 (songwriter guide, blocked on O lane and O4) per b102 part 2:39.
- R-IDEA-10209 (partly done): Make the pre-send worst-case cost check closer to what a song really costs (the dry-run worst case was many times the actual per-song charge), so a musician's cap is not consumed or refused by an over-large bound; until then, show both the worst case and the typical cost. MG-1153 (pending) reports estimated bound vs billed from recorded usage only; MG-1079 (pending) covers durable reserve; no id tightens the bound itself.
- R-IDEA-10214 (partly done): Make the lead melody engines follow the chords by default: the lab sweep found most lead engines largely ignore the chords (chord-blind). MG-620 and MG-621 (pass) add an optional strong-beat chord snap and FOLLOW HARMONY; tests/core_standalone/chord_aware_engines_check.cpp:1-4 states default output must not change, so engines stay chord-blind by default.

## Workflow: other: documentation governance

- R-IDEA-10203 (missing): Repoint the Round 5 song-craft register (checked by CTest governance.round5_research) away from the 20 research paths it cites before any of them is merged or deleted, including engineering-plan.md which the earlier map missed. No ledger id or backlog row names the song-craft register repoint (searched mg.txt and backlog.md for song-craft, round5_research); MG-1125 covers retire waves generally.

## Workflow: recover

- R-IDEA-10208 (missing): Tell the musician what a failed song means and what to do: a plan that ran out of room will fail again at the same settings (shorten or split the brief or raise the plan limit), a brief that stopped twice should not be retried with new seeds, while a refused (invalid after repair) plan is worth one retry with a new seed; nothing is ever resent automatically. No ledger id or backlog row gives the user a per-stop-class recovery hint (searched mg.txt and backlog.md for plan stop advice, recovery hint, retry advice); MG-1128 adds a single stop code only; the hint exists only as draft guide text in b10.
- R-IDEA-10211 (partly done): Record in each finished song which extra setting it actually used (longer plan, a repair turn, more role turns), so guide advice can be based on what helped rather than on guesses. MG-1134 (pending) aligns fullsong result.json with aisong fields and a checkpoint settings line; no field names per-song use of repair or extra turns (searched mg.txt for repair used, turns used)
- R-IDEA-10226 (missing): Fix the repair-turn payload: the repair request includes the previous answer verbatim (or excludes it), the same in both arms, decided before the seal. No code or id found: git grep "previous answer", previous_answer in src/ include/ at f91f77541: no hit; MG-1144 scope names the shared validator, not the repair payload.
- R-IDEA-10236 (missing): When a song must halt (a terminal stop), mark every remaining window not_attempted and stop the whole song cleanly, with ctest cases H1-H5. No ledger id or code names not_attempted windows or a whole-song halt (searched .autonomy/ledger.json text for not_attempted, halt whole; reported FAIL in the engineering F0 matrix per b103 part 2:57).
- R-IDEA-10237 (partly done): Pin the model id and dated snapshot in a run's protocol and have the driver refuse to send when the provider's model id changes (alias move or deprecation), never substituting another model; finished pairs are kept and the rest is administrative missing. MG-657 (pass) pins the model id in audit and run records; no id makes the driver refuse on mismatch (searched mg.txt for model id, mismatch, deprecat); MG-1155 (pending) provider capability fingerprint is nearest.
- R-IDEA-10248 (partly done): A paid or study run's preflight refuses a wrong build (binary sha256 not the pinned one) or a dirty source tree before the first send, so a musician's or study's songs always come from a known build. tools/evidence/equiv_run.cpp:151, :268 and op_child.cpp:353-357 record a dirty tree (MG-888) but do not refuse; the readiness row E-29 is folded into MG-1134 (pending) as acceptance.

## Workflow: other: reproducibility

- R-IDEA-10212 (missing): Record the Qt version in the freeze environment record (freeze-env.json lists MSVC, C runtime, ucrtbase and Python but not Qt), so a run of record can state its full toolchain. git grep -i qt in docs/lab/engineering/rounds/round6/freeze-env.json at f91f77541: no hit; MG-1000 checks the MG-769 record and freeze-env but names no Qt field.

## Workflow: other: research tooling

- R-IDEA-10215 (missing): Have the claim-matrix generator write the reason a "supports" row is left uncounted (for example an empty bibkey, row C01-R2) into validation-report.md, instead of a hand-written note. No id or backlog row (searched mg.txt, rp.txt, backlog.md for validation-report, uncounted, bibkey); listed open as M-29 in b100:85-88 and b102 part 2:149-152.

## Workflow: other: paper

- R-IDEA-10216 (missing): Once the receipt-2 reviewer is named, state the actual review form in the manuscript (internal AI-assisted or independent, by whom) instead of the general sentence that every review was a simulated AI-assisted pass (M-28). Open by design until the review exists (b100:83-84); RP-188 covers the RC1 draft and review generally.

## Workflow: other: study method

- R-IDEA-10223 (partly done): During study development, build both arms' texts from one template, cap arm-specific revisions, and log every prompt, schema or adapter change with the dev brief it followed and whether it was a bug fix or tuning, so one arm is not tuned more than the other. Accepted in b102 part 1:83 as v6 text; no ledger id names the change log (searched rp.txt and mg.txt for revision cap, change log); RP-196 (v6 text plus non-writer PASS) is the nearest. Status of the v6.x text is checked in b105 rows below.

## Workflow: other: experiment tooling

- R-IDEA-10229 (missing): Profile and fix the analysis-only path of mg_evidence entry analyze for E44, which hit its 900 s bound with no output and an empty envelope even with no build load (diagnostic only, never feeding the frozen record). No id or backlog row for E44 analysis profiling (searched mg.txt and backlog.md for E44, entry analyze, profil); b102 part 2:129 calls it a Round 8 offline health proposal.

## Workflow: other: research bookkeeping

- R-IDEA-10230 (partly done): Keep research scope from being lost or double-counted: give the claim-matrix patch (R19-10) a home, refresh the readiness register against the current design, spell NE5'/NE6' one way, add the P1/P2/P5 brief pools to the overlap audit so the study pool is shown disjoint, and call the closeout receipts "Receipt 1..4" to avoid the R-1..R-6 collision. RP-194 now exists in the paper ledger (pending), so the "existing RP-194" wording flag is resolved; the other flags have no id (searched rp.txt for R19-10, overlap audit).

## Workflow: other: run operations

- R-IDEA-10231 (partly done): Every paid or study driver honours a quiet-window PAUSE marker: it pauses only at song, line or segment boundaries and logs "paused", and the measurement window starts only once every driver has logged it. tests/evidence/ne6/ne6_test.cpp:89-93, :315-320 at f91f77541 test a --quiet-flag marker for the NE6' harness; b103:29 says only the P1 driver had it and the other lane drivers must show it; MG-1150/MG-1151 (NE6') pending.

## Workflow: other: experiments

- R-IDEA-10242 (partly done): Rerun the 11 corpus experiment entries on a later build only as separate new-build studies with their own question, manifest and label, stratified by build and never pooled with or replacing the frozen RC1 rows. backlog.md:102 has the rerun row (E02, E04, E07, E13, E29, E44, E48, E56-E59) with no MG or RP id; no per-rerun proposal exists.

## Workflow: hear

- R-IDEA-10243 (partly done): Check the licences of the exact FluidSynth library and SoundFont before any packaging (primary sources, register entry), with no bundle and no automatic install, so a musician can hear previews from a lawfully packaged synth. backlog.md:168 and :263 (FluidSynth rights feasibility, doc-only, after X06) with no id; MG-098, MG-294 and MG-514 (pass) give the optional FluidSynth preview with explicit SoundFont rights.

## Workflow: other: research records

- R-IDEA-10247 (missing): Fix the double-encoded text in the paper ledger (RP-005..RP-024 acceptance reads "2â€“3" instead of "2-3"), which every tool that copies the ledger, like the coverage rows, carries forward. docs/lab/paper/ledger.json at f91f77541 holds 20 lines with the "â€" byte sequence (grep -c); no RP id or backlog row names the encoding fix (searched rp.txt, backlog.md for mojibake, encoding). These are done records, so a fix needs the frozen-record rule (a wording note, not a rewrite).

## w3-s03/missing.md
# W3 slice 03: missing and partly-done ideas

Pin f91f77541. Rows come from ideas.tsv in this folder. The six files are versions v6 and v6.5 to v6.9 of one study design (b105 part 1, the 400 USD GEN vs P+ study), so each idea is listed once with sources in every version that holds it. The design's money rules (pots X, D and V, the n_G formula, billing pauses, key headroom, the tax basis and the allowance grid) are funding and spend items and get no idea rows here.

## Generating a song (what the model is asked to write and how it is checked)

- R-IDEA-10304 (missing): nothing checks that each 8-bar span of a song has at least one sounding note-on. A song can pass with a silent span, and the model gets no issue text telling it so.
- R-IDEA-10301 (partly done): validation exists and `window_check_draft` is a model-callable tool in real_validation. There is no harness mode that feeds the full issue text back as a plain user turn after every draft, the same for tool and no-tool routes.
- R-IDEA-10302 (partly done): curated per-role tool subsets exist. The census that rejects planted over-cap, hidden-state, hidden-range and write-capable helpers, or a readable earlier candidate, is not built (named as MG-1133 work).
- R-IDEA-10308 (partly done): the provider layer maps the API refusal stop reason. Nothing shows that refusal-like text without that signal goes to the ordinary repair path.
- R-IDEA-10311 (partly done): local pacing and bounded rate-limit retries exist. Pacing from the provider's rate-limit headers, with a 429 treated as a stop and never a key switch, does not.
- R-IDEA-10317 (partly done): the profile extraction and manifest scripts exist. The 40-path-per-arm zero-send run on the candidate binary waits on the MG-1127 mock adapter.

## Exporting and checking the MIDI

- R-IDEA-10305 (partly done): the SMF contract oracle and the NE5 multiset rebuild exist as tests. No single checker reports the eight file checks Q1-Q8 by name for one exported song. MG-1037 and MG-1038 are still pending.
- R-IDEA-10306 (partly done): the Q10 lineage checker and planted sidecars exist in tests. The product writes no per-note origin sidecar, so a musician cannot see which notes the model wrote and which an engine filled.

## Recovering from crashes and outages

- R-IDEA-10313 (partly done): the project lock records the holder's process id. Stale-lock takeover after replay, and halting with no send on a corrupt journal, have no fixtures (RP-202 pending).
- R-IDEA-10312 (missing): no code reads a provider status feed or counts consecutive transport or 5xx failures as an outage, and none applies a restart rule.

## Experiment and repository tooling

- R-IDEA-10314 (missing): there is no fresh, isolated workspace per study cell with a hashed clean listing and unreadable earlier candidates. The design lists it as an engineering prerequisite without an MG id.
- R-IDEA-10324 (partly done): the LF rule in .gitattributes covers only the h1-record folder. The b105 design files have no rule, so a Windows checkout may not hash like the blob.

## w3-s04/missing.md
# w3 slice 04: missing and partly done ideas

Pin f91f77541. Rows in ideas.tsv of this folder.

## Hearing and listening

- R-IDEA-10432 (missing): the 15 ms fade-in of listening excerpts has no cited source, and the render path match was never confirmed. A short source note would close it.
- R-IDEA-10433 (missing): excerpts rated garbage should become tracked defect rows; the rule exists only in the protocol.

## Generating songs

- R-IDEA-10425 (partly done): role tools are read/analyse/propose only, but no test plants a wrong tool conclusion to see whether a role follows it.
- R-IDEA-10427 (partly done): lint already finds duplicate names and channel overflow, but the repair turn does not get those hints and not every failed plan has a diagnostic.
- R-IDEA-10430 (partly done): adherence checks a JSON brief, but cannot read the stated form (with ranges) from a free-text brief.
- R-IDEA-10436 (missing): no check that each 8-bar span of the fixed form has a new note.

## Recovering from trouble

- R-IDEA-10437 (partly done): local pacing and rate-limit retries exist; status-feed outage detection and header-based pacing do not.
- R-IDEA-10438 (partly done): project locks record the holder pid, but no request journal has fault fixtures (disk full, corrupt journal, killed child).

## Study analysis and setup tooling

- R-IDEA-10402 (partly done): roots record, manifest and extraction scripts exist; the reviewer's completeness check and the ceiling receipt do not.
- R-IDEA-10407 (missing): no offline profile of E44's analysis step to tell slow from hung.
- R-IDEA-10421 (missing): the stats library has the exact McNemar test but no mid-p value beside it.
- R-IDEA-10435 (partly done): the provider maps the refusal stop reason; the study scoring rule for refusals is only in the design.
- R-IDEA-10444 (partly done): the LF rule in .gitattributes covers h1-record only, not the b105 design files.

## Documentation

- R-IDEA-10408 (partly done): the Terminology line is in the paper; the wider removal of round wording is still pending.
- R-IDEA-10422 (partly done): Newcombe is in the References, but the source register has no entries for the statistics methods.
- R-IDEA-10423 (partly done): most review findings were applied; the 531 note in fact-fixes.md, the O2 reason and the cost-gap breakdown remain.
- R-IDEA-10429 (partly done): gate test counts are marked as ledger-only because the gate logs are not committed.

## w3-s05/missing.md
# Missing and partly done ideas: part w3-s05

Pin: f91f77541. Source folder: docs/lab/research-review-audit/agents-1210b/ (b13 to b17 and the b130 draw fixture).

## Workflow: export

- R-IDEA-10500 (missing): the evidence bundle writer refuses archives past the plain zip limit, so a long run's
  MIDI and records cannot be packed into one verifiable bundle. Needs zip64 or a split archive in mg_evidence.

## Workflow: recover

- R-IDEA-10502 (missing): no written rule says how a quiet-window entry that fails after a clean start is recorded
  (not_run with cause, no further attempt) or whether it counts toward the experiments-done verdict.
- R-IDEA-10521 (partly done): MG-1134 records per-window outcomes, but no report shows failed windows by stage and
  window order, so early-failure cascades between arms stay hidden.

## Workflow: generate

- R-IDEA-10522 (partly done): studio adherence measures brief following, but the study has no published check that
  its adherence features are computed by no generation tool, so it cannot serve as a tool-blind secondary outcome.

## Workflow: edit

- R-IDEA-10524 (partly done): the C05 claim now names CSyMR and ScoreSpeak, but ScoreSpeak's full text is unread, so
  the one music score-editing comparison found cannot be counted.

## Workflow: other (results backup and run scheduling)

- R-IDEA-10501 (missing): files over the 100 MB push limit have no stated route in the private results repository;
  one local exclude line is all that kept a 358 MB bundle from blocking every push.
- R-IDEA-10503 (missing): the 15-minute automatic results backup has no logged pause and restart for quiet windows.

## Workflow: other (research tracking and governance)

- R-IDEA-10516 (missing): the research ledger is still schema v1 with free-text status and no checkable close record
  (commit and file sha256) or MG links, and it sits under docs/ where it counts against the docs cap.
- R-IDEA-10517 (missing): no tool or test reads docs/lab/paper/ledger.json; ids, predecessors and evidence paths are
  checked by hand, and the 12-09 audit found four days of unrecorded work.
- R-IDEA-10518 (missing): MG entries that came from research name their source in free prose; a fixed
  "source: RP-NNN" form checked by mg_ledger lint would make hand-offs traceable both ways.
- R-IDEA-10519 (missing): research checklists lack the nine research items (frozen files with sha256, outcome-blind,
  holdout pruning, primary sources, no fabricated listening, paid cap, exploratory label, evidence per FR, hand-off).
- R-IDEA-10520 (missing): CLAUDE.md's research section still lists "specs" without saying MG specs, so a strict
  reading forbids research's own specs/rp-* folders.

## w3-s06/missing.md
# w3 slice 06: missing and partly done ideas

Pin f91f77541. Grouped by the workflow each idea affects.

## generate

- R-IDEA-10602 (missing, feature): Raise or derive the album-bible stage output limit: the current model truncates the album bible at 4096 output tokens (stop_reason max_tokens, bible held), so the album plan cannot be written. Why: Only post-experiments-sweep.md:25 (item 7) names it, waiting on a research and owner ruling; no MG id. src/ai/provider/structured.cpp:460 caps structured requests at min(cap, 4096); git grep for an album-bible limit in src/orchestration found no derived value.
- R-IDEA-10617 (partly done, research): Design rules for any tools-on versus tools-off song study: analyse every brief by the arm it was offered (not only runs that called a tool), report tool-call rate per arm and model, change only tool access, fix the turn budget, split rule-checkable outcomes (key, form, locks, ranges) from overall quality, and report Claude and local Qwen separately. Why: Lane O vs O-min tools-off pilot is ledgered (R-IDEA-7209, R-IDEA-7250); git grep for 'intention-to-treat|tools offered|tool-call rate' in docs/lab at f91f77541 finds only round7-research-design.md and archive files, no rule splitting rule-checkable from overall outcomes.

## hear

- R-IDEA-10614 (missing, feature): Two optional checks on the one listener: repeat 2 part-A pairs later with sides swapped to describe self-agreement, and add one synthetic deliberately broken excerpt to part B as a low anchor (excluded from counts) to show the garbage label is used. Why: git grep -i 'anchor' in src/cli/studio/studio_listen.cpp and src/analysis/listening at f91f77541: 0 hits; no repeat-pair option found.
- R-IDEA-10615 (missing, research): Open research questions for listening to generated MIDI: does a 45 s excerpt from the 30% point represent the whole song, how large is the louder-sounds-better bias at matched RMS, and how much does the General MIDI SoundFont renderer shape judgements of symbolic music. Why: No source or study found; related renderer note R-IDEA-7554 (partly done); start bar and section are now logged (studio_listen.cpp:267-292) so position can be described.
- R-IDEA-10616 (partly done, documentation): Add the listening-method sources (MUSHRA, BS.1116, BS.1770, small-panel critiques, pairwise choice, thin slices, order and AI-label effects, fatigue, ODAQ) to the source register before the paper cites them, each marked by how much was read. Why: docs/lab/paper/SOURCES.md at f91f77541 holds Wester 2015 and Shank 2023 (grep counts 2 and 3) but not Belfi 2018, Schellenberg 2012, Torcoli 2023, Varadhan 2025, Mantiuk 2012 or BS.1770.

## other: experiment analysis

- R-IDEA-10619 (partly done, tooling): A standard paired-binary analysis command for exploratory lane studies: keep each cell's last attempt that reached the model, class refused and capped cells apart from failures, give paired tables with method-10 intervals and the protocol's verdict rules, as one evidence command instead of a research Python file under docs/lab. Why: The script exists only as docs/lab/research-review-audit/agents-1210b/b31/paired_analysis.py (outside scripts/experiments); studio stats proportion (MG-900) gives intervals only; closeout reports RP-207 pending.

## other: experiment statistics

- R-IDEA-10611 (partly done, tooling): Statistics edge conventions written as contract and fixed together in product and stats.py: exact Wilson boundaries, binomial p at n = 0 is null with 'no trials', McNemar with no discordant pairs, TOST conventions, a rank-biserial field, and a guard for spearman_halfwidth near |rho| = 1. Why: 'no trials' at scripts/experiments/stats.py:1981 and src/analysis/stats/experiment_stats_proportion.cpp:107; exact Wilson boundaries implemented (R-IDEA-10134); no contract text found for the McNemar, TOST and spearman clamp items.

## other: key estimation checks

- R-IDEA-10610 (missing, research): Redesign the key-estimation entry (E52) with enough clusters for its registered method, as a candidate for a later study, while its registered not_run stays reported. Why: Backlog only (b22:47, owner question PB-F20); no RP or MG id found in docs/lab/paper/ledger.json at f91f77541.

## other: paper sources

- R-IDEA-10618 (partly done, documentation): Register the tool-use literature found (CSyMR, MCPGauge, cross-component interference, OSWorld-MCP, harness effects, Loop Copilot and others), narrow the C05 counterargument wording in light of CSyMR, and read ScoreSpeak in full. Why: CSyMR is in docs/lab/paper/evidence/literature/C05.json:87 and SOURCES.md; the other 11 arXiv ids have 0 hits in SOURCES.md at f91f77541; argument-nodes/C05.md:5 still says 'no study measures musical-tool diagnoses'.

## other: research records

- R-IDEA-10609 (missing, process): Record-keeping process: number deviation entries when they are appended (not when reserved), keep one amendment place per study, fix the wording of RC1 exploratory versus post-RC1 exploratory study, and use a shorter rulings format. Why: No rule found in docs/lab/paper/deviations.md headers or CLAUDE.md at f91f77541; RP-195 covers round wording only.

## other: run records

- R-IDEA-10607 (partly done, tooling): Make operator log lines trustworthy for outcome-blind readers: record the paid line that actually ran beside each entry (the concurrency text was copied unchanged across entries), keep result fields out of process lines, and verify bundles against their raw byte copy, not the normalised content part. Why: b22:62 says offline-run3.sh adds the end line from E04 on; the result field still sits beside process fields in operator lines; no split found by git grep 'concurrent paid line' in tools/evidence at f91f77541.

## other: studio CLI

- R-IDEA-10620 (missing, feature): When a studio subcommand does not exist, name the full command in the error (today 'studio album links' fails with "unknown studio command 'album'" although other album commands work). Why: src/cli/studio/studio_core.cpp:625 at f91f77541 builds the message from p.words[0] only.

## other: study governance (copy-guard rule files)

- R-IDEA-10603 (missing, documentation): Reword q9-rule-v3 and q9-cases-v3, which still say they are aligned to and decide Q9 for design v6.8, so they name the design that cites them; until then the H1 record states the reading. Why: git ls-tree of docs/lab/research-review-audit/agents-1210b/q9-q11/ at f91f77541 shows only q9-rule-v3 and q9-cases-v3 as newest (no v4); rewording waits for a later revision because it changes the hashed files.

## recover

- R-IDEA-10606 (missing, process): Keep experiment song files safe before cleanup: offline entries' indexed songs lived only under a run worktree's out/ folder, not in the bundles or the private results repository, so copy or back them up before any worktree removal. Why: Not checkable from the repository (MidiGenesis-out is out of scope for this read); no tracked backup step for worktree-only song folders found by git grep 'rc1-exec2' in tools/evidence and scripts at f91f77541.
- R-IDEA-10608 (missing, tooling): Paid driver lessons: stop a driver after a run of consecutive zero-token refusals instead of walking through later rows, and test the key switch with a driver-level mocked HTTP 400. Why: git grep for a consecutive-refusal stop in tests/tools and scripts at f91f77541 found none; no MG id in .autonomy/ledger.json.

## w3-s07/missing.md
# Missing and partly done ideas: part w3-s07

Pin: f91f77541. Source folder: docs/lab/research-review-audit/agents-1210b/ (b37 to b56, b4 and b5).

## Workflow: generate

- R-IDEA-10700 (partly done): the tools-off role option exists only on an unmerged reserve branch. It needs a ledger
  id, tests and a merge to main.
- R-IDEA-10706 (missing): E11 pools come from engine seeds of one plan. Any reuse needs pools from independent plans.
- R-IDEA-10729 (missing): no stated or tested route rule says that a window which fails all its repairs is skipped and
  the song goes on. Without that rule, one hard window can end the whole song.
- R-IDEA-10730 (missing): the tool route does not cap tool calls per turn. Nothing sets parallel tool use off.
- R-IDEA-10732 (partly done): brief and seed input is ledgered (MG-1133). Building every request phrase from brief
  values, with no fixed reference literals (FS-B+), has no id.

## Workflow: edit

- R-IDEA-10731 (missing): no record says whether the final answer equals the last checked draft. A musician cannot
  tell whether the kept song is the checked version.

## Workflow: recover

- R-IDEA-10701 (missing): aisong result.json has no exit code, validator verdict or lock-violation list. The rc has
  to be rebuilt from driver logs.
- R-IDEA-10704 (partly done): "one folder per attempt" is only a lane rule. Rank and other offline steps can still
  overwrite an earlier attempt.
- R-IDEA-10725 (missing): the bench writes no record for a refusal before send. It also keeps .mgl files from failed
  plans without a flag, so rank pools can take them in.
- R-IDEA-10734 (partly done): error classes are ledgered (MG-1149). The timeout bound that separates provider-side
  from model-side stops, the rerun-once rule and the per-arm report are not.
- R-IDEA-10738 (missing): only one cumulative song index exists. No per-block copy is kept at block end.
- R-IDEA-10742 (partly done): the analysis-only rerun of E44 on its recorded calls is approved but has not run.

## Workflow: hear

- R-IDEA-10718 (missing): the source register has no libebur128 entry, and BS.1770-5 is not upgraded to full text.

## Workflow: export

- R-IDEA-10720 (missing): CLAUDE.md has no words for a REAPER Lua scripting exception. DAW automation work cannot
  start under the C++-only tooling rule until it does.

## Workflow: other

- R-IDEA-10702 (missing): paid-lane drivers live outside git (MidiGenesis-tmp) with no pinned hash. A run cannot be
  repeated with a proven driver.
- R-IDEA-10703 (partly done): the method-minimum guard works only at analysis time. There is no pre-seal check that
  primary commands exist, that arms differ, or that known faults are listed.
- R-IDEA-10705 (missing): E04's corpus source is not named in the regen list, so its third source stays not
  estimable.
- R-IDEA-10707 (missing): reuse needs corpora and pairs that earlier analysis and product tests never saw.
- R-IDEA-10722 (partly done): the literature scope decision is open until X06.
- R-IDEA-10723 (partly done): the docs-merge decisions (named-commit rule for pinned protocols, the 167 hand-off
  files) are open.
- R-IDEA-10724 (partly done): the pre-result manuscript patches are applied. The CS-12 row and the post-result fills
  are not.
- R-IDEA-10733 (missing): there is no public timestamped posting of the protocol hash and no named independent
  reviewer. Both wait on owner decision 2.
- R-IDEA-10735 (missing): no check shows that each guard band can be reached on mock songs of the study form, and
  there is no blind fallback picker.
- R-IDEA-10736 (partly done): the follow-up study draft and its red team exist. The draft is not frozen: owner
  decisions and four engineering confirmations are open.

## w3-s08/missing.md
# w3 slice 08: missing and partly done ideas

Pin f91f77541. Grouped by what a musician (or the study run on their behalf) does. One or two lines each; full
evidence is in ideas.tsv.

## Generate a song with AI

- R-IDEA-10802 (missing): write long plans in two steps, section outline first, then details per section.
- R-IDEA-10809 (missing): record a route failure after a valid plan (for example HTTP 503) as its own class, apart
  from a refused plan.
- R-IDEA-10817 (missing), R-IDEA-10857 (missing, dup): report acceptance by repairs used and make the
  continue-or-halt choice after a window runs out of repairs a fixed, recorded setting.
- R-IDEA-10850 (partly done): stop a song at the first of several limits and record which one; missing are a
  wall-clock song limit, the "which limit stopped it" field and per-request running totals (MG-1127 covers the USD cap).
- R-IDEA-10852 (partly done): curated per-role generation tools in full-song windows; missing are the final selector
  (gen-t is a stand-in), the role binding per window and a metric-leak check per set.
- R-IDEA-10819 (partly done): strict fixed tool subset per arm; missing are the final selector, metric-tool removal
  and a per-window tool-call log with ids.
- R-IDEA-10806 (partly done): a frozen provider-side versus model-side stop classifier; only rate-limit retries exist.
- R-IDEA-10820 (missing): local Qwen runs record model id, quantisation, model file hash and server version, and mark
  settings the server ignores as declared only.

## Inspect and check a song

- R-IDEA-10854 (missing): registry score readers that can read a workflow draft branch, so the song route and the MCP
  server share one handler set.
- R-IDEA-10824 (partly done): a declared-versus-realised form verdict; only self-similarity metrics and a heatmap exist.
- R-IDEA-10825 (partly done): motif recurrence measured from the exported notes rather than the in-memory song.

## Album

- R-IDEA-10843 (partly done): `studio album links` does not exist; the album revision itself is ledgered (MG-1111).

## Export and keep songs

- R-IDEA-10827 (partly done): an export loss list of everything SMF export drops or changes.
- R-IDEA-10800 (partly done): checks for split evidence bundles (parts, rejoined whole, zip manifest); one-index
  checks are ledgered (MG-1044).
- R-IDEA-10830 (partly done): a binary hash at every invocation and per-attempt folders in the product run record.
- R-IDEA-10808 (missing): an explicit process status per bench cell (run, failed, not run for cap, not started).

## Listening

- R-IDEA-10839 (partly done): route each listening defect line to the findings backlog or engineering by a fixed
  rule; unblind already writes the lines.

## Research method and reporting

- R-IDEA-10848 (missing): a pinned, rerunnable power simulation script for the study's probability table.
- R-IDEA-10804 (missing): before a pilot, run every arm end to end on the study build through the outcome checker,
  with a request-hash test and interval-method minimum checks.
- R-IDEA-10807 (missing): count a lesson as addressed only when its named check passed on the build that uses it.
- R-IDEA-10831 (partly done), R-IDEA-10832 (partly done): entry follow-ups and redesigns before reuse (corpus source,
  split route, velocity relation, cluster minimum, independent key finder).
- R-IDEA-10803 (missing): a manuscript section on what RC1 could not show and the rule each lesson becomes.
- R-IDEA-10834 (missing): two possible later methods papers, each a separate decision.
- R-IDEA-10840 (missing): a version 2 research ledger schema with a read-only check.

## w3-s09/missing.md
# Missing and partly done ideas: part w3-s09

Pin: f91f77541. Source folder: docs/lab/research-review-audit/agents-1210b/ (b76 r19 registers, b8, b80 to b85r6, b87).
Funding and spend proposals are excluded. No result values are copied.

## Workflow: generate

- R-IDEA-10912 (partly done): Make the reservation input estimate closer to real input (chars/2 and a fixed 4000-token
  estimate are about twice real input), so the allowance a musician sets is not shortened by the estimator. Still
  missing: a fixed estimate exists; a closer estimator with a stated margin is missing.
- R-IDEA-10917 (missing): When the in-loop check accepts a draft, end the attempt with that checked draft byte for byte
  as the answer, with no further request.
- R-IDEA-10919 (missing): Allow one tool call per turn in the tool arm, so the check budget is equal across arms.
- R-IDEA-10920 (partly done): An inlined song-facts block (score_summary and score_sections output for the window's base
  snapshot, canonical JSON, sha256 logged per window) and a matched-request hash test with planted one-character
  differences. Still missing: the readers exist; the block, its hash log and the test are missing.
- R-IDEA-10923 (partly done): The critique stage defaults to one round and keeps the revised draft; state the default in
  the settings line and let a run set it explicitly. Still missing: the option and JSON field exist; the settings-line
  rule is missing.
- R-IDEA-10943 (partly done): An engine precondition can fail after a plan passes validation; validate those
  preconditions. Still missing: some preconditions are checked; the full list is missing.
- R-IDEA-10968 (missing): Route tests that the ceiling is hidden from the model (sentinel), that prompts are prefix-
  equivalent across arms, that nothing adapts to the remaining budget, and that each song runs in one process.
- R-IDEA-10970 (missing): Every aligned 8-bar span holds at least one note onset.

## Workflow: edit

- R-IDEA-10930 (partly done): Locks hold on every mutation entry point, including export transforms, and bind to the
  caller, not only to a role label. Still missing: section locks guard edit paths; export transforms and caller binding
  are missing.
- R-IDEA-10942 (missing): Every user control states its declared effect and invariant, tested so the control changes
  only what it says.

## Workflow: hear

- R-IDEA-10936 (partly done): The analyzer reads only the first lead track (fact stated at 3190b5597); score all melody
  tracks. Still missing: melody metrics merge lead tracks; theme recurrence for MGL songs is missing.
- R-IDEA-10940 (partly done): A structure recurrence audit (advisory), and motif recurrence measured on re-imported
  notes with metadata stripped, so recurrence is not inflated by stored motif labels. Still missing: a recurrence metric
  exists; the metadata-free measure and the audit are missing.

## Workflow: recover

- R-IDEA-10909 (partly done): Count truncated-role fallbacks after the fact from each run's final-folder wire log (never
  segment copies), one line per run with U and L counts, from a fixed template. Still missing: a template exists; the
  counting command is missing.
- R-IDEA-10916 (missing): A tool-loop failure uses up a repair instead of skipping all repairs; repair states include
  not_attempted and the rule is printed in result.json; behaviour after a window runs out of repairs is stated; a non-
  truncation failure marks the remaining windows instead of silently halting the run.
- R-IDEA-10948 (partly done): A per-request reservation journal: a reservation is released only if the request never
  left, with crash points tested. Still missing: a durable reserve exists; the per-request journal and crash tests are
  missing.
- R-IDEA-10950 (partly done): A run of consecutive zero-token spend refusals stops the driver; the credit-balance 400
  message is matched; a mocked-400 driver test. Still missing: key rollover on credit exhaustion exists; the driver stop
  and the mocked test are missing.
- R-IDEA-10953 (missing): lab rank keeps each attempt in its own folder, and a brief that yields no candidates is
  recorded as "no candidate" instead of failing with the pool_file error.
- R-IDEA-10957 (partly done): Drivers check fallback through structured result.json fields, never a grep pattern, with a
  no-send test. Still missing: the fix lives outside the repository; a repository check is missing.
- R-IDEA-10966 (partly done): A provider-side halt reruns once as the same cell in its own -a2 folder, keeping attempt
  1; a driver fault gets one rerun after a dated deviation entry; double halts are reported. Still missing: the rule
  exists; a driver check is missing.
- R-IDEA-10967 (partly done): Keep every song as .mid plus .mgproj with result.json, dry-run.json, wire log, checkpoint,
  settings line and a sha256 index, never overwritten. Still missing: .mid keeping exists; .mgproj and full records for
  fullsong are missing.
- R-IDEA-10975 (partly done): A refusal classifier that types content refusals apart from other failures. Still missing:
  some failure codes exist; a content refusal class is missing.

## Workflow: export

- R-IDEA-10928 (partly done): SMF export reports what it loses (chord map, motifs, energy and tension, roles guessed
  from program, same-pitch overlaps rewritten) with counts, and refuses to lose locked notes; the decompiler keeps same-
  pitch overlaps. Still missing: export works; the loss report, counts and locked-note refusal are missing.
- R-IDEA-10929 (missing): A repeatability contract per artifact: which outputs repeat byte for byte and which only as
  canonical notes.
- R-IDEA-10960 (partly done): Record the W3C licence line for xml.xsd in the MusicXML schema SOURCE.md. Still missing:
  the licence of xml.xsd is not recorded.
- R-IDEA-10974 (missing): The evidence bundle writer handles archives past the zip limit, and files over 100 MB have a
  stated route in the results repository.

## Workflow: other (cost records, run safety, study readiness, statistics)

- R-IDEA-10911 (partly done): Log an uncached-equivalent cost beside the cache-priced booked cost, and log cache-write
  tokens per request, so spend can be compared across runs with and without caching. Still missing: cache token fields
  are read; the uncached-equivalent figure and per-request cache-write log are missing.
- R-IDEA-10918 (partly done): A tool identity package (source, handler entry, schema sha256, handler digest, side-effect
  class, snapshot read) and a no-send census of the tools offered per request, hash-matched across arms. Still missing:
  census and identity exist for the GEN subset; the cross-arm hash match is missing.
- R-IDEA-10926 (partly done): A paid run's preflight refuses a wrong build or a dirty source tree before the first send.
  Still missing: a dirty tree is recorded; the refusal is missing.
- R-IDEA-10927 (partly done): Hash the executing image at launch and record it, with a test that swaps the binary and
  expects a refusal. Still missing: the listen command hashes itself; other commands and the swap test are missing.
- R-IDEA-10947 (partly done): Integer micro-USD amounts and cache-write and budget-token fields in every record. Still
  missing: key ring uses micros; other records still use decimal USD.
- R-IDEA-10949 (partly done): The key ring and real_validation use different worst-case estimators, and the ring books
  truncated answers as unbilled; use one estimator and reconcile booked-zero classes (HTTP 400 and above with no usage)
  against billing. Still missing: billed and booked are split in some reports; the single estimator is missing.
- R-IDEA-10955 (missing): An experiment entry's analysis step can hit the 900 s runner bound under load; give analysis
  its own stated bound or run it serially.
- R-IDEA-10956 (missing): Re-analysis of an entry finds its fixtures under --root when the tree comes from git archive.
- R-IDEA-10958 (partly done): Exact Hodges-Lehmann in tost_paired and a minimum-n check per statistical method.

## w3-s10/missing.md
# Missing and partly done ideas: part w3-s10

Pin: f91f77541. Source folder: docs/lab/research-review-audit/agents-1210b/ (b88 to b99 and h1-staging).

## Workflow: generate

- R-IDEA-11003 (partly done): `--tool-turns N` exists for the gen-t census path, but the full-song route has no
  bound on tool calls per window and does not record one (MG-1133).
- R-IDEA-11008 (missing): `--role-tool-turns N` and `--role-tools off` exist only on a reserve build; the main
  build gives the musician no per-role control of tool turns.
- R-IDEA-11010 (missing): the F16 brief grammar (seeded choices, checks V1-V9) is a hand procedure; no command makes
  or checks such briefs.

## Workflow: edit

- R-IDEA-11009 (partly done): the effective pitch range of each role comes from several files that disagree; no single
  table or command shows the range a role will really use. Briefs can carry role_ranges (MG-1054).

## Workflow: recover

- R-IDEA-11006 (missing): result.json of a resumed run folder lists only the last process's wire results, so a
  resumed song's full request history is not in its result file.

## Workflow: other

- R-IDEA-11005 (missing, audit): aisong writes no per-song cells file, so song outcomes must be rebuilt from
  result.json and logs.
- R-IDEA-11007 (missing, audit): bench cell rows lack the effort and tool-iteration limit actually used.
- R-IDEA-11011 (missing, record integrity): roots_record.py and models_page.py do not refuse to run when edited.
- R-IDEA-11014 (missing, timing): the per-request wall-time timer includes the credential read.

## w3-s11/missing.md
# W3 slice 11: missing and partly done ideas, by theme

Pin f91f77541. 38 of 40 files read in full (eight earlier Q9-Q11 versions read via line-by-line diffs against their
read later versions); the two T2 analysis files are deferred as outcome-bearing.

## Editing a song and hearing whether the edit fits

- R-IDEA-11129 (missing, dup-of R-IDEA-8011): a continuity measure for scoped edits (pitch-class overlap, seam jump,
  copy guard). Nothing tells a musician or a study whether an edited span joins its neighbours; no id or code exists.
- R-IDEA-11130 (missing, dup-of R-IDEA-7120): a groove-similarity companion so drum-only edits get a continuity
  reading too.
- R-IDEA-11111 (missing): the hard range gate checks a track against its role default, not the instrument it plays
  (a trumpet lead is gated as synth lead 36-96). A musician who picks a real instrument can get wrong range refusals.
- R-IDEA-11132 (missing, dup-of R-IDEA-8013/8014): a paid planner route that gets the same declared context as the
  native generator and returns a transaction under the same locks. No id covers it.

## Generating with a model and knowing what to expect

- R-IDEA-11127 (missing, dup-of R-IDEA-7392/12037): test whether the local Qwen path repeats its output under fixed
  settings. The paper says it is untested, and no test or entry exists.
- R-IDEA-11104 (missing): record time to first byte and connection setup apart from total request time. Today the
  only latency includes a fresh connection per request, so slowness cannot be traced.
- R-IDEA-11128 (missing): add the optional songwriter-guide line that tool access by itself is not enough and that
  tool output should be checked against the guards. The manuscript has it; the guide does not.

## Study records and checks

- R-IDEA-11106 (partly done): two study400 scripts lack the self-blob check and every script lets a failed
  subprocess call crash without a clear message.
- R-IDEA-11109 (partly done): the red-team command pack is written, but no dry-run record of it exists yet (RP-203
  pending).
- R-IDEA-11113 (partly done): the brief grammar defines "role present in a section" as a note-on inside its bars,
  but the product gate has no per-section presence check, so a missing part is not reported the same way.
- R-IDEA-11118 (partly done): the Q10 lineage oracle has 45 case folders, but MG-1149 is pending, so it has not run on the study build.
- R-IDEA-11136 (partly done, dup-of R-IDEA-8019): the MG-1106 and S-6 golden cases are still in research files, not
  pinned test fixtures.

## w3-s12/missing.md
# w3 slice 12: missing and partly-done ideas

Pin f91f77541. 33 of 35 files read in full; 2 outcome-bearing files deferred (midi-tooluse-evidence.md,
midi-tooluse-traces.md). Ids R-IDEA-11200..11271.

## Generating songs with the AI roles

- R-IDEA-11258 (partly done): per-role answer length, tool turns, session token total, repairs and a tools-off switch
  exist only on unmerged run builds; main has none of them.
- R-IDEA-11261 (partly done): the plan tool loop has no stop-on-valid rule and the bench has no equal-spend resampling
  baseline; the checker already returns specific diagnostics.
- R-IDEA-11264 (partly done): the record-backed "best MIDI files" section is a draft outside the songwriter guide.
- R-IDEA-11252 (missing): the blocked provider arms (direct notes, roles vs one generalist, tool-grounded diagnosis,
  model comparison) have no study or id.

## Hearing and judging songs (metrics, key verdicts, listening)

- R-IDEA-11254 (partly done): key adherence still reads the legacy key, so a song with no key can pass a C major target.
- R-IDEA-11256 (partly done): role separation median, drums on channel 10, stepwise 0/0 and final-chord order differ
  from their cards; only acceptance cases exist (MG-1106).
- R-IDEA-11216 (partly done): full metric report and the accent-alignment relation wait on MG-1058.
- R-IDEA-11227 (missing): no golden tests the on-beat filter where absolute tick and tick-in-bar disagree.
- R-IDEA-11242 (partly done): the listening packet command exists; the session record and MG-1140 are pending.
- R-IDEA-11268 (partly done): no independent oracle for the adherence rule, relation table or continuity endpoint
  (cadence is covered by MG-1049).

## Editing under locks

- R-IDEA-11270 (partly done): seam metrics exist, but motif continuity and an independent seam oracle do not.
- R-IDEA-11229, R-IDEA-11230 (partly done): H3's power limit and per-arm lock-refusal counts are drafted, not in a
  registered protocol.
- R-IDEA-11247 (missing): two supporting links for the scoped-edit claim are unreviewed and uncached.

## Recovering and reproducing runs

- R-IDEA-11237 (missing): wire-log dispatch rows carry no cell key, so sends cannot be matched to song cells.
- R-IDEA-11251 (missing): no step reruns the determinism checks on a second machine with the same build.
- R-IDEA-11244 (missing): no repeatability check of local Qwen plans under fixed settings.
- R-IDEA-11212 (missing): some artifact-manifest.json keys use backslashes.

## Records, oracles and documentation

- R-IDEA-11241 (missing): nothing parses or checks the research ledger.
- R-IDEA-11265 (missing): no check that goldens are committed before the oracle code.
- R-IDEA-11266, R-IDEA-11267 (partly done): the oracle guard does not require fileformat targets by name and checks links
  by prefix only; metric_family and fileformat lack authorship records and pinned hand goldens.
- R-IDEA-11220, R-IDEA-11222 (missing): the AS key profile is unverified and its appendix source is not obtained.
- R-IDEA-11262 (missing): role_tools.cpp still says MG-375 "measured a benefit".
- R-IDEA-11263 (missing): the bench field accepted counts refinement proposals, which is easy to misread.
- R-IDEA-11204 (partly done): the history locator has no rows yet for the X06 deletions.
- R-IDEA-11231, R-IDEA-11245 (missing): new lock literature is not in the register; CS-6 lacks wrong-fact cells.

## w3-s13/missing.md
# w3 slice 13: missing and partly done ideas

Pin f91f77541. Grouped by the workflow each idea affects.

## generate

- R-IDEA-11309 (missing, tooling): pre-seal feasibility compile of each base plan at check seed 0, returning only codes. Why: briefs that cannot meet scope or lock counts are found before sealing, not after a paid run.
- R-IDEA-11320 (missing, feature): adherence checks every tempo and metre change, not only the first. Why: adherence_instrument.cpp:351-352 reads only the first tempo and metre, so later changes are never judged.

## edit

- R-IDEA-11312 (missing, research): decide whether native scoped regeneration reads requested checks (program, register, density, key, bars) as parameters. Why: if it does, those checks pass by construction and say nothing about the edit.
- R-IDEA-11323 (missing, test): fuzz song.propose_change on the in-app provider path as well as MCP. Why: the in-app route a model uses for edits is not covered by the tool-input fuzz.

## hear

- R-IDEA-11321 (partly done, feature): report half, imperfect and authentic cadence counts beside the seam cadence rate. Why: the subtype is computed, but the rate counts any section ending on V as a cadence.

## export

- R-IDEA-11308 (partly done, test): exported MIDI keeps each MGL track name as the track-name event and every engine note inside its track's REGISTER. Why: the track-name event is written (smf.cpp:165) but no test pins the name match and the register bound together.

## recover

- R-IDEA-11318 (missing, test): the clean-tree check also refuses ignored data under .autonomy/evidence or any corpus-loader path. Why: runner_checks.h:42 checks only scripts and tests/fixtures.
- R-IDEA-11319 (missing, feature): each corpus source gets its own content hash, name, date and provider. Why: corpus_sources.json has no sha256 entries, so regenerated recordings can be read under an old name and date.
- R-IDEA-11324 (missing, tooling): a registered run can start from the freeze commit itself. Why: the record lives only in a later commit, so runs needed a second worktree and a junction.
- R-IDEA-11325 (partly done, tooling): operator wrappers take each entry's outcome from summary.json or a non-zero exit. Why: exit 7 exists, but refused runs were first logged as rc 0.

## other: experiment statistics

- R-IDEA-11316 (partly done, research): anchor each stats-oracle method group to a published worked value. Why: only the ICC group has a published anchor; the others rest on hand goldens.
- R-IDEA-11317 (partly done, feature): the product exports its bootstrap resample indices in one agreed format. Why: without them the oracle cannot recompute percentile, cluster and BCa bounds on the product's own draws.

## other: study brief audit

- R-IDEA-11313 (partly done, research): calibrate the melody-overlap lines on pilot briefs and a held-out split before the rules freeze. Why: the lines are set, but no fixed calibration ladder has been run.

## other: reading research claims

- R-IDEA-11301 (partly done, documentation): tag every manuscript paragraph with one evidence label and its allowed verbs. Why: the label table exists, but not every paragraph carries a label.

## w3-s14/missing.md
# w3-s14 missing and partly-done ideas

Slice 14 (research-review-audit rev-status, red team, REV-01, REV-02, REV-04, REV-05 files), read at f91f77541.
New ids R-IDEA-11400..11407. Rows with older ids in ideas.tsv are true duplicates; they keep both citations.

## Generating a song from a brief

- **R-IDEA-11400 (missing)**: a blank tempo or metre is sent to the planner as "120 BPM" and "4/4". The planner
  cannot tell a choice from a default, and tempo adherence is scored against a value the musician never gave.
- **R-IDEA-11401 (partly done)**: the bass engine refuses a register under one octave only when it runs. A plan
  can lose its last repair turn on it. A lint check that gives the limit and a suggested fix would catch it first.
- **R-IDEA-11402 (partly done)**: the studio allows one repair turn and the benchmark allows two. Without acceptance
  per turn, benchmark figures can overstate what a musician gets in the app.
- **R-IDEA-11407 (partly done)**: cost is recorded per cell, not per accepted song, and local compute and latency
  spread are not reported. So Claude and a local model cannot be compared on the cost of a usable song.
- Duplicates kept: R-IDEA-7530 (full serving configuration per call, partly done), R-IDEA-0062 (budget figures kept
  apart, partly done).

## Privacy and the offline promise

- **R-IDEA-11405 (partly done)**: the privacy summary is built from the declared policy. No test compares what a
  role's request actually carries with that declaration.
- Duplicate kept: R-IDEA-7340 (real traffic capture of an offline run, partly done; the manuscript now says no
  traffic was captured).

## Export, archives and history

- **R-IDEA-11406 (missing)**: nothing tells a musician what a "self-contained" archive leaves out. MIDI and MusicXML
  carry no edit history, provider replies cannot be re-run, and the software environment is not included.
- Duplicates kept: R-IDEA-4146 (second-machine archive transfer, partly done), R-IDEA-7351 (replay on a second
  machine and an outside build, missing).

## Editing, branches and locks

- Duplicates kept: R-IDEA-7095 (false refusals of protective edits, ledgered as MG-775 E06), R-IDEA-7433 (conflict outcomes when draft branches are promoted, missing), R-IDEA-7844 (locks
  bind roles, not callers, partly done).

## Analysis tooling and provenance

- **R-IDEA-11404 (ledgered, gap)**: paired Newcombe method 10 is MG-1129 (pending). The Wilcoxon-inverted
  Hodges-Lehmann interval and the fallback rule for fewer than 20 differences have no id.
- **R-IDEA-11403 (partly done)**: the manifests record the harness script hash, but cited harness lines are not
  checked against it, so later script edits move them silently.
- Duplicates kept: R-IDEA-8058 (the link counter should enforce review independence, missing), R-IDEA-8056 (MG-doc
  backup and missing link hashes, partly done), R-IDEA-10722 (literature-scope decision at X06, partly done).

## Deferred and completed reads

- rev04-x8-disclosure.md and rev04-manuscript-proposals.md are deferred as outcome-bearing (X8 result values in the
  first 30 lines). The earlier part w3-review-audit already cites them (R-IDEA-8061, R-IDEA-8062).
- rev02-link-verdicts.csv and rev01-link-ledger.csv are now read in full: every row and column, in consecutive
  ranges. The ledger holds no product proposals. Two verdict notes duplicate existing ideas: R-IDEA-7751 (repair
  prompt says "change nothing else", implemented) and R-IDEA-7095 (false refusals of the edit pipeline, ledgered).

## w3-s15/missing.md
# W3 slice 15: missing and partly done ideas, by theme

Pin f91f77541. 6 of 7 files read in full. rev08-toulmin.json (6,909 lines) was read by field: claim notes, edits,
proposition, falsifier, disposition and class for all 80 reasons, every contrary-check verdict and the note of every
non-accurate check. Warrant, assumptions, counterexample, scope, relevance and dependence were read for C01-R1 and
part of C01-R2 only. No file in the slice holds RC1 run results. Every row is a duplicate of an earlier idea and keeps
both citations.

## Plans that compile but do not sound as written

- R-IDEA-11503 (partly done, dup-of R-IDEA-6611): 79 of 183 replayed plans held constructs the compiler accepts but
  does not generate. TENSION is now realised or flagged. VOICING, FOLLOW, VARIATION and DEVELOPMENT still pass
  without a warning.
- R-IDEA-11507 (partly done, dup-of R-IDEA-7376): truncation and the energy dead zone are fixed, but the plan author
  is still not told which parameter levels make a difference.

## Getting a song out and back in

- R-IDEA-11504 (partly done, dup-of R-IDEA-7331): export reports the plan fields it drops (chord map, motifs, section
  energy and tension, track roles) but does not keep them, so re-import falls back to defaults.
- R-IDEA-11516 (missing, dup-of R-IDEA-7332): exported MIDI and MusicXML carry no provenance or AI-involvement mark.
- R-IDEA-11515 (partly done, dup-of R-IDEA-4146): archive import is tested only in a second process on the same
  machine, not on a second machine or another app version.

## Editing safely and recovering work

- R-IDEA-11512 (missing, dup-of R-IDEA-7805): nothing shows that renaming a track or inserting bars leaves other
  cells' notes unchanged.
- R-IDEA-11514 (partly done, dup-of R-IDEA-7435): crash tests cover process kills and simulated write failures, not a
  real power cut or failed fsync.
- R-IDEA-11509 (partly done, dup-of R-IDEA-7797): the one product repair turn sends full diagnostics but not the
  rejected plan.
- R-IDEA-11520 (partly done, dup-of R-IDEA-7834): failure codes exist in the product, but the recorded X8 failures
  (37 of 46 with no compiler diagnostic) were never classified.
- R-IDEA-11527 (partly done, dup-of R-IDEA-7843): the reviser still gates on metric guards that can be gamed.
- R-IDEA-11519 (partly done, dup-of R-IDEA-7540): a reply that ends normally but leaves tracks unwritten is not
  checked against the workspace state.

## Trust and authorship

- R-IDEA-11517 (partly done, dup-of R-IDEA-7479): the revision history is not tamper-evident, and nothing records
  whether a person or a model wrote each note.
- R-IDEA-11521 (missing, dup-of R-IDEA-7351): repeatability is shown on one machine only. No second-machine census
  or outside build has been run.

## Research reporting

- R-IDEA-11500 (ledgered RP-188/189, with a gap): Figure 1, Table 1 (the acceptance flow) and the 10-section
  restructure are not in the manuscript.
- R-IDEA-11501 (ledgered RP-223/194, with a gap): the research subfolders still have no keep, merge or delete map.
- R-IDEA-11502 (partly done, dup-of R-IDEA-7009): there are no evidence labels on paragraphs and no automatic check
  for labels or banned verbs.

## w3-s16/missing.md
# w3-s16 missing and partly-done ideas, by theme

Slice 16: the REV-09 to REV-14 research audits at pin f91f77541. Ids R-IDEA-11600..11653.

## Editing under locks and revisions

- R-IDEA-11600 (partly done): the stale check compares the whole branch head. A valid edit to another part is refused. The fix is to check only the parts the proposal declares.
- R-IDEA-11602 (partly done): one CLI commit can clear a lock and rewrite the locked unit. Lock clearing should be a separate step.
- R-IDEA-11603 (partly done): promotion uses a three-way merge, but no test covers edits made to main while a draft runs.
- R-IDEA-11632 (missing): song.propose_change is fuzzed through MCP only, not on the in-app path.

## Recovery and portability

- R-IDEA-11605 (partly done): saving is tested with process kills and simulated write failures, but never with a real power cut.
- R-IDEA-11606 (partly done): archives open across app versions. No check moves an archive to a second machine.

## Generation controls a musician feels

- R-IDEA-11640 (missing): most engines ignore the seed for pitch, so re-rolling gives the same melody.
- R-IDEA-11627 (partly done): transitions are opt-in only, so default songs have no fills at section boundaries.
- R-IDEA-11637 (partly done): energy ramps now work, but density accepts whole numbers only.
- R-IDEA-11650 (partly done): no check yet shows that the same plan and seed give the same notes on Windows, Linux and macOS.

## Import and export

- R-IDEA-11636 (partly done): exported MIDI keeps the exact key but loses the chord map, section energy and tension, and motif tags. Roles are guessed from the instrument program on re-import.
- R-IDEA-11638 (partly done): only the evidence tool reads MusicXML. The product cannot open a MusicXML file.

## Albums

- R-IDEA-11614 (partly done): there is no `album links` command, so cross-track motif links cannot be measured.
- R-IDEA-11630 (missing): the near-duplicate guard cannot tell a shared song bible from a copied track.

## Musical checks that misread songs

- R-IDEA-11645, 11646, 11647 (missing): chord_tone_ratio counts on-beat notes only and returns unknown on humanised timing. scale_alignment ignores key changes. meter_coherence reads the metre of bar 0 only. Songs that modulate, change metre or are played loosely are scored wrongly.
- R-IDEA-11642 (missing): theme_recurrence is unknown for every MGL song because the compiler does not tag theme notes.
- R-IDEA-11643 (missing): voice metrics pair voices by register rank, not by real parts.
- R-IDEA-11626, 11644, 11648, 11649, 11629 (partly done): the cadence checks use one key per song, read the chord map instead of notes and treat a half cadence like a perfect one. Drums dominate the rhythm counts. Hook metrics need a section labelled "chorus". Chord fit uses the chord at each note's onset, and the 0.5 pass line is uncalibrated.

## Provenance, cost and run tooling

- R-IDEA-11609 (partly done): songs carry no model label for plan-written parts and no attribution per note or track.
- R-IDEA-11611 (partly done): latency is an optional audit field. The product reports no latency figures.
- R-IDEA-11613 (partly done): tool calls are recorded but never counted as offered against used.
- R-IDEA-11612 (missing): analyses have no `--max-seconds` time limit.

## Study design

- R-IDEA-11620 (missing): paid arm D has no registered check that it asked for exactly k plans and stayed within the matched budget.
- R-IDEA-11617 (partly done): B' is in the protocol. The C-x context control waits on MG-1103 and MG-1044.

## w3-s17/missing.md
# W3 slice 17: missing and partly done ideas, by theme

Pin f91f77541. 33 of 33 files read (two data files read record by record through their free-text fields and anomaly
rows; see receipts.tsv). No file in this slice held result values, so none was deferred. Spend proposals (MG-1079
budget profile; the money guards in RP-200 rows 6-9) were read but given no idea row, as the receipts brief says.

## Generating from a brief

- R-IDEA-11706 (missing): the studio always tells the model "Tempo: 120 BPM" and "Metre: 4/4", even when the person
  set neither (plan_editing.cpp:427-449). The model cannot tell a default from a choice, so a "slow waltz" brief
  still says 120 BPM in 4/4.
- R-IDEA-11707 (partly done, dup-of R-IDEA-7073): the offline planner silently uses the default preset for an
  unknown genre name (18 of 23 names in X2).

## Editing a song

- R-IDEA-11710 (missing, dup-of R-IDEA-7021): every edit replaces the whole score; no edit names a track or note.
- R-IDEA-11712 (missing): no test shows that changing one track-section leaves every other cell's notes unchanged.
  A musician who regenerates one part cannot be sure the rest stays put.
- R-IDEA-11711 and R-IDEA-11721 (partly done, dups): branch promotion under interleaved editing, false refusals
  and the kill, disk-full and power-loss matrix are not all tested.

## Exporting and getting the music out

- R-IDEA-11714 (partly done, dup-of R-IDEA-10101): MIDI export still has no failure class for musical loss.
- R-IDEA-11723 (partly done, dup-of R-IDEA-7331): chord map, motifs, section energy and tension and track roles
  are not written to MIDI, so re-import resets them.
- R-IDEA-11724 (partly done): overlapping same-key notes are shortened and reported; there is no lossless option
  that moves the second note to another channel or track.
- R-IDEA-11702 (partly done): the secret and path scan before a package was done once by hand; no reusable command.

## Measuring the music

- R-IDEA-11715 (missing): rhythm.accent_alignment changes when every velocity is scaled (analysis.cpp:418 divides
  the raw gap by 64), so a softer copy of the same song scores differently.
- R-IDEA-11725 (partly done): metric cards exist, but invariance results and format-loss effects per metric are
  not documented.

## Paper and study tooling

- R-IDEA-11716 (missing): the citation identifier check reads only manuscript.md, not the technical report.
- R-IDEA-11717 (missing, dup-of R-IDEA-5321): the drift test fails on any real r6 marker in the manuscript, so
  filled numbers cannot be guarded by it.
- R-IDEA-11718 (partly done): paper inputs outside the split map are placed on paper only; moves wait for X06.
- R-IDEA-11719 (partly done): reviewer test requests are classified per claim, not each request.

## Records, licences and rater data

- R-IDEA-11701 (missing): no dated record of the provider terms version per paid key or of the LM Studio terms.
- R-IDEA-11703 (partly done): the rater consent rule (aggregates only by default) waits for the owner decision.
- R-IDEA-11704 (partly done): the output path pattern for the study waits for the operator (READY E19).

## w3-s18/missing.md
# W3 slice 18: missing and partly-done ideas

Pin f91f77541. Statuses checked against .autonomy/ledger.json, docs/lab/paper/ledger.json, docs/lab/engineering/backlog/ and code at the pin. Details are in ideas.tsv.

## Hear and analyse

- R-IDEA-11830 (partly done): the local Qwen critic runs only inside a whole-song pipeline; the studio CLI refuses local:qwen and `studio critique run --critic role` runs on mock or replay only.
- R-IDEA-11829 (missing): some metrics read the chord map instead of the notes, or score a missing feature as best (leap_recovery with no leaps); they should read realised notes or say "not applicable".
- R-IDEA-11840 (missing): MGL and imported songs record no style preset, so analyze uses the progressive_trance profile unless --weights is given.
- R-IDEA-11842 (missing): two different rankers are both called "composite" (analyze's weight-profile composite and `studio lab rank --ranker composite`).

## Generate

- R-IDEA-11841 (missing): MGL VOICING is still recorded only; it does not change the harmony notes.

## Recover and provenance

- R-IDEA-11801 (partly done): spend-journal failure fixtures are designed but no class has a log, four classes have no named fixture, and the lock-release and replay rule is not written.
- R-IDEA-11831 (missing): local model runs do not record server and model identity, stop on a change, or log whether the seed was honoured.

## Paid-run accounting

- R-IDEA-11807 (missing): prompt-cache and batch spend accounting has no feature and no trigger before a paid study uses them.

## Evaluation and study design

- R-IDEA-11800 (partly done): an exact re-run checks the d* design, but its acceptance tolerance is still a fixed literal, not one set from the Monte Carlo standard error.
- R-IDEA-11832 (partly done): product lock and edit-cost scoring follows the golden rules; the independent oracle (MG-1102) is pending.
- R-IDEA-11836 (partly done): the oracle independence check exists; the agreement gates, the disagreement register and the "measurement not agreed" label do not.

## Documentation and tooling

- R-IDEA-11810 (partly done): two doc consolidation waves landed; the remaining rows wait on code readers, and there is no committed link and anchor check.
- R-IDEA-11818 (partly done): `studio corpus` covers census, read and taxonomy; the four helper forms that step scripts still import from corpus.py have no C++ form.
- R-IDEA-11823 (partly done): the round-wording allow-list and check are registered; the research section of CLAUDE.md and most live text still use round wording.

## w3-s19/missing.md
# Slice 19: missing and partly done ideas

Pin f91f77541. Grouped by the workflow each idea affects. One line of rationale each.

## Generation and AI requests

- R-IDEA-11910 (partly done): Hook diversity and homogenisation guard: measure melodic and rhythmic similarity between hooks across seeds, candidate sets and album tracks, report the share of near-duplicates, and mark near-duplicate candidates... Still needed: Similarity across seeds and across album tracks; only within-set duplicate marking is planned.
- R-IDEA-11932 (partly done): Coordinated groove: pass kick onsets to one bass operation as a rhythm guide on the pop slice, add a named constant-swing mode (gv_swing_curve ramps), check alignment after groove and humanize, and keep every... Still needed: The post-humanize alignment check (not verified in code).
- R-IDEA-11943 (partly done): Make the next paid study ask whether MCP tools improve full MIDI songs (not just bench tasks): tools vs plan-only on the same model, budget and briefs, a defined tool subset and turn limit that avoid the... Still needed: The fullsong route on the key ring with spend safeguards (MG-1127) and a settled study text.
- R-IDEA-11949 (partly done): Pre-send hash checks for the scoped paid request builder: refuse a send when the brief manifest sha256 differs from the frozen list hash, or when the request template text differs from the frozen template hash... Still needed: The manifest-equals-frozen-list check and its MG-1109 pass record are not yet in place.
- R-IDEA-11953 (partly done): Context controls: a determinism control B' (rerun of the native arm at the same seed, must be byte-identical) and a context control C-x (the arm given another brief's declared context, deranged by the order seed) so... Still needed: C-x checker rule and generator change.
- R-IDEA-11954 (partly done): Refuse a changed or unknown served model id: the run pauses and never substitutes another model or provider. Still needed: Served-model-id check on responses.
- R-IDEA-11957 (partly done): Raise the bench validator tool-loop limit from 6 to 12 iterations only if a frozen paired study shows the limit binding, acceptance not lower and cost per accepted plan at most 1.25x. Still needed: Decision and any default change depend on the T1b outcome.
- R-IDEA-11958 (partly done): Put the full-song tools vs plan-only route (fullsong --variant plan_only|tool_use) on the same key ring, shares, credit gate and worst-case dry-run path as aisong, with no-send tests, so a real tools-vs-no-tools... Still needed: Key-ring, share and credit-gate wiring for fullsong.

## Other: spend safety

- R-IDEA-11918 (partly done): Fail-closed paid harness flags: refuse an odd argument count and any unknown option, parse every no-send flag (dry-run, preflight) strictly as yes/no on every command, make fullsong stop after a printed worst-case... Still needed: Strict parsing for production, the authorization gate and --preflight; the studio CLI and mg_evidence allowlist (NEW-2).

## Editing and locks

- R-IDEA-11919 (partly done): Scoped regeneration audit cases: one strategy per selected track by role, a recorded seed in the revision label instead of an unrecorded wall-clock seed, the applied scope equal to the scope shown (no silent widening... Still needed: Recorded GUI seed and exact scope display; lock-safe export overlap rule.
- R-IDEA-11928 (partly done): Aligned alternatives: audit and extend the existing MG-508 selective acceptance (accept by bars and tracks) inside MG-1072/1073 with the same origin and render settings, a factual note diff and reject-all, instead of... Still needed: Factual note diff, reject-all and same-origin audition on top of MG-508.

## Other: research process

- R-IDEA-11945 (partly done): Research ledger and Spec Kit weight: compare one ledger for research and engineering, separate ledgers, or one tool with two id spaces and no build gates for research; and consider a lighter Spec Kit profile for... Still needed: A decision and tooling for either option.

## Other: study statistics

- R-IDEA-11951 (partly done): Independent stats oracle methods: Newcombe hybrid score interval for paired proportions, index-based BCa bootstrap with a percentile fallback below 20 non-zero differences, Hodges-Lehmann with a Wilcoxon-inverted... Still needed: Oracle-side Newcombe, BCa fallback, HL and Pratt methods and their goldens.

## Other: study brief checks

- R-IDEA-11952 (missing): Brief inclusion script: check inclusion rules 1-4 offline at each brief's seed with a per-brief log, give the same result on two runs, and re-run it on the final study build, dropping failing briefs in list order...

## Recovery and failure handling

- R-IDEA-11955 (partly done): Typed refusal code on every attempt record: keep the workspace error code verbatim (for a lock refusal ws.service.locked, never the MCP rename), separate from the free reason, and fail refusal_code_missing or... Still needed: Checker codes and the paid-route writer under MG-1044/MG-1109.

## Other: release records

- R-IDEA-11959 (partly done): Commit gate manifests and log hashes (or a signed digest) beside the ledger pass record so the stated test counts of a freeze gate can be checked from commits alone.

## Other: reproduction checks

- R-IDEA-11960 (missing): Equivalence compare must list every differing leaf (path, both values, ULP and relative difference) and treat its own within_tolerance as necessary, not sufficient, against the frozen tolerance table.
- R-IDEA-11961 (missing): Equivalence compare --exclude drops a key name at every depth, hiding real fields such as the key mode; scope exclusions to a JSON path and assert the excluded value.
- R-IDEA-11962 (missing): mg_evidence --version --json should report source commit, compiler and fp mode like the other command-line programs, so a reproduction can prove which build ran.
- R-IDEA-11964 (partly done): Offline reproduction legs on Linux and macOS: keep loopback up inside the network sandbox, use an empty HOME, and check on each host that no key, credential entry or enabled provider exists (the spend total only sees... Still needed: Packaged sandbox wrapper and host checks.

## Export and saved files

- R-IDEA-11963 (missing): mg_evidence run writes songs outside its --out folder, and equiv compare silently skips files absent on both sides; copy songs into the compared folder and fail a compare with 0 fields compared.

## w3-s20/missing.md
# w3-s20: missing and partly-done ideas (slice 20, pin f91f77541)

## Evidence comparison tool (`mg_evidence equiv compare`)
- R-IDEA-13000 (missing): list every differing leaf with ULP and tolerance flags; 0 fields compared must fail. The tool keeps only the first difference, so research needs a separate script to judge values.
- R-IDEA-13001 (missing): path-scoped `--exclude` with a value check. A bare name is dropped at every depth and can hide key-mode and verdict differences.
- R-IDEA-13002 (missing): tolerance class from whole key tokens or a schema. Substring matching gives `expected_*` the log/exp tolerance.
- R-IDEA-13003 (partly done): recompute one entry from its stored run folder and compare it with the record, ignoring the runner's 13 keys. Only full re-runs (`reproduce`) exist today.

## Build and run provenance
- R-IDEA-13005 (missing): `mg_evidence --version --json` should name its source commit, compiler and fpMode, as the other CLIs do.
- R-IDEA-13006 (missing): store the per-request timeout in AI run summaries and wire logs. Today it is checked only from the operator's command line.
- R-IDEA-13007 (missing): built-in model/effort/timeout provenance check per paid line. The check exists only as a research script.

## Exported MIDI comparison
- R-IDEA-13008 (partly done): a musical comparison of byte-different songs that covers every event type (CC, program, pitch bend, sysex, dangling note-ons). Evidence compare uses sha256 only, and `smf diff` stops at the first difference.

## Custody, offline and run tooling
- R-IDEA-13009 (missing): C++ MANIFEST/bin-root checks, custody tar pack/unpack with an inner index and holdout refusal, and an EOL check.
- R-IDEA-13010 (partly done): a no-shell runner that saves raw stdout, writes a run record and keeps prompt text out of logs. mg_job_run only manages the process tree.
- R-IDEA-13011 (partly done): an offline harness for Linux and macOS legs (namespace or sandbox, clean env and HOME, key check, no-wire count). The offline probe only reports endpoints.
- R-IDEA-13012 (missing): port the three pinned Track A Python helpers to C++. They fall outside the scripts/experiments retirement group G19.
- R-IDEA-13013 (missing): a pinned command that rebuilds the per-brief arm differences (ITT and per-protocol) from the attribute outputs (open item O6).
- R-IDEA-13015 (partly done): an expected test list per OS with skip reasons, checked against the run. Today only the `windows_only` label exists.

## Process and research
- R-IDEA-13018 (partly done): a committed "window closed" format for the quiet window (dup-of R-IDEA-0060).
- R-IDEA-13019 (missing): decide on the 0 USD engine seeds 6-10 (dup-of R-IDEA-8054).
- R-IDEA-13023 (partly done): remove the offline execution-root worktrees after XC-29 and report it.
- R-IDEA-13024 (missing): re-rate link directness with a second independent reader from full-text extracts.
- R-IDEA-13025 (partly done): the limitation sentence is in the manuscript, but the owner has not yet accepted the narrower literature scope, and the 12 newer contrary entries are unchecked.

## w4-s01/missing.md
# w4-s01 missing and partly-done ideas (C01 literature record)

Pin f91f77541. Source: docs/lab/paper/evidence/literature/C01.json, read in full.

## Brief to plan (generate)
- R-IDEA-20101 (partly done): the older prompt-adherence scorer still passes the key on the declared key; studio adherence already uses the notes-only estimate, so one path disagrees with the other.
- R-IDEA-20102 (partly done): no per-field view pairing brief words with plan targets, and no flag for brief wording with more than one reading; only tempo and metre divergences are announced.
- R-IDEA-20103 (partly done): plan-field accuracy is ledgered (MG-783, MG-812 pending); whether correcting the plan raises delivered adherence has no id.
- R-IDEA-20115 (missing): tempo stated in another beat unit (eighth, dotted quarter) is not read; the same tempo can be doubled or halved.

## Plan language and compile (generate)
- R-IDEA-20104 (missing): no grammar-constrained or draft-then-encode arm for the local model; only post-hoc validation and repair.
- R-IDEA-20106 (partly done): engine preconditions and patch overlaps are found only at compile; the fallback hides them instead of letting the LLM repair them.
- R-IDEA-20108 (partly done): no independent oracle checks compiled plan fields (bar durations, bar count, key, chords) at note level.
- R-IDEA-20114 (partly done): ideas stated in free-text rationale are not checked against the notes; only TENSION and CADENCE are.

## Measurement (evaluate)
- R-IDEA-20111 (partly done): no omitted-target baseline, so hitting a default such as 4/4 counts as following the brief; judge validation is pending.

## Editing (edit)
- R-IDEA-20112 (partly done): regeneration keeps the rest unchanged, but the new span's seams and form are not checked or shown before approval.
- R-IDEA-20113 (partly done): the regenerate action takes no per-measure controls (density, leap, range) and reports no control results.

## w4-s02/missing.md
# Missing and partly done ideas: part w4-s02

Pin: f91f77541. Source: docs/lab/paper/evidence/literature/C02.json (read in full, lines 1-1698).

## Workflow: generate

- R-IDEA-20200 (partly done, dup of R-IDEA-7412): cadence targets are realised, but engines do not make phrase
  and section ends sound closed (long final note, tonic) without an explicit target, and no stored measure compares
  phrase ends with the rest.
- R-IDEA-20201 (partly done): exact reuse works only through theme and phrase references written by the plan
  author; sections that merely share a label get no shared material and no warning.
- R-IDEA-20208 (missing): no optional model self-check turn (checklist or step-by-step foresight) before
  validation; the older self-critique experiment arm was removed.

## Workflow: recover

- R-IDEA-20204 (partly done, dup of R-IDEA-7800 and R-IDEA-7414): engine preconditions are still found only at
  compile (with fallback), not by the validator.

## Workflow: edit

- R-IDEA-20205 (partly done, dup of R-IDEA-7750): located findings exist; minimal conflict sets with hard or soft
  labels do not.

## Workflow: hear

- R-IDEA-20203 (partly done, dup of R-IDEA-7411): the development detector separates transforms from repeats, but
  the self-similarity structure score has no looping guard.
- R-IDEA-20209 (partly done, dup of R-IDEA-7520): construct checks do not yet cover the structure scores C02 relies
  on, and there is no perceptual check.

## w4-s03/missing.md
# w4-s03 missing and partly-done ideas (C03.json)

Source: docs/lab/paper/evidence/literature/C03.json at f91f77541.

## Generation scope and tuning
- R-IDEA-20306 (partly done): state the covered idioms (52 Western profiles, 12-TET, functional tonality) and warn when a brief asks for an unrepresented tradition. Only a generic default-preset notice exists.
- R-IDEA-20307 (missing): a tuning table or microtonal engine; today only hand-drawn pitch bend leaves 12-TET.
- R-IDEA-20301 (partly done): non-default genre briefs collapsed onto one preset; the alias table exists but the re-measure (MG-819) is pending.

## Engine behaviour the musician can see
- R-IDEA-20302 (partly done): chord-aware lead engines are optional, not the default.
- R-IDEA-20310 (partly done): named failure with a relaxation hint and a time limit when constraints cannot all be met; only some engines name infeasibility.
- R-IDEA-20311 (missing): list per engine which rules are guaranteed and which are only optimised, with soft-rule violation counts per result.
- R-IDEA-20312 (missing): label each check as exact (surface) or analyser-based (key, chords, sections), so a pass is not read as how the music is heard.

## Studies
- R-IDEA-20304 (missing): offline memorisation screen of model-written motifs against public-domain tunes (lower bound only).
- R-IDEA-20314 (missing): checked LLM-only arm (LLM writes notes, same checks rerank) beside plan plus engine.
- R-IDEA-20309 (partly done): report cross-compiler hash agreement already implied by CI and local runs.

## w4-s04/missing.md
# w4-s04 missing and partly-done ideas (docs/lab/paper/evidence/literature/C04.json, pin f91f77541)

## Roles versus one agent (study design)
- R-IDEA-20400 (missing): no arm runs one agent through the same role partition at the same token cap, for Claude and Qwen; C04's claim rests on this untested contrast. Duplicates R-IDEA-7421/7689/12012/7355.
- R-IDEA-20408 (missing): no design or entry splits decomposable per-track drafting (roles) from tightly coupled harmony-melody fit (one agent); the literature predicts role benefit only for the first.
- R-IDEA-20403 (missing): no audit of which role profiles can veto or hold proposals; a gating reviewer cut feedback and recovery in the cited study. Duplicates R-IDEA-7422.

## Coordination between parts (measures)
- R-IDEA-20401 (partly done): onset alignment exists, but the shuffled-pairing reference and a pitch-range overlap measure between parts are missing, so "multitrack coordination" stays undefined in the product.
- R-IDEA-20409 (partly done): section-level presence and final-cadence checks exist; a bar-located blank-bar finding per track is missing.

## Edits and merges
- R-IDEA-20405 (partly done): locks, declared scopes and stale refusal exist; missing are recorded dependencies per proposal and a semantic clash check (part written against old harmony), with acceptance of stale proposals whose dependencies did not change. Duplicates R-IDEA-7806/7499.

## Critics
- R-IDEA-20406 (partly done): deterministic findings and planted-fault recall exist; no arm switches LLM commentary off at equal budget to show whether the critic adds anything.
- R-IDEA-20407 (partly done): providers are chosen per role, but nothing warns when critic and generator share a model family, and runs do not record both families.

## w4-s05/missing.md
# Missing and partly done ideas: part w4-s05

Pin: f91f77541. Source: docs/lab/paper/evidence/literature/C05.json (read in full, lines 1-2791).

## Workflow: edit

- R-IDEA-20504 (partly done, dup of R-IDEA-7021): scoped engine regeneration exists (MG-1059 pending), but AI roles
  still cannot commit a typed edit addressed to a track and bar range; the tested commit path replaces the whole score.
- R-IDEA-20505 (partly done, dup of R-IDEA-7501): changes outside the target are refused only in locked regions or
  scoped engine regeneration; unlocked model-written edits get no outside-target report.
- R-IDEA-20507 (missing): no guard flags an edit that passes the request check but strips the music (note-count or
  role loss in the target).
- R-IDEA-20502 (ledgered MG-809, modal part missing): key estimates are major/minor only; no modal-aware comparison,
  no alternatives with confidence, no estimate label on findings.
- R-IDEA-20513 (partly done): brief fields become hard constraints, but a musician cannot add a new checkable
  criterion after hearing candidates.
- R-IDEA-20516 (partly done): range, bar and leap-recovery checks exist; no located out-of-key-note or large-leap finding.

## Workflow: recover

- R-IDEA-20508 (partly done, dup of R-IDEA-7797): the product repair turn sends diagnostics with hints but not the
  rejected plan text the harness kept.
- R-IDEA-20510 (partly done, dup of R-IDEA-7426): failed attempts keep code and position; the rejected text and a
  default typed category are not kept, and classification must not rest on reasoning text.
- R-IDEA-20511 (partly done): recorded sessions can be replayed for verification, but not reset at a chosen step,
  edited and resumed.

## Workflow: generate

- R-IDEA-20501 (ledgered MG-1196, dup of R-IDEA-7495): harness-computed short facts for small local models exist only
  as a pending critic command.
- R-IDEA-20515 (partly done): part-level generation exists, but no guided one-part-at-a-time mode names the step a
  clash came from.

## Other: AI role results, evaluation and study design

- R-IDEA-20509 (partly done, dup of R-IDEA-7748): completion and re-check gates exist; no per-claim measurement
  contract labels unmeasured role claims as unverified.
- R-IDEA-20500 (ledgered MG-804, parts missing): no pass^k repeatability, per-role rejection rate or per-category
  tool effect for tool-using roles.
- R-IDEA-20503 (missing, dup of R-IDEA-11245): no tool-grounding protocol fixes derivation depth per arm or includes
  wrong-fact cells.
- R-IDEA-20512 (partly done): the MGL diagnostic census plants variants, but no assertion that each variant raises
  only its own code and no false-rejection count per rule.
- R-IDEA-20514 (partly done): failure taxonomy exists (MG-763); no labelled agreement study on musical tool traces.

## w4-s06/missing.md
# Missing and partly done ideas: part w4-s06

Pin: f91f77541. Source: docs/lab/paper/evidence/literature/C06.json (read in full, lines 1-2775). No row is "missing"; 15 rows are partly done (several are duplicates of earlier rows, named in the evidence column).

## Workflow: generate
- R-IDEA-20601 Verdict-only versus located feedback for a model reviser. E50 tests information levels for a mechanical repairer only; the literature says binary verdicts plus retries often matched detailed feedback.
- R-IDEA-20602 Repair success per revising model (dup-of R-IDEA-4117). Success depends strongly on the reviser; no matched per-model comparison is ledgered.
- R-IDEA-20606 Typicality pressure of the revision gate (dup-of R-IDEA-7428). No novelty balance in the gate and no measure of the pull.
- R-IDEA-20613 Round curves per constraint family and model. Round effects differ by family; MG-682 records curves but does not split them.
- R-IDEA-20614 Harness two repair turns versus product one (dup-of R-IDEA-11509). Harness acceptance does not estimate the product.

## Workflow: edit
- R-IDEA-20603 Reviser targets the song's own median, not brief constraints; critic ignores the brief (dup-of R-IDEA-7373). The loop is not the sound check over brief constraints the claim names.
- R-IDEA-20605 Similarity screens must never become a revision objective. True today only by absence; no refusal or test.
- R-IDEA-20611 Song-wide invariants after a local edit (dup-of R-IDEA-7496). Locally valid edits can break global properties.
- R-IDEA-20615 Checks out of the reviser's reach; no LLM judge as a loop check (dup-of R-IDEA-7486). No refusal rule or test.
- R-IDEA-20616 Richer steering for region regeneration. MG-594 offers text, alternatives and engine; explicit musical parameters and steering success are missing.
- R-IDEA-20618 Edit precision of model proposals. Over-editing is measured nowhere for model proposals.

## Workflow: recover
- R-IDEA-20607 Per-round counts of candidates rejected for regression. Rejections are recorded per candidate but not counted per round in reports.
- R-IDEA-20609 Apply machine-applicable fixes before a model repair turn. MG-750 fixes exist but only the research repair turn applies them.

## Workflow: hear
- R-IDEA-20608 Coverage and false-positive rate of metric guards against musical judgement (dup-of R-IDEA-7497). Validity record states status, not measured error.

## w4-s07/missing.md
# W4 slice 07: missing and partly done ideas

Source files: `docs/lab/paper/evidence/literature/C07.json` and `C08.json` at pin f91f77541. Ids R-IDEA-20700..20714.

## Edit contracts (stale check, locks, scope)

- R-IDEA-20700 (partly done): stored task candidates are rebased with a read-dependency check, but direct commits, approvals and scoped regeneration proposals are still refused whenever the branch head moved, so valid disjoint proposals are lost. MG-1059 pending.
- R-IDEA-20704 (partly done): clearing a lock from the command line needs `--allow-lock-override`, but any script or model can pass it and is recorded as the person; there is no person-only confirmation.
- R-IDEA-20706 (partly done): a declared scope is enforced only when a commit declares one; whole-score agent commits without a scope can still change unlocked material outside their task.
- R-IDEA-20707 (missing): no test shows that editing one MGL track-section cell leaves the other cells unchanged, and renaming a track or section changes its notes because streams are keyed by name.

## Merge and recovery

- R-IDEA-20702 (partly done): the semantic merge check exists (MG-745), but draft-branch promotion under interleaved person and agent edits has no test.
- R-IDEA-20703 (partly done): process-kill and simulated write faults are tested (MG-351) and E08 is pending (MG-773); failed fsync, torn writes and power loss on the SQLite save path are not.

## Export fidelity

- R-IDEA-20712 (partly done): MusicXML export reports that velocities are not represented but writes no dynamics marks, so a notation editor shows none.
- R-IDEA-20713 (missing): the MusicXML structure check looks only at tags, measure numbers and durations; no check that note types match durations, bars fill the metre or voices do not overlap.

## w4-s08/missing.md
# w4-s08 missing and partly-done ideas (C09 and C10 literature records)

Pin f91f77541. Sources: docs/lab/paper/evidence/literature/C09.json and C10.json, both read in full. All rows are duplicates of earlier inventory rows; both citations are kept.

## Crash recovery and restoration (recover)
- R-IDEA-20800 (partly done): no real power-cut or failed-fsync test; recovery is tested by process kills and simulated write errors only.
- R-IDEA-20801 (partly done): no crash-state replay of reordered writes between flushes; only kills and torn WAL frames.
- R-IDEA-20805 (partly done): restoration fidelity is checked on fixtures; no run over real song histories yet (MG-773 pending).
- R-IDEA-20803 (partly done): per-revision engine version exists, but sampling settings and local weights checksum are not recorded.

## Branches and concurrent edits (edit, hear)
- R-IDEA-20804 (partly done): race tests cover one person and one assistant; no multi-agent or cross-process race.
- R-IDEA-20806 (missing): conflict rate of merges on musical draft branches is unmeasured.
- R-IDEA-20807 (partly done): alternatives can be kept, but there is no side-by-side palette to play and compare them.

## Archive transfer and export (recover, export)
- R-IDEA-20808 (partly done): no real second-machine or second-account archive transfer.
- R-IDEA-20809 (partly done): a cross-version fixture exists; refusing a newer archive on an older app is untested.
- R-IDEA-20810 (partly done): the archive has a manifest and data-only renders but no description of its database tables.
- R-IDEA-20811 (missing): exported MIDI and MusicXML carry no revision, branch or AI-involvement mark.

## Privacy boundaries (generate, other)
- R-IDEA-20816 (partly done): no per-role opt-out for note content and no consent line naming note content as sent.
- R-IDEA-20818 (missing): consent does not ask whether the person may send imported or third-party tracks.
- R-IDEA-20819 (missing): the content of plan payloads, tool results and transcripts is unmeasured.
- R-IDEA-20820 (missing): the quality cost of minimisation and local-only models is unmeasured.

## w4-s09/missing.md
# w4-s09 missing and partly-done ideas (docs/lab/paper/evidence/literature/C11.json, pin f91f77541)

## Recording what ran
- R-IDEA-20900 (partly done): runtime, weight format and quantisation are recorded as declared, but the sampling values sent, a weights-file checksum and the runtime version are not, so a local song cannot be traced to exactly what ran.

## Capability checks and reply reading
- R-IDEA-20903 (partly done): the pre-send capability check exists, but no probe is ever sent; unreported structured-output and tool-use support is assumed until the server rejects a request mid-run.
- R-IDEA-20906 (partly done): song generation and the benchmark arms use two different MGL reply readers with small separate tests; one shared reader with a shared list of reply shapes and an unreadable count per arm would stop a reader gap looking like a model effect.
- R-IDEA-20911 (missing): on third-party compatible endpoints the served model name is the endpoint's own claim; nothing marks it as unverified.

## Cost records
- R-IDEA-20910 (missing): token counts are not labelled provider-reported and usage is not compared per song, though counts differ across tokenizers.

## Comparison studies
- R-IDEA-20907 (partly done): paraphrase templates exist, but matched provider runs use one wording per cell, so no spread over wordings is reported.
- R-IDEA-20908 (missing): no crossed model-by-harness design has been run, so what the layer adds is untested.
- R-IDEA-20909 (missing): locality is confounded with model identity; only the same open weights served locally and hosted would separate them.

## w4-s10/missing.md
# w4-s10 missing and partly done ideas (C12.json, pin f91f77541)

## Spend and output caps
- R-IDEA-21001 (missing): per-role output caps are fixed defaults, not derived from measured reply lengths; a cap set below the natural length cuts off charged work, one set far above over-reserves.
- R-IDEA-21003 (partly done): the preflight is now labelled an estimate and checked against recorded usage, but the input bound is still the (chars+1)/2 heuristic, which can misjudge billed tokens by script.

## Per-role shares
- R-IDEA-21004 (partly done): the whole-plan precheck exists in the budget library with a test, but no coordinator or GUI path calls it, so roles are still checked call by call and can run out mid-plan.
- R-IDEA-21005 (missing): fixed shares are not compared with adaptive or work-conserving allocation under one global cap; the literature suggests fixed splits waste budget a busy role could use.

## Uncertain dispatch
- R-IDEA-21009 (missing): keyed automatic resend would be safe where a provider offers idempotency keys; today no-resend is the only policy (correct while the provider documents no key).

## Completeness of musical output
- R-IDEA-21010 (partly done): the requested-form check (missing sections, bars, tempo, roles) exists in the analysis library and the studio CLI, but the shipped plan-approval path still relies on structural MGL checks and the person's approval.

## Research process
- R-IDEA-21013 (partly done): the project's own screening file logs selected works only; only the red-team trail records screened counts, so the base rate is not auditable from the scout screening.
- R-IDEA-21014 (missing): deferred leads (Demers 1989, Sun 2026, IdempotencyBench, alert-fatigue works) are unread.

## w4-s11/missing.md
# w4-s11 missing and partly-done ideas (C13.json, C14.json at f91f77541)

No idea in this slice is fully missing; nine are partly done. Grouped by theme.

## Metric reading and validity
- R-IDEA-21101 (partly done): the pitch metrics assume 12-tone equal temperament, major/minor tonality, chord labels and a regular metre. MetricCard has no field for these assumptions, and analyze has no not-applicable result for input that breaks them.
- R-IDEA-21103 (partly done): reading a value as typical needs a band from a matched genre or corpus. Cited human-reference bands exist for only some styles. The calibration bands describe synthetic project pieces.
- R-IDEA-21105 (partly done): the metamorphic transforms exist (MG-707). The registry-wide run that checks encoding-only changes (RP-213) is still pending.

## Search pressure and diversity
- R-IDEA-21106 (partly done): MCP evolve reports its evaluation count. No optimiser checks its gains against held-out measures that it did not optimise.
- R-IDEA-21108 (partly done): selection can add a diversity term. No search records population diversity per generation or flags a collapse.
- R-IDEA-21115 (partly done): evolve.search is still capped at 64 evaluations with a population of 16, and survivors are kept by score first, with no archive. That is far too few to represent a front with five objectives.

## Selection and alternatives
- R-IDEA-21112 (partly done): the person can pick one named weight profile or a sweep. They cannot set their own weights or choose from a front view, so the developers' weight choices stay hidden.
- R-IDEA-21113 (partly done): nothing shows that the near-duplicate archive (RMS distance 0.05) or the discovery-lab shortlist separates musically distinct candidates.
- R-IDEA-21114 (partly done): the QD grid and crowding are research candidates only. The default path keeps no per-region elites on descriptors of musical character.

## w4-s12/missing.md
# w4-s12 missing and partly-done ideas (C15.json and C16.json under docs/lab/paper/evidence/literature/, pin f91f77541)

## Chord fit and tonal measures
- R-IDEA-21200 (partly done): bands come from literature numbers that often use a different measure (melody at onset vs all parts on the beat); no like-for-like flag per band.
- R-IDEA-21201 (missing): no melody-only chord-tone ratio and no non-chord-tone type labels; the all-parts ratio is inflated by accompaniment chord tones.
- R-IDEA-21202 (missing): no recomputation against note-inferred chord labels, so circularity of plan-label measures is unchecked.
- R-IDEA-21209 (partly done): the 12-TET and functional-tonality scope of these measures is stated in prose but not as a per-metric flag that the diagnosis honours.

## Motifs, recurrence and form
- R-IDEA-21204 (partly done): within a song, theme_recurrence counts tagged notes, not realised intervals; the development detector is not used there.
- R-IDEA-21206 (partly done): loop-versus-form discrimination is labelled unvalidated; planted loop tests are still pending in E04.
- R-IDEA-21205 (partly done): typicality pressure from bands, gates and ranking has no novelty counterweight in the reviser and is unmeasured.

## Parts, register and coordination
- R-IDEA-21207 (missing): no bounded-vs-unbounded study of whether range bounds reduce collisions and crossings.
- R-IDEA-21210 (missing): pitched percussion (808 kick) tuning against bass and key is not checked.
- R-IDEA-21216 (partly done): cross-part metrics lack shuffled-pairing and real-music references and the rule-conformance label.

## Expression, export and parameters
- R-IDEA-21211 (partly done): truncation warnings exist, but the planner is not told each parameter's effective levels.
- R-IDEA-21213 (partly done): pressure is in the score and export but not expressible in MGL; MPE and expression-event measurement are absent.
- R-IDEA-21215 (partly done): same-pitch overlaps are resolved at export rather than in the score.

## Style ranges and timing feel
- R-IDEA-21218 (partly done): genre tempo ranges are hand-set strings without sources or validation; in-piece tempo drift is not considered.
- R-IDEA-21219 (partly done): swing is a fixed 2:1 shape scaled by amount, with no tempo dependence and no systematic soloist-delay feel.

## w4-s13/missing.md
# w4 slice 13: missing and partly-done ideas (C17.json, C18.json)

Pin f91f77541. Most proposals in these two literature records are already ledgered or implemented after the paper's pinned build; the rows below are the ones still open.

## Full-song structure measurement
- R-IDEA-21300 (missing): long-range recurrence metric on MidiGenesis output with a human reference band. metric_style.cpp:210-213 says the structureness indicator is not computed, so the plan route cannot be placed beside learned generators.
- R-IDEA-21310 (missing): return-to-theme test after a contrasting interruption. Nothing checks that later A sections still carry theme A after a person inserts a B section.

## Plan fields that still fall short
- R-IDEA-21302 (partly done): recurrence ceilings exist (MG-671) but come only from the plan or job, not from a per-style human-corpus band, so dance styles and pop share no reference.
- R-IDEA-21305 (partly done): riser notes and single CC patches exist; there is no per-section controller ramp (filter sweep) in the plan.
- R-IDEA-21306 (partly done): adherence checks are wired in (MG-668), but the older promptAdherence key item still reads the declared key.
- R-IDEA-21308 (partly done): cadence realisation and checkers exist; no selectable per-style boundary-convention set (prechorus on V, chorus on I).
- R-IDEA-21309 (partly done): boundary-aware transitions are opt-in (MG-766) and rarely active; no copy-baseline comparison at dissimilar boundaries yet (E17 pending).
- R-IDEA-21312 (partly done): no EDM buildup devices (kick withheld before a drop, snare-roll acceleration).

## Album
- R-IDEA-21317 (partly done): no cross-track link command, so the shared-bible and independent-songs arms of E31 are equal by construction.
- R-IDEA-21318 (partly done): a program palette means a sound only with a fixed renderer; the album audition and palette report do not say so.
- R-IDEA-21319 (partly done): the album concept is free text; tracks carry no thematic tags.
- R-IDEA-21320 (missing): no symbolic same-artist baseline for palette consistency, so the palette check has no expected band.

## w4-s14/missing.md
# w4-s14 missing and partly-done ideas (C19.json)

## Provenance record
- R-IDEA-21400 (missing): song revision history is not tamper-evident; only the experiment operator transcript is hash-chained (MG-737).
- R-IDEA-21401 (partly done): authorship is per whole-score revision with a model label only on agent patches; no per-note author and no model-written mark on plan-compiled revisions (MG-471 badges are UI only).
- R-IDEA-21410 (missing): reference material given to a generation is not recorded with the output, so the source link can only be inferred from similarity.

## Exported files
- R-IDEA-21402 (missing): exported MIDI and MusicXML carry no AI-involvement, provenance or licence mark although both formats have fields for it; survival through DAW import is untested.

## Reference-overlap screen
- R-IDEA-21405 (partly done): the user-facing screen uses an unweighted share of the reference's 6-grams; commonness weighting and a short-quotation flag are missing (containment exists only in the detector library).
- R-IDEA-21406 (partly done): all-voices and rhythm-invariant representations exist (MG-687, MG-743) but the user screen compares top lines only; no polyphonic piano-roll matcher.
- R-IDEA-21407 (partly done): error rate only planned on planted labels (MG-770 pending); no adjudicated real cases, base rate or precision-weighted operating point.
- R-IDEA-21408 (missing): the 137 model-written THEME/MOTIF sequences were never screened against public-domain tune collections (lower bound on memorisation).
- R-IDEA-21409 (partly done): the report states it is not a merit judgement, but command, schema and code names still say "originality".
- R-IDEA-21413 (partly done): references store label, provenance and hash but no declared licence field marked as unverified.

## w4-s15/missing.md
# Slice w4-s15: missing and partly done ideas

Source: C20.json, the scout-contra candidate lists and the scout-eval and scout-hci candidate lists (pin f91f77541).

## Reproducibility and archiving

- R-IDEA-21500 (partly done): the X1 census runs in CI; the X8 census, a second machine and toolset, and an audit of CI hash failures are missing.
- R-IDEA-21501 (partly done): the seeded random source uses portable maths, but some generator calls (wave contour, humanise arc) still use the standard library.
- R-IDEA-21504 (partly done): evidence bundle and reproduce commands are ledgered (MG-823/826); no persistent identifier or deposit.
- R-IDEA-21505 (partly done): MIT licence exists; no per-class statement for model output and SoundFonts.
- R-IDEA-21506 (missing): no test that the local Qwen path repeats exactly at temperature 0.
- R-IDEA-21521 (partly done): pinned model ids are recorded (MG-657); small functional probes per model before comparisons are missing.

## Experiment design and statistics

- R-IDEA-21508 (missing): no factorial swap of component, prompt template and metric set over several seeds.
- R-IDEA-21510 (partly done): some provider settings were run once; repeated runs per cell with intervals are needed.
- R-IDEA-21529 (partly done): confidence intervals and TOST exist; prediction intervals for new pieces and Bayes-factor evidence are missing.
- R-IDEA-21530 (partly done): diversity search and selection exist; quality-diversity curves over a swept knob are not reported.
- R-IDEA-21523 (partly done): the amount of ranking pressure (candidates per brief) is not reported beside held-out checks.

## Roles, critique and revision

- R-IDEA-21515, R-IDEA-21537 (missing): no budget-matched single-prompt or single-agent arm against the role split.
- R-IDEA-21514 (missing): the cost of validate-after-generation is not compared with constrained decoding.
- R-IDEA-21517 (partly done): regression counts per revision round and a verdict-only versus itemised-feedback test are missing.
- R-IDEA-21538 (partly done): offline planted-fault recall is ledgered (MG-803); the grounded versus ungrounded critic comparison has no id.
- R-IDEA-21541 (partly done): a critic ablation tool exists (MG-720); no comparison of revision with and without the critique text.

## Traces and failure analysis

- R-IDEA-21507 (partly done): failed attempts keep only an error string; the rejected text (opt-in) is not kept.
- R-IDEA-21540 (partly done): a fault locator exists (MG-763); checkpointed reset-and-edit replay of a role step and a labelled attribution study are missing.

## Persistence

- R-IDEA-21519 (partly done): crash tests cover process kills; failed flush, torn write and failed rename are not fault-injected.

## Musical output and reporting

- R-IDEA-21525 (partly done): humanisation is controllable, but defaults are not tied to style and not presented as a choice rather than a gain.
- R-IDEA-21535 (partly done): no predictability or information-content measure is reported as its own dimension.

## Reference material and rights

- R-IDEA-21533 (missing): the reference material that conditioned each generation is not recorded with the output.
- R-IDEA-21534 (missing): reference items have no datasheet-style origin and licence record.

## w4-s16/missing.md
# w4-s16 missing and partly-done ideas

Slice w4-s16 (61 files, pin f91f77541). Rows are in ideas.tsv; each line names the gap.

## Brief, plan and adherence checks
- R-IDEA-21649 (partly done): plan targets are scored against the brief only after the fact; no gate at the prose-to-plan handoff.
- R-IDEA-21650 (partly done): tempo and genre defaults are announced; other open brief fields and alternative readings are not shown.
- R-IDEA-21651 (missing): tempos stated in eighth or dotted-quarter units are not converted to the quarter-note tempo.
- R-IDEA-21652 (missing): no omitted-target baseline, so default hits such as 4/4 count as instruction following.
- R-IDEA-21666 (partly done): checks are not split into exact surface checks and estimated analysis-dependent checks (key, chords, sections) with error and alternatives.
- R-IDEA-21665 (missing): the plan lint does not list the faults it cannot see, and no self-check pass covers them.

## Evaluation validity and guards
- R-IDEA-21657 (missing): no guard for output that passes every rule check but is musically degenerate.
- R-IDEA-21667 (missing): check-driven selection and repair report no variety beside compliance and no independent audit sample.
- R-IDEA-21661 (missing): structure and pattern measures are not validated against annotators or another independent construct.
- R-IDEA-21610 (partly done): no benchmark-rigour audit of each experiment's scoring code (for example refusals scored as success).
- R-IDEA-21641 (partly done): chord fit is a defined measure but deliberate melody-chord independence is not treated as style.
- R-IDEA-21621 (partly done): recurrence is not scored against style-relative bands; more repetition is not always better.

## Comparison arms and research design
- R-IDEA-21653 (missing): no arm where the same LLM writes notes directly, scored field by field against plan-then-compile.
- R-IDEA-21658 (missing): no arm where the model drafts freely and then encodes the draft as MGL.
- R-IDEA-21602 (missing): detailed validator feedback is not compared with a bare pass/fail verdict plus retries.
- R-IDEA-21603 (partly done): the role pipeline is not compared with one agent on the same partition and token budget.
- R-IDEA-21609 (missing): provider effort setting is not treated as a study factor.
- R-IDEA-21613 (partly done): the share of a model's stated musical ideas that reach the MIDI is not measured.
- R-IDEA-21601 (missing): unscreened HCI full texts flagged by the scout are still unread.

## Editing and regeneration
- R-IDEA-21600 (partly done): region regeneration has little steering beyond one parameter.
- R-IDEA-21606 (partly done): the edit format for model revisions (musical units, note indices or whole sections) is not chosen by test.
- R-IDEA-21608, R-IDEA-21660 (partly done): changes outside the target are refused only in locked regions and not measured for unlocked ones.
- R-IDEA-21659 (partly done): no per-edit seam or form-fit report at the edges of a regenerated span.
- R-IDEA-21605 (partly done): parts written in parallel do not see each other's declared changes, so their clashes go unchecked.

## Musical structure and realisation
- R-IDEA-21662 (partly done): no per-occurrence development operations in LLM plans and no warning when a plan only copies its motif.
- R-IDEA-21615 (partly done): plans cannot set how close a later section should be to the theme.
- R-IDEA-21639, R-IDEA-21663 (partly done): boundary marking (long note, rest, cadence) is not measured on realised notes at declared ends.
- R-IDEA-21642 (partly done): theme type (sentence, period and others) is not checked on realised melodies.
- R-IDEA-21618, R-IDEA-21619, R-IDEA-21620 (partly done): style-relative seam conventions, boundary drum fills from both sections and chorus contrast checks are incomplete.
- R-IDEA-21640 (missing): no per-note chord-function classification or anchoring index.
- R-IDEA-21643 (missing): no report of whether the lead sits in an outer voice.
- R-IDEA-21646 (missing): no report of when the lead first enters and when the first hook arrives.
- R-IDEA-21647 (partly done): no complexity report for recurring album motifs.
- R-IDEA-21616 (partly done): novelty is not balanced against typicality in rule engines.
- R-IDEA-21617 (partly done): drums are not written from bass and guitar onsets, and cross-track groove fit is not measured.
- R-IDEA-21644, R-IDEA-21645 (partly done): swing and humanised timing do not depend on tempo or role, and plausibility ranges do not depend on style.

## Providers, budget and privacy
- R-IDEA-21611 (partly done): request parameters are not checked for each provider and pinned model version.
- R-IDEA-21612 (partly done): reasoning-token counts reported by providers are not labelled as unverified.
- R-IDEA-21634, R-IDEA-21635, R-IDEA-21636 (partly done): no monitor for growing context per task, no report of the cost of attempts that hit the cap, and role budget shares are not set in cost units.
- R-IDEA-21637 (partly done): no keyed resend for providers that support idempotency keys.
- R-IDEA-21631 (missing): no measure of the personal content in payloads sent to providers.
- R-IDEA-21632 (partly done): allowlisted hosts that relay or redirect to other destinations are not refused.

## Persistence, export and reproducibility
- R-IDEA-21625 (missing): MusicXML and MIDI export losses are not counted per category with an independent reader.
- R-IDEA-21626 (partly done): no crash injection at each persistence point.
- R-IDEA-21627 (partly done): archives do not fully describe themselves (no complete schema or tool-version record).
- R-IDEA-21628 (partly done): release rebuilds are not yet byte-identical.

## w4-s17/missing.md
# w4-s17 missing and partly-done ideas (redteam-C03..C10.json under docs/lab/paper/evidence/literature/, pin f91f77541)

Almost every idea here repeats one already inventoried from the matching claim file (w4-s03..w4-s08); the dup-of ids are in ideas.tsv. New in this slice: R-IDEA-21707, R-IDEA-21709, R-IDEA-21712, R-IDEA-21740.

## Planning, roles and critics
- R-IDEA-21700 (missing): no checked LLM-only arm (the model writes the notes) to test whether the engines add anything to the LLM plan.
- R-IDEA-21706 (missing): no budget-matched single agent following the same role partition; every matched comparison in the literature favours one agent.
- R-IDEA-21707 (missing): the planning role is a single point of failure; no test plants a plausible wrong fact in the plan and counts how many tracks inherit it.
- R-IDEA-21712 (missing): role prompts are not audited or ablated for persona wording that does not bear on the task.
- R-IDEA-21710 (partly done): no findings-only or vote-of-N arm beside the LLM critic.
- R-IDEA-21711 (partly done): no warning when the critic and the generator use the same model family.
- R-IDEA-21716 (missing): tool-grounding studies have no cells where the tool returns a wrong fact.

## Edits, conflicts and staleness
- R-IDEA-21709 (partly done): parallel role jobs are merged by footprint only (src/orchestration/parallel_roles.cpp:262-295); the semantic merge check runs only on branch merges.
- R-IDEA-21731 (partly done): a proposal whose own track is current but whose harmonic context changed is not flagged.
- R-IDEA-21733 (partly done): the direct commit path still refuses any proposal made before the head moved.
- R-IDEA-21717 (partly done): model edits replace the whole score; there are no typed, range-scoped edit operations for models.
- R-IDEA-21749 (missing): conflict rates of draft-branch promotion onto a moved main are unmeasured.

## Checks, revision loops and claims
- R-IDEA-21705 (missing): no per-engine list of guaranteed (hard) and optimised (soft) rules with soft-violation counts.
- R-IDEA-21718, R-IDEA-21728 (partly done): false-accept, false-reject and coverage rates per check are not reported.
- R-IDEA-21723, R-IDEA-21726 (partly done): repair success and round curves are not split by revising model or constraint family.
- R-IDEA-21725 (partly done): only satisfied brief constraints are re-checked after a local edit; piece-wide invariants are not.
- R-IDEA-21729 (partly done): nothing forbids an LLM judge as a loop's acceptance check.
- R-IDEA-21730 (partly done): held-out measures are not tracked per revision round, so a checked score can rise while quality falls unseen.
- R-IDEA-21720 (partly done): role claims of a fix are not required to cite a measurement.
- R-IDEA-21721, R-IDEA-21722 (partly done): no labeller-agreement study on musical traces, and no resume-from-step for role sessions.

## Persistence, provenance and transfer
- R-IDEA-21734, R-IDEA-21745 (partly done): no failed-fsync, torn-write or power-loss injection on the real NTFS save path.
- R-IDEA-21746 (partly done): no race test with several agents, the CLI and MCP writing at once.
- R-IDEA-21747 (partly done): revisions do not record sampling settings or a weights checksum for the AI step that produced them.
- R-IDEA-21748, R-IDEA-21750 (partly done): restoration over real histories, second-machine transfer and a self-describing archive schema are not tested.

## Export and inspection
- R-IDEA-21740 (partly done): loss counts are not tied to a named diff tool and metric, and agreement with a second method is not reported.
- R-IDEA-21741 (missing): MusicXML export is not checked for type/duration agreement, measure fill or same-voice overlaps.

## Privacy
- R-IDEA-21753, R-IDEA-21756 (missing): the personal and creative content of payloads and role transcripts has not been measured.

## w4-s18/missing.md
# w4-s18 missing and partly done ideas (red-team records C11-C18)

Pin f91f77541. Nine files, all read in full. Most rows repeat ideas already in the inventory; each row names its duplicates.

## Model providers and AI calls
- R-IDEA-21801 (partly done): compare local and remote models over several brief wordings and repeats. Paraphrase templates exist, but matched provider comparisons do not use them.
- R-IDEA-21802 (partly done): record hardware, cache state and load beside local-model latency. Runtime and quantisation are already recorded.
- R-IDEA-21803 (missing): label hidden reasoning tokens as reported by the provider, and give cost per song rather than per token.
- R-IDEA-21804 (partly done): run empirical capability probes. The fingerprint check exists, but every record says not_probed.
- R-IDEA-21805 (partly done): report MGL format failures both separately and inside each model's results. Separate counting is ledgered (MG-1128).
- R-IDEA-21806 (missing): run the same open weights both locally and through a hosted provider, so locality is not confounded with the model.
- R-IDEA-21807 (missing): on third-party compatible endpoints, mark the served model name as an unverified claim.

## Budget, recovery and completion
- R-IDEA-21809 (partly done): the share precheck exists. Still missing are the behaviour when a share runs out mid-plan and adaptive or work-conserving allocation.
- R-IDEA-21810 (partly done): no-resend is implemented and tested. Still missing are a measurement of how much work it leaves incomplete (MG-777/778 pending) and a delayed resend the person can see and approve.
- R-IDEA-21811 (partly done): check that every role answer is complete against the workspace state (sections and bars). Today this check exists only in the evidence tool.

## Metrics, bands and selection
- R-IDEA-21814 (partly done): bands should name their reference corpus and say whether they depend on the encoding. When no matched reference exists, show 'no matched reference'.
- R-IDEA-21815 (partly done): limit the search pool size and confirm gains on a held-out measure.
- R-IDEA-21816 (partly done): seed intervals exist. Still missing is the smallest difference each metric can detect at a given sample size.
- R-IDEA-21820 (partly done): chord-relative ratios need human bands with the same measure definition (like for like), and should never be maximised.
- R-IDEA-21822, R-IDEA-21831 (partly done): repetition measures should tell loops from planned returns, and need a per-style recurrence ceiling.
- R-IDEA-21824, R-IDEA-21825 (partly done, missing): cross-part metrics need shuffled-pairing and real-music anchors, and engine alignment should be labelled as conformance. No study yet measures part-to-part coordination.

## Timing, velocity and sound
- R-IDEA-21826, R-IDEA-21829 (partly done): give sources for the style timing ranges, add notes on genre-label quality, and use the wording 'fidelity to a reference'.
- R-IDEA-21827, R-IDEA-21835 (partly done): velocity, energy and palette checks should state that they assume one named SoundFont and measure program numbers or velocity, not heard timbre or loudness.
- R-IDEA-21828 (partly done): add per-style limits on humanised microtiming.
- R-IDEA-21823 (missing): warn when parts that overlap in register also share a GM timbre family.

## Form and plans
- R-IDEA-21832 (partly done): seam reports should say that a pass means conformance to the declared convention.
- R-IDEA-21834 (missing): compare TENSION curves written by the LLM with style template curves.

## w4-s19/missing.md
# w4-s19 missing and partly-done ideas

Slice w4-s19 (19 literature red-team and review files, pin f91f77541). Rows grouped by theme; full text in ideas.tsv.

## Originality and similarity screening
- R-IDEA-21900 (missing): screen LLM-written themes and progressions for memorised melodies; the screen covers references only.
- R-IDEA-21902 (missing): show a base rate of ordinary borrowing beside each screen result so a flag can be read.
- R-IDEA-21903 (partly done): provenance labels are user declarations; label them unverified in reports.
- R-IDEA-21939 (partly done): report detector, window and measured error with every similarity flag.

## Plan format, decoding and repair
- R-IDEA-21911, R-IDEA-21961 (missing): grammar- or schema-constrained decoding of MGL against post-hoc validation; no path exists.
- R-IDEA-21912 (missing): measure whether strict MGL lowers plan quality against a freer plan format.
- R-IDEA-21919 (partly done): count reply-format failures apart from content failures; fence extraction exists.
- R-IDEA-21941 (missing): let the LLM check easily verifiable omissions before compile.
- R-IDEA-21965 (partly done): label one product repair turn against two benchmark turns in reported figures (MG-806 pending).

## Revision loop and critic soundness
- R-IDEA-21914, R-IDEA-21922 (partly done): separate self-feedback and critique content from external verification plus resampling.
- R-IDEA-21957, R-IDEA-21958 (partly done): stop gating on gameable or misassigned metrics; theme recurrence and energy arc still pending (MG-1058, MG-1104, MG-1070).
- R-IDEA-21966 (missing): let a repair loop dispute an alert it judges false rather than being forced to resolve every alert.
- R-IDEA-21956 (partly done): detect bounded edits that apply cleanly at the wrong place (MG-771 pending).

## Engine rules and musical measures
- R-IDEA-21952 (missing): tell the musician which rules hold by construction and which are only optimised, with soft-rule violation counts.
- R-IDEA-21913, R-IDEA-21934, R-IDEA-21940 (partly done): measure realised structure, variation and form adherence, not only plan requests.
- R-IDEA-21935 (missing): check whether register bounds reduce collisions and crossings.
- R-IDEA-21936, R-IDEA-21937, R-IDEA-21949, R-IDEA-21950, R-IDEA-21951 (partly done): coupling as ranges, humanised timing, timbre-aware crossing, rhythm alignment against other parts, soft tempo ranges.
- R-IDEA-21938 (partly done): person-set album order arcs.

## Reproducibility and export
- R-IDEA-21906, R-IDEA-21943 (partly done): publish output hashes of the seeded path; claim reproducibility only per verified run.
- R-IDEA-21916 (missing): test whether local Qwen repeats under greedy decoding.
- R-IDEA-21927, R-IDEA-21947 (partly done): check exported MIDI in other programs; score export losses per dimension.
- R-IDEA-21926 (partly done): crash fault-injection of the song store.

## Providers, budget and privacy
- R-IDEA-21920 (partly done): several prompt wordings per evaluation.
- R-IDEA-21921 (missing): compare cost per song, not per token.
- R-IDEA-21930, R-IDEA-21931, R-IDEA-21960 (partly done): keyed idempotent resend; show reservation bounds spend; tokenizer-based input bound.
- R-IDEA-21959 (partly done): refuse to send when the served model changes (MG-1155 pending).
- R-IDEA-21929 (partly done): state full-plan disclosure after consent and measure plan personal content.
- R-IDEA-21954 (missing): measure LM Studio prompt-log default on Windows.
- R-IDEA-21925 (partly done): rebase stale non-conflicting proposals.

## Study design and reporting
- R-IDEA-21908 (partly done): report each negative result.
- R-IDEA-21918, R-IDEA-21962 (missing): budget-matched single agent against role agents; which roles gatekeep.
- R-IDEA-21964 (missing): crossed model-by-harness design.

## w4-s20/missing.md
# w4-s20 missing and partly-done ideas (pin f91f77541)

Slice: ten RP-179/RP-180 independent literature verification records (review-round15-*, review-round16-*). Almost every idea here repeats an earlier inventory row (dup-of named in ideas.tsv); this list keeps them grouped for the owner.

## Export and provenance
- R-IDEA-22002, R-IDEA-22050 (missing): no AI-involvement, licence or provenance mark in exported MIDI or MusicXML; EU AI Act Art. 50(2) makes this a live question.
- R-IDEA-22009 (partly done): MusicXML drops are reported but later tempos, keys, chord-member durations and doubled pitches are still dropped.
- R-IDEA-22044 (partly done): provenance is per revision; nothing records which request or person wrote each note.
- R-IDEA-22049 (partly done): provenance records are not tamper-evident (no hash chain or signature).
- R-IDEA-22055 (missing): decompile loses the source engine plan (engine-less tracks with exact-note patches).

## Generation scope and musical behaviour
- R-IDEA-22000, R-IDEA-22020 (partly done): no stated cultural, tuning and repertoire scope; no warning for briefs naming unrepresented traditions; no per-metric scope flag.
- R-IDEA-22001 (missing): no tuning table or microtonal scales; only manual pitch bend leaves 12-TET.
- R-IDEA-22024 (partly done): most non-default genre briefs reached one preset; preset-clustered inference not used everywhere.
- R-IDEA-22039 (partly done): lead engines stay chord-blind by default; chord following is opt-in.
- R-IDEA-22040 (partly done): section energy is not expressed through layer entries, kick withholding or automation curves.
- R-IDEA-22041 (partly done): articulation, pedalling and expressive timing are settable but not measured.
- R-IDEA-22045 (partly done): part-at-a-time generation into an existing song is pending (MG-1059).
- R-IDEA-22051 (partly done): MGL validation does not check engine preconditions, so validated plans can fail or fall back at compile.

## Structure and recurrence measures
- R-IDEA-22015, R-IDEA-22036 (partly done): a plan recurrence ceiling exists, but no style-relative upper bound.
- R-IDEA-22016 (missing): no check that a theme returns after a contrasting section.
- R-IDEA-22017 (partly done): motif recurrence is not measured from the exported notes.
- R-IDEA-22018 (partly done): no long-range structure score of realised output against a human reference.
- R-IDEA-22019, R-IDEA-22021 (partly done): structure measures are labelled diagnostic but not validated against rated structure; invariance checks use one raw tolerance rather than per-metric equivalence margins.
- R-IDEA-22035 (partly done): novelty metrics exist but do not counterweight the typicality pull of bands, the reviser and ranking.

## Editing and concurrency
- R-IDEA-22029, R-IDEA-22046 (partly done): candidate promotion can rebase, but direct commits and workbench accepts refuse every stale base, discarding paid work.
- R-IDEA-22056 (missing): no test that a one-cell edit leaves other cells' random substreams unchanged; renaming effects undocumented.

## AI provider path
- R-IDEA-22003 (partly done): note content goes to roles that may not need it, and the consent text does not name it.
- R-IDEA-22005 (partly done): no per-accepted-plan or per-repair-turn token report.
- R-IDEA-22053 (partly done): no budget rule that keeps reasoning from consuming the plan's output tokens.
- R-IDEA-22054, R-IDEA-22064 (partly done): repair turns omit the rejected plan; failed attempts carry no failure class.
- R-IDEA-22057 (partly done): structured-output and tool support are assumed, not probed, for non-Claude providers.
- R-IDEA-22063 (partly done): wire records lack sampling parameters, a local weights checksum and the server version.

## Determinism and reproducibility
- R-IDEA-22031, R-IDEA-22059 (partly done): humanise, contour wave and other generator files still call the C math library.
- R-IDEA-22060 (partly done): no cross-toolchain or cross-machine output hash census.
- R-IDEA-22025, R-IDEA-22061 (partly done): there is no committed manifest generator, X8 entry, toolchain versions, RO-Crate package or persistent deposit.

## Research studies with no id
- R-IDEA-22004, R-IDEA-22048 (missing): no memorisation screen of model-written motifs against a public corpus.
- R-IDEA-22047 (partly done): the reference-overlap screen has no commonness weighting, no real-case error rate and no stated operating point.
- R-IDEA-22058 (missing): there is no constrained-decoding arm comparing against post-hoc validation.

## w4-s21/missing.md
# w4 slice 21: missing and partly-done ideas (REV-02 link audit and round-2 literature re-reviews)

Pin f91f77541. These six files audit literature links, so most ideas repeat earlier rows and are already ledgered or implemented. No row is outright missing; the partly-done rows below name the open part.

## Repair and editing
- R-IDEA-22100 (partly done): located repair exists (MG-682, MG-750); no matched-budget comparison of located vs generic feedback.
- R-IDEA-22102 (partly done): window-bounded reviser exists; no edit-precision measure or refusal for model proposals that change non-target material when nothing is locked.
- R-IDEA-22119 (partly done): note-id edit ops exist, but the AI commit path still replaces the whole score instead of typed bar-range edits.

## Interchange and persistence
- R-IDEA-22104 (partly done): the writer emits key signatures and section markers, but no independent reader checks that exports read the same.
- R-IDEA-22113 (partly done): crash tests cover process kill and simulated I/O only; no power-cut or failed-flush arm on Windows/NTFS.

## Provider calls, budgets and reporting
- R-IDEA-22106 (partly done): infrastructure failures are typed; the reply parser is not validated and its unreadable rate per model is not reported.
- R-IDEA-22108 (partly done): cap-hit counters exist; run reports do not yet give stop reason, realised cost, eligible candidates, stop rule and selector together.
- R-IDEA-22109 (partly done): MCP clients see calls remaining; in-app role tool loops never tell the model its remaining budget (keep it hidden in studies).
- R-IDEA-22110 (partly done): per-role reservations exist; there is no check before a multi-call step and no share borrowing.
- R-IDEA-22118 (partly done): the offline parser paraphrase check exists; no LLM prompt-format sensitivity arm.
- R-IDEA-22121 (partly done): local-model precision is recorded, but nothing checks whether repeated same-seed local runs give the same notes.

## Album and originality reference values
- R-IDEA-22115 (partly done): the order arc has a shuffle baseline; the palette check has no same-artist baseline band.
- R-IDEA-22116 (partly done): the originality screen works, but its threshold is not calibrated on planted exact and time-scaled copies (E04).

## w4-s22/missing.md
# w4-s22 missing and partly-done ideas

Slice: the round-3 literature reviews review-round3-C01.json to review-round3-C18.json, read at pin f91f77541.
Missing: 5. Partly done: 25.

## Agents, edits and validation
- R-IDEA-22212 (missing): no music test compares specialised role agents with one agent following the same roles at a matched budget.
- R-IDEA-22214 (partly done): edits that are each valid but clash musically when combined are not yet tested as semantic conflicts.
- R-IDEA-22216 (partly done): commits are bounded by locks, but it is not stated which edit path is bounded by bar range and track or note id.
- R-IDEA-22218 (partly done): the docs do not yet state that validation rejects broken rules but does not make an accepted proposal correct.
- R-IDEA-22219 (partly done): per-step inputs and outputs exist, but there is no summary of long agent logs that helps someone find the faulty step.
- R-IDEA-22223 (partly done): repairs are confined to the located span, but no one measures how often that span is the real fault.
- R-IDEA-22205 (partly done): no music study compares an external validator's feedback with the LLM's own self-critique.
- R-IDEA-22217 (partly done): the product's own tool failure modes are recorded but not reported beside the literature.

## Privacy, providers and portability
- R-IDEA-22241 (missing): local-versus-remote comparisons do not require the same minimised payload in both arms.
- R-IDEA-22235 (partly done): payloads are minimised, but whole content classes are not yet left out in preference to scrubbing free text.
- R-IDEA-22242 (partly done): hidden reasoning token counts reported by the provider are not labelled as unverifiable.
- R-IDEA-22232 (partly done): no test shows a portable archive opening and being reused on another machine.

## Metrics, selection and optimisation
- R-IDEA-22204 (partly done): a looping guard exists, but structure claims can still rest on a repetition index that rewards naive loops.
- R-IDEA-22250 (partly done): there are band guards, but no pool-size limit, pessimistic selector or unscored endpoint for best-of-N.
- R-IDEA-22251 (partly done): selection keeps diversity, but optimisation loops have no explicit unscored-diversity guard.
- R-IDEA-22252 (partly done): a policy for unknown values exists, but the effect of missing values on rankings (E11, MG-782) has not been measured.
- R-IDEA-22257 (partly done): per-region elites are only an opt-in research candidate, not the default selection.
- R-IDEA-22260 (partly done): the chord-tone ratio has a band, but non-chord tones are not typed by approach (passing, neighbour, suspension).

## Melody, rhythm and part writing
- R-IDEA-22203 (partly done): phrase ends are marked by long notes and cadences; rests are not yet used as a phrase-end cue.
- R-IDEA-22262 (missing): no test measures whether per-part pitch ranges reduce crossings and collisions in generated songs.
- R-IDEA-22265 (partly done): onset alignment exists, but there is no shuffled-pairing reference for cross-part rhythm.
- R-IDEA-22266 (partly done): swing is a fixed setting; no default depends on tempo and no onset band suits contrametric styles.
- R-IDEA-22267 (partly done): systematic groove patterns exist, but there is no soloist downbeat-delay pattern and no cap on random offsets.

## Song structure and seams
- R-IDEA-22270 (partly done): cadences are checked at seams, but there is no named per-style convention set a person can switch on.
- R-IDEA-22271 (partly done): TENSION is realised or flagged, but adherence to the tension curve on realised output waits on E03 (MG-784).
- R-IDEA-22273 (partly done): seam checks use the plan's exact boundaries, with no tolerance window for boundary ambiguity.

## Paper record upkeep
- R-IDEA-22263 (missing): RP-094 has a placeholder title, the RP-094..097 acceptance tests nothing, and RP-132's title states the original claim.
- R-IDEA-22274 (missing): RP-105's title still quotes the superseded C17-R4 wording.
- R-IDEA-22279 (partly done): RP-135's title still says "retaining diversity", and the C18 status line does not mention the album layer that has shipped.
- R-IDEA-22228 (partly done): the C07 SeraEdit licence wording still says "CC BY 4.0 article; code MIT" in four places.

## w4-s23/missing.md
# w4-s23 missing and partly-done ideas

Slice w4-s23 (round-3 and round-4 literature reviews C19, C20, C01..C11), pin f91f77541. Grouped by theme; each line gives the reason it is not done.

## Originality and reference screening
- R-IDEA-22301 (partly done): the reference screen compares 6-grams of each track's top line only; re-rhythmed, ornamented, re-harmonised and inner-voice borrowings are not compared.
- R-IDEA-22303 (missing): the diversity search calls the batch diversity analysis with an empty reference list, so candidates are never screened against approved references.

## Reproducibility and portability
- R-IDEA-22304 (partly done): deterministic output hashes are checked on one machine and one build only; no second-machine or second-build comparison.
- R-IDEA-22337 (partly done): archive portability is tested on one machine in a clean folder and profile; no second-machine or other-app-version import.
- R-IDEA-22338 (partly done): the archive manifest names a schema id and version, but no table description travels inside the archive.
- R-IDEA-22335 (partly done): the pending E07 roundtrip uses in-house methods only; no named third-party reader re-imports MIDI or MusicXML exports.

## Storage durability
- R-IDEA-22331 (partly done): fault tests cover process kill, simulated write errors, page-limit disk-full, locks and permissions; failed fsync and real power loss are untested.

## Export fidelity
- R-IDEA-22336 (partly done): velocities are reported as not represented in MusicXML; no dynamics markings are written.

## Agent and critique design
- R-IDEA-22309 (partly done): no call-budget-matched control (validator feedback vs validator-screened resampling) has been run in music.
- R-IDEA-22316 (partly done): role teams have not been compared with one budget-matched agent following the same role split.
- R-IDEA-22317 (partly done): nothing warns when the critic runs on the same model as the generator.
- R-IDEA-22318 (partly done): outputs of separate agents are not checked against the shared plan's declared commitments before merge.
- R-IDEA-22320 (partly done): validator feedback does not always name the violated rule and its location.
- R-IDEA-22321 (partly done): a model's completion claim on an unmeasured part is not refused.
- R-IDEA-22322 (partly done): failed long runs are rerun whole; no repair from the earliest failing step in the trace.
- R-IDEA-22325 (partly done): the revision check is not fully hidden from and locked against the reviser.
- R-IDEA-22326 (missing): revision round limits are fixed, not set per constraint family and model from measured round curves.
- R-IDEA-22310 (partly done): no check that engine content responds to its position in a form template (cadences and long notes at phrase ends).

## Edit safety
- R-IDEA-22324 (partly done): AI edits are not bounded to a range or diff, so a malformed edit can replace the whole score.
- R-IDEA-22330 (partly done): commits check locked material only; unlocked material outside the declared target scope is not checked.

## Network and privacy
- R-IDEA-22340 (partly done): redirects are refused and addresses re-checked, but user-added allowlist hosts get no relay or forwarding warning.

## Provider evaluation records
- R-IDEA-22343 (missing): the comparative benchmark has no seeded interleaved arm order, so drift and cache warm-up line up with arms.
- R-IDEA-22344 (missing): cost records do not label token and hidden-reasoning counts as unverifiable provider statements.

## Paper evidence register
- R-IDEA-22313 (missing): the same work can carry different keys in different claims; no cross-claim duplicate-key check.
- R-IDEA-22323 (partly done): no warning when a link that counted before stops counting after an edit.
- R-IDEA-22341 (partly done): the answer-type legend exists in integrate.py, but equal situations are not checked for equal codes across claims.

## w4-s24/missing.md
# w4-s24 missing and partly-done ideas (pin f91f77541)

Slice: sixteen literature review records (review-round4-C12..C20 and review-round5-C01..C07). Most ideas repeat earlier inventory rows (dup-of named in ideas.tsv); this list groups them for the owner.

## Provider requests and completion
- R-IDEA-22400 (missing): the older requestPlan loop resends the request after any provider error, including timeouts (src/ai/ai.cpp:271).
- R-IDEA-22403 (partly done): on the plan path nothing compares the delivered song with the requested sections and length after a normal stop.
- R-IDEA-22438 (partly done): role claims of "fixed" or "done" are not required to cite a measurement of the current revision.
- R-IDEA-22431 (partly done): retries do not yet send the model detailed, located validator errors.

## Plans, briefs and structure
- R-IDEA-22429 (partly done): the step from prose brief to plan targets is not measured on musician-style briefs.
- R-IDEA-22430 (missing): no comparison of plan-then-compile against direct note writing with the same checks and best-of-k.
- R-IDEA-22432 (partly done): no check that realised notes mark planned phrase boundaries.
- R-IDEA-22412 (partly done): realised notes are not verified to carry the planned motif; recurrence counts tags.
- R-IDEA-22419 (partly done): recurrence targets have no upper bound against loops.
- R-IDEA-22420 (partly done): two open-access leads for the section-plan claim are still unread.
- R-IDEA-22423 (missing): the album palette constraint has no symbolic grounding.

## Parts, groove and selection
- R-IDEA-22413 (partly done): no measurement of whether per-part ranges reduce collisions and crossings.
- R-IDEA-22416 (partly done): cross-part metrics are not read against a shuffled-pairing baseline.
- R-IDEA-22417 (partly done): swing reference ranges do not depend on tempo.
- R-IDEA-22410 (partly done): no check that diversity-aware selection keeps the top-scoring candidate.

## Editing, revision and recovery
- R-IDEA-22436 (partly done): any stale proposal is refused, even when disjoint from later changes; no rebase on the commit path.
- R-IDEA-22437 (partly done): workspace edits replace the whole score; no track, region or note-addressed edit.
- R-IDEA-22441 (partly done): the studio revision pass localizes against the song's own median and guards critic metrics, not the brief's constraints.
- R-IDEA-22439 (partly done): a failed agent run cannot be restarted from a chosen step with an edited input.

## Originality and reproducibility
- R-IDEA-22425 (partly done): the overlap screen ignores inner voices and re-rhythmed or ornamented copies.
- R-IDEA-22427 (partly done): determinism is shown on one machine and build, not for recorded LLM plans.

## Agent organisation
- R-IDEA-22435 (missing): no test of role agents against a budget-matched single agent following the same role partition.

## w4-s25/missing.md
# w4-s25: missing and partly done ideas

Slice w4-s25 (19 literature review records, pin f91f77541). 55 ideas: 20 implemented, 18 partly done, 7 ledgered, 6 missing, 4 rejected or superseded. This file lists the 24 missing and partly done rows by theme.

## Export fidelity

- R-IDEA-22500 (partly done): MusicXML still gives every note of a chord one length, merges duplicate pitches and drops velocities and percussion. The drop report exists, but these losses are not yet kept where the format allows.
- R-IDEA-22554 (partly done): the structure check does not add up note durations per measure against the time signature. Duration conflicts are common in published MusicXML, and readers then disagree.

## Brief fidelity, critique and revision

- R-IDEA-22543 (partly done): the LLM's plan is not scored against the brief field by field (key, instruments, form). Only tempo and metre conflicts are recorded.
- R-IDEA-22552 (partly done): the critic copies the brief's constraints but never checks them. The reviser answers a slice's distance from the song's own median, not the brief.
- R-IDEA-22553 (partly done): the studio runs one critique and revision pass. The multi-round loop has no studio control and no per-round draft branches.
- R-IDEA-22523 (partly done): candidate pools of about ten cannot fill a five-objective front. There is no pool-size check or warning.

## Originality screen

- R-IDEA-22534 (partly done): copies that change mode or rhythm are not matched, and no recall figure has been measured for them.
- R-IDEA-22537 (partly done): the overlap score is a share of the reference, so a short exact quotation from a long reference can pass. A rule for short quotations that does not depend on reference length is missing.

## Metrics and their references

- R-IDEA-22521 (partly done): a set-versus-set comparison does not use the between-seed spread to call small gaps inconclusive.
- R-IDEA-22525 (partly done): chord-tone bands are not checked for like-for-like comparison. The metric includes accompaniment, and the human references count melody only.
- R-IDEA-22527 (partly done): cross-part metrics have no shuffled-pairing baseline beside them, so their meaning is unclear.
- R-IDEA-22528 (partly done): no study tests whether rule-based role rhythms coordinate parts better than shuffled pairings.
- R-IDEA-22529 (partly done): 24 of 52 genre profiles cite only "general practice convention" for their tempo and rhythm ranges.

## Provider safety and local runs

- R-IDEA-22514 (missing): the older local plan path sends the request again after a provider error or an invalid plan. This conflicts with the no-automatic-resend rule.
- R-IDEA-22539 (missing): the licence object in a worker's hello message is read but not checked, unlike the licences in extension manifests.
- R-IDEA-22511 (partly done): local run records leave out the hardware, so speed cannot be compared across machines.
- R-IDEA-22512 (missing): the same open weights have not been run both locally and on a hosted endpoint. Without that, locality cannot be separated from the model, precision and serving stack.
- R-IDEA-22517 (missing): fixed per-role budget shares are not compared with an adaptive allocator under one global cap.

## Comparison studies

- R-IDEA-22545 (missing): there is no checked LLM-only arm (direct notes reranked or repaired by the same checks) to compare with plan plus engine at matched samples.
- R-IDEA-22541 (partly done): golden tests pass on both toolchains. Missing is a reported census, across builds and a second machine, showing that recorded LLM plans give byte-identical MIDI.

## Workspace robustness

- R-IDEA-22505 (partly done): an I/O write or fsync failure is only simulated. Disk-full, lock and permission faults are already tested for real.
- R-IDEA-22506 (partly done): the archive does not include a plain description of its tables and revision graph, so another person cannot easily read it.

## Evidence tooling

- R-IDEA-22503 (partly done): reviewer wording proposals are applied by hand. Nothing checks mechanically whether each is applied or pending, or recounts the numbers in its wording.
- R-IDEA-22513 (missing): the integrator ignores a record's verdict_proposed field. A proposed downgrade changes no count until someone edits the record by hand.

## w4-s26/missing.md
# w4-s26 missing and partly-done ideas (24 literature review files at f91f77541)

Nine ideas are missing and eighteen are partly done. They are grouped by theme below. Most repeat earlier inventory rows, and each row in ideas.tsv cites the row it duplicates.

## Studies not yet run
- R-IDEA-22608, R-IDEA-22633 (missing): no study measures how generated parts relate to each other (onset alignment, chord agreement between parts) against a shuffled-pairing baseline and real music.
- R-IDEA-22621, R-IDEA-22636 (missing): no study shows that an LLM plan plus a procedural realiser beats LLM-only output. The only listening test used hand-picked pieces and no significance test.
- R-IDEA-22622 (missing): brief adherence has not been measured as constraints pile up. Per-constraint pass rates hide the much lower rate at which all constraints hold together.
- R-IDEA-22617 (partly done): no study tests whether reviewing the plan before notes exist catches wrong targets in music.
- R-IDEA-22619 (partly done): there is no music study comparing correction by self-critique with correction by a sound external checker.
- R-IDEA-22623, R-IDEA-22638 (partly done): scoped edits and locks exist, but bounded edits have not been compared with whole-project rewrites on music.

## Adherence and brief reading
- R-IDEA-22612 (partly done): adherence checks live in test tools. The product does not yet score the key heard in the notes against the declared key.
- R-IDEA-22618 (missing): a tempo written in another beat unit (75 BPM per eighth note) is not treated as the same tempo (150 BPM per quarter note).
- R-IDEA-22620 (missing): checks are not labelled as surface checks (decided exactly) or analysis-dependent checks (key, chords).
- R-IDEA-22632 (partly done): genre tempo ranges are soft now. The hand-set ranges have not been checked against tempo corpora, and handling should be confirmed to match in every component.
- R-IDEA-22635 (partly done): tempo and unknown-genre defaults are announced. There is no general detector for ambiguous wording in briefs.

## Edits, export and sound
- R-IDEA-22624 (partly done): there is no diff outside the target after a model-written edit unless a region lock is set.
- R-IDEA-22625 (partly done): MusicXML export does not write dynamics markings derived from note velocities.
- R-IDEA-22634 (partly done): the album palette check compares GM program numbers and is not tied to a declared renderer or SoundFont.

## Provider robustness and failure records
- R-IDEA-22600 (partly done): the save path has not been crash-tested on storage that drops or reorders flushes.
- R-IDEA-22603 (partly done): there is no single list of automatic resends of billed calls, and no decided durable retry policy.
- R-IDEA-22629 (partly done): provider capabilities are declared but not backed by empirical probes per model version.
- R-IDEA-22630 (partly done): there is no single closed failure scheme that separates provider failures, format failures and task failures.

## Search and optimisation
- R-IDEA-22605 (partly done): the MCP evolve.search default budget cannot fill a five-objective front.
- R-IDEA-22631 (partly done): no optimiser watches an independent measure that it does not optimise, which would guard against over-optimisation.

## Literature and paper tooling
- R-IDEA-22602 (missing): integrate.py does not flag a stale verdict_proposed or a link that lacks a source URL.
- R-IDEA-22607 (partly done): paper status phrases for MG ids are not checked against the ledger automatically.
- R-IDEA-22637 (partly done): no validator checks literature directness labels against a fixed vocabulary.

## w4-s27/missing.md
# w4-s27 missing and partly-done ideas

Slice: 24 literature review and screening records (review-round8-C16, review-round9-C03, screening-C01..C20, two C01 red-team screening logs) at pin f91f77541. Ideas R-IDEA-22700..22752.

## Brief, plan and adherence
- R-IDEA-22702 (partly done): check the LLM's plan against the brief before notes exist; output-vs-plan checks miss plan-stage errors.
- R-IDEA-22703 (partly done): show the readings or defaults chosen for an underspecified brief instead of collapsing silently.
- R-IDEA-22708 (missing): report adherence by constraint load; instruction following drops as constraints pile up.
- R-IDEA-22744 (partly done): check tension-curve adherence when tension is combined with other controls.
- R-IDEA-22752 (partly done): keep a model's "cannot meet this brief" as a typed not-met result when grammar enforcement or repair applies.

## Repair loops and checker gaming
- R-IDEA-22704 (missing): guard against rule-valid but degenerate music; report content loss beside validity.
- R-IDEA-22705 (partly done): compare validator repair, best-of-N resampling and self-critique at equal budget.
- R-IDEA-22710 (missing): audit repaired plans for passing the letter of checks while losing the brief.
- R-IDEA-22718 (partly done): set round caps per constraint family from measured round curves.
- R-IDEA-22719 (partly done): drive repair from checks the reviser cannot see, never from a same-model judge.
- R-IDEA-22720 (partly done): recheck the whole song after local repairs (patchwork risk).
- R-IDEA-22734 (partly done): confirm selected gains on measures the search did not optimise; report selection pressure.
- R-IDEA-22737 (partly done): flag diversity collapse while the rewarded score rises.

## Roles and agents
- R-IDEA-22711 (missing): compare the role ensemble with a budget-matched single agent.
- R-IDEA-22712 (partly done): check parallel role edits for musical clashes, not only overlapping bars.
- R-IDEA-22713 (partly done): use or warn about a critic from the same model family as the writer.
- R-IDEA-22714 (partly done): attribute a failed multi-role task to the role and step from the trace.
- R-IDEA-22715 (partly done): give models analyser facts as estimates with error and alternatives.
- R-IDEA-22716 (partly done): verify a role's "done" against the workspace, not schema validity.

## Editing, saving and export
- R-IDEA-22717 (partly done): bound model edits to the requested region even without locks.
- R-IDEA-22721 (partly done): merge disjoint stale edits and refuse only real conflicts.
- R-IDEA-22722 (partly done): fault-inject the save path beyond process kills (fsync failure, mid-operation crash).
- R-IDEA-22724 (partly done): per-song export loss report and a third-party reader cross-check.
- R-IDEA-22725 (partly done): reopen older-build projects and check notes and MIDI are unchanged or refused clearly.

## Musical analysis and sound
- R-IDEA-22706 (partly done): report motif copy versus development share.
- R-IDEA-22709 (partly done): validate the product's analysers against annotated corpora and show their error.
- R-IDEA-22740 (partly done): style-dependent melody-chord fit and typed non-chord tones.
- R-IDEA-22741 (missing): timbre-aware part-separation warnings for same-register similar-timbre parts.
- R-IDEA-22742 (partly done): tempo- and role-dependent swing and humanised timing.
- R-IDEA-22743 (partly done): write and check section transitions from both neighbours.
- R-IDEA-22748 (partly done): show predictability (information content) as its own dimension.

## Measurement validity
- R-IDEA-22700 (missing): report cross-part fit measures against real and randomly re-paired anchors.
- R-IDEA-22707 (missing): validate structure measures against listeners or annotators before calling them quality.
- R-IDEA-22746 (partly done): calibrate near-duplicate detection with planted transforms and report its error.
- R-IDEA-22747 (partly done): state what the originality screen can and cannot catch.
- R-IDEA-22750 (partly done): measure local-model repeatability separately from hosted APIs.

## Providers, privacy and cost
- R-IDEA-22726 (missing): measure personal or unneeded content in cloud payloads and test redaction beyond surface patterns.
- R-IDEA-22728 (partly done): test the host allowlist against redirect and relay bypasses.
- R-IDEA-22731 (partly done): record local runtime and quantisation with each local call.
- R-IDEA-22732 (partly done): status check before any resend; keyed resend only with provider idempotency keys.
- R-IDEA-22733 (partly done): per-model output budgets from measured length distributions; report cap hits.

## w4-s28/missing.md
# w4-s28 missing and partly done ideas

Slice: red-team screening tables for C02, C03 (R3 round and main), C04 at pin f91f77541.

## Literature evidence tooling (screening tables)

- R-IDEA-22800 (missing): a work key holds HTML markup (C02 line 336); nothing validates screening-table keys.
- R-IDEA-22801 (missing): one work screened under two ids double-counts it in base rates and can get two different exclusion reasons; no screening dedupe exists.
- R-IDEA-22812 (missing): stance and decision disagree ("irrelevant" but "include", C04 line 244) and 213 C04 rows share one reason naming three different grounds; no validator, no per-row reason.
- R-IDEA-22813 (missing): peer-review letters, figure, table and supplement DOIs and query noise sit in the tables as excluded rows; no record-type filter.

## Literature coverage

- R-IDEA-22802 (missing): opposing works excluded only for lack of an open-access copy (C02, C03-R3, C03); unread contrary evidence is not listed with its possible effect on the verdict.

## Study design

- R-IDEA-22805 (missing): adherence is not reported by how many constraints a brief sets, though compliance falls as constraints pile up.
- R-IDEA-22808 (missing): role profiles are not tested against a budget-matched single agent following the same role partition.

## Product behaviour

- R-IDEA-22803 (partly done): key, chord and section labels have no confidence or competing reading, though harmony and form analysis is contested.
- R-IDEA-22807 (missing): results do not list which rules each engine guarantees and how many soft-rule violations remain.
- R-IDEA-22809 (partly done): per-role providers exist, but there is no warning when the critic and the writer share a model family.
- R-IDEA-22810 (partly done): the semantic merge check runs on branch merges but not on parallel role merges.
- R-IDEA-22811 (partly done): a fault locator exists, but a failed role step does not stop the roles that build on it.

## w4-s29/missing.md
# w4-s29 missing and partly-done ideas

Slice: screening-redteam-C05.csv, -C06.csv, -C07.csv (pin f91f77541). All rows are citation screening records; every idea is about the literature evidence pipeline, not the product. No partly-done rows.

## Screening data quality (tooling)
- R-IDEA-22900 (missing): versions of one work are screened as separate rows, sometimes with conflicting decisions (C06 line 426 off-topic vs line 600 mixed; C07 fsync study included once and excluded once), and repeated editions inflate the supporting count (C07 lines 468-482). Dedupe and reconcile before base rates; extends R-IDEA-22801.
- R-IDEA-22901 (missing): supplements, figure and table DOIs, front matter, mojibake standards, markup titles, impossible years and keyword-only hits sit in the screened-work count. Filter and report as query noise.
- R-IDEA-22903 (missing): templated or blanket exclusion reasons are applied to rows they do not fit (a survey called an attribution method; an on-topic verifiability paper marked off-topic). Audit templated reasons.

## Red-team completeness (research)
- R-IDEA-22902 (missing): opposing or mixed works excluded only because they were not read, verified or retrieved, across all three claims. List them as unread opposing evidence with a note on whether they could change each verdict; extends R-IDEA-22802 and R-IDEA-7573.
- R-IDEA-22904 (missing): in C07, 44 of 55 opposing works are excluded with one blanket reason. Require a per-work reason and a check that the included set is the strongest of the opposing pool.

## w4-s30/missing.md
# w4-s30 missing and partly done

## Import and export fidelity
- R-IDEA-23002 (partly done): import warns on implausible tempo and meter but says nothing when tempo, meter or key are absent and defaults are assumed; scraped MIDI often carries presets.
- R-IDEA-23001 (partly done): the MusicXML structure check does not sum each measure's durations against the meter, so compliant but wrong measures pass.
- R-IDEA-23006 (missing): polymeter is not written; no user doc says so.

## Paper evidence and screening
- R-IDEA-23000 (missing): opposing C08 works excluded only for access or time; list them as unread contrary evidence.
- R-IDEA-23007 (missing): the title screen mislabels non-music records and labels one work differently across reasons; add a consistency check and report screen precision.

## w4-s31/missing.md
# w4-s31 missing and partly done ideas

All rows duplicate ideas already inventoried from C09.json and review-round5-C09.json; this file adds the screening citations.

## Recovery and durability
- R-IDEA-23100 (partly done): crash-state replay and power-fault checks of the save path; only process kills and torn WAL are tested.
- R-IDEA-23102 (partly done): restore real revision histories exactly and record what produced each state, including sampling settings.
- R-IDEA-23105 (partly done): newer archive refused clearly by an older app; plain table description shipped inside the archive.

## Concurrent editing and branches
- R-IDEA-23101 (partly done): race many writers (CLI, MCP, agents) on one project; only the two-writer race is tested.
- R-IDEA-23103 (missing): measure the conflict rate of draft-branch merges.

## Portability
- R-IDEA-23104 (partly done): export on one machine, import on another, compare hashes.

## Literature process
- R-IDEA-23106 (missing): find lawful copies of works excluded only for lack of full text, or record the reason.

## w4-s32/missing.md
# w4-s32 missing and partly done ideas

Source: screening-redteam-C10.csv (1737 lines, all read). Most included works repeat points already inventoried from C10.json and review-round5-C10.json; rows keep both citations.

## Privacy of AI requests
- R-IDEA-23200 (partly done): test sanitised payloads against an inference or re-identification check; only surface redaction is tested.
- R-IDEA-23202 (partly done): restrict each allowlisted host to its API paths and audit user-content endpoints; redirects are already refused.

## Consent
- R-IDEA-23205 (partly done): audit every consent surface for equal prominence and neutral wording; default-deny on the consent dialog is tested.

## Literature process
- R-IDEA-23209 (missing): read in full the C10 works flagged for full-text reading, or record why not.

## w4-s33/missing.md
# w4-s33 missing and partly done ideas

Sources: screening-redteam-C11.csv (918 lines) and screening-redteam-C12.csv (691 lines). Most rows duplicate ideas already inventoried from C11.json, C12.json and their red-team records; this file adds the screening citations. One new idea: R-IDEA-23315.

## Provider comparison and records
- R-IDEA-23300 (missing): crossed design of two models by two harnesses before claiming what the shared contract adds.
- R-IDEA-23301 (partly done): several brief wordings and repeats per provider cell, reporting the spread.
- R-IDEA-23302 (missing): same open weights local and hosted, to separate locality from model.
- R-IDEA-23303 (missing): mark a compatible endpoint's model name as its unverified claim.
- R-IDEA-23305 (missing): usage per song, token and reasoning counts labelled provider-reported.
- R-IDEA-23306 (partly done): weights checksum, measured runtime version and hardware for local calls.
- R-IDEA-23307 (partly done): functional structured-output probe and per-model format-failure count.
- R-IDEA-23308 (missing): two-coder agreement on failure categories.
- R-IDEA-23309 (partly done): attempts, retries, fallbacks and total cost per accepted song.

## Budgets, caps and recovery
- R-IDEA-23312 (partly done): adaptive or work-conserving role allocation compared with fixed shares.
- R-IDEA-23313 (partly done): measured incomplete work under outages and one person-visible retry after recovery.
- R-IDEA-23316 (partly done): stop a tool loop on cumulative input growth.

## Completion and trust in model statements
- R-IDEA-23314 (partly done): check completion against the workspace on every shipped path, never the model's own claim.
- R-IDEA-23315 (missing, new): label model-stated confidence (judge, critic findings) as self-reported and check its calibration against order-swap agreement.

## Literature process
- R-IDEA-23310 and R-IDEA-23317 (missing): read the abstract-only and on-topic-but-unread leads (many opposing) or record why not.

## w4-s34/missing.md
# w4-s34 missing and partly done ideas

Source: docs/lab/paper/evidence/literature/screening-redteam-C13.csv (1692 lines, read in full). Most rows repeat C13 ideas already inventoried; this part adds the screening citations.

## Metric validity
- R-IDEA-23401 (partly done): check that metrics and the composite do not mainly detect genre; style-relative bands exist, no genre-shortcut test.
- R-IDEA-23402 (partly done): encoding-invariance check of hand-crafted metrics and an encoding-dependence field in the metric card.
- R-IDEA-23405 (partly done): print the smallest detectable difference beside each set comparison; intervals and seed variance exist.

## Selection and search
- R-IDEA-23403 (partly done): record pool size and pressure per selected candidate and confirm gains on held-out measures.
- R-IDEA-23404 (partly done): warn on diversity collapse while the score rises.
- R-IDEA-23406 (missing): report how often the top candidate stays first under seed changes and resampling.

## Literature process
- R-IDEA-23408 (missing): find lawful copies of works excluded only for missing text, or record why not.
- R-IDEA-23409 (missing): reconcile conflicting decisions for one work across claim reasons.
- R-IDEA-23410 (missing): filter non-article records (figure, table, supplement, review DOIs) before screening.

## w4-s35/missing.md
# w4-s35 missing and partly done ideas

Sources: screening-redteam-C14.csv and screening-redteam-C15.csv (red-team literature screening). Most rows duplicate ideas already inventoried from the C14 and C15 evidence, review and screening files; this part adds the red-team screening citations and two refinements.

## Candidate selection (C14)
- R-IDEA-23501 (partly done): flag redundant objectives and warn when almost every candidate is nondominated; pairwise tau and front size exist, reduction and the warning do not.
- R-IDEA-23502 (partly done): diversity archive needs music descriptors with stated bounds and a stability check under re-scoring.
- R-IDEA-23504 (partly done): rank with metric noise taken into account (several seeds, probabilistic dominance); evaluate.uncertainty measures sensitivity but ranking ignores it.

## Music-theory measures (C15)
- R-IDEA-23506 (missing): recompute chord fit against inferred chord labels; experts disagree on labels.
- R-IDEA-23507 (partly done): treat chord fit and harmonicity as guards against listener-validated bands, not targets.
- R-IDEA-23509 (partly done): tell planned returns from loops and check boundary hierarchy in the notes.
- R-IDEA-23510 (missing): warn on similar-timbre overlaps, too many same-timbre parts and a lead buried in an inner voice.

## Literature process
- R-IDEA-23505, R-IDEA-23511 (missing): find lawful full texts of relevant works excluded only for closed access, or record the search.

## w4-s36/missing.md
# w4-s36 missing and partly-done ideas (red-team screening C16-R2, C16, C17)

## Cross-part relations and timing
- R-IDEA-23600 (partly done): cross-part metrics need shuffled-pairing and human-reference baselines; only raw kick-bass alignment exists.
- R-IDEA-23601 (partly done): cross-part timing targets should be role-dependent two-sided ranges, not "more aligned is better".
- R-IDEA-23603 (partly done): drums should read the bass and other parts' onsets; fills exist, conditioning does not.
- R-IDEA-23604 (partly done): humanisation should follow phrase and role with tempo-dependent swing, kept small; today it is random jitter plus fixed swing.

## Style and genre
- R-IDEA-23605 (missing): no way to blend two styles in one brief; genre labels are fuzzy in practice.
- R-IDEA-23606 (partly done): reference sets used for bands are not audited for duplicates and mislabels.

## Structure, repetition and tension
- R-IDEA-23607 (partly done): no structureness indicator on output beside a human reference or learned generators.
- R-IDEA-23609 (partly done): tonal tension exists; no multi-feature tension measure checked against the plan curve.
- R-IDEA-23611 (partly done): recurrence ceiling exists; planned returns are not separated from degenerate loops.
- R-IDEA-23612 (partly done): repetition is pooled over tracks; no lead-versus-accompaniment split.
- R-IDEA-23613 (partly done): only ENERGY ramps per bar; no bar-range density or polyphony targets.

## Output and export
- R-IDEA-23608 (partly done): output never says MIDI carries no timbre; the sound depends on the renderer.
- R-IDEA-23615 (partly done): the copy screen is unweighted and uncalibrated.

## w4-s37/missing.md
# w4-s37 missing and partly-done ideas (screening-redteam-C18.csv, screening-redteam-C19.csv)

## Album layer (C18)
- R-IDEA-23700 (partly done): the album palette report should say it compares General MIDI program numbers under one renderer, not heard timbre. One approved SoundFont exists; the wording is missing.
- R-IDEA-23704 (missing): the palette check has no same-artist or same-album reference baseline; no symbolic study was found to supply one.
- R-IDEA-23705 (partly done): album motif links should be described as symbolic recurrence whose audibility across tracks is untested; the contract already says "never quality judgements".

## Reference screen, memorisation and labels (C19)
- R-IDEA-23706 (missing): no check of model-written themes and motifs against public-domain melodies for memorised material.
- R-IDEA-23709 (partly done): reference licence and provenance labels are form-checked only; no declared-versus-verified marker in reports.
- R-IDEA-23712 (missing): song revision history is not tamper-evident (no parent hash chain or verify command).

## Typicality balance
- R-IDEA-23711 (partly done): novelty metrics exist, but ranking and the reviser have no novelty or surprise term balancing band closeness, and the pull toward typical output is unmeasured.

## w4-s38/missing.md
# w4-s38 missing and partly done

## Paper evidence and screening
- R-IDEA-23800 (missing): eight opposing C20 works were excluded only because no copy was retrieved; list them as unread contrary evidence.
- R-IDEA-23801 (missing): the C20 screen labels one work differently across reasons and preprint versions; add a consistency check.
- R-IDEA-23825 (partly done): the literature search client should refuse keyless, HTTP and over-limit calls and keep raw responses; only bearer-key reruns and throttling exist.

## Model runs and provenance
- R-IDEA-23802 (partly done): offline seed variance exists; no repeated-run spread for Claude or local Qwen at fixed settings.
- R-IDEA-23803 (partly done): the model id is pinned and recorded, but nothing refuses to send when the served id changes.
- R-IDEA-23804 (missing): local runs do not record quantisation, runtime version or weights checksum.
- R-IDEA-23824 (partly done): latency and served model are recorded; capabilities are declared, not probed.
- R-IDEA-23813 (partly done): per-role providers exist; no warning when the critic shares the generator's model family.

## Briefs and generation quality
- R-IDEA-23805 (missing): brief adherence is not reported by number of simultaneous targets.
- R-IDEA-23806 (partly done): no accuracy measure for LLM extraction of targets from prose briefs, and no confirm step.
- R-IDEA-23808 (partly done): no per-phrase check for a lengthened final note and cadential harmony.
- R-IDEA-23810 (missing): no budget-matched single-agent comparison with the role pipeline.

## Editing and recovery
- R-IDEA-23811 (partly done): the workspace refuses every stale base, even disjoint edits; rebase exists only in orchestration.
- R-IDEA-23812 (partly done): no agreement-checked labelling of failures in musical tool traces, no replay from the faulty step.
- R-IDEA-23814 (partly done): no per-edit report of non-target changes when no lock is set.
- R-IDEA-23817 (partly done): save path tested with process kills only, not fsync failure or power loss.
- R-IDEA-23819 (missing): no archive transfer test between two machines.
- R-IDEA-23820 (partly done): newer-version archives in older apps untested; no bundled MIDI copy.

## Privacy
- R-IDEA-23822 (missing): offline-default check uses in-process counters, not OS packet capture.
- R-IDEA-23823 (partly done): imported text (names, markers, lyrics) sent in prompts is not delimited or screened for instructions.

## w4-s39/missing.md
# w4-s39 missing and partly done

## Analysis metrics that read the plan, not the notes
- R-IDEA-23904 (partly done): theme recurrence counts sections holding plan-tagged notes; nothing checks that tagged notes realise the theme's intervals.
- R-IDEA-23905 (missing): chord-tone ratio pools all pitched tracks, so accompaniment that plays the chord inflates the lead's chord fit; a lead-only ratio is missing.

## Human reference for song form
- R-IDEA-23908 (missing): no form band (segments per song, distinct section labels) taken from a lawful annotated human corpus such as the Harmonix Set.

## Overlap screen wording and calibration
- R-IDEA-23910 (partly done): the screen is still named originality and has no evaluation on adjudicated cases; literature shows similarity measures disagree with expert and legal judgments.

## Paper evidence hygiene
- R-IDEA-23900 (missing): works the searches named as relevant but could not read (no lawful copy, bot checks) are not listed per claim with reason and possible impact on the verdict.

## w4-s40/missing.md
# w4-s40 missing and partly-done ideas

None. All 11 files in this slice are red-team literature search logs (search-log-redteam-C11..C20, including C16-R2).
Every record was read in full; they hold only queries, hit counts, screening counts, OpenAlex HTTP 429 fallbacks,
reruns and identity lookups. No record carries a limitation, future-work note, red-team finding or proposal, so no
idea rows were written (id block R-IDEA-24000..24099 unused).

