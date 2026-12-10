# Cumulative owner review (Rounds 1–8)

Generated from `.autonomy/ledger.json` by `mg_ledger owner-review --write` (MG-146).
Do not edit by hand; CTest `governance.owner_review` fails when this file is stale.

## Blocked features

| Feature | Name | Blocker |
|---|---|---|
| MG-010 | Withdrawn feature | Withdrawn by owner decision. |
| MG-135 | Release candidate | Release candidate ZIP (MidiGenesis-0.1.0-win64.zip) builds and passes install/launch checks on the dev host with Qt and toolchain removed from PATH, but acceptance requires an install on a clean native Windows machine, and tagging/publishing needs owner authorization. Distribution is also on license hold (LGPL source-offer mechanism, VC++ redistribution confirmation). |
| MG-876 | Key-estimate `as` profile with verified values (MG-736 B1 follow-up) | Deferred past Round 6: owner decision via the PM 2026-12-06, "Defer past Round 6"; Albrecht and Shanahan 2013 (the as profile source) is closed access, so its 24 profile values cannot be verified from the primary source. Not a pass; real_validation stays not_applicable; as stays refused with key.unknown_option. |

## Real-validation sub-gates awaiting the owner

| Feature | Scope | State | Owner action / note |
|---|---|---|---|
| MG-092 | real rendered audio comparison | pending | Synth renders and descriptors are real computation; cross-engine listening comparison with approved instruments not yet performed |
| MG-099 | real audio device smoke | pending | Real default output smoke: device 'Remote Audio' (remote-session redirection) started and consumed 142404 bytes; audibility not confirmed by a human; local speaker test pending |
| MG-123 | clean Windows VM launch | pending | Clean-PATH launch of the installed package and extracted ZIP passed on the dev host; a run on a clean Windows VM without Qt/VS installed has not been performed (owner action). |
| MG-127 | human listening review | pending | Human listening review not performed. |
| MG-129 | real overnight campaign | pending | Real 8-job campaign (~48 s) interrupted and resumed with measured CPU/GPU (.autonomy/evidence/MG-129/real-campaign/); no overnight run performed. |
| MG-135 | clean machine install | pending | not started |
| MG-294 | real speaker and approved instrument validation | pending | Real FluidSynth renders done (see MG-098 evidence); the local speaker check and listening are human-only and pending (owner listening session). |
| MG-299 | clean Windows VM | pending | owner action: run scripts/owner/hyperv-clean-vm.ps1 as admin (dry run verified) |
| MG-302 | native actual GUI screenshot inventory | pending | not started |
| MG-314 | native measured task baseline | pending | not started |
| MG-351 | optional actual hardware power-cut validation; simulated tests separate | pending | owner action: Stop-VM -TurnOff power-cut test automated in scripts/owner/hyperv-clean-vm.ps1 (guest caches lost; host and drive caches not cut); not run |
| MG-429 | native GPU and remote desktop evidence | pending | RDP timing interrupted by concurrent benchmarks (numbers discarded); NVIDIA OpenGL 4.6 available in RDP, Auto still chooses software; rerun pending a quiet host; owner action: scripts/owner/gpu-console-check.ps1 at the console |
| MG-431 | native visual/interaction smoke | pending | Automated integration gate passed with a native screenshot; the interactive visual check by a person is owner-pending. |
| MG-521 | actual MIDI input device | pending | owner action: install loopMIDI (needs admin for its driver) and run scripts/owner/midi-device-check.ps1 (virtual round trip, then a physical device); probe and script ready |
| MG-523 | actual MIDI output device | pending | owner action: install loopMIDI (needs admin for its driver) and run scripts/owner/midi-device-check.ps1 (virtual round trip, then a physical device); probe and script ready |
| MG-526 | actual speaker/DAW validation as available | pending | Actual offline renderer evidence recorded; REAPER 7.86 DAW import observed 2026-12-01 (see MG-104 reaper-20261201T2020Z); speaker listening and hardware device loss remain owner-pending. |
| MG-540 | owner Narrator walkthrough | pending | automated Axe.Windows scan recorded; Narrator NR1-NR5 and high contrast HC1-HC3 owner-pending (nothing listened to) |
| MG-541 | owner accessibility walkthrough | pending | Axe.Windows CLI 2.4.2 automated scan: default shell 5, classic 35 rule errors, all from Qt's UIA bridge (TabItem exposes Invoke; hidden-header table corner cell has an empty rectangle); keyboard-only pass, Narrator and FastPass tab stops stay owner-pending |
| MG-567 | clean machine transfer if available | pending | not started |
| MG-569 | owner feedback/listening, optional | pending | not started |
| MG-571 | owner release approvals and real validation | pending | not started |
| MG-579 | clean Windows VM and distribution rights | pending | not started |
| MG-608 | owner Narrator checks | pending | not started |
| MG-609 | owner visual review of native screenshots | pending | not started |

## Autonomous decisions recorded in the ledger

Divergence notes and notes that record autonomous or lead-session decisions. The owner may revisit any of them.

- MG-140 (Research intake and source registry): note: 86 verified sources (docs/research/sources.json, source-register.md); 165/165 active features mapped (139 by source, 26 by rationale); 15 unverifiable candidates excluded. Owner actions: MIDI Association RP-001/GM1 documents, MusicXML XSD.
- MG-140 (Research intake and source registry): note: Spec text revised 2026-11-30 (wording cleanup by owner decision); re-gate pending.
- MG-141 (Musical benchmark baseline): divergence: MG-140 temporarily back to pending after a spec wording revision (2026-11-30); its implementation is unchanged and is re-gated with the post-rewrite gate.
- MG-142 (CI and XSD closure): note: Hosted CI green (run 46370442125); XSD validation blocked on owner approval (real_validation=blocked)
- MG-143 (Revised architecture contracts): divergence: Independent of MG-142 (CI/XSD closure, waiting on a hosted CI run and owner XSD approval): architecture rules and checker are local governance tooling.
- MG-144 (Security threat model): divergence: MG-142 awaits a green CI run (runner-only accessibilitySmoke failure on Qt 6.8.3, fix in progress); MG-144 is independent of CI evidence
- MG-145 (Experimental protocol): note: Preregistration v1 frozen by lead session (not owner approval); human evidence pending (owner-run MG-284/285)
- MG-147 (MGL design contract): divergence: MG-145/146 pending; MGL track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-148 (Lexical grammar): divergence: MG-145/146 pending; MGL track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-149 (Parser and AST): divergence: MG-145/146 pending; MGL track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-150 (Semantic validation): divergence: MG-145/146 pending; MGL track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-151 (Time and duration): divergence: MG-145/146 pending; MGL track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-152 (Harmony language): divergence: MG-146 pending; MGL track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-153 (Motif language): divergence: MG-146 pending; MGL track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-154 (Arrangement language): divergence: MG-146 pending; MGL track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-155 (Exact note directives): divergence: MG-146 pending; MGL track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-156 (Canonical formatter): divergence: MG-146 pending; MGL track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-157 (MGL compiler): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-158 (MGL decompiler): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-159 (MGL patches): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-160 (MGL preview and dry run): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-161 (MGL CLI): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-162 (MGL studio editor): divergence: Developed in parallel with provider MG-167..171 and strategy MG-234..237 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-166) records MG-162..166 together.
- MG-163 (MGL schema tooling): divergence: Developed in parallel with provider MG-167..171 and strategy MG-234..237 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-166) records MG-162..166 together.
- MG-164 (MGL coverage): divergence: Developed in parallel with provider MG-167..171 and strategy MG-234..237 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-166) records MG-162..166 together.
- MG-165 (MGL corpus): divergence: Developed in parallel with provider MG-167..171 and strategy MG-234..237 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-166) records MG-162..166 together.
- MG-166 (MGL robustness): divergence: Developed in parallel with provider MG-167..171 and strategy MG-234..237 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-166) records MG-162..166 together.
- MG-167 (Provider abstraction): divergence: Developed in parallel with MGL MG-162..166 and strategy MG-234..237 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-171) records MG-167..171 together. Real Claude/Qwen validation remains owner-blocked under MG-181; MG-168 supports workspace-scoped keys only (anthropic-workspace-id deferred to MG-172).
- MG-168 (Claude Messages API): divergence: Developed in parallel with MGL MG-162..166 and strategy MG-234..237 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-171) records MG-167..171 together. Real Claude/Qwen validation remains owner-blocked under MG-181; MG-168 supports workspace-scoped keys only (anthropic-workspace-id deferred to MG-172).
- MG-169 (Secure API credentials): divergence: Developed in a parallel agent worktree (MG-169/MG-172: key-file amendment); recorded from one clean batch gate on main.
- MG-170 (Endpoint policy): divergence: Developed in parallel with MGL MG-162..166 and strategy MG-234..237 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-171) records MG-167..171 together. Real Claude/Qwen validation remains owner-blocked under MG-181; MG-168 supports workspace-scoped keys only (anthropic-workspace-id deferred to MG-172).
- MG-171 (Network consent): divergence: Developed in parallel with MGL MG-162..166 and strategy MG-234..237 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-171) records MG-167..171 together. Real Claude/Qwen validation remains owner-blocked under MG-181; MG-168 supports workspace-scoped keys only (anthropic-workspace-id deferred to MG-172).
- MG-172 (Provider settings): divergence: Developed in a parallel agent worktree (MG-169/MG-172: key-file amendment); recorded from one clean batch gate on main.
- MG-173 (Structured outputs): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-174 (Strict tool use): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-175 (Streaming and cancellation): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-176 (Cost and rate budget): divergence: Developed in a parallel agent worktree and integrated with MG-172..175; recorded from one clean batch gate on main.
- MG-177 (Provider resilience): divergence: Developed in a parallel agent worktree and integrated with MG-172..175; recorded from one clean batch gate on main.
- MG-178 (Local Qwen / LM Studio): divergence: Developed in a parallel agent worktree and integrated with MG-172..175; recorded from one clean batch gate on main.
- MG-179 (Privacy and retention): divergence: Developed in a parallel agent worktree and integrated with MG-172..175; recorded from one clean batch gate on main.
- MG-180 (Session audit and replay): divergence: Developed in a parallel agent worktree and integrated with MG-172..175; recorded from one clean batch gate on main.
- MG-182 (MCP protocol research): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-183 (Tool registry): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-184 (MCP stdio transport): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-185 (Workspace sessions): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-186 (Read-only inspection tools): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-187 (Generator tools): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-188 (Harmony tools): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-189 (Melody tools): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-190 (Rhythm tools): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-191 (Arrangement tools): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-192 (Evaluation tools): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-193 (Evolution tools): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-194 (Transactional edit tools): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-195 (Audio and export tools): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-196 (MCP permissions): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-197 (MCP resources and prompts): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-202 (Composition state): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-203 (Lead composer): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-204 (Music theorist role): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-205 (Melody specialist): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-206 (Harmony specialist): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-207 (Rhythm specialist): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-208 (Bass specialist): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-209 (Percussion specialist): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-210 (Counterpoint specialist): divergence: Developed in a parallel agent worktree (MG-169/MG-172: key-file amendment); recorded from one clean batch gate on main.
- MG-211 (Orchestrator role): divergence: Developed in a parallel agent worktree (MG-169/MG-172: key-file amendment); recorded from one clean batch gate on main.
- MG-212 (Expression specialist): divergence: Developed in a parallel agent worktree (MG-169/MG-172: key-file amendment); recorded from one clean batch gate on main.
- MG-213 (Transition specialist): divergence: Developed in a parallel agent worktree (MG-169/MG-172: key-file amendment); recorded from one clean batch gate on main.
- MG-222 (Constrained melody search): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-223 (Motivic transformation library): divergence: MG-145..221 pending; strategy track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-224 (Phrase architecture): divergence: MG-145..221 pending; strategy track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-225 (Melodic expectation): divergence: MG-145..221 pending; strategy track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-226 (Voice-leading optimization): divergence: MG-146..221 partly pending; strategy track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-227 (Harmonic progressions): divergence: MG-146..221 partly pending; strategy track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-228 (Tonal motion): divergence: MG-146..221 partly pending; strategy track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-229 (Counterpoint expansion): divergence: MG-146..221 partly pending; strategy track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-230 (Canonic and fugal forms): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-231 (Rhythm grammar): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-232 (Groove algorithms): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-233 (Percussion composition): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-234 (Bass interaction): divergence: Developed in parallel with MGL MG-157..166 and provider MG-167..171 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-237 run 20261130T121431Z) records MG-234..237 together.
- MG-235 (Accompaniment textures): divergence: Developed in parallel with MGL MG-157..166 and provider MG-167..171 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-237 run 20261130T121431Z) records MG-234..237 together.
- MG-236 (Arpeggio extensions): divergence: Developed in parallel with MGL MG-157..166 and provider MG-167..171 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-237 run 20261130T121431Z) records MG-234..237 together.
- MG-237 (Integer sequence research): divergence: Developed in parallel with MGL MG-157..166 and provider MG-167..171 tracks in an isolated agent worktree; per-feature gates on the agent branch, then one clean merged-main gate (MG-237 run 20261130T121431Z) records MG-234..237 together.
- MG-238 (Dynamical systems research): divergence: Developed in a parallel agent worktree; one clean merged-main gate (MG-240) records MG-238..240.
- MG-239 (Reaction-diffusion and automata): divergence: Developed in a parallel agent worktree; one clean merged-main gate (MG-240) records MG-238..240.
- MG-240 (Graph-based composition): divergence: Developed in a parallel agent worktree; one clean merged-main gate (MG-240) records MG-238..240.
- MG-241 (Stochastic phrase design): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-242 (Spectral and acoustic mappings): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-243 (Minimalism and phase): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-244 (Algorithmic form): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-245 (Narrative energy planning): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-246 (Orchestration textures): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-247 (Instrument idioms): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-248 (Expression generation): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-249 (Transition generation): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-250 (Genre profiles): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-251 (Arrangement template catalog): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-252 (Catalog integration): divergence: Developed in a parallel agent worktree (MG-169/MG-172: key-file amendment); recorded from one clean batch gate on main.
- MG-253 (Multi-seed semantic diversity): divergence: Developed in a parallel agent worktree (MG-169/MG-172: key-file amendment); recorded from one clean batch gate on main.
- MG-257 (Metric baseline audit): divergence: Independent of pending MG-142..MG-256: analysis-only additions in mg_core (metric registry and families); baseline 39 metrics frozen and unchanged (core.metric_baseline, benchmark.round1_baseline).
- MG-258 (Pitch statistics): divergence: Independent of pending MG-142..MG-256: analysis-only additions in mg_core (metric registry and families); baseline 39 metrics frozen and unchanged (core.metric_baseline, benchmark.round1_baseline).
- MG-259 (Interval descriptors): divergence: Independent of pending MG-142..MG-256: analysis-only additions in mg_core (metric registry and families); baseline 39 metrics frozen and unchanged (core.metric_baseline, benchmark.round1_baseline).
- MG-260 (Harmonic descriptors): divergence: Independent of pending MG-142..MG-256: analysis-only additions in mg_core (metric registry and families); baseline 39 metrics frozen and unchanged (core.metric_baseline, benchmark.round1_baseline).
- MG-261 (Voice-leading descriptors): divergence: MG-145..260 partly pending; metrics track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-262 (Tonal tension descriptors): divergence: MG-145..260 partly pending; metrics track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-262 (Tonal tension descriptors): note: Spec text revised 2026-11-30 (wording cleanup by owner decision); re-gate pending.
- MG-263 (Rhythmic descriptors): divergence: MG-145..260 partly pending; metrics track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-264 (Cross-track groove descriptors): divergence: MG-145..260 partly pending; metrics track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-265 (Texture descriptors): divergence: MG-145..260 partly pending; metrics track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-266 (Form and recurrence metrics): divergence: MG-145..260 partly pending; metrics track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-266 (Form and recurrence metrics): note: Spec text revised 2026-11-30 (wording cleanup by owner decision); re-gate pending.
- MG-267 (Development metrics): divergence: MG-145..260 partly pending; metrics track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-268 (Expressive descriptors): divergence: MG-145..260 partly pending; metrics track implemented in parallel worktree (disjoint files), merged and gated on main
- MG-269 (Audio preview descriptors): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-270 (Originality and diversity): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-271 (Prompt and structure adherence): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-272 (Metric localization): divergence: parallel track implemented in a disjoint worktree, merged and gated on main; intermediate features pending
- MG-277 (Mutation catalog): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-278 (Crossover catalog): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-279 (Diversity search): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-280 (Local refinement): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-281 (Critic-guided evolution): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-282 (Campaign improvements): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-283 (Preference modeling): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-284 (Blind listening protocol): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-285 (Human evaluation study): divergence: Developed in a parallel agent worktree (MG-169/MG-172: key-file amendment); recorded from one clean batch gate on main.
- MG-286 (Comparative benchmark): divergence: Developed in a parallel agent worktree (MG-169/MG-172: key-file amendment); recorded from one clean batch gate on main.
- MG-287 (Metric validity study): divergence: Developed in a parallel agent worktree (MG-169/MG-172: key-file amendment); recorded from one clean batch gate on main.
- MG-288 (Musical regression library): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-289 (Performance profiling): divergence: Developed in a parallel agent worktree; recorded from one clean batch gate on main.
- MG-294 (Instrument preview): divergence: Built and gated independently of MG-293 (composer workbench, in progress): the sampled FluidSynth backend touches playback/export and its own preview dock, not the workbench.
- MG-296 (VisualCore/projectM interchange): divergence: Built and gated independently of MG-295 (MIDI production, in progress): the visual feed and projectM host do not depend on articulation/controller-lane export.
- MG-300 (Documentation and sample compositions): divergence: MG-299 was reopened only to re-gate its 2026-11-30 owner-decision amendment (licence docs); MG-300 documentation does not depend on that amendment.
- MG-317 (Workspace ADR): divergence: Moved ahead of MG-314..316 per autocreator.md section 7 (P0 storage contracts before research gate and UI); disjoint files; research inputs MG-304..308 already merged.
- MG-357 (Task lifecycle): divergence: Orchestration core moved ahead of MG-342..356 (durability remainder) per autocreator.md section 7 (shared contracts first); integrated with MG-337..341 by the lead-assigned integration merge.
- MG-377 (Revision graph): divergence: Versions phase moved ahead of MG-372..376 (orchestration remainder): uses only the merged workspace service; disjoint files.
- MG-392 (Shared presentation model): divergence: Studio shell started ahead of MG-382..391 (versions remainder): hosts already merged components behind the --shell=studio2 flag; disjoint files.
- MG-407 (Render architecture): divergence: Piano-roll model/render contracts moved ahead of the studio-shell phase (MG-392..406): pure Qt-free model plus a raster backend not yet wired into the shell; disjoint files.
- MG-430 (Large-score indexing): divergence: MG-429 (optional OpenGL backend) remains open only for its GL pixel-parity task T012; large-score performance (culling, indexes, caches) is independent of the GL path and fully exercised on the software renderer.
- MG-432 (Timeline hierarchy): divergence: Arrangement timeline moved ahead of MG-416..431; consumes only the merged MG-407..410 contracts; Built ahead of its predecessor phase with a recorded divergence (autocreator.md section 7: independent work on disjoint files after shared contracts); spec records it.
- MG-482 (Unified provider factory): divergence: Moved ahead of MG-357..481 per autocreator.md section 7 (provider pipeline prerequisite before orchestration/GUI); disjoint files.
- MG-486 (Consent gate): divergence: Provider safety moved ahead of MG-485 (budget ledger needed workspace persistence still in progress); Built ahead of its predecessor phase with a recorded divergence (autocreator.md section 7: independent work on disjoint files after shared contracts); spec records it.
- MG-495 (Provider privacy review): divergence: Documentation-only provider privacy review moved ahead of MG-485..494; no code paths changed; findings handed to MG-486/487/576.
- MG-512 (Transport state): divergence: Playback moved ahead of MG-497..511 (candidate comparison); independent of it; Built ahead of its predecessor phase with a recorded divergence (autocreator.md section 7: independent work on disjoint files after shared contracts); spec records it.
- MG-521 (MIDI input): divergence: MIDI devices moved ahead of the remaining playback items with a recorded divergence; independent files; real devices owner-pending.
- MG-527 (Keyboard action map): divergence: Keyboard/accessibility applied to the current studio ahead of MG-512..526 completion; carried into the new shell; Built ahead of its predecessor phase with a recorded divergence (autocreator.md section 7: independent work on disjoint files after shared contracts); spec records it.
- MG-531 (Accessible arrangement): divergence: Accessible arrangement and keyboard/a11y items done ahead of MG-530 (piano-roll accessibility, in progress in another worktree); disjoint files.
- MG-542 (Performance baseline): divergence: independent of MG-539..541 (accessibility features in an agent branch, disjoint files): MG-542 measures performance only and uses none of their code
- MG-558 (Crash before dispatch): divergence: independent of MG-552..557 (scripted journeys in a separate branch, merged after this gate; disjoint files): the crash fault-injection harness uses none of the journey harness
- MG-572 (Workspace format guide): divergence: independent of MG-571 (release readiness gate, recorded with the next gate): the workspace format guide documents shipped behaviour and consumes nothing from the readiness gate
- MG-578 (SpecKit migration tooling): divergence: Executed first as the Round 3 tooling bootstrap per autocreator.md section 7; audits the owner's activation commit.
- MG-600 (Review hub): divergence: Fixed after recording: the Review hub's last-section preference (ui/review/section) was not stored when the shell built the hub (studioShell() not yet set); fixed in review_hub_wiring/studio_shell.cpp with a test in test_review_hub, checked by the 2026-12-03 batch gates.
- MG-608 (Round 4 accessibility gate): divergence: Owner checks NR-R4 (Narrator), HC-R4 (high contrast) and AX-R4 (Axe.Windows, needs an owner-approved install) stay pending; contrast on the custom-drawn Edit and Arrange pages and stylesheet-only colours are not measured.
- MG-609 (Native screenshot re-capture): divergence: Owner visual review of the native screenshots is the pending real sub-gate (human-only). Lead spot check found a Create page layout defect (stray dock tab strip over the page), recorded in the native evidence README for the owner review.
- MG-611 (Role tool sets and tool-use prompting): divergence: Re-recorded after the MG-608 journeys found that response isolation rejected tool-use turns (fixed in src/ai/response_isolation.cpp with a regression case). Real-model use, observed in MG-607's real AI song runs on 2026-12-03: Claude made 35 tool calls over 6 tool loops; Qwen made none (it answered in one turn). No quality benefit is claimed from one run each (see MG-375 for the measured comparison). The MG-593 planner keeps one request without tools. An interrupted tool loop is resumable by the person (Resume interrupted run); single non-loop requests are re-sent on resume.
- MG-618 (Gate failure reasons): divergence: Recorded on batch gate 20261203T162753Z (9987892f) before its predecessor: disjoint files; the predecessor's checklist review found spec wording gaps that are fixed and re-gated in the next batch
- MG-621 (Chord-aware melody engines): note: owner amendment 2026-12-03: chord_snap for authored leads merged 4e812be1 changed spec/plan; re-gated in the next batch gate
- MG-622 (Anti-gaming guards): divergence: MG-621 reopened 2026-12-03 for the owner's chord_snap addendum (re-gate pending in the next batch); MG-622 does not depend on the addendum
- MG-623 (Song-level metrics): divergence: Recorded on batch gate 20261203T162753Z (9987892f) before its predecessor: disjoint files; the predecessor's checklist review found spec wording gaps that are fixed and re-gated in the next batch
- MG-640 (Song and album guide): divergence: Recorded on batch gate 20261203T181655Z (b337d5f6) before predecessors MG-638/MG-639: disjoint files (guide, checker); MG-638/MG-639 are finishing in their slots
- MG-641 (Round 5 scripted journeys): divergence: Recorded on batch gate 20261203T162753Z (9987892f) before its predecessor: disjoint files; the predecessor's checklist review found spec wording gaps that are fixed and re-gated in the next batch
- MG-656 (Fault-injection decorator over the scripted mock provider): divergence: Predecessor MG-651 (stable goldens) is built and tested but not yet gated: it is re-merging main after the MG-652 test split. MG-656 touches only src/ai/fault_injection_provider.*, its own test and tests/r6_mock_provider.cmake, disjoint from MG-651's golden and pin files; MG-656 passed the full gate 20261204T143454Z at c8af8993 without MG-651.
- MG-664 (Recorded-plan corpus loader and source census): divergence: Predecessor MG-651 (stable goldens) is still in progress in slot-3; MG-664 is a Python-only corpus loader under scripts/r6/corpus and tests/r6/corpus with files disjoint from MG-651, and it does not read MCP goldens. Gated green at 45776421 (gate 20261204T162017Z).
- MG-769 (Evidence build freeze): note: owner reopen 2026-12-09T23:31:42+00:00 (pass -> in_progress): lead correction under the owner's standing rule of 2026-12-06 (PM GO 2026-12-09 ~18:20 EST): record 244efc807 ticked T015-T021/T023 in specs/769 tasks.md after gate 20261209T213937Z on 06b90be17 (FROZEN-DRIFT); re-gated on the correction commit and re-recorded with the same freeze facts (amendments/002.md)
- MG-769 (Evidence build freeze): note: amendment note: re-recorded 2026-12-09 after the record correction (amendments/002.md): freeze facts unchanged (frozen on 3190b5597, record 3b30d4a9b, bin-root manifest cddd8b152; post-freeze gate 20261209T213937Z on 06b90be17, 2007/2007 Release and 921/921 core); correction gate 20261210T001944Z on 539659b55 passed every step (Release, core build and core tests); earlier correction gates 20261209T225056Z (r6_ledger_lint, r6_spec_frozen_at_gate: pass record not reopened) and 20261209T233207Z (owner_review stale) failed and were fixed by 3f9a0d94f and 539659b55
- MG-801 (E44 effective number of metrics on untouched realisations): divergence: amendment specs/801-mg-801-e44-effective-number-of-metrics-on-untouched-rea/amendments/001.md (2026-12-06): MG-897 (owner "Want 480", contract docs/lab/engineering/rounds/round6/contracts/engine-families.md) replaces preregistration mismatch 1 and the 120-row design with 480 realisations over 4 engine families; spec.md unchanged
- MG-869 (Close: no Python or PowerShell tooling outside the allowed places, docs switched, wrappers removed): divergence: owner 2026-12-05: MG-869 pulled forward ahead of MG-866 (MG-866 still waits on its 12 product predecessors); disjoint files; gate AQ 19af2112
- MG-882 (Theory definitions version 2 label fixes found by MG-875 (B1 crossing, B2 tendency tones)): note: owner reopen 2026-12-06T15:17:16+00:00 (pass -> in_progress): owner 2026-12-06 (direct, engineering lead session): 'Yes, reopen it'. The lead ticked T013 in tasks.md after gate BG (08c1dddc6) and recorded pass on that gate, so tasks.md drifted from the gated revision (FROZEN-DRIFT); MG-882 is re-recorded on the next batch gate (BH), whose revision contains the tick
- MG-897 (E44 engine-family factor: `--engine-family` on studio validity matrix and studio reproduce): divergence: MG-801 is the E44 experiment run, which needs the MG-769 frozen build; MG-897 is the engine-family factor that run uses and must land before MG-769 (amendment e44family1206). The edge to MG-801 means uses-with, not built-on: MG-897's code and tests depend only on passed MG-722/760/651/652, and gate BN (MG-897/20261207T023712Z) covers it on dev fixtures. MG-801 still runs after the freeze.
- MG-950 (`mg_evidence run-all`: the evidence.py run-all driver with its stage journal and --resume): divergence: predecessor MG-932 (E17 migration) is pending only on its task T015 (seam-table cross-check test); its E17 entry, harness and equivalence tests are in the gated revision and passed gate CF2 (2793e8b6e). This feature uses none of T015, so it is recorded on the same gate; MG-932 is recorded once T015 lands (lead 2026-12-08)
- MG-951 (`mg_evidence run --entry`: the run_experiment.py Context, run folder, checks and song keeping): divergence: predecessor MG-932 (E17 migration) is pending only on its task T015 (seam-table cross-check test); its E17 entry, harness and equivalence tests are in the gated revision and passed gate CF2 (2793e8b6e). This feature uses none of T015, so it is recorded on the same gate; MG-932 is recorded once T015 lands (lead 2026-12-08)
- MG-966 (Harness conversion base: C++ test helpers, the oracle allow-list check and the assertion-map and mutation tooling): divergence: predecessor MG-932 (E17 migration) is pending only on its task T015 (seam-table cross-check test); its E17 entry, harness and equivalence tests are in the gated revision and passed gate CF2 (2793e8b6e). This feature uses none of T015, so it is recorded on the same gate; MG-932 is recorded once T015 lands (lead 2026-12-08)
- MG-974 (Convert the corpus, MGL taxonomy and holdout harnesses): divergence: predecessor MG-947 is merged and gated (CK) with only T019 open, which waits on the X38 corpus regeneration; MG-974 reads no X38 data (synthetic holdout stand-in, census inverted cases documented as unreachable)
- MG-993 (Linux CI job on dev fixtures, the no-registered-inputs guard, Linux build docs and the Track B runbook): divergence: Recorded before predecessor MG-985 (mg_core GCC/Clang part 2): the linux-ci job, linux_dev_only guard and Track B runbook gated here run on Windows and do not depend on MG-985's remaining T010 (G7b-dependent) or the WSL gcc fixes; MG-985 lands in its own completion group with the L5 Linux batch. Lead decision 2026-12-07, reversible.
- MG-1099 (F43-a Documentation consolidation below 40 docs): note: Narrowed 2026-12-10 (owner and PM agreed 09:42 EST, routine lead allocation): count and plan only, zero deletion, Dependency none; the deletions are MG-1112..MG-1126 (A MG-1112, B MG-1113, C MG-1114, D1-D6 MG-1115..MG-1120, D0 MG-1121, D7 MG-1122, E MG-1123, E2 registration fold MG-1124, F MG-1125, G MG-1126) from count-record.md section 12 at 54d52008e. Execution: nothing runs before the experiments end; MG-1123 and MG-1124 wait for X06.
- MG-1099 (F43-a Documentation consolidation below 40 docs): note: Amendment docs/lab/engineering/rounds/round8/amendments/002-docs-tooling-reconciled.md (owner via the PM 12:22 EST 2026-12-10, 'yes, reconcile the master plan'): master-plan 'no Sphinx' lines superseded by steer 11.10 and CLAUDE.md 547e7db7f; locked docs env only; <40 docs and the nine-file manual unchanged; no docs work starts from it.
- MG-1100 (F43-b The 14 final documents): note: Owner 2026-12-10 09:42 EST (PM session), verbatim: "Manual in 9 files (Recommended)": MG-1100 is capped at 9 manual files (MG-1099 split, count-record.md section 12 at 54d52008e).
- MG-1100 (F43-b The 14 final documents): note: Amendment docs/lab/engineering/rounds/round8/amendments/002-docs-tooling-reconciled.md (owner via the PM 12:22 EST 2026-12-10, 'yes, reconcile the master plan'): master-plan 'no Sphinx' lines superseded by steer 11.10 and CLAUDE.md 547e7db7f; locked docs env only; <40 docs and the nine-file manual unchanged; no docs work starts from it.
- MG-1135 (Reserved: steer H2 in-app adapter vs stdio MCP parity (proposed, not allocated)): note: Correction 2026-12-10 (lead, coordinator's brief): MG-1135 is reserved for steer.md's proposed H2 (in-app adapter vs stdio MCP parity), not allocated until the owner or PM accepts it. The e057 long-path archive export first drafted here, and the note above about it, moved to MG-1139

Totals: 3 blocked feature(s), 24 real-validation sub-gate(s) awaiting the owner, 181 recorded decision(s).
