---
description: "Task list for MG-1140 Listening packet per b5 Rev 3"
---

# Tasks: Listening packet per b5 Rev 3 (MG-1140)

**Input**: `specs/1140-mg-1140-listening-packet/` (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)

**Tests**: required (constitution V; spec SC-001..SC-006; b5 §13 tests 1-27). Within each slice tests come first and
must fail before the implementation.

**Slices**: phases 2-8 are the plan's slices S1-S7, each at most 3 h. Builds and tests run only through the build and
test token (`cmake -P cmake/build_token.cmake`), Release only, `-j 8` below normal. Holdout paths are never read.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Bind MG-1140 on round8/integ's pending ledger (lead), merge the current round8 integration branch into the slot, and record the spec folder `specs/1140-mg-1140-listening-packet` against the ledger's `spec_path` (`specs/1140-mg-1140-listening-packet-b5-rev3`; lead aligns one of the two) (gate 4c review 2026-12-25: MG-1140 is bound in .autonomy/ledger.json on main with spec_path specs/1140-mg-1140-listening-packet, the folder that exists)
- [X] T002 Create the test folders and CMake registration stubs in tests/analysis/listening/CMakeLists.txt, tests/export/loudness/CMakeLists.txt, tests/cli/studio/listen/CMakeLists.txt and tests/evidence/listening_check/CMakeLists.txt (labels `listen`, all tests offline, no holdout path) — OPEN: S1-S3 registrations done (tests/analysis/listening, tests/export/loudness, label listen); cli/studio/listen and evidence/listening_check land with S4/S7

## Phase 2: Slice S1 - Draw and oracle agreement (US1, P1, about 2.5 h)

**Goal**: two-stream b5 Rev 3 draw reproducing draw_codes.py. **Independent test**: pinned digests equal on planted sets.

- [X] T003 [P] [US1] Write planted CSV sets in tests/analysis/listening/resources/ (set A: 20 briefs, 14 two-seed, 4 one-seed, 2 none; set B: 25 briefs; set C: 6-lane pool with a one-song lane, a duplicate sha256 across lanes, non-`.mid` rows; set D: a pool of 7 songs) with synthetic 64-hex sha256 values — OPEN: research-owned (research answers 2026-12-10 item 1): research commits the planted sets with the golden fixture; engineering used only in-code planted lists Research supplied b130-draw-fixture (research/paper 46f11d129, sets A, B, C, D, G3, G5, X5, X5L, X7); copied byte for byte, 25 files equal its sha256 list.
- [X] T004 [US1] Run research's draw_codes.py once per set at a named research/paper commit (outside CTest, `python -I -B`, key paths outside any packet dir), and write tests/analysis/listening/resources/draw-expectations.json with per-set `selection_sha256`, `mapping_sha256`, `key_sha256`, the draw_codes.py sha256 and the research/paper commit; search seeds for a set E whose order stream hits a code collision and pin it — OPEN: research-owned: fixture tests/analysis/listening/fixtures/draw_codes/ (manifest.json + <set>/pairs.csv, pool.csv, key.json; format in test_listening_draw.cpp); listen.draw_oracle skips (77) until committed. Private scratch run of draw_codes.py on 7 synthetic sets (not committed) matched byte for byte. Lead 2026-12-10 (research b119 §10, b125): no natural-collision seed search (about 2M order seeds per hit at 30 codes); US1/AC4 is covered by a planted repeating code stream in listen.draw_unit (drawCode). Research supplies the fixture files (b130-draw-fixture, manifest format); engineering copies them byte for byte. A scratch reproduction of the b119 G1-G5 recipe matched every pinned pairs/pool/key/selection/mapping sha256 (not committed). Set E dropped by research and the lead (b119 §10, b125); US1/AC4 by the planted stream in listen.draw_unit.
- [X] T005 [US1] Write failing tests in tests/analysis/listening/test_listening_draw.cpp: generator `below` and both shuffles against SplitMix64/xoshiro256** reference values; sets A-E codes, sides (O on A = floor(n/2)), order and both digests equal to draw-expectations.json; order-seed-only change keeps `selection_sha256`; validation refusals (rc not 0, non-`.mid`, bad hex, same song both sides, duplicate brief/seed, more than two rows per brief, unknown lane) — listen.draw_unit (in-code planted lists; generator reference values left to the existing RandomStream tests; set A-E oracle comparison in listen.draw_oracle)
- [X] T006 [US1] Implement include/midigenesis/analysis/listening_draw.h and src/analysis/listening_draw.cpp (pair/pool validation, draw stream steps 1-6, order stream steps 7-10, whole-code redraw, `selection_sha256` with Python `json.dumps(sort_keys=True)` bytes, `mapping_sha256` sorted `name\tsha` lines with final LF) per contracts/draw-and-digests.md, Qt-free, using core/random.h only — src/analysis/listening/listening_draw.cpp; a brief with >2 complete rows is refused (draw_codes.py takes the first)
- [X] T007 [US1] Register the S1 tests in tests/analysis/listening/CMakeLists.txt, build through the token and run `ctest -R listen.draw`; commit — ctest log in the S1-S3 commit

## Phase 3: Slice S2 - BS.1770-5 loudness (US3, P1, about 2.5 h)

**Goal**: integrated loudness function. **Independent test**: tone cases within 0.1 LU, coefficients pinned.

- [X] T008 [P] [US3] Write failing tests in tests/export/loudness/test_loudness_bs1770.cpp: b5 tests 16 (1 kHz tone, float and after 16-bit encode), 17 (tone + silence, 397 blocks, 200 kept), 18 (tone + -40 dBFS tail), 19 (447 blocks for 1,984,500 frames), 20 (44.1 kHz coefficients to 1e-12; 48 kHz Tables 1-2 to printed digits), 21 (silence gives null), 22 (pair flags at 1.01/1.00/0.99 LU; 60 Hz vs 2 kHz equal-RMS pair flagged) — listen.loudness_bs1770 (tests 16-22; per-check numbers logged)
- [X] T009 [US3] Implement include/midigenesis/export/loudness_bs1770.h and src/export/loudness_bs1770.cpp: coefficients from the b5 §5.3 prototype constants at the given rate, two biquads per channel in double with zero state, 400 ms blocks every 100 ms, absolute gate > -70, relative gate (strict) 10 LU below, -0.691 offset; returns value or none plus blocks total and kept; also the pair-flag helper (diff > 1.0, undefined side flags) — pair flag on the 0.01-rounded difference so the stored diff and the flag agree
- [ ] T010 [P] [US3] Upgrade docs/lab/engineering/research/register/sources/S883.json to full text and add S1261.json (libebur128, MIT, constants only) from the b43 drafts; update docs/lab/engineering/research/source-register.md and the MG-1140 feature map — OPEN: deferred to the merge into main: new S-ids are taken only right after merging main (register rule); drafts in b43 2026-12-12: S883 is upgraded to full text (JSON and Markdown view), from b43 only; written, not checked by a run. S1261 and the MG-1140 feature map are NOT added: `mg_repo_check research-register` knows feature ids only up to MG-993 (Round 6 range plus the id-map amendments), and every source needs a non-empty `informs` list, so both would fail `governance.research_register`. Widening that range to the Round 8 ids is a separate tool change for the lead; the S1261 text is ready in b43.
- [X] T011 [US3] Register the S2 tests, build through the token, run `ctest -R "listen.loudness|^(governance|docs)\."`; commit

## Phase 4: Slice S3 - Excerpt, fades and section (US2, P1, about 2.5 h)

**Goal**: excerpt start, section lookup, blind_listening extensions. **Independent test**: b5 tests 3-7, 14, 23.

- [X] T012 [P] [US2] Write failing tests in tests/analysis/listening/test_listening_excerpt.cpp: b5 test 3 (bar 31 for 100 bars at 120 bpm; tempo and 3/4-7/8 meter changes; L = 59.9 vs 60.0 s; last note-off sets L), test 23 (markers intro/verse/chorus2: `in_section`, label `chorus2`, type `chorus`, index 3 of 3, `start_fraction` 0.3000; `no_sections`; `before_first`; 64-byte label cut and flagged) — listen.excerpt_start (start via exact tempo-map microseconds, so a bar line at exactly 30% is taken; sections through the product SMF export/import)
- [X] T013 [P] [US2] Write failing tests in tests/analysis/listening/test_blind_listening_ext.cpp: b5 tests 4 (1,984,500 frames, pad recorded), 5 (frame 0 is 0, i/662 within 1 LSB, last 44,100 frames to 0, note across S, bar-1 short song), 6 (RMS within 0.05 dB of -23.0, `peak_limited` at or below -1.0 dBFS, 0 clipped), 7 (`silent` kept, `no_notes`), 14 (MG-284 and MG-632 outputs unchanged with defaults) — listen.excerpt_audio incl. the G7 fade-in measurement at 44.1 and 48 kHz on planted sines (per-check numbers logged); G7 through both render paths is open until S5 wires the osc and fake-FluidSynth pipeline
- [X] T014 [US2] Implement include/midigenesis/analysis/listening_excerpt.h and src/analysis/listening_excerpt.cpp (excerptStart: L, start bar, S, start_fraction; sectionAtBar over Composition::sections with status, label cut at 64 bytes, type, index, count, import warnings)
- [X] T015 [US2] Extend include/midigenesis/analysis/blind_listening.h and src/analysis/blind_listening.cpp with start offset, pad, keep-silence and fade-in options (all default off so MG-284 output stays byte-identical); fixed step order cut, fade-in, fade-out, RMS gain with ceiling — as a separate cutExcerpt() in blind_listening, so prepareStimulus and MG-284/MG-632 outputs are untouched (test 14 = existing blind/pref suites unchanged)
- [X] T016 [US2] Register the S3 tests, build through the token, run `ctest -R "listen.excerpt|blind|pref"`; commit

## Phase 5: Slice S4 - Packet inputs, refusals, renderer seam and provenance input (US2, US6, P1/P2, about 2.5 h)

**Goal**: `studio listen packet` front end. **Independent test**: every refusal fires before any read or write.

- [X] T017 [P] [US2] Write failing CLI tests in tests/cli/studio/listen/listen_inputs.cmake: b5 tests 8 (key folder equal, inside, case variant: `listen.key_inside`), 9 (holdout in any path, any case: `listen.forbidden_path` before any read), 10 (`listen.input_hash`), 11 (missing library or unapproved SoundFont: `listen.renderer_unavailable`; mixed renderer: `listen.mixed_renderer`), existing outputs (`listen.exists`), `listen.pool_mismatch` (pool.csv differs from index rows) (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T018 [P] [US6] Write failing CLI tests in tests/cli/studio/listen/listen_provenance.cmake: a planted MG-1012 bin-manifest listing the running executable's sha256 passes; one not listing it refuses `listen.bin_manifest` before any song is read (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T019 [US2] Implement the config reader and refusal pass in src/cli/studio_listen.cpp (lp-config.json fields of data-model.md "PacketConfig"; lane rows from index.csv `file`/`path` and `sha256` columns; optional pool.csv equality check; sha256 re-check; refusal order per FR-002) and register `listen packet` in the studio command table and CLI reference (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T020 [US2] Add a trailing synth-backend factory to studio::Host in src/cli/studio_core.h; inject the MG-294 FluidSynthBackend (via qt::FluidSynthLibrary, absolute path, approval by sha256) in src/cli_ws/studio_host.cpp; the core host provides only the MG-284 oscillator for `--renderer osc` (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log) Reversible lead decision 2026-12-10 (accepted by the lead): the dependency rule wscli-no-gui-network keeps midigenesis/qt out of src/cli_ws, so the ws host opens the FluidSynth library itself (LoadLibraryEx / dlopen from the absolute path, library sha256 from the config) instead of qt::FluidSynthLibrary; the MG-294 entry-point, version-floor, SoundFont-approval-by-sha256 and probe checks are kept.
- [X] T021 [US6] Implement the bin-manifest check (parse MG-1012 lines, hash the running executable, refuse `listen.bin_manifest`) and the `--build-branch`/`--build-commit` capture in src/cli/studio_listen.cpp (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T022 [US2] Build through the token, run `ctest -R "listen\.|cli.studio"`; commit (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)

## Phase 6: Slice S5 - Packet outputs (US2, US6, P1, about 3 h)

**Goal**: the full packet. **Independent test**: b5 tests 1, 4, 12, 26 on an oscillator packet and a fake-FluidSynth packet.

- [X] T023 [P] [US2] Write failing CLI tests in tests/cli/studio/listen/listen_packet.cmake: test 1 (two builds byte-identical except the shared mtime; draw_seed change changes the draw; order_seed change changes sides, order and codes only), 12 (one mtime, trial copy order), 26 (README: the three O8 lines and the hard-stop line byte for byte; no arm, build or lane word), FR-011a (a planted render failure leaves the packet folder empty, `listen.render_failed`), FR-017a packet id, file set of FR-015, `provenance.json` fields and label "exploratory listening; round8 build, not main" (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T024 [US2] Implement the pipeline in src/cli/studio_listen.cpp: draw to key header before rendering; whole-song render once per song into staging/; excerpt, fades, RMS, encodeWav16 (44-byte header, no LIST chunk); LUFS on decoded 16-bit samples; per-item and per-pair key fields (b5 §7 Revision 2 fields, 0.01 rounding); copy in trial order; one mtime (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T025 [US2] Write README.txt, sheet.csv (sheet v2), partA.m3u8, partB.m3u8 and packet-manifest.json (names, sizes, sha256 only) in src/cli/studio_listen.cpp; text constants in one place (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T026 [US6] Write key.json (`mg.listen.key/1`), build.log (b5 §11 facts, coefficients to 17 digits, renderer record) and provenance.json (`mg.listen.provenance/1`: label, build_branch, build_commit, bin_manifest_sha256, executable_sha256, packet_manifest_sha256, key_sha256, packet_id) in the key folder; print the stdout fields of contracts/studio-listen.md (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T027 [US2] Build through the token, run `ctest -R "listen\.|cli.studio"`; commit (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)

## Phase 7: Slice S6 - Unblind (US5, P2, about 2.5 h)

**Goal**: descriptive counts against a locked sheet. **Independent test**: b5 tests 13, 24, 25, 27.

- [X] T028 [P] [US5] Write failing tests in tests/cli/studio/listen/listen_unblind.cmake and tests/analysis/listening/test_listen_sheet.cpp: 13 (synthetic sheet labelled synthetic; changed sheet `listen.sheet_changed`; hand counts; no p-value), 24 (time stamps: present/missing/invalid/order breaks; pause minutes), 25 (halves A01-A10 / A11-A20; 18-pair split A01-A09), 27 (limitation copied byte for byte; changed file `listen.limitation_changed`), `listen.packet_id`, `--of-record` with a synthetic sheet `listen.not_owner_run`, strict sheet refusals `listen.sheet` (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T029 [US5] Implement the sheet v2 parser and counts in src/cli/studio_listen_sheet.cpp (Qt-free; strict choice/rating rules, lenient time stamps) (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T030 [US5] Implement `studio listen unblind` in src/cli/studio_listen.cpp: hash checks, join with the key, results.csv and counts.json (`mg.listen.counts/1`) with b5 §10 item 4 fields, label, process-defect rows using the lane `build` field or `unknown` (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T031 [US5] Build through the token, run `ctest -R "listen\."`; commit (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)

## Phase 8: Slice S7 - listening-check (US4, P1, about 2.5 h)

**Goal**: read-only pre-hand-over check with leak scan. **Independent test**: clean packet passes; each planted defect fails with its code.

- [X] T032 [P] [US4] Write failing tests in tests/evidence/listening_check/listening_check.cmake on a packet built by T023's fixture: clean pass (exit 0, 0 leaks); planted leaks (arm mapping, seed label, build commit prefix, tool version, lane name, section label) each give `listen.check.leak` naming file and field kind only; one-frame-short WAV `listen.check.format`; changed byte `listen.check.hash`; duplicate code `listen.check.codes`; side imbalance `listen.check.balance`; missing provenance `listen.check.provenance`; mapping mismatch `listen.check.mapping` (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T033 [US4] Implement tools/evidence/listening_check.cpp (`mg_evidence listening-check --packet DIR --key-dir DIR [--json]`) per contracts/listening-check.md: renders and writes nothing; leak targets of FR-021 with the 4-character `not_scannable` rule; register in the mg_evidence command table and CLI reference (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)
- [X] T034 [US4] Build through the token, run `ctest -R "listen\.|evidence"`; commit (evidence: specs/1140-mg-1140-listening-packet/evidence/ctest-listen-s4-s7.log)

## Phase 9: Polish and cross-cutting

- [x] T035 Run the targeted tests of cycle-time rule 2 after the final merge of the round8 integration branch: `listen\.`, `^(governance|docs)\.`, the CLI and studio suites and evidence; record the log. Done 2026-12-10: branch already contained origin/round8/integ (a6314cbee, merge "Already up to date"); 672 targeted tests, 669 passed (evidence/ctest-targeted-t035.log). governance.temp_cleanup flagged the G7 test temp SoundFont; fixed (removed after use), rerun 12/12 passed (evidence/ctest-temp-cleanup-fix.log). Not MG-1140: cli.r6_studio_client_cli_parity e057 fails the same way on origin/round8/integ without this branch; governance.r6_evidence_build_record EBR-007 (build inputs after the freeze).
- [X] T036 [P] Update docs (studio CLI reference, mg_evidence reference) and the quickstart if a name changed; confirm `governance.qt_free_core` and the offline probe tests pass Studio catalogs regenerated (command-catalog.md, evidence-release cli.md, studio.py client api) by cmake/goldens_update.cmake CLASS=catalogs; mg_evidence has no generated command reference page.
- [X] T037 Hand research the copy-out recipe (binary folder plus MG-1012 bin-manifest, its sha256, branch and commit) so runbook steps 7-9 can run; no packet is built by engineering Recipe in quickstart.md step 6.

## Dependencies

- S1, S2, S3 (phases 2-4) are independent and can run in parallel.
- S4 needs S3's headers (excerpt options) for the renderer seam signature; S5 needs S1-S4; S6 and S7 need S5's key format.
- Story order: US1, US3 (MVP digests and loudness) -> US2 -> US6 -> US4 -> US5.

## Parallel examples

- T003, T008, T012 and T013 (test fixtures in different folders) can start together.
- T010 (source register) runs beside any slice.
- T017 and T018; T028 and T032 test writing can run together.

## Implementation strategy

MVP: S1 + S2 (oracle agreement and loudness, the two §67 acceptance facts). Then S3-S5 for a buildable packet, S7 for the
hand-over check, S6 for unblinding (needed only after the owner's session).

## Phase 10: Convergence

- [X] T038 Run the G7 fade-in measurement (1 kHz sine at -12 dBFS from t = 0; checks a-c with per-check numbers logged) through both render paths, the MG-284 oscillator and the MG-294 FluidSynth backend (fake library), at 44.1 and 48 kHz, once S5 wires the packet pipeline; S3 measures cutExcerpt on planted sines only per US2/AC5 and research answer 2 (partial) Done: listen.g7_render_paths (evidence/g7-render-paths.log). Both paths, 44.1 and 48 kHz: (a) first sample 0; (b) envelope monotonic, >= 0.95 by 16 ms; (c) met on the FluidSynth substitute (0.0463 vs 0.0474 at 44.1 kHz). On the oscillator, (c) as specified is not met (0.171 vs 0.159 at 44.1 kHz) because its timbre decays after the attack (envelope 1.12 of steady at 16 ms), so the steady-state reference is lower than the source itself; the fade adds no step the source lacks (c': 0.171 <= 0.178 unfaded). Open for research: accept c' for decaying timbres or name another reference. Amendment 001 (research rulings §125): (c) asserted on the FluidSynth path of record, (c') replaces (c) on the oscillator path with (c) logged as not applicable (self-decaying tone); 12/12 listen + temp_cleanup tests pass (evidence/ctest-amendment-001.log).
- [X] T039 Carry the SMF import report's marker warnings into `section_import_warnings` when the packet reads each song (sectionAtBar has no import report input) per FR-014 (partial) renderOne counts import.marker_misaligned and import.marker_unused from the SMF import report into section_import_warnings.

## Phase 11: Convergence

- [ ] T040 Decide with MG-662's owner what `--dry-run` does for `studio listen packet` and `studio listen unblind` (today both write the key folder, staging, packet and results while the envelope says dry_run true; audit result-05 MG-662 row, src/cli/studio/studio_listen.cpp:587-665) and add a refusal or a plan-only path with a test, per FR-025 (no file but the named outputs) and MG-662 FR-007 (contradicts; not repaired here: the switch belongs to MG-662 and touches four other commands)
- [x] T041 Turn listen.cli_packet and listen.loudness_bs1770 red with the code plants planted-1140-forbidden-path.patch and planted-1140-loudness-offset.patch (outside the repository), per FR-002, FR-012, SC-002, SC-006 and group brief rule 4 (missing)
- [x] T042 Move the committed run logs of specs/1140-mg-1140-listening-packet/evidence/ out of the repository (spec folder holds the usual files and at most one converge.md, group brief rule 9), keeping their hashes in a ledger note (unrequested; lead decision, not done by the group agent)

## Gate 4c review (2026-12-25)

- T010 open: S1261 and the MG-1140 feature map are still not added (research-register range ends at MG-993); needs the register tool change.
- T040 open: the --dry-run behaviour of studio listen packet/unblind is still undecided with MG-662's owner; no refusal or plan-only path exists.
