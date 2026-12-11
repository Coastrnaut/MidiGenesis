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
