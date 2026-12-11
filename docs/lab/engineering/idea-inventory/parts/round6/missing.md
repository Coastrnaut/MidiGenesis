# Round 6 idea inventory: missing and partly-done items

Source: ideas.tsv in this folder (steer.md section 11). Grouped by theme; one line each: id, status, summary, then the evidence or gap.

## metric design (14)

- IDEA-3918 (missing): Measure from the first onset (or first section) instead of tick 0 / bar 0, so leading silence or added empty bars do not change polyphony, density, empty-beat, groove, bar-matrix, density-arc and audio level values (today declared known-change or doubt) Gap/evidence: searched backlog.md and allocation-draft.md for leading silence, tick 0, first onset: only the export common-origin work (backlog.md:1821), nothing for metrics; no id
- IDEA-3929 (missing): Make the octave-band metrics (pitch.register_shift_jsd, texture.register_occupancy) transposition-stable, e.g. bands relative to the lowest pitch, or declare the expected change Gap/evidence: searched backlog.md and allocation-draft.md for octave band: none; bands at src/analysis/metric_pitch.cpp:110 and src/analysis/metric_texture.cpp:107
- IDEA-3930 (missing): Make groove.timing_deviation pair onsets symmetrically so track order cannot change the value Gap/evidence: searched backlog.md for timing_deviation: none; formula at src/analysis/metric_groove.cpp:68
- IDEA-3932 (missing): Replace fixed phrase grids anchored at bar 0 (4-bar sine phase in expression.velocity_arc, phrase ends every 4 bars in harmony.cadence_coverage, 2-bar segments in melody.phrase_development, 8-bar blocks in song.section_contrast) with detected phrases such as the MG-266 rest rule already used by expressive.phrase_end_lengthening Gap/evidence: searched backlog.md and allocation-draft.md for phrase grid, 4-bar, detected phrase: none for metrics
- IDEA-3933 (missing): Make metric beat rules meter-aware: the song strong-beat rule only adds beat 3 when the numerator is 4 (3/4, 6/8, 7/8 get only the bar start), accent_alignment is neutral in 6/8, harmony.change_rate uses the bar length at bar 0 Gap/evidence: rule at src/analysis/metric_song.cpp:129; odd-meter ids MG-1039, MG-1065, MG-1067 (pending) cover generation and export, not these metrics
- IDEA-3934 (missing): Apply the rhythm.ext deswing and a timing tolerance to the baseline exact-grid tests (microtiming, meter_coherence, chord_tone_ratio start % beat, syncopation) so swing, triplets and humanised timing are not read as off-grid Gap/evidence: searched backlog.md for triplet, deswing, humanis: none for metrics; deswing exists only in the MG-263 family
- IDEA-3935 (missing): Use the key map (key changes, modes, or the MG-736 notes-only key estimate) instead of one Composition.key with a major fallback in harmony.scale_alignment, harmony.chromaticism and song.melody_in_scale_time; the /5 in chromaticism assumes a seven-note scale Gap/evidence: fallback at src/analysis/analysis.cpp:247; the MG-736 pass key module is not used by these metrics; no id
- IDEA-3936 (missing): Restrict the voice.unresolved_tendency leading-tone rule (tonic + 11) to keys and modes that have a leading tone; in natural minor and modal keys it flags tones that are not tendency tones Gap/evidence: rule at src/analysis/metric_voice.cpp:264 ignores the scale; no id
- IDEA-3938 (missing): Return unknown (or flag) instead of a placeholder value with low confidence when there is nothing to measure (dissonance 0 at 0.2, role_separation 1.0 at 0.2, leap_recovery 1.0 at 0.3, accent_alignment 0.5 at 0.2), so placeholders cannot enter means and tests Gap/evidence: placeholders at src/analysis/analysis.cpp:287 and :341; no id
- IDEA-3943 (missing): Report when a length cap truncates the input (256 bars in form and pattern_similarity, 4096 intervals in longest_repeat, 4096 beat samples in arrangement.polyphony, 65536 beats in texture) so long songs are not silently measured on a prefix Gap/evidence: caps at src/analysis/metric_texture.cpp:22, src/analysis/metric_interval.cpp:107, src/analysis/analysis.cpp:448; searched backlog.md for truncat: only provider-token truncation
- IDEA-3944 (missing): Replace the sorted-index voice pairing of harmony.voice_leading_smoothness (Pad/Strings/Piano/Chords roles only) with the minimal assignment used by voice.assignment_cost, or record why both are kept Gap/evidence: computed at src/analysis/analysis.cpp:302-303; no id
- IDEA-3946 (missing): Give longform.theme_recurrence a tag-free fallback: it reads only notes tagged with a recorded motif (MG-615) and is unknown for imported or untagged songs Gap/evidence: unknown paths at src/analysis/analysis.cpp:478-482; no id
- IDEA-3950 (missing): Use the MG-753 realised-notes cadence checker (used today only by seam.cadence_at_boundary) for cadence_strength, final_resolution and cadence_coverage, which read chord-map roots and say nothing about the notes actually played Gap/evidence: MG-753 pass checker exists; chord-map reads at src/analysis/analysis.cpp:306-317 and :497; MG-1054 pending covers actual-event checks for findings, not these metrics
- IDEA-3952 (missing): Detect kicks beyond GM pitches 35/36 (other drum maps or a kick role) in groove.kick_bass_alignment Gap/evidence: rule at src/analysis/metric_groove.cpp:90; no id

## evidence pipeline (10)

- IDEA-3173 (partly done): Result reuse key: match on entry sha256, source commit, preset, compiler version, seeds, fixture hash, driving-tree commit, scripts/experiments sha256 and runner version, never on binary sha256 (MSVC binaries embed paths and timestamps) Gap/evidence: used by MG-786 and MG-826 (both pending); tools/evidence/runall.cpp; tests/r6/pipeline/orchestrator/pipeline.cpp:336 (reuse cases); gap: features not recorded pass
- IDEA-3195 (partly done): Unattended evidence pipeline orchestrator: one run-all command over a registry of every entry in topological order, not_run for paid or LM Studio entries, reuse of matching committed results, dry-run plan, --only and --rerun-all (spec named evidence.py; now C++ in mg_evidence) Gap/evidence: MG-786 pending; tools/evidence/runall.cpp; tests/r6/pipeline/orchestrator/pipeline.cpp:57; scripts/experiments/evidence_registry.json; gap: not recorded pass
- IDEA-3198 (partly done): Crash-resumable pipeline journal: append-only checksummed stage records, atomic writes, resume re-verifies outputs, a torn last record is tolerated; the former E28 kill-point census becomes an acceptance test (60 seeded kill points) Gap/evidence: MG-789 pending; tools/evidence/journal.cpp; tests/r6/experiments.cmake:195 and :197 (governance.r6_journal_kill_points); gap: not recorded pass
- IDEA-3199 (partly done): Pipeline self-check: preflight (entry, fixture, evidence-build and version checks, zero outbound connections polled out of process) and postflight (every entry has a result or not_run reason, complete logs, no stray outputs); 8 planted defects Gap/evidence: MG-790 pending; tools/evidence/selfcheck.cpp; tests/r6/experiments.cmake:196; gap: not recorded pass
- IDEA-3200 (partly done): Hashed canonical evidence bundle split into content and environment parts, deterministic zip, bundle manifest and content root hash, verify command Gap/evidence: MG-791 pending; tools/evidence/bundle.cpp; tools/evidence/zipstore.cpp; tests/r6/experiments.cmake:194; gap: not recorded pass
- IDEA-3204 (partly done): Clean-room rebuild check: fresh detached worktree, build, run the whole pipeline, bundle and compare content byte for byte with the reference; environment differences listed per file Gap/evidence: MG-795 pending; tools/evidence/cleanroom.cpp; tests/r6/experiments.cmake:383; gap: not recorded pass, the real run happens only in E26
- IDEA-3355 (partly done): Unattended evidence pipeline: run-all orchestrator, crash-resumable journal, pre/postflight self-check, hashed canonical bundle, clean-room rebuild check Gap/evidence: MG-786 pending, MG-789 pending, MG-790 pending, MG-791 pending, MG-795 pending; code present (tools/evidence/runall.cpp:1) but feature not recorded pass
- IDEA-3359 (partly done): Paper v2 evidence pack assembly and Round 6 integration and reconciliation (full gate, owner review, every record passed or not_applicable) Gap/evidence: MG-826 pending, MG-827 pending; code present (tools/evidence/release.cpp:1) but feature not recorded pass; runs of record for the 40 offline entries are kept outside main (private out repo per OD-R8-2), not checked here
- IDEA-3545 (partly done): Unattended evidence pipeline: orchestrator, crash-resumable journal, self-check, hashed evidence bundle, clean-room rebuild check, per-table PROV lineage Gap/evidence: code in tools/evidence (journal.cpp, selfcheck.h, bundle.h, lineage.cpp) but ledger pending; ids: MG-786 pending, MG-789 pending, MG-790 pending, MG-791 pending, MG-795 pending, MG-796 pending
- IDEA-3546 (partly done): Paper v2 evidence pack: claim table with Holm per family, Results v2 tables, reproduce every reported number, manuscript drift check, pack assembly Gap/evidence: code in tools/evidence (claims.cpp, tables.cpp, release.cpp) but ledger pending; reproduce.py name superseded by mg_evidence; ids: MG-820 pending, MG-821 pending, MG-823 pending, MG-824 pending, MG-826 pending

## metrics validity (9)

- IDEA-3218 (partly done): Fold E41, E43 and E44 validity results into the metric cards and paper metric tables through the evidence bridge, with a summary of failing, redundant and undetermined metrics; metrics without results stay untested Gap/evidence: MG-807 pending; tests/governance/CMakeLists.txt:749 (governance.r6_validity_cards_cite_results); tools/evidence/cards.cpp; docs/lab/engineering/rounds/round6/validity-summary.md; gap: results not yet of record
- IDEA-3505 (partly done): Per-metric validity records surfaced as metric documentation cards (studio, MCP catalog, GUI tooltip) and filled from validity results Gap/evidence: cards and surfaces passed; MG-807 (validity results into cards and paper tables) pending, code in tools/evidence/cards.cpp; ids: MG-646 pass, MG-730 pass, MG-733 pass, MG-807 pending
- IDEA-3648 (partly done): Validity summary and index from E41/E43/E44 into metric cards (failing, redundant, undetermined, untested relations; effective number of metrics); currently 1488 relations untested and all three entries not run Gap/evidence: tools/evidence/cards.h:13 (validity_index schema); MG-912 pass (cards fold/check); MG-807 pending; E41 MG-798, E43 MG-800, E44 MG-801 pending
- IDEA-3702 (missing): Calibrate the chord-fit threshold (chord_tone_time >= 0.5 is marked uncalibrated and kept out of the outcome) Gap/evidence: threshold still uncalibrated at src/analysis/adherence/adherence_instrument.cpp:526; no MG/RP id; grep chord.fit/uncalibrated in backlog.md and round8 allocation-draft.md: no hit
- IDEA-3858 (partly done): Round 6 campaign: metric validity, metamorphic relations, statistics toolkit and benchmark Gap/evidence: ledger states (status-index.tsv): pass: MG-646, MG-667, MG-705, MG-706, MG-707, MG-708, MG-709, MG-710, MG-711, MG-712, MG-713, MG-714, MG-715, MG-716, MG-717, MG-718, MG-719, MG-721, MG-730, MG-733; pending: MG-807
- IDEA-3874 (missing): Resolve the 190 undeclared relation cells by stating the formula details the reasons name (chord-map span start, empty track-bars, 8-bar block grouping, octave-band edges, section-bound behaviour) Gap/evidence: no backlog.md or allocation-draft.md entry (grep undeclared, b_cad, b_span)
- IDEA-3877 (missing): Fix accent_alignment's construct: drum tracks counted in both means, 6/8 eighth grid gives 0.5, the clamp hides changes once the gap reaches 32 Gap/evidence: MG-1058 scope is the relation and card text only (allocation-draft.md:177); no formula change found
- IDEA-3878 (missing): Find the cause of the MG-287 vs X6 known-groups disagreement for melody.leap_recovery and melody.phrase_development Gap/evidence: cards say cause unknown; no backlog.md or allocation-draft.md entry (grep leap_recovery)
- IDEA-3880 (missing): Add the audio (Timbre Toolbox, Bello 2005) and seam-boundary (Dai et al., van Kranenburg and Karsdorp) sources to the engineering source register Gap/evidence: cards state they are not in the shared register; no backlog entry (grep Timbre, Bello)

## operator/replay (9)

- IDEA-3221 (partly done): Project Claude Code skills r6-plan-experiment, r6-run-experiment (family runbooks read from the registry) and r6-replay-verify, with a governance lint that every command and entry they name exists Gap/evidence: MG-810 pending; .claude/skills/r6-run-experiment/; tests/r6/operator/skills/skills_lint.cmake:1; gap: not recorded pass
- IDEA-3225 (partly done): Desktop-app operator walkthrough for the research lead (app and terminal form of each step, where outputs land, when a result can be cited) with a docs test that it names only real commands and no install or settings edit Gap/evidence: MG-814 pending; tests/r6/operator/walkthrough/desktop_walkthrough.cmake:1; docs/lab/engineering/rounds/round6/operator/; gap: not recorded pass
- IDEA-3337 (partly done): Project Claude Code skills as experiment-family runbooks and a desktop-app operator walkthrough Gap/evidence: MG-810 pending, MG-814 pending; tests/governance/CMakeLists.txt:487; .claude/skills/r6-plan-experiment, r6-run-experiment, r6-replay-verify, r6-new-experiment and docs/lab/engineering/rounds/round6/operator/desktop-app.md exist; not recorded pass
- IDEA-3533 (partly done): Project Claude Code skills as experiment runbooks and a desktop-app operator walkthrough Gap/evidence: pending in ledger; tests/r6/operator/skills/skills.cmake and tests/r6/operator/walkthrough/*.cmake exist; .claude skills r6-run-experiment etc. present; ids: MG-810 pending, MG-814 pending
- IDEA-3809 (missing): Anchor the transcript chain head outside the transcript (copy it into the result manifest or a commit) because the chain is integrity evidence, not a signature Gap/evidence: searched tools/evidence run*.cpp, bundle.cpp for chain_head: only op_*.cpp and transcript.cpp handle it; no manifest field; not in backlog.md or allocation-draft.md
- IDEA-3815 (missing): Extend the reproducibility lint to see `from random import ...` names and paths built at run time (stated blind spots) Gap/evidence: tools/evidence/op_lint.cpp keeps the same five rules; no backlog or allocation entry (grep lint/unseeded)
- IDEA-3816 (missing): Make `studio export --format archive` deterministic (the parity check lists it as product non-determinism) Gap/evidence: tests/r6/operator/client/client_parity.cmake:72 still carries a product_nondeterministic list; nothing in backlog.md/allocation-draft.md
- IDEA-3819 (missing): Pin the workspace store's wall-clock bookkeeping stamps with --clock so store files can be compared byte-for-byte instead of presence-only Gap/evidence: replay still compares presence_only_files (docs/lab/engineering/rounds/round6/operator/replay.md:36); no backlog or allocation entry found (grep presence_only, studio_volatile)
- IDEA-3857 (partly done): Round 6 campaign: operator and research-session tooling Gap/evidence: ledger states (status-index.tsv): pass: MG-693, MG-729, MG-737, MG-740, MG-752; pending: MG-810, MG-814

## paper provenance (8)

- IDEA-3205 (partly done): Per-table W3C PROV-JSON lineage records from each table to result, entry, fixtures, executables, seeds and command lines, with query and check commands Gap/evidence: MG-796 pending; tools/evidence/lineage.cpp; tests/r6/experiments.cmake:419; gap: not recorded pass
- IDEA-3231 (partly done): Paper v2 claim table: Holm once per claim family over the preregistered members (not_run counts as p=1, m never reduced), round-level Holm across all primaries against the frozen at-least-six threshold, status changes only through contrast entries Gap/evidence: MG-820 pending; tools/evidence/claims.cpp:1; tests/r6/experiments.cmake:467; docs/lab/engineering/rounds/round6/claim-table-rules.md; gap: not recorded pass
- IDEA-3232 (partly done): Results v2 tables rendered from result files only with spec-declared rounding, marker-framed fragments and inline numbers; every entry shown, including null, contrary, not_estimable and not_run rows Gap/evidence: MG-821 pending; tools/evidence/tables.cpp; tests/r6/experiments.cmake:530; docs/lab/engineering/rounds/round6/evidence-release/table-specs; gap: not recorded pass
- IDEA-3234 (partly done): Reproduce command rebuilding every reported number on a build of the evidence commit with declared tolerance classes (exact, excluded-volatile, timing); outcome differs exits 5 so CI fails Gap/evidence: MG-823 pending; tools/evidence/reproduce.cpp; tests/r6/experiments.cmake:554; gap: not recorded pass
- IDEA-3235 (partly done): Manuscript drift check comparing marked table and number regions with freshly rendered fragments and flagging unmarked hand-typed numbers, with marker coverage; the former E27 study becomes its planted-edit acceptance test Gap/evidence: MG-824 pending; drift handling in tools/evidence/claims_commands.cpp; tests/r6/experiments.cmake:617; gap: not recorded pass
- IDEA-3237 (partly done): Paper v2 evidence pack assembly: full unattended pipeline, self-check, bundle, lineage, tables, claim table, reproduce, CLI reference, drift and citation checks written to evidence-release with a release manifest; optional extensions never enter it Gap/evidence: MG-826 pending; tools/evidence/release.cpp; tests/r6/release/release.cmake:4; gap: runs of record and the release not done
- IDEA-3238 (partly done): Backing rule: a claim reason is newly backed only by a contrast entry in its family whose support predicate holds on the Holm-adjusted p; census, check, by_construction and reanalysis never back, and a shipped instrument alone backs nothing Gap/evidence: encoded in docs/lab/engineering/rounds/round6/claim-table-rules.md and tools/evidence/claims.cpp; applied by MG-820 and MG-827 (pending)
- IDEA-3356 (partly done): Paper provenance: PROV-JSON lineage per table, claim table with Holm once per family, Results v2 table rendering, reproduce every reported number, manuscript drift check Gap/evidence: MG-796 pending, MG-820 pending, MG-821 pending, MG-823 pending, MG-824 pending; code present (tools/evidence/claims_commands.cpp:1) but feature not recorded pass

## Round 6 experiments (8)

- IDEA-3537 (partly done): Run of record: detector and validator calibration, near-duplicate guard calibration, injection containment, schema fuzz rejection and tool-safety enforcement censuses (E04, E05, E32, E34, E35, E36) Gap/evidence: specs/ and scripts/experiments/eNN exist; ledger pending, run of record not recorded; ids: MG-770 pending, MG-771 pending, MG-792 pending, MG-793 pending, MG-794 pending, MG-797 pending
- IDEA-3538 (partly done): Run of record: determinism census with /fp ablation, kill-and-recover, MIDI round trip, edit contract, stale-base refusal, end-to-end rerun reproducibility (E01, E08, E07, E06, E60, E26) Gap/evidence: specs and scripts exist; ledger pending; E06 is a quiet-window entry; ids: MG-772 pending, MG-773 pending, MG-774 pending, MG-775 pending, MG-816 pending, MG-825 pending
- IDEA-3539 (partly done): Run of record: mocked provider fault grid, telemetry and stored-attempt mining, canary egress test (E14, E13, E15) Gap/evidence: specs and scripts exist; ledger pending; ids: MG-777 pending, MG-778 pending, MG-779 pending
- IDEA-3540 (partly done): Run of record for metric validity: seed variance, composite exploitation, selection comparison, metamorphic census, known-groups sensitivity, effective number of metrics, trivial-generator controls, null control, specification curve (E09, E10, E11, E41, E43, E44, E59, E64, E39) Gap/evidence: specs and scripts exist; ledger pending; E43 held not_run holdout_sealed; ids: MG-780 pending, MG-781 pending, MG-782 pending, MG-798 pending, MG-800 pending, MG-801 pending, MG-815 pending, MG-818 pending, MG-822 pending
- IDEA-3541 (partly done): Run of record for plan/parameter adherence: plan ablation, parameter adherence, seam baseline, paraphrase robustness, recorded-plan re-analyses, held-out phrasings, genre presets (E02, E03, E17, E42, E56, E57, E58, E63, E65) Gap/evidence: specs and scripts exist; ledger pending; E63 held not_run holdout_sealed; MG-785 waits on MG-890/891 via next_action; ids: MG-783 pending, MG-784 pending, MG-785 pending, MG-799 pending, MG-811 pending, MG-812 pending, MG-813 pending, MG-817 pending, MG-819 pending
- IDEA-3542 (partly done): Run of record: autonomous loop vs best-of-N at matched compute, album coherence comparison (E29, E31) Gap/evidence: specs and scripts exist; ledger pending; E29 quiet window; ids: MG-787 pending, MG-788 pending
- IDEA-3543 (partly done): Run of record: critique fault recall and unsupported-statement rate, MGL grammar-fuzz census and fix effectiveness, theory-checker precision/recall, key-estimation accuracy (E47, E48, E49, E50, E51, E52) Gap/evidence: specs and scripts exist; ledger pending; E49 quiet window; ids: MG-803 pending, MG-804 pending, MG-805 pending, MG-806 pending, MG-808 pending, MG-809 pending
- IDEA-3544 (partly done): Run of record: performance scaling census (E46) Gap/evidence: specs and scripts exist; ledger pending; quiet window; ids: MG-802 pending

## metric validity (6)

- IDEA-3905 (partly done): Record a validity check for the 119 metrics whose evidence status is unchecked (no validity check recorded); only 5 are checked, all from hand-written X6 overrides Gap/evidence: MG-646 pass stores the status (hand overrides at src/analysis/metric_registry.cpp:232); the checks wait on MG-800 and MG-807 (pending); 119 of 124 still unchecked
- IDEA-3907 (missing): Find the cause of the disagreement between the MG-287 known-groups test (failed: 19% and 69% lower) and the X6 pass for melody.leap_recovery and melody.phrase_development Gap/evidence: searched backlog.md and round8 allocation-draft.md for disagree, leap_recovery, phrase_development: no entry; no MG/RP id; card text at src/analysis/metric_registry.cpp:234-238 says cause unknown
- IDEA-3908 (partly done): Correct the X6 should-drop list, which misassigned melody.interval_entropy (rises under pitch shuffle as an entropy should) and rhythm.accent_alignment (a rhythm metric) Gap/evidence: the cards record the misassignment (src/analysis/metric_registry.cpp:248-251); no engineering id corrects the X6 record itself (paper-side record, research-owned)
- IDEA-3909 (partly done): Refresh the interval.gap_fill failure note (X6 could not measure it through the CLI, 39 of 110 metrics reported) and record a validity check now that the registry-wide report exists Gap/evidence: MG-667 pass (registry-wide metric report engine) covers every registered metric (src/analysis/metric_interval.cpp:152); the card note at src/analysis/metric_registry.cpp:253 still says unmeasurable and no check is recorded
- IDEA-3945 (missing): Check voice.parallel_perfect_rate for false positives from octave or unison doubling across tracks (voices paired by register rank over all tracks), e.g. with a planted doubled-melody fixture Gap/evidence: searched backlog.md and allocation-draft.md for parallel, doubling: none for this metric
- IDEA-3951 (missing): Validate the tension proxies and groove descriptors against published annotated material (the cards make no perception, groove or pleasure claim); no human study Gap/evidence: searched backlog.md for tension rating, groove validation: none; RP-105 done concerns tension-contour targeting, not validation of these proxies

## MGL diagnostics (5)

- IDEA-3882 (missing): Add hints to error codes that have none: all 10 mgl.jsonschema.*, all 8 mgl.tx.schema.*, mgl.schema duration/empty/json_parse/missing_field/null_value/string_length/type, lex number/string/word_too_long, compile.unrealized (Q4 = 0) Gap/evidence: no entry in backlog.md or allocation-draft.md (grep hint, jsonschema, Q4)
- IDEA-3883 (missing): Make messages name the offending text where Q3 is 0 or low (harm.cadence_mismatch, jsonschema const/enum/pattern, lex invalid_escape/non_ascii/unterminated_string/word_too_long, parse.bad_enum 0.24, sem.unknown_scale, time.ppq_indivisible, tx.schema.version, arr.too_many_tracks) Gap/evidence: no backlog.md or allocation-draft.md entry
- IDEA-3884 (missing): Give a locator to codes whose Q2 is 0: motif.too_deep, lint.directive.no_effect, arr.too_many_tracks, compile.theme_loop, patch.boundary_note, sem.density_mode_unused Gap/evidence: no backlog.md or allocation-draft.md entry (grep locator)
- IDEA-3885 (missing): mgl.compile.no_effect is registered but no code emits it, while the grammar coverage text says ENERGY a TO a and engine-free TENSION sections warn it: emit it or drop the code and the text Gap/evidence: src/mgl/coverage.cpp:60-61 documents the warning; no emitter in src/mgl (src/cli/main.cpp:732 is an unrelated action string)
- IDEA-3886 (missing): Seed the census for registered codes it cannot reach today: crafted MIDI for mgl.decompile.*, a workspace project for mgl.tx.*, a base composition for locked_* and timeline_mismatch Gap/evidence: census still lists them as unseeded; no backlog or allocation entry

## citations (4)

- IDEA-3608 (missing): Resolve the 125 review entries that name no worker link (orphan reviews listed per claim reason) - the check reports them but nothing assigns them a disposition Gap/evidence: No RP/MG id or backlog row found (grep orphan in backlog.md and allocation-draft.md: none); MG-1116 F43-D2 "Citations check sources" pending may be related but is not specific
- IDEA-3609 (partly done): Raise PDF cache coverage for the cache-hash check: only 9 of 697 cited works are hash-verified at this source commit and 688 are reported not cached (RP-176 had re-opened 373 cached PDFs, now held in the private MG-doc repo) Gap/evidence: RP-176 done re-verified 373 PDFs, but the release check at commit 54470480 sees 9 hash-verified; no item found to re-run the check against the full cache (grep cache in backlog.md: none)
- IDEA-3610 (missing): Close the open link verdicts: 2 unreviewed links (C04-R3 an icra57147.2024 DOI (key truncated in the record view), C05-R4 doi:10.1145/3706598.3713581) and 1 not_counted link (C01-R2 arxiv:2609.23742), and update the brief's reference count 366 to the current 392 Gap/evidence: No RP id or backlog row names these links (grep unreviewed in backlog.md: none)
- IDEA-3611 (missing): citations.py still searches the old docs/pdf folder as a fallback after the flat docs/lab/pdf rule; drop the legacy path Gap/evidence: scripts/experiments/citations.py:30 DEFAULT_PDF_DIRS includes docs/pdf; no backlog row found

## docs cleanup (4)

- IDEA-3744 (partly done): Close the research rechecks: record the A1.3 result line (still "pending" though A2.3 records it) and the pending research recheck of the committed A2 labels Gap/evidence: A2.3 cites research ea165f0f7 for A1; A1 file line 74 still reads pending; A2 recheck of committed labels pending; no id
- IDEA-3753 (partly done): Fix stale references in the contracts: docs/cli/studio-cli.md does not exist (now docs/lab/reference/cli/studio-cli.md), theory contracts name only the Python validity.py commands, and the R6 prompts/id map still name the old reference folder Gap/evidence: round6-plan.md:627 already uses scripts/experiments/theory_reference/; docs/cli/studio-cli.md missing (checked); prompts.md not searched (research-owned)
- IDEA-3811 (partly done): Refresh the operator pages: they still describe `studio.py op` and its Python EXIT/VERBS tables as the implementation, while the verbs now run in `mg_evidence op` (C++) Gap/evidence: commands still valid through the thin wrapper (scripts/experiments/studio.py:4-8, MG-963 pass), but op-cli.md, replay.md, studio-client.md never name mg_evidence op or tools/evidence/op_*.cpp
- IDEA-3871 (missing): Frozen claim-table rules page still names scripts/r6/runner/frozen.json and scripts/r6/run_experiment.py, both renamed to scripts/experiments; a wording fix needs a new MG id and a deviation note Gap/evidence: paths stale since the 2026-12-05 rename (CLAUDE.md); runner now tools/evidence; no backlog or allocation entry

## audio descriptors (4)

- IDEA-3925 (missing): Mix preview tracks in an order-independent way (sorted or integer accumulation) so track_reorder leaves every audio descriptor bit-identical Gap/evidence: searched src/ and backlog.md for summation order, order-independent mix: none; the renderer (MG-411 pass) mixes in track order
- IDEA-3926 (missing): Remove or separate oscillator aliasing from audio.spectral_centroid_hz (band-limited preview oscillators, or a centroid restricted below an aliasing limit) Gap/evidence: searched src/ and backlog.md for aliasing, band-limit: only the card wording at src/analysis/metric_audio.cpp:110; no id
- IDEA-3927 (missing): Add a true-peak (oversampled) level next to the sample-peak audio.peak_dbfs, which the card says is not true peak Gap/evidence: searched src/ and backlog.md for true peak, true-peak, oversampl: none
- IDEA-3928 (partly done): Keep audio preview descriptors (timbre and mix of the midigenesis-osc-v1 render) out of composition-level summaries and comparisons Gap/evidence: scope text says so (src/analysis/metric_audio.cpp:43); no rule found that excludes the audio family from composition aggregates or the E44 metric set

## holdout (3)

- IDEA-3184 (partly done): Unseal the sealed holdout (30 briefs, 12 MGL songs, 72 files) only after the evidence build record, verify against sealed.sha256, never repair a mismatch; no product feature may depend on it Gap/evidence: MG-776 pending; checks built at tests/r6/experiments.cmake:44 (holdout_unsealed) and :55 (holdout_after_freeze); gap: unseal not done or recorded
- IDEA-3305 (partly done): Sealed holdout set (30 briefs, 30 sidecars, 12 MGL songs) authored blind by a fresh agent, unsealed and hash-verified only after the evidence build freeze Gap/evidence: MG-649 pass, MG-776 pending; src/analysis/corpus_holdout.cpp:2; authoring and sealed.sha256 done; unseal deferred: OD-R8-1 (docs/lab/engineering/backlog.md:770) keeps the old holdout sealed and skips MG-776 holdout entries in RC1
- IDEA-3501 (partly done): Sealed holdout set authored before the freeze, unsealed and verified only after the evidence build freeze Gap/evidence: authoring passed; unseal/verify pending (src/analysis/corpus_holdout.cpp names MG-776; E43/E63 held not_run holdout_sealed per CLAUDE.md); ids: MG-649 pass, MG-776 pending

## recorded corpus (3)

- IDEA-3647 (missing): Save the in-loop repair diagnostics of every rejected attempt with the cell (today they exist only inside the next request's user turn or tool result; 2857 of 2871 records carry no diagnostics, and X38 had to recompute them offline) Gap/evidence: src/evolution/comparative_benchmark.cpp:600-603 keeps lastDiagnostics only for the next turn; no backlog row found (grep diagnostics of every rejected / in-loop: none)
- IDEA-3654 (partly done): X38 corpus regeneration: rerun the lost MG-286, MG-375 and MG-642 corpora on a new build with the same prompts and parameters (local arms 0 USD, Claude arms capped at 80 USD), as a new labelled sample that never replaces the record Gap/evidence: Phase A local arms done (run-plan.md:152-174); Phase B ran (post-experiments-sweep.md:25 cites the X38 MG-642 regen); rerunning the 11 corpus entries on it is backlog.md:102 (deviation item 42)
- IDEA-3663 (partly done): Open X38 follow-ups: the MG-375 8192-context variant needs an LM Studio reload (owner ask), the two short 16:30 MG-375 runs were dropped, and E48 stage 2's stored-critique manifest must be rebuilt Gap/evidence: 16:30 runs dropped by lead decision (run-plan.md:80); E48 rebuilt manifest folded into backlog.md:102 (Round 8 or 400 USD study); 8192 variant not found recorded

## seam metrics (3)

- IDEA-3733 (missing): Address the stated seam-metric limits: no distance limit on last_before (pickups), sustained notes counted in both windows, fills move density, no target band, modulation not tracked (one key per song) Gap/evidence: limits listed as "stated, not changed"; grep modulation/pickup/seam in backlog.md and allocation-draft.md: no seam item; no id
- IDEA-3948 (partly done): Exclude seam.closing_long_note and seam.closing_tonic from arm comparisons involving the MG-760 boundary-aware engine, where they are true by construction Gap/evidence: label in the registry (src/analysis/metric_seam.cpp:362); MG-785 pending (E17 seam baseline) decides how the arm is reported
- IDEA-3949 (missing): Source a target band for seam.density_step and seam.pitch_jump from the boundary literature (the cards say no sourced target band) Gap/evidence: searched backlog.md and allocation-draft.md for target band, density_step, pitch_jump: none

## freeze/runs of record (3)

- IDEA-3823 (partly done): Run-of-record safeguards (FZ-02): detached worktree at the freeze SHA, clean class paths including ignored files, PYTHONDONTWRITEBYTECODE, only the frozen bin-root mg_evidence, X38 corpus manifest check, TEMP outside every checkout, no recursive scans of the checkout parent Gap/evidence: code-enforced refusals wrong_build and temp-inside-repository in tools/evidence/runner_checks.cpp:283, 456 (plus dirty_tree); the rest are manual runbook steps recorded in run notes
- IDEA-3824 (partly done): freeze-env record (mg.r6.freeze_env/1) with pinned Python, CRT, compiler and HEAD fields, rerun and compared before each run of record; move the comparison into `mg_evidence run` itself Gap/evidence: tool implemented tools/evidence/run.cpp:229-265; in-run check not yet: backlog.md:2081 section 9.4 item W17 (contract R8F29/39, no MG id)
- IDEA-3828 (partly done): Per-entry plain operator log (command line, EST times, exit, manifest sha256, freeze-env compare), one run per entry at a time, timeouts never resent Gap/evidence: runbook rule only; no tool writes the log or enforces one run per run folder (searched tools/evidence for operator log)

## experiments (E-entries) (3)

- IDEA-3843 (partly done): Source runners write per-unit raw tables (raw.json, raw_tables in the manifest) so E39's specification curve has inputs Gap/evidence: raw rows written by tools/evidence/entries/entry.cpp:354-398 and e10/e31/e43/e47/e50; not every primary owner; historical raw-table lineage is backlog item R8-17 (backlog.md:2041)
- IDEA-3849 (partly done): E11 open items: pool.json vs `lab rank` reading only .mgl files with one --compile-seed (32-seed pools refused), and plan-level pass making top picks indistinguishable Gap/evidence: pool.json moved to the C28 form (tools/evidence/entries/e11.cpp:6); plan-level pass issue not seen resolved; backlog R8-18 lists E11 (backlog.md:2042)
- IDEA-3850 (missing): E15 option A: E15 discovery picks `provider select` (sends nothing), passes an mg.fault_schedule where an mg.mock_script is needed, and never records consent or a budget session Gap/evidence: tools/evidence/entries/e15.cpp:42 still builds an mg.fault_schedule; no consent or budget in e15.cpp; not in backlog.md

## export fidelity (2)

- IDEA-3181 (missing): MusicXML reader for an E07 note-F1 roundtrip secondary (dropped before the freeze because main has no MusicXML reader; deviation citing RP-169 U1; no reader added in Round 6) Gap/evidence: no MusicXML reader in src/ or include/ (grep readMusicXml, parseMusicXml, musicxml_reader: none); MG-1110 corpus tool reads MusicXML lead sheets only for audits
- IDEA-3182 (missing): Optional E07 extension: third-party MIDI reader arm (needs an owner decision for the download) Gap/evidence: searched backlog.md and allocation-draft.md for third-party reader, mido, pretty_midi: none

## Python retirement (2)

- IDEA-3422 (partly done): Make run_experiment.py, studio.py and evidence.py thin wrappers over mg_evidence run/op/run-all/cleanroom/reproduce/release Gap/evidence: MG-963, MG-964 pass; evidence.py forwards (header lines 1-30) but keeps a 1868-line kept section; run_experiment.py (1315 lines) and studio.py (1482 lines) stay whole-file as named residuals (tests/governance/portability/thin_wrappers_retained.txt) until MG-1084 pending (allocation-draft.md:252)
- IDEA-3423 (partly done): Delete the duplicated experiment Python (smf.py, moved validity.py and freeze.py sections, helper copies) and enforce script size via governance.r7_experiment_scripts Gap/evidence: MG-965 pass; gap: removal tasks T007 (smf.py, 149 lines), T008 (validity.py, 3846 lines), T009 (freeze.py) parked per docs/lab/engineering/rounds/round7/equivalence/removal.md:7, :18-23; follow-up MG-1084 and MG-1085 pending

## test harness conversion (2)

- IDEA-3425 (partly done): Convert tests/scripts Python harnesses (workspace schema/SQLite/fault oracles, piano-roll and journey oracles, MCP checks, CLI checks) to C++ or cmake -P, deleting each old harness with its replacement Gap/evidence: MG-967, MG-968, MG-969 pass; gap: tests/scripts/test_workspace_fault_oracle.py and test_workspace_sqlite_oracle.py still registered (tests/qt/CMakeLists.txt:76, :135); native fault-oracle judge is MG-1131 (allocation-draft.md:233)
- IDEA-3428 (partly done): Convert the 42 in-process entry tests to fixture-fed CTest tests with residual Python files, assertion maps and mutation runs proving each old planted case still fails Gap/evidence: MG-976, MG-977, MG-978, MG-979, MG-980, MG-981, MG-982 pass; gap: 70 old tests/r6/eNN/test_*.py remain as old-side mutation oracles (e.g. tests/r6/e17/test_e17.py beside test_e17.cpp); old-side deletion waits on mutation runs (removal.md:76); entry retirement MG-1085 pending

## style bands (2)

- IDEA-3652 (missing): New registry metric: share of melody notes whose pitch class belongs to the chord at their onset (all onsets, melody tracks), matching Choi et al. 2021 so its human value 71.42% becomes the first transcribable style band Gap/evidence: Only song.melody_chord_tone_time (duration-weighted) exists, src/analysis/metric_song.cpp:279; no MG id, backlog or allocation row (grep chord tone: only POP-01 hook rows)
- IDEA-3653 (missing): Possible further registry metrics for literature measures with no counterpart: melodic anchoring index, scape-plot structureness indicator, cross-track beat synchronisation, swing ratio, share of sections repeating the previous one Gap/evidence: mapping rows with metric_id null; grep structureness/swing ratio/anchoring in backlog.md and allocation-draft.md: none

## C++ tooling port (2)

- IDEA-3659 (partly done): Offline recompute of each answered attempt's diagnostics (attempts.py: extracted MGL, sha256, mgl validate and compile at seed) kept as run-only Python outside the repo Gap/evidence: attempts.py lives in out/x38-tools only (run-plan.md:162); not in scripts/experiments; no C++ equivalent found; conflicts with the C++-first tooling rule
- IDEA-3747 (partly done): Move the theory fixture generator and checks from Python validity.py to C++ `studio theory fixtures` and retire the Python path Gap/evidence: C++ commands exist (src/cli/studio/studio_core.cpp:766,380; MG-924, MG-925, MG-926 pass) but governance.r6_theory_definitions_frozen/_fixtures_manifest/_definitions_v2 still run scripts/experiments/validity.py (tests/governance/CMakeLists.txt:64-70); no Round 8 id for the switch (grep validity.py in allocation-draft.md: none)

## key estimation (2)

- IDEA-3703 (missing): Modal key estimation: the estimator has only major/minor profiles, so modal plan keys fall back to a pitch-class-set comparison and K4 modal passages accept the relative keys Gap/evidence: src/analysis/key_estimate.cpp has no modal profiles (grep dorian/modal: none); backlog.md only lists a Dorian test brief (DEV-17, line 1793); no id in allocation-draft.md
- IDEA-3724 (partly done): bass_weight only acts on Bass-role tracks, which a .mid file gets only via a GM bass program, so it is a no-op on .mid fixtures; comparisons run at 1.0 and must state the input format Gap/evidence: documented convention only; no import-side bass-role inference found; E52 ablation on .mid stays null

## metric cards: wording (2)

- IDEA-3931 (missing): State in the formula whether the chord-map span counts from bar 0 or the first chord (harmony.change_rate, harmony.cadence_coverage) and whether empty track-bars count as patterns (longform.repetition_balance) Gap/evidence: searched backlog.md for chord-map span, empty track-bars: none
- IDEA-3954 (missing): Trim the song.melody_chord_tone_time formula text, which repeats the strong-beat rule although the metric weights all melody time Gap/evidence: formula string in src/analysis/metric_song.cpp; no id

## scriptable studio CLI (1)

- IDEA-3047 (missing): Optional extension: host-injected live Claude or loopback Qwen provider through the studio provider commands (needs a new owner cap; not part of pass) Gap/evidence: studio provider commands are mock/replay only: src/cli/studio/studio_provider.cpp:88 sets live=false; src/cli/studio/studio_auto.cpp:13 refuses providers other than offline and mock; no hit for a live studio provider in backlog.md or round8 allocation-draft.md; paid runs go through real_validation instead

## reproducibility (1)

- IDEA-3178 (missing): Optional E01 extension: second toolchain or second machine arm (CI or VS 2022 Build Tools side by side), needs an owner decision Gap/evidence: searched backlog.md and allocation-draft.md for second toolchain, VS 2022, second machine: no row

## telemetry privacy (1)

- IDEA-3188 (missing): Optional E15 extension: OS packet-capture arm to catch short-lived connections that polling can miss Gap/evidence: searched backlog.md and allocation-draft.md for packet capture: none

## critique faithfulness (1)

- IDEA-3214 (missing): Optional paid or local LLM arms: an LLM critic arm for E47 and a paid repairer arm for E50 (need a new owner cap) Gap/evidence: searched backlog.md and allocation-draft.md for LLM critic, paid repairer: none

## statistical honesty (1)

- IDEA-3289 (partly done): Label offline-engine and mock results as mechanism or pipeline results, never model results; by_construction checks never count as claim support Gap/evidence: claim-table weights checked by governance.r6_claim_table_weights (tests/r6/experiments.cmake:467 group, MG-820 pending); claim-table-rules.md

## round governance (1)

- IDEA-3500 (partly done): Round 6 bootstrap (archive Round 5 plan, extend ledger, id map R6->MG) and final Round 6 integration and reconciliation Gap/evidence: bootstrap done; final reconciliation pending (tools/ledger/round_amend6.cpp, tools/repo_check/checks/migration_audit.cpp exist); ids: MG-644 pass, MG-827 pending

## consent/privacy (1)

- IDEA-3516 (partly done): One consent store shared by the studio CLI and studio window (split from MG-893) Gap/evidence: pending; src/workspace/consent_store.cpp and src/qt/consent.cpp touched, not recorded; Round 8 allocation-draft.md:361 says finish as MG-896 after X06 or fold into MG-1078; ids: MG-896 pending

## results registry (1)

- IDEA-3634 (partly done): The committed registry and paper table still show all 42 entries not_run; write and commit the registry after every recorded run so the repo reflects the runs of record Gap/evidence: results/registry.md:7-48 all not_run; no E-NN result folders under results/; integration MG-827 pending, evidence pack MG-826 pending

## MGL (1)

- IDEA-3646 (missing): Code the 38 uncoded error strings in the recorded attempts so every failure maps to a registered diagnostic code Gap/evidence: uncoded_error_strings 38; no backlog or allocation row found (grep uncoded: none)

## paid-run operations (1)

- IDEA-3657 (missing): Guard finalize against a second run on an already finalized folder (a stale lead chain re-ran finalize.sh, rewrote attempts, run-meta and MANIFEST, and started a duplicate MG-375 run) Gap/evidence: finalize.sh has no refuse-if-finalized check (finalize.sh:1-22); no backlog row found

## cadence checker (1)

- IDEA-3713 (partly done): Handle a non-chord tone at a chord change (appoggiatura_at_tc) in the realised labeller; today only reported as a limitation Gap/evidence: chord-map top reading resolves it inside the final span; realised mode still flags the limitation at src/theory/checkers_harmony.cpp:944; no id or backlog entry (grep appoggiatura in backlog.md: none)

## experiment statistics (1)

- IDEA-3717 (partly done): Confirm the reversible lead decisions on zero differences (pratt frozen, drop as alternative level) and the one-arm-lost-seed rule Gap/evidence: contract marks them reversible and "research to confirm"; confirmation not visible in docs/lab/engineering; E39 run MG-822 pending

## theory definitions (1)

- IDEA-3745 (missing): Theory version 3 question: should the inner-voice exception cover a voice that holds degree 5 over tc without striking it again Gap/evidence: no MG/RP id; grep "version 3" in backlog.md: only an unrelated DAW export note (line 833)

## theory reference (1)

- IDEA-3749 (missing): Turn the authoring-time mutation sanity checks (remove octave-shift exception, step exemption, D1 run length, inner-voice exception, closed window, profile rotation and others) into a standing test Gap/evidence: protocol says "not part of the tests"; grep mutation in scripts/experiments/theory_reference/test_theory_reference.py: none; no id

## theory fixtures (1)

- IDEA-3752 (partly done): Report counts of reading-dependent cases (upper_step, strict, consecutive, hc_v7, dc_broad) in result summaries so stricter readings can be recomputed Gap/evidence: labels carry reading_dependent (src/theory/fixtures_v1.cpp); no summary count found in tools/evidence or src (grep upper_step)

## test reliability (1)

- IDEA-3839 (partly done): Flaky-test follow-ups: per-run scratch and bounded wait for governance.r6_journal_kill_points, order-based timing for core.workspace_writer_standalone, 20/20 repeats under a parallel build Gap/evidence: kill points now a C++ test (tests/r6/experiments.cmake:317); writer test made RUN_SERIAL (tests/workspace/CMakeLists.txt:87) rather than order-based; 20/20 acceptance not recorded

## album (1)

- IDEA-3840 (missing): `studio album links`: cross-track all-voice motif link rate with a chance baseline, plus an album record written by `studio auto album`, so E31's primary becomes estimable Gap/evidence: tools/evidence/entries/e31.cpp:36 still reports the build has no album links command; backlog.md W13 (line 2097) covers only E31's by-construction estimand

## theory checkers (1)

- IDEA-3841 (missing): Apply the MG-887 A2 inner-voice exception (TD 9 step 4) in the version 2 tendency branch so the two known-label defects disappear Gap/evidence: tests/r6/theory/v2/v2_checkers_check.cpp:86-87 still lists both passages as FR-018 known defects; deferred to Round 7 by PM (docs/lab/engineering/rounds/round6/amendment-queue.md:168-169) with no id; not in backlog.md

## paid runs/MIDI (1)

- IDEA-3888 (partly done): Exploratory MIDI-for-Ableton runs: one `real_validation aisong` per song on the newest Opus from a copied frozen build, per-song cap S + 2.40, no-send preflight, kept .mid plus sha256 index, five original genre briefs, 20-song batches with stop rules, an album batch, push to MidiGenesis-out and a result note Gap/evidence: plan on main (commit 36d8461e5); the step-5 result note (totals) is not in the page; briefs reused as dev inputs by MG-1010 pending (rounds/round8/planning/F06-engineering-musical-baseline.md:43-68)

## process/governance (1)

- IDEA-3894 (missing): Source-register chore (research proposal P3 of RP-167) kept outside MG-652 Gap/evidence: not traced: no MG id named; searched tools/repo_check for register checks (only evaluation_protocol.cpp, note_text.h) and backlog.md; RP-167 done

## metric consistency (1)

- IDEA-3912 (missing): Give distinct names to metrics that share a short name across families but measure different things (repetition_balance x2, section_contrast x3, motif_recurrence x2) so reports and prompts cannot confuse them Gap/evidence: searched backlog.md and allocation-draft.md for duplicate metric, near-duplicate, section_contrast, repetition_balance: none; MG-1104 renames composites only

## metric validity: relations (1)

- IDEA-3922 (missing): Make the section_reorder transform move key changes and tempo changes with their sections (or record that it does), removing the doubt for the three key-map tension metrics and expressive.tempo_deviation Gap/evidence: MG-707 pass built the transform library but the cards still record the doubt; no open id names it (searched backlog.md for key changes, tempo changes, section_reorder)

## metric calibration (1)

- IDEA-3937 (partly done): Calibrate the fixed normalisation constants and conventions (development.repetition_balance is an uncalibrated convention, /24 range, /8 polyphony, /12 interval, /64 return timing, /4 lengthening, bins/6, /64 accent gap) against reference material and record the source Gap/evidence: MG-273 pass (Metric calibration) predates these families; the cards still state fixed constants without a calibration source

