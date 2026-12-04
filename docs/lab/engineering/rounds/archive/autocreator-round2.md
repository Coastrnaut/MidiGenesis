# MidiGenesis — AutoCreator: Musical Intelligence (Round 2)

**Authoritative forward engineering plan.** Baseline snapshot [6de8bf2](https://github.com/Coastrnaut/MidiGenesis/commit/6de8bf2f4e02b6348db4dfc4ac038e554c20a8cb), 2026-11-30. The first 136 features are historical evidence: 132 pass, four blocked, no failures. They are not reset or reimplemented. This plan defines 165 new features (MG-137–MG-301), 301 cumulative. New work is pending, not implemented merely by this document. The complete first-round specification is preserved in [docs/archive/autocreator-round1.md](docs/archive/autocreator-round1.md); the original ledger records remain authoritative historical observations. No release claim.

## 1. Product direction

MidiGenesis is an open-source, local-first native Windows music composition studio and programmable musical intelligence engine. Claude is the preferred optional creative planner/composer, not a modified or retrained model. Use general-purpose LLMs to operate a deterministic C++ musical laboratory: high-level intent, musical plan, structured music language, typed composition tools, multiple specialist roles, targeted criticism, candidates, human preference and iterative revision. The user owns the project, edits every note and exports synchronized multitrack MIDI to their DAW. Quality is the central objective now, not accumulating arbitrary feature counts. No specialized MIDI neural models, token-vocabulary expansion, neural music training, model-weight replication, distillation or scraped musical training data. Remove those active dependencies and roadmap items without deleting historical evidence. Optional local Qwen via LM Studio and other explicitly approved compatible general LLM endpoints are retained. Claude API use is optional, user-authorized and separately billed if applicable; a Claude subscription is not assumed to include API credits. Claude Code Desktop is the engineering agent, Claude Desktop/Code through local MCP is interactive composition, and the Qt app can call a configured provider directly. Do not automate consumer accounts through unsupported interfaces or harvest credentials.

### Product requirements retained from round 1
- Native Windows x64 C++20 / MSVC, CMake presets, Qt 6 Widgets, Qt Core/Gui/Network/Multimedia/Sql/Test/Concurrent, Qt-free `mg_core`, CLI and Studio. No WSL, MinGW, Electron or Python GUI. Python development oracles only. MIT preserved; Qt and runtime licensing audited separately.
- Existing canonical integer-tick composition, tempo/meter maps, stable IDs, note/chord/track/section/motif/role models, MIDI SMF 0/1 import and Type 1 export, controllers, program/channel, validation, seeded independent streams, atomic project/save/export, original import untouched, undo/redo and locks.
- Offline algorithmic mode with no model, GPU, credentials or network. All existing generators, theory, genre profiles, score analysis, evolution, batch/campaign checkpoints, original oscillator audio, SQLite, GUI, plugin SDK, visual-event export and CLI retained and extended.
- Song planning: genre/mood/key/scale/tempo/meter/duration/complexity/creativity/seed/instrument roles, section lengths, harmony, motifs, recurrent themes, phrase-level generation, transitions, articulation, expressive velocity/timing, orchestration and accompaniment. Support melodies, bass, piano, synth lead, pads, strings, drums, arpeggios, guitar, winds, brass. Control tonal and rhythmic choices instead of mapping random numbers blindly.
- Original five-minute reference: progressive trance, 128 BPM, D minor, 4/4, 160 bars, seven roles, intro 16/build 32/theme 32/breakdown 16/climax 48/outro 16. Legacy tutorial reports 6970 notes and valid export, not good music by proof. Keep baseline fixture; improve via opt-in versions.
- GUI: piano roll, arrangement timeline, chord editor, track locks, selective four-bar regeneration, mute/solo, dynamics, jobs, variation browser, quality weights, project library, batch/campaigns, undo and recovery. Native preview; optional approved improved instrument rendering.
- Export: full_composition.mid, per-track MIDI with synchronized tempo map, alternate melodies/bass/arrangements, preview.wav, score.musicxml, composition/chord/structure/settings/quality JSON, manifest hashes, seeds, lineage and visual-event interchange. DAW import observed only if performed. Future VisualCore/projectM audiovisual and mobile/cross-platform work optional, no mandatory dependency.
- Musical evaluation: hard validity before scoring, metric vectors and confidence, genre-conditioned targets, originality screening against original/approved sources only, blind listening and user preferences local. Dissonance, irregularity, repetition and silence may be intentional. No guaranteed originality, quality, copyright noninfringement or artist cloning.
- AI-assisted algorithm discovery: research classical techniques, write independently implemented code, review rights and security, fixtures and candidate auditions, promote only verified algorithms. Sandbox untrusted experimental workers with time/memory/filesystem/network limits. No auto-execution of LLM code; tools are constrained musical operations.
- No ads, mandatory subscription, telemetry, required cloud, automatic model/data/SoundFont download, remote storage or user-data sale. Optional explicit provider connections only.

### Baseline and cumulative targets
| Capability | Verified/reported baseline | Round 2 target |
|---|---|---|
| Strategies | 118 | >=250 distinct registered, documented and tested |
| Metrics | 39 | >=100 nonredundant named metrics |
| Genre profiles | 10 | >=50 |
| Forms | existing templates | >=100 distinct templates |
| Motif transformations | existing | >=50 meaningful transforms |
| Evolution operators | existing | >=50 meaningful mutations |
| Musical tools | no MCP | >=100 callable operations/strategies; count contracts separately |
| Agent roles | no composition orchestrator | 20 role contracts, not necessarily simultaneous API calls |
| MGL | no dedicated language | versioned JSON AST, readable syntax, compiler, patches |
| Claude backend | not implemented | opt-in Messages API, MCP and real validation |
| Human quality | not confirmed | blinded matched-render evaluation, honest blockers |

## 2. Architecture

User prompt -> lead planner -> MGL AST -> validated plan -> musical tool router -> existing C++ generation and exact note patches -> immutable canonical Composition -> hard gate -> metrics -> candidate search/evolution -> specialist critique -> proposed transactional revision -> user acceptance -> expressive performance -> preview/export. Use shared existing score and typed ComposeRequest, not a duplicate engine. Core remains no Qt/no network. Qt support owns provider networking, credentials, model settings, storage and playback. CLI remains headless; optional MCP native stdio executable links shared core and approved services. Native GUI orchestrates local jobs off main thread with bounded concurrency, cancel, undo and checkpoint.

### Music language (MGL)
Versioned JSON AST is the canonical interchange; human-readable syntax compiles to the same AST. Use bar/beat rational positions converted to ticks with explicit meter/tempo; names, themes, sections, harmony and instrument constraints are typed and resolved. Exact notes allowed. No arbitrary executable expressions, filesystem paths, shell commands or network operations. Scope region and track IDs; revisions are optimistic and atomic, enforce locked notes/chords/tracks and no events outside region. Diagnostics include source location and actionable errors. Deterministic compilation, formatter, migrations and decompiler with explicit loss reporting.

Example proposed syntax (not implemented):
```text
COMPOSITION "Original Study"
TEMPO 128
KEY D_MINOR
METER 4/4
SECTION INTRO 16 BARS
SECTION BUILD 32 BARS
SECTION THEME 32 BARS
SECTION BREAKDOWN 16 BARS
SECTION CLIMAX 48 BARS
SECTION OUTRO 16 BARS
HARMONY { Dm | Bb | F | C }
THEME MAIN { MOTIF D5 F5 A5 G5; RHYTHM 1/4 1/8 1/8 1/2; DEVELOPMENT SEQUENTIAL }
TRACK BASS { ENGINE bass_octave; FOLLOW HARMONY; REGISTER D2..D3 }
TRACK LEAD { ENGINE contour_arch; THEME MAIN; VARIATION 0.35 }
```
Resolve real registered IDs at runtime; this example is a design target, not a validated fixture. Support exact-note and declarative tool directives; syntax must be versioned. MGL is not a learned tokenizer.

### Provider and network contract (supersedes former loopback-only policy)
Offline is default and must produce zero outbound connections. Explicit user profile and consent enable Claude HTTPS (official api.anthropic.com endpoint) or approved custom HTTPS compatible provider; localhost HTTP for LM Studio permitted. No hidden fallback from local to cloud. Validate scheme, host, TLS certificate, redirects (deny by default), userinfo, port, private network destination and DNS/SSRF risk; allow explicit local network only when separately configured by owner with clear warning. Never disable TLS checks or send secrets across redirected hosts. Store API keys through Windows credential storage or environment override; never project JSON, logs, Git, model prompts or MCP tool output. Show exact destination/model, payload categories, pricing source/estimate, call/token/time/spend budget, provider retention disclosure, opt-in and revoke. No automatic API purchases, usage charges outside approved budgets, downloads or telemetry. Fail closed for missing consent. Minimal musical context; redact file paths and personal metadata; transcript opt-in and local only. Tool output is untrusted data, schema + semantic validation required. Rate limits, timeout, cancellation, refusal, retries, model capability discovery; preserve deterministic offline fallback with provenance. Real API calls require credentials and user budget; mocks are never real validation. See official [structured outputs](https://platform.claude.com/docs/en/build-with-claude/structured-outputs) and [data retention](https://platform.claude.com/docs/en/manage-claude/api-and-data-retention); verify exact current API contract before coding.

### MCP and composition roles
Native stdio MCP service; no listening socket by default; initialize/version negotiate, discover tools, schema validate and return structured bounded results. Pin tested protocol/client versions. Read-only analysis, local candidate generation, explicit project mutation and export permission classes; no arbitrary shell, unrestricted read/write, raw network, credentials or code execution tools. Workspace roots allowlisted, opaque IDs, revision checked, lock preserving, tool names/arguments stable, candidate previews prior to apply, user confirmation for external export. Claude Desktop/Code setup with documented native executable path and actual supported config. Provide tool discovery over the whole registry and domain-specific operations: harmony, melody, motif, bass, arpeggio, groove, drums, counterpoint, fractal/chaotic generation, orchestration, expression, analyze, compare, revise, evolve, export. Target 100+ meaningful callable operations or strategies, not aliases. 
20 roles: lead composer, theory reviewer, melody, harmony, rhythm, bass, percussion, counterpoint, orchestration, expression, transition, form, genre, independent critic, revision, rhythmic analyst, harmonic analyst, texture reviewer, evaluation coordinator, final reviewer. Use shared immutable state and typed proposals; sequential default, parallel only independent proposals, lead resolves conflicts. Agent roles may be prompts to same model; no assumption of 20 separate models. Critic reads actual score summaries, localized metrics and exact-note context; do not claim it listened unless genuine audio capability/observed evidence. User approval before replacing original projects. Iterate within explicit cost/time/call budget, stagnation stop, preserve candidates and rollback. 

## 3. Research and quality

Read [round2 research register](docs/research/round2-musical-intelligence.md) before implementing. Expand it through primary literature, official API/MCP documentation, classical theory with Claude web research. The initial survey links literature on functional taxonomy, constrained generation, tonal tension, self-similarity, MusPy, jSymbolic and human evaluation. Record sources, exact claim, limitation, independently reviewed algorithm/metric design, provenance, and verification tests. Download PDFs only to ignored local cache if permitted; never commit restricted source. Research at least 40 credible sources, challenge conclusions and distinguish published findings from proposed implementation. No copyrighted training corpus. No copying code or proprietary algorithms.

At least 250 strategies and 100 metrics total, preserving 118 and 39 baseline IDs. See expanded ledger for explicitly named candidate families, parameter bounds, fixtures and tests. Each strategy gets ID/version/provenance/role/parameters/seed/semantic differences, multi-seed and meter/key/range tests. Distinct hashes alone insufficient; preserve baseline fingerprints or version changes. Each metric has formula, units, direction, target range, confidence, unknown conditions, raw value and normalized mapping, scope and fixture. Do not reward all high values; use genre-conditioned targets, Pareto and diversity, avoid redundant metric weight, hard validation cannot be traded for aesthetics. Compare baseline offline vs expanded offline vs Qwen MGL vs Claude MGL vs Claude tools vs Claude+critique/evolution under matched prompts, budget, instruments and held-out seeds. Collect blind A/B human feedback; no simulated human data. Report distributions, costs, latency, uncertainty and failure cases. No claim of improved musical quality until human evidence. 
Campaigns: configurable populations (e.g. 100, select 20), mutation/crossover, lineage, checkpoints, cancellation, stop by stagnation or budget, overnight real run only if actually executed. Personal preferences local. Audio preview compare same approved instrument set; built-in oscillator available; no unapproved SoundFonts. 

## 4. Migration and engineering governance
The 136 original feature specs, evidence and exact original plan remain available in Git history and archive; do not reset/relabel historical passes. Old specialized model work (MG-069–075 and MG-128 as applicable) is superseded in active scope, not evidence of real inference. MG-008 CI, MG-102 XSD, MG-135 clean machine/licensing remain owner/technical holds; MG-128 old hybrid gate retained historically and new real Claude/Qwen gates replace active objective. Maintain one extended ledger with original 136 records unchanged, append 165 pending entries; `current=MG-137`. New features depend on prior new feature (first depends on MG-136), explicit divergence for independent work if predecessor blocked. Preserve optional real-validation sub-gates. Record immutable evidence tied to source revision, exact commands, log SHA, environment, test kind, measured values, fixture hash, actual model/version, usage/cost and human/DAW/device/VM evidence separately. No fake passes. Review old source paths and audit active model candidates/manifest/UI/docs/policy and tests; legacy historical strings allowed only historical or migration tests. Do not break current build by deleting manifest entries prematurely: MG-138 implements migration with tests and runtime removal. 
SpecKit 1.2.4 in existing repo, actual Claude skills `/speckit-specify`, `/speckit-clarify`, `/speckit-plan`, `/speckit-checklist`, `/speckit-tasks`, `/speckit-analyze`, `/speckit-implement`, `/speckit-converge` if supported. Check installed version and exact syntax before invocation. Amend constitution already in this change; run constitution review and ensure alignment. One canonical spec directory `specs/NNN-mg-NNN-slug/` per new feature; no duplicates. Explicitly set active feature before each command. Test-first, analyze before implementation, converge and independent verification after. All gates require native Debug/Release CTest plus targeted negative cases, evidence and documentation; Qt-free core check where relevant. Real external validation is not waived by a mock. Limit retries to three before honest blocker; continue independent safe work with recorded divergence. Lead owns ledger and integration, parallel agents on disjoint worktrees, serial build/evidence/commits. Commit after each scoped task/feature, no AI/coauthor trailers, no force pushes, preserve owner work. Use only authorized pushes; this task authorizes current documentation commit, future publishing/tagging/credentials/spend not implicitly authorized. 
Native preflight: VS2026 or 2022 C++ workload, matching Qt6 MSVC x64 ABI, CMake 3.25+, Windows SDK, Git. Existing presets:
```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug --output-on-failure
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release --output-on-failure
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug
ctest --preset windows-msvc-core-debug --output-on-failure
python -I scripts/ledger.py validate
python scripts/feature_evidence.py
```
Do not mistake historical logs for new build evidence. Missing host, external account, approved credentials, human participants or rights is a blocker for actual validation, not for unrelated work. 
## 5. Active feature index

| ID | Phase | Feature | State at plan creation |
|---|---|---|---|
| MG-137 | Baseline, scope migration and governance | Baseline evidence reconciliation | pending |
| MG-138 | Baseline, scope migration and governance | Remove specialized neural model scope | pending |
| MG-139 | Baseline, scope migration and governance | Provider networking policy | pending |
| MG-140 | Baseline, scope migration and governance | Research intake and source registry | pending |
| MG-141 | Baseline, scope migration and governance | Musical benchmark baseline | pending |
| MG-142 | Baseline, scope migration and governance | CI and XSD closure | pending |
| MG-143 | Baseline, scope migration and governance | Revised architecture contracts | pending |
| MG-144 | Baseline, scope migration and governance | Security threat model | pending |
| MG-145 | Baseline, scope migration and governance | Experimental protocol | pending |
| MG-146 | Baseline, scope migration and governance | Roadmap gate audit | pending |
| MG-147 | MGL and canonical musical language | MGL design contract | pending |
| MG-148 | MGL and canonical musical language | Lexical grammar | pending |
| MG-149 | MGL and canonical musical language | Parser and AST | pending |
| MG-150 | MGL and canonical musical language | Semantic validation | pending |
| MG-151 | MGL and canonical musical language | Time and duration | pending |
| MG-152 | MGL and canonical musical language | Harmony language | pending |
| MG-153 | MGL and canonical musical language | Motif language | pending |
| MG-154 | MGL and canonical musical language | Arrangement language | pending |
| MG-155 | MGL and canonical musical language | Exact note directives | pending |
| MG-156 | MGL and canonical musical language | Canonical formatter | pending |
| MG-157 | MGL and canonical musical language | MGL compiler | pending |
| MG-158 | MGL and canonical musical language | MGL decompiler | pending |
| MG-159 | MGL and canonical musical language | MGL patches | pending |
| MG-160 | MGL and canonical musical language | MGL preview and dry run | pending |
| MG-161 | MGL and canonical musical language | MGL CLI | pending |
| MG-162 | MGL and canonical musical language | MGL studio editor | pending |
| MG-163 | MGL and canonical musical language | MGL schema tooling | pending |
| MG-164 | MGL and canonical musical language | MGL coverage | pending |
| MG-165 | MGL and canonical musical language | MGL corpus | pending |
| MG-166 | MGL and canonical musical language | MGL robustness | pending |
| MG-167 | Provider transport and Claude integration | Provider abstraction | pending |
| MG-168 | Provider transport and Claude integration | Claude Messages API | pending |
| MG-169 | Provider transport and Claude integration | Secure API credentials | pending |
| MG-170 | Provider transport and Claude integration | Endpoint policy | pending |
| MG-171 | Provider transport and Claude integration | Network consent | pending |
| MG-172 | Provider transport and Claude integration | Provider settings | pending |
| MG-173 | Provider transport and Claude integration | Structured outputs | pending |
| MG-174 | Provider transport and Claude integration | Strict tool use | pending |
| MG-175 | Provider transport and Claude integration | Streaming and cancellation | pending |
| MG-176 | Provider transport and Claude integration | Cost and rate budget | pending |
| MG-177 | Provider transport and Claude integration | Provider resilience | pending |
| MG-178 | Provider transport and Claude integration | Local Qwen / LM Studio | pending |
| MG-179 | Provider transport and Claude integration | Privacy and retention | pending |
| MG-180 | Provider transport and Claude integration | Session audit and replay | pending |
| MG-181 | Provider transport and Claude integration | Actual provider smoke | pending |
| MG-182 | MCP musical toolkit and tool contracts | MCP protocol research | pending |
| MG-183 | MCP musical toolkit and tool contracts | Tool registry | pending |
| MG-184 | MCP musical toolkit and tool contracts | MCP stdio transport | pending |
| MG-185 | MCP musical toolkit and tool contracts | Workspace sessions | pending |
| MG-186 | MCP musical toolkit and tool contracts | Read-only inspection tools | pending |
| MG-187 | MCP musical toolkit and tool contracts | Generator tools | pending |
| MG-188 | MCP musical toolkit and tool contracts | Harmony tools | pending |
| MG-189 | MCP musical toolkit and tool contracts | Melody tools | pending |
| MG-190 | MCP musical toolkit and tool contracts | Rhythm tools | pending |
| MG-191 | MCP musical toolkit and tool contracts | Arrangement tools | pending |
| MG-192 | MCP musical toolkit and tool contracts | Evaluation tools | pending |
| MG-193 | MCP musical toolkit and tool contracts | Evolution tools | pending |
| MG-194 | MCP musical toolkit and tool contracts | Transactional edit tools | pending |
| MG-195 | MCP musical toolkit and tool contracts | Audio and export tools | pending |
| MG-196 | MCP musical toolkit and tool contracts | MCP permissions | pending |
| MG-197 | MCP musical toolkit and tool contracts | MCP resources and prompts | pending |
| MG-198 | MCP musical toolkit and tool contracts | MCP host configuration | pending |
| MG-199 | MCP musical toolkit and tool contracts | Tool fuzz and quotas | pending |
| MG-200 | MCP musical toolkit and tool contracts | Tool count target | pending |
| MG-201 | MCP musical toolkit and tool contracts | MCP end-to-end | pending |
| MG-202 | Composer orchestration and iterative musical intelligence | Composition state | pending |
| MG-203 | Composer orchestration and iterative musical intelligence | Lead composer | pending |
| MG-204 | Composer orchestration and iterative musical intelligence | Music theorist role | pending |
| MG-205 | Composer orchestration and iterative musical intelligence | Melody specialist | pending |
| MG-206 | Composer orchestration and iterative musical intelligence | Harmony specialist | pending |
| MG-207 | Composer orchestration and iterative musical intelligence | Rhythm specialist | pending |
| MG-208 | Composer orchestration and iterative musical intelligence | Bass specialist | pending |
| MG-209 | Composer orchestration and iterative musical intelligence | Percussion specialist | pending |
| MG-210 | Composer orchestration and iterative musical intelligence | Counterpoint specialist | pending |
| MG-211 | Composer orchestration and iterative musical intelligence | Orchestrator role | pending |
| MG-212 | Composer orchestration and iterative musical intelligence | Expression specialist | pending |
| MG-213 | Composer orchestration and iterative musical intelligence | Transition specialist | pending |
| MG-214 | Composer orchestration and iterative musical intelligence | Form specialist | pending |
| MG-215 | Composer orchestration and iterative musical intelligence | Genre specialist | pending |
| MG-216 | Composer orchestration and iterative musical intelligence | Independent critic | pending |
| MG-217 | Composer orchestration and iterative musical intelligence | Revision specialist | pending |
| MG-218 | Composer orchestration and iterative musical intelligence | Agent coordination | pending |
| MG-219 | Composer orchestration and iterative musical intelligence | Critique iteration | pending |
| MG-220 | Composer orchestration and iterative musical intelligence | Context compression | pending |
| MG-221 | Composer orchestration and iterative musical intelligence | Composer session UI | pending |
| MG-222 | New generation strategies: melody, harmony and rhythm | Constrained melody search | pending |
| MG-223 | New generation strategies: melody, harmony and rhythm | Motivic transformation library | pending |
| MG-224 | New generation strategies: melody, harmony and rhythm | Phrase architecture | pending |
| MG-225 | New generation strategies: melody, harmony and rhythm | Melodic expectation | pending |
| MG-226 | New generation strategies: melody, harmony and rhythm | Voice-leading optimization | pending |
| MG-227 | New generation strategies: melody, harmony and rhythm | Harmonic progressions | pending |
| MG-228 | New generation strategies: melody, harmony and rhythm | Tonal motion | pending |
| MG-229 | New generation strategies: melody, harmony and rhythm | Counterpoint expansion | pending |
| MG-230 | New generation strategies: melody, harmony and rhythm | Canonic and fugal forms | pending |
| MG-231 | New generation strategies: melody, harmony and rhythm | Rhythm grammar | pending |
| MG-232 | New generation strategies: melody, harmony and rhythm | Groove algorithms | pending |
| MG-233 | New generation strategies: melody, harmony and rhythm | Percussion composition | pending |
| MG-234 | New generation strategies: melody, harmony and rhythm | Bass interaction | pending |
| MG-235 | New generation strategies: melody, harmony and rhythm | Accompaniment textures | pending |
| MG-236 | New generation strategies: melody, harmony and rhythm | Arpeggio extensions | pending |
| MG-237 | New generation strategies: math, arrangement and expressive production | Integer sequence research | pending |
| MG-238 | New generation strategies: math, arrangement and expressive production | Dynamical systems research | pending |
| MG-239 | New generation strategies: math, arrangement and expressive production | Reaction-diffusion and automata | pending |
| MG-240 | New generation strategies: math, arrangement and expressive production | Graph-based composition | pending |
| MG-241 | New generation strategies: math, arrangement and expressive production | Stochastic phrase design | pending |
| MG-242 | New generation strategies: math, arrangement and expressive production | Spectral and acoustic mappings | pending |
| MG-243 | New generation strategies: math, arrangement and expressive production | Minimalism and phase | pending |
| MG-244 | New generation strategies: math, arrangement and expressive production | Algorithmic form | pending |
| MG-245 | New generation strategies: math, arrangement and expressive production | Narrative energy planning | pending |
| MG-246 | New generation strategies: math, arrangement and expressive production | Orchestration textures | pending |
| MG-247 | New generation strategies: math, arrangement and expressive production | Instrument idioms | pending |
| MG-248 | New generation strategies: math, arrangement and expressive production | Expression generation | pending |
| MG-249 | New generation strategies: math, arrangement and expressive production | Transition generation | pending |
| MG-250 | New generation strategies: math, arrangement and expressive production | Genre profiles | pending |
| MG-251 | New generation strategies: math, arrangement and expressive production | Arrangement template catalog | pending |
| MG-252 | New generation strategies: math, arrangement and expressive production | Catalog integration | pending |
| MG-253 | New generation strategies: math, arrangement and expressive production | Multi-seed semantic diversity | pending |
| MG-254 | New generation strategies: math, arrangement and expressive production | Advanced generator composition | pending |
| MG-255 | New generation strategies: math, arrangement and expressive production | Generator discovery lab | pending |
| MG-256 | New generation strategies: math, arrangement and expressive production | Generator UX | pending |
| MG-257 | Evaluation research and metric implementation | Metric baseline audit | pending |
| MG-258 | Evaluation research and metric implementation | Pitch statistics | pending |
| MG-259 | Evaluation research and metric implementation | Interval descriptors | pending |
| MG-260 | Evaluation research and metric implementation | Harmonic descriptors | pending |
| MG-261 | Evaluation research and metric implementation | Voice-leading descriptors | pending |
| MG-262 | Evaluation research and metric implementation | Tonal tension descriptors | pending |
| MG-263 | Evaluation research and metric implementation | Rhythmic descriptors | pending |
| MG-264 | Evaluation research and metric implementation | Cross-track groove descriptors | pending |
| MG-265 | Evaluation research and metric implementation | Texture descriptors | pending |
| MG-266 | Evaluation research and metric implementation | Form and recurrence metrics | pending |
| MG-267 | Evaluation research and metric implementation | Development metrics | pending |
| MG-268 | Evaluation research and metric implementation | Expressive descriptors | pending |
| MG-269 | Evaluation research and metric implementation | Audio preview descriptors | pending |
| MG-270 | Evaluation research and metric implementation | Originality and diversity | pending |
| MG-271 | Evaluation research and metric implementation | Prompt and structure adherence | pending |
| MG-272 | Evaluation research and metric implementation | Metric localization | pending |
| MG-273 | Evaluation research and metric implementation | Metric calibration | pending |
| MG-274 | Evaluation research and metric implementation | Multiobjective ranking | pending |
| MG-275 | Evaluation research and metric implementation | Metric catalog target | pending |
| MG-276 | Evaluation research and metric implementation | Evaluation visualization | pending |
| MG-277 | Evolution, human evaluation and musical research | Mutation catalog | pending |
| MG-278 | Evolution, human evaluation and musical research | Crossover catalog | pending |
| MG-279 | Evolution, human evaluation and musical research | Diversity search | pending |
| MG-280 | Evolution, human evaluation and musical research | Local refinement | pending |
| MG-281 | Evolution, human evaluation and musical research | Critic-guided evolution | pending |
| MG-282 | Evolution, human evaluation and musical research | Campaign improvements | pending |
| MG-283 | Evolution, human evaluation and musical research | Preference modeling | pending |
| MG-284 | Evolution, human evaluation and musical research | Blind listening protocol | pending |
| MG-285 | Evolution, human evaluation and musical research | Human evaluation study | pending |
| MG-286 | Evolution, human evaluation and musical research | Comparative benchmark | pending |
| MG-287 | Evolution, human evaluation and musical research | Metric validity study | pending |
| MG-288 | Evolution, human evaluation and musical research | Musical regression library | pending |
| MG-289 | Evolution, human evaluation and musical research | Performance profiling | pending |
| MG-290 | Evolution, human evaluation and musical research | Research iteration | pending |
| MG-291 | Evolution, human evaluation and musical research | Quality release gate | pending |
| MG-292 | Studio, rendering and release integration | Provider studio UX | pending |
| MG-293 | Studio, rendering and release integration | Composer workbench | pending |
| MG-294 | Studio, rendering and release integration | Instrument preview | pending |
| MG-295 | Studio, rendering and release integration | MIDI production enhancements | pending |
| MG-296 | Studio, rendering and release integration | VisualCore/projectM interchange | pending |
| MG-297 | Studio, rendering and release integration | Offline release regression | pending |
| MG-298 | Studio, rendering and release integration | Cloud integration regression | pending |
| MG-299 | Studio, rendering and release integration | Packaging and licensing | pending |
| MG-300 | Studio, rendering and release integration | Documentation and sample compositions | pending |
| MG-301 | Studio, rendering and release integration | Final reconciliation | pending |

## 6. Expanded SpecKit feature definitions and executable prompts

### Phase — Baseline, scope migration and governance

#### MG-137 — Baseline evidence reconciliation

**Dependency:** MG-136. **Spec slug:** mg-137-baseline-evidence-reconciliation. **Scope:** Audit 132 passed and four blocked original gates, preserve all evidence and archive legacy plan. **Acceptance:** Native regression, old 136 entries unchanged, exact active IDs and owner holds reported.

```text
/speckit-specify MG-137 Baseline evidence reconciliation: Audit 132 passed and four blocked original gates, preserve all evidence and archive legacy plan. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Native regression, old 136 entries unchanged, exact active IDs and owner holds reported. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-137: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Baseline evidence reconciliation; clarify how to demonstrate Native regression, old 136 entries unchanged, exact active IDs and owner holds reported. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-137: Inspect relevant existing modules and research register; design Audit 132 passed and four blocked original gates, preserve all evidence and archive legacy plan using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Native regression, old 136 entries unchanged, exact active IDs and owner holds reported.
/speckit-checklist MG-137: Audit completeness and testability of Baseline evidence reconciliation, especially Native regression, old 136 entries unchanged, exact active IDs and owner holds reported; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-137: Produce ordered test-first tasks for Audit 132 passed and four blocked original gates, preserve all evidence and archive legacy plan; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Native regression, old 136 entries unchanged, exact active IDs and owner holds reported. Map each task to requirements.
/speckit-analyze MG-137: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Native regression, old 136 entries unchanged, exact active IDs and owner holds reported. Resolve high-severity gaps before implementation.
/speckit-implement MG-137: Execute scoped tasks for Audit 132 passed and four blocked original gates, preserve all evidence and archive legacy plan. Prove Native regression, old 136 entries unchanged, exact active IDs and owner holds reported; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-137: If installed, review all Baseline evidence reconciliation requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Native regression, old 136 entries unchanged, exact active IDs and owner holds reported.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-138 — Remove specialized neural model scope

**Dependency:** MG-137. **Spec slug:** mg-138-remove-specialized-neural-model-scope. **Scope:** Remove active MIDI-LLM, Text2midi, MIDI-GPT, Anticipatory and Magenta candidates and tokenizer/training paths; preserve historical specs and logs. **Acceptance:** No active neural model dependency, no download, old passes not misrepresented; legacy compatibility tested.

```text
/speckit-specify MG-138 Remove specialized neural model scope: Remove active MIDI-LLM, Text2midi, MIDI-GPT, Anticipatory and Magenta candidates and tokenizer/training paths; preserve historical specs and logs. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No active neural model dependency, no download, old passes not misrepresented; legacy compatibility tested. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-138: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Remove specialized neural model scope; clarify how to demonstrate No active neural model dependency, no download, old passes not misrepresented; legacy compatibility tested. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-138: Inspect relevant existing modules and research register; design Remove active MIDI-LLM, Text2midi, MIDI-GPT, Anticipatory and Magenta candidates and tokenizer/training paths; preserve historical specs and logs using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No active neural model dependency, no download, old passes not misrepresented; legacy compatibility tested.
/speckit-checklist MG-138: Audit completeness and testability of Remove specialized neural model scope, especially No active neural model dependency, no download, old passes not misrepresented; legacy compatibility tested; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-138: Produce ordered test-first tasks for Remove active MIDI-LLM, Text2midi, MIDI-GPT, Anticipatory and Magenta candidates and tokenizer/training paths; preserve historical specs and logs; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No active neural model dependency, no download, old passes not misrepresented; legacy compatibility tested. Map each task to requirements.
/speckit-analyze MG-138: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No active neural model dependency, no download, old passes not misrepresented; legacy compatibility tested. Resolve high-severity gaps before implementation.
/speckit-implement MG-138: Execute scoped tasks for Remove active MIDI-LLM, Text2midi, MIDI-GPT, Anticipatory and Magenta candidates and tokenizer/training paths; preserve historical specs and logs. Prove No active neural model dependency, no download, old passes not misrepresented; legacy compatibility tested; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-138: If installed, review all Remove specialized neural model scope requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No active neural model dependency, no download, old passes not misrepresented; legacy compatibility tested.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-139 — Provider networking policy

**Dependency:** MG-138. **Spec slug:** mg-139-provider-networking-policy. **Scope:** Replace loopback-only runtime rule with opt-in explicit HTTPS provider allowlist and loopback support; update all policy/tests/help. **Acceptance:** Offline mode makes zero network calls; remote HTTPS policy and refusal paths tested.

```text
/speckit-specify MG-139 Provider networking policy: Replace loopback-only runtime rule with opt-in explicit HTTPS provider allowlist and loopback support; update all policy/tests/help. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Offline mode makes zero network calls; remote HTTPS policy and refusal paths tested. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-139: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Provider networking policy; clarify how to demonstrate Offline mode makes zero network calls; remote HTTPS policy and refusal paths tested. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-139: Inspect relevant existing modules and research register; design Replace loopback-only runtime rule with opt-in explicit HTTPS provider allowlist and loopback support; update all policy/tests/help using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Offline mode makes zero network calls; remote HTTPS policy and refusal paths tested.
/speckit-checklist MG-139: Audit completeness and testability of Provider networking policy, especially Offline mode makes zero network calls; remote HTTPS policy and refusal paths tested; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-139: Produce ordered test-first tasks for Replace loopback-only runtime rule with opt-in explicit HTTPS provider allowlist and loopback support; update all policy/tests/help; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Offline mode makes zero network calls; remote HTTPS policy and refusal paths tested. Map each task to requirements.
/speckit-analyze MG-139: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Offline mode makes zero network calls; remote HTTPS policy and refusal paths tested. Resolve high-severity gaps before implementation.
/speckit-implement MG-139: Execute scoped tasks for Replace loopback-only runtime rule with opt-in explicit HTTPS provider allowlist and loopback support; update all policy/tests/help. Prove Offline mode makes zero network calls; remote HTTPS policy and refusal paths tested; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-139: If installed, review all Provider networking policy requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Offline mode makes zero network calls; remote HTTPS policy and refusal paths tested.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-140 — Research intake and source registry

**Dependency:** MG-139. **Spec slug:** mg-140-research-intake-and-source-registry. **Scope:** Deep web research primary music theory, MIR, algorithmic composition, prior art, legal status and official API specs; map every new feature to evidence. **Acceptance:** At least 40 reviewed primary/authoritative references with DOI/URL, access date, limitations, provenance and actionable decisions; no invented citations.

```text
/speckit-specify MG-140 Research intake and source registry: Deep web research primary music theory, MIR, algorithmic composition, prior art, legal status and official API specs; map every new feature to evidence. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: At least 40 reviewed primary/authoritative references with DOI/URL, access date, limitations, provenance and actionable decisions; no invented citations. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-140: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Research intake and source registry; clarify how to demonstrate At least 40 reviewed primary/authoritative references with DOI/URL, access date, limitations, provenance and actionable decisions; no invented citations. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-140: Inspect relevant existing modules and research register; design Deep web research primary music theory, MIR, algorithmic composition, prior art, legal status and official API specs; map every new feature to evidence using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate At least 40 reviewed primary/authoritative references with DOI/URL, access date, limitations, provenance and actionable decisions; no invented citations.
/speckit-checklist MG-140: Audit completeness and testability of Research intake and source registry, especially At least 40 reviewed primary/authoritative references with DOI/URL, access date, limitations, provenance and actionable decisions; no invented citations; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-140: Produce ordered test-first tasks for Deep web research primary music theory, MIR, algorithmic composition, prior art, legal status and official API specs; map every new feature to evidence; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for At least 40 reviewed primary/authoritative references with DOI/URL, access date, limitations, provenance and actionable decisions; no invented citations. Map each task to requirements.
/speckit-analyze MG-140: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for At least 40 reviewed primary/authoritative references with DOI/URL, access date, limitations, provenance and actionable decisions; no invented citations. Resolve high-severity gaps before implementation.
/speckit-implement MG-140: Execute scoped tasks for Deep web research primary music theory, MIR, algorithmic composition, prior art, legal status and official API specs; map every new feature to evidence. Prove At least 40 reviewed primary/authoritative references with DOI/URL, access date, limitations, provenance and actionable decisions; no invented citations; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-140: If installed, review all Research intake and source registry requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains At least 40 reviewed primary/authoritative references with DOI/URL, access date, limitations, provenance and actionable decisions; no invented citations.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-141 — Musical benchmark baseline

**Dependency:** MG-140. **Spec slug:** mg-141-musical-benchmark-baseline. **Scope:** Freeze existing 118 strategies, 39 metrics, ten presets, reference song, scores and output hash fixtures; audit duplicated semantics. **Acceptance:** Publish reproducible baseline data and classify metrics, meaningful variants and known gaps without changing historical outputs.

```text
/speckit-specify MG-141 Musical benchmark baseline: Freeze existing 118 strategies, 39 metrics, ten presets, reference song, scores and output hash fixtures; audit duplicated semantics. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Publish reproducible baseline data and classify metrics, meaningful variants and known gaps without changing historical outputs. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-141: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Musical benchmark baseline; clarify how to demonstrate Publish reproducible baseline data and classify metrics, meaningful variants and known gaps without changing historical outputs. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-141: Inspect relevant existing modules and research register; design Freeze existing 118 strategies, 39 metrics, ten presets, reference song, scores and output hash fixtures; audit duplicated semantics using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Publish reproducible baseline data and classify metrics, meaningful variants and known gaps without changing historical outputs.
/speckit-checklist MG-141: Audit completeness and testability of Musical benchmark baseline, especially Publish reproducible baseline data and classify metrics, meaningful variants and known gaps without changing historical outputs; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-141: Produce ordered test-first tasks for Freeze existing 118 strategies, 39 metrics, ten presets, reference song, scores and output hash fixtures; audit duplicated semantics; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Publish reproducible baseline data and classify metrics, meaningful variants and known gaps without changing historical outputs. Map each task to requirements.
/speckit-analyze MG-141: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Publish reproducible baseline data and classify metrics, meaningful variants and known gaps without changing historical outputs. Resolve high-severity gaps before implementation.
/speckit-implement MG-141: Execute scoped tasks for Freeze existing 118 strategies, 39 metrics, ten presets, reference song, scores and output hash fixtures; audit duplicated semantics. Prove Publish reproducible baseline data and classify metrics, meaningful variants and known gaps without changing historical outputs; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-141: If installed, review all Musical benchmark baseline requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Publish reproducible baseline data and classify metrics, meaningful variants and known gaps without changing historical outputs.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-142 — CI and XSD closure

**Dependency:** MG-141. **Spec slug:** mg-142-ci-and-xsd-closure. **Scope:** Inspect current Actions and official MusicXML XSD rights; run CI and schema validation if permitted. **Acceptance:** Actual workflow and XSD evidence or precise external blocker, no fabricated pass.

```text
/speckit-specify MG-142 CI and XSD closure: Inspect current Actions and official MusicXML XSD rights; run CI and schema validation if permitted. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Actual workflow and XSD evidence or precise external blocker, no fabricated pass. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-142: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for CI and XSD closure; clarify how to demonstrate Actual workflow and XSD evidence or precise external blocker, no fabricated pass. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-142: Inspect relevant existing modules and research register; design Inspect current Actions and official MusicXML XSD rights; run CI and schema validation if permitted using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Actual workflow and XSD evidence or precise external blocker, no fabricated pass.
/speckit-checklist MG-142: Audit completeness and testability of CI and XSD closure, especially Actual workflow and XSD evidence or precise external blocker, no fabricated pass; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-142: Produce ordered test-first tasks for Inspect current Actions and official MusicXML XSD rights; run CI and schema validation if permitted; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Actual workflow and XSD evidence or precise external blocker, no fabricated pass. Map each task to requirements.
/speckit-analyze MG-142: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Actual workflow and XSD evidence or precise external blocker, no fabricated pass. Resolve high-severity gaps before implementation.
/speckit-implement MG-142: Execute scoped tasks for Inspect current Actions and official MusicXML XSD rights; run CI and schema validation if permitted. Prove Actual workflow and XSD evidence or precise external blocker, no fabricated pass; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-142: If installed, review all CI and XSD closure requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Actual workflow and XSD evidence or precise external blocker, no fabricated pass.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. **Separate real-validation:** real CI and MusicXML validation. 

#### MG-143 — Revised architecture contracts

**Dependency:** MG-142. **Spec slug:** mg-143-revised-architecture-contracts. **Scope:** Specify native core, MGL, orchestration, tool service, provider transport, studio and CLI dependency boundaries. **Acceptance:** Core remains Qt/network-free; architecture dependency tests and ADRs pass.

```text
/speckit-specify MG-143 Revised architecture contracts: Specify native core, MGL, orchestration, tool service, provider transport, studio and CLI dependency boundaries. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Core remains Qt/network-free; architecture dependency tests and ADRs pass. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-143: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Revised architecture contracts; clarify how to demonstrate Core remains Qt/network-free; architecture dependency tests and ADRs pass. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-143: Inspect relevant existing modules and research register; design Specify native core, MGL, orchestration, tool service, provider transport, studio and CLI dependency boundaries using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Core remains Qt/network-free; architecture dependency tests and ADRs pass.
/speckit-checklist MG-143: Audit completeness and testability of Revised architecture contracts, especially Core remains Qt/network-free; architecture dependency tests and ADRs pass; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-143: Produce ordered test-first tasks for Specify native core, MGL, orchestration, tool service, provider transport, studio and CLI dependency boundaries; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Core remains Qt/network-free; architecture dependency tests and ADRs pass. Map each task to requirements.
/speckit-analyze MG-143: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Core remains Qt/network-free; architecture dependency tests and ADRs pass. Resolve high-severity gaps before implementation.
/speckit-implement MG-143: Execute scoped tasks for Specify native core, MGL, orchestration, tool service, provider transport, studio and CLI dependency boundaries. Prove Core remains Qt/network-free; architecture dependency tests and ADRs pass; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-143: If installed, review all Revised architecture contracts requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Core remains Qt/network-free; architecture dependency tests and ADRs pass.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-144 — Security threat model

**Dependency:** MG-143. **Spec slug:** mg-144-security-threat-model. **Scope:** Model untrusted prompts, tool responses, provider redirects, secrets, local filesystem and hostile extensions. **Acceptance:** Threat register and mitigations tested; no unrestricted shell/file/network tools.

```text
/speckit-specify MG-144 Security threat model: Model untrusted prompts, tool responses, provider redirects, secrets, local filesystem and hostile extensions. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Threat register and mitigations tested; no unrestricted shell/file/network tools. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-144: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Security threat model; clarify how to demonstrate Threat register and mitigations tested; no unrestricted shell/file/network tools. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-144: Inspect relevant existing modules and research register; design Model untrusted prompts, tool responses, provider redirects, secrets, local filesystem and hostile extensions using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Threat register and mitigations tested; no unrestricted shell/file/network tools.
/speckit-checklist MG-144: Audit completeness and testability of Security threat model, especially Threat register and mitigations tested; no unrestricted shell/file/network tools; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-144: Produce ordered test-first tasks for Model untrusted prompts, tool responses, provider redirects, secrets, local filesystem and hostile extensions; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Threat register and mitigations tested; no unrestricted shell/file/network tools. Map each task to requirements.
/speckit-analyze MG-144: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Threat register and mitigations tested; no unrestricted shell/file/network tools. Resolve high-severity gaps before implementation.
/speckit-implement MG-144: Execute scoped tasks for Model untrusted prompts, tool responses, provider redirects, secrets, local filesystem and hostile extensions. Prove Threat register and mitigations tested; no unrestricted shell/file/network tools; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-144: If installed, review all Security threat model requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Threat register and mitigations tested; no unrestricted shell/file/network tools.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-145 — Experimental protocol

**Dependency:** MG-144. **Spec slug:** mg-145-experimental-protocol. **Scope:** Define original seed prompts, holdout set, baselines, ablations, blinded listening and statistical analysis before tuning. **Acceptance:** Versioned preregistration, reproducibility manifest and separate human evidence.

```text
/speckit-specify MG-145 Experimental protocol: Define original seed prompts, holdout set, baselines, ablations, blinded listening and statistical analysis before tuning. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Versioned preregistration, reproducibility manifest and separate human evidence. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-145: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Experimental protocol; clarify how to demonstrate Versioned preregistration, reproducibility manifest and separate human evidence. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-145: Inspect relevant existing modules and research register; design Define original seed prompts, holdout set, baselines, ablations, blinded listening and statistical analysis before tuning using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Versioned preregistration, reproducibility manifest and separate human evidence.
/speckit-checklist MG-145: Audit completeness and testability of Experimental protocol, especially Versioned preregistration, reproducibility manifest and separate human evidence; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-145: Produce ordered test-first tasks for Define original seed prompts, holdout set, baselines, ablations, blinded listening and statistical analysis before tuning; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Versioned preregistration, reproducibility manifest and separate human evidence. Map each task to requirements.
/speckit-analyze MG-145: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Versioned preregistration, reproducibility manifest and separate human evidence. Resolve high-severity gaps before implementation.
/speckit-implement MG-145: Execute scoped tasks for Define original seed prompts, holdout set, baselines, ablations, blinded listening and statistical analysis before tuning. Prove Versioned preregistration, reproducibility manifest and separate human evidence; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-145: If installed, review all Experimental protocol requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Versioned preregistration, reproducibility manifest and separate human evidence.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-146 — Roadmap gate audit

**Dependency:** MG-145. **Spec slug:** mg-146-roadmap-gate-audit. **Scope:** Validate new feature specs, active scope, dependency chain, historical references and owner review. **Acceptance:** Ledger validation rejects removed IDs, stale evidence and fabricated passes.

```text
/speckit-specify MG-146 Roadmap gate audit: Validate new feature specs, active scope, dependency chain, historical references and owner review. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Ledger validation rejects removed IDs, stale evidence and fabricated passes. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-146: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Roadmap gate audit; clarify how to demonstrate Ledger validation rejects removed IDs, stale evidence and fabricated passes. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-146: Inspect relevant existing modules and research register; design Validate new feature specs, active scope, dependency chain, historical references and owner review using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Ledger validation rejects removed IDs, stale evidence and fabricated passes.
/speckit-checklist MG-146: Audit completeness and testability of Roadmap gate audit, especially Ledger validation rejects removed IDs, stale evidence and fabricated passes; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-146: Produce ordered test-first tasks for Validate new feature specs, active scope, dependency chain, historical references and owner review; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Ledger validation rejects removed IDs, stale evidence and fabricated passes. Map each task to requirements.
/speckit-analyze MG-146: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Ledger validation rejects removed IDs, stale evidence and fabricated passes. Resolve high-severity gaps before implementation.
/speckit-implement MG-146: Execute scoped tasks for Validate new feature specs, active scope, dependency chain, historical references and owner review. Prove Ledger validation rejects removed IDs, stale evidence and fabricated passes; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-146: If installed, review all Roadmap gate audit requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Ledger validation rejects removed IDs, stale evidence and fabricated passes.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

### Phase — MGL and canonical musical language

#### MG-147 — MGL design contract

**Dependency:** MG-146. **Spec slug:** mg-147-mgl-design-contract. **Scope:** Define versioned JSON AST as authoritative music intermediate representation and optional readable text syntax. **Acceptance:** Schema fixtures validate; no second competing canonical score model.

```text
/speckit-specify MG-147 MGL design contract: Define versioned JSON AST as authoritative music intermediate representation and optional readable text syntax. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Schema fixtures validate; no second competing canonical score model. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-147: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MGL design contract; clarify how to demonstrate Schema fixtures validate; no second competing canonical score model. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-147: Inspect relevant existing modules and research register; design Define versioned JSON AST as authoritative music intermediate representation and optional readable text syntax using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Schema fixtures validate; no second competing canonical score model.
/speckit-checklist MG-147: Audit completeness and testability of MGL design contract, especially Schema fixtures validate; no second competing canonical score model; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-147: Produce ordered test-first tasks for Define versioned JSON AST as authoritative music intermediate representation and optional readable text syntax; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Schema fixtures validate; no second competing canonical score model. Map each task to requirements.
/speckit-analyze MG-147: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Schema fixtures validate; no second competing canonical score model. Resolve high-severity gaps before implementation.
/speckit-implement MG-147: Execute scoped tasks for Define versioned JSON AST as authoritative music intermediate representation and optional readable text syntax. Prove Schema fixtures validate; no second competing canonical score model; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-147: If installed, review all MGL design contract requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Schema fixtures validate; no second competing canonical score model.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-148 — Lexical grammar

**Dependency:** MG-147. **Spec slug:** mg-148-lexical-grammar. **Scope:** Specify tokens, identifiers, quoted strings, comments, units, rational durations and error locations. **Acceptance:** Golden lexical cases, malformed input and resource caps.

```text
/speckit-specify MG-148 Lexical grammar: Specify tokens, identifiers, quoted strings, comments, units, rational durations and error locations. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Golden lexical cases, malformed input and resource caps. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-148: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Lexical grammar; clarify how to demonstrate Golden lexical cases, malformed input and resource caps. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-148: Inspect relevant existing modules and research register; design Specify tokens, identifiers, quoted strings, comments, units, rational durations and error locations using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Golden lexical cases, malformed input and resource caps.
/speckit-checklist MG-148: Audit completeness and testability of Lexical grammar, especially Golden lexical cases, malformed input and resource caps; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-148: Produce ordered test-first tasks for Specify tokens, identifiers, quoted strings, comments, units, rational durations and error locations; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Golden lexical cases, malformed input and resource caps. Map each task to requirements.
/speckit-analyze MG-148: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Golden lexical cases, malformed input and resource caps. Resolve high-severity gaps before implementation.
/speckit-implement MG-148: Execute scoped tasks for Specify tokens, identifiers, quoted strings, comments, units, rational durations and error locations. Prove Golden lexical cases, malformed input and resource caps; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-148: If installed, review all Lexical grammar requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Golden lexical cases, malformed input and resource caps.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-149 — Parser and AST

**Dependency:** MG-148. **Spec slug:** mg-149-parser-and-ast. **Scope:** Implement recursive descent or audited bounded parser for song, track, section, theme, harmony and engine statements. **Acceptance:** Roundtrip canonical AST; malformed/deep input refused.

```text
/speckit-specify MG-149 Parser and AST: Implement recursive descent or audited bounded parser for song, track, section, theme, harmony and engine statements. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Roundtrip canonical AST; malformed/deep input refused. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-149: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Parser and AST; clarify how to demonstrate Roundtrip canonical AST; malformed/deep input refused. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-149: Inspect relevant existing modules and research register; design Implement recursive descent or audited bounded parser for song, track, section, theme, harmony and engine statements using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Roundtrip canonical AST; malformed/deep input refused.
/speckit-checklist MG-149: Audit completeness and testability of Parser and AST, especially Roundtrip canonical AST; malformed/deep input refused; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-149: Produce ordered test-first tasks for Implement recursive descent or audited bounded parser for song, track, section, theme, harmony and engine statements; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Roundtrip canonical AST; malformed/deep input refused. Map each task to requirements.
/speckit-analyze MG-149: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Roundtrip canonical AST; malformed/deep input refused. Resolve high-severity gaps before implementation.
/speckit-implement MG-149: Execute scoped tasks for Implement recursive descent or audited bounded parser for song, track, section, theme, harmony and engine statements. Prove Roundtrip canonical AST; malformed/deep input refused; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-149: If installed, review all Parser and AST requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Roundtrip canonical AST; malformed/deep input refused.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-150 — Semantic validation

**Dependency:** MG-149. **Spec slug:** mg-150-semantic-validation. **Scope:** Resolve names, ranges, meter, keys, chords, references and engine parameter contracts. **Acceptance:** Unknown reference, contradictory constraints and cyclic dependency diagnostics.

```text
/speckit-specify MG-150 Semantic validation: Resolve names, ranges, meter, keys, chords, references and engine parameter contracts. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Unknown reference, contradictory constraints and cyclic dependency diagnostics. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-150: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Semantic validation; clarify how to demonstrate Unknown reference, contradictory constraints and cyclic dependency diagnostics. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-150: Inspect relevant existing modules and research register; design Resolve names, ranges, meter, keys, chords, references and engine parameter contracts using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Unknown reference, contradictory constraints and cyclic dependency diagnostics.
/speckit-checklist MG-150: Audit completeness and testability of Semantic validation, especially Unknown reference, contradictory constraints and cyclic dependency diagnostics; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-150: Produce ordered test-first tasks for Resolve names, ranges, meter, keys, chords, references and engine parameter contracts; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Unknown reference, contradictory constraints and cyclic dependency diagnostics. Map each task to requirements.
/speckit-analyze MG-150: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Unknown reference, contradictory constraints and cyclic dependency diagnostics. Resolve high-severity gaps before implementation.
/speckit-implement MG-150: Execute scoped tasks for Resolve names, ranges, meter, keys, chords, references and engine parameter contracts. Prove Unknown reference, contradictory constraints and cyclic dependency diagnostics; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-150: If installed, review all Semantic validation requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Unknown reference, contradictory constraints and cyclic dependency diagnostics.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-151 — Time and duration

**Dependency:** MG-150. **Spec slug:** mg-151-time-and-duration. **Scope:** Represent bar-relative beat positions, PPQ, pickups, variable tempo/meter and tuplets. **Acceptance:** Exact integer tick conversion and roundtrip against canonical score.

```text
/speckit-specify MG-151 Time and duration: Represent bar-relative beat positions, PPQ, pickups, variable tempo/meter and tuplets. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Exact integer tick conversion and roundtrip against canonical score. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-151: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Time and duration; clarify how to demonstrate Exact integer tick conversion and roundtrip against canonical score. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-151: Inspect relevant existing modules and research register; design Represent bar-relative beat positions, PPQ, pickups, variable tempo/meter and tuplets using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Exact integer tick conversion and roundtrip against canonical score.
/speckit-checklist MG-151: Audit completeness and testability of Time and duration, especially Exact integer tick conversion and roundtrip against canonical score; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-151: Produce ordered test-first tasks for Represent bar-relative beat positions, PPQ, pickups, variable tempo/meter and tuplets; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Exact integer tick conversion and roundtrip against canonical score. Map each task to requirements.
/speckit-analyze MG-151: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Exact integer tick conversion and roundtrip against canonical score. Resolve high-severity gaps before implementation.
/speckit-implement MG-151: Execute scoped tasks for Represent bar-relative beat positions, PPQ, pickups, variable tempo/meter and tuplets. Prove Exact integer tick conversion and roundtrip against canonical score; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-151: If installed, review all Time and duration requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Exact integer tick conversion and roundtrip against canonical score.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-152 — Harmony language

**Dependency:** MG-151. **Spec slug:** mg-152-harmony-language. **Scope:** Express roman numerals, absolute chords, voicings, cadence goals, modulations and locked segments. **Acceptance:** Transposed/mixed meter fixtures preserve intent and lock boundaries.

```text
/speckit-specify MG-152 Harmony language: Express roman numerals, absolute chords, voicings, cadence goals, modulations and locked segments. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Transposed/mixed meter fixtures preserve intent and lock boundaries. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-152: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Harmony language; clarify how to demonstrate Transposed/mixed meter fixtures preserve intent and lock boundaries. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-152: Inspect relevant existing modules and research register; design Express roman numerals, absolute chords, voicings, cadence goals, modulations and locked segments using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Transposed/mixed meter fixtures preserve intent and lock boundaries.
/speckit-checklist MG-152: Audit completeness and testability of Harmony language, especially Transposed/mixed meter fixtures preserve intent and lock boundaries; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-152: Produce ordered test-first tasks for Express roman numerals, absolute chords, voicings, cadence goals, modulations and locked segments; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Transposed/mixed meter fixtures preserve intent and lock boundaries. Map each task to requirements.
/speckit-analyze MG-152: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Transposed/mixed meter fixtures preserve intent and lock boundaries. Resolve high-severity gaps before implementation.
/speckit-implement MG-152: Execute scoped tasks for Express roman numerals, absolute chords, voicings, cadence goals, modulations and locked segments. Prove Transposed/mixed meter fixtures preserve intent and lock boundaries; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-152: If installed, review all Harmony language requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Transposed/mixed meter fixtures preserve intent and lock boundaries.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-153 — Motif language

**Dependency:** MG-152. **Spec slug:** mg-153-motif-language. **Scope:** Express pitch/interval/rest/duration motif, transform, phrase and recurrence references. **Acceptance:** Stable motif identity and exact transforms; circular references refused.

```text
/speckit-specify MG-153 Motif language: Express pitch/interval/rest/duration motif, transform, phrase and recurrence references. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Stable motif identity and exact transforms; circular references refused. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-153: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Motif language; clarify how to demonstrate Stable motif identity and exact transforms; circular references refused. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-153: Inspect relevant existing modules and research register; design Express pitch/interval/rest/duration motif, transform, phrase and recurrence references using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Stable motif identity and exact transforms; circular references refused.
/speckit-checklist MG-153: Audit completeness and testability of Motif language, especially Stable motif identity and exact transforms; circular references refused; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-153: Produce ordered test-first tasks for Express pitch/interval/rest/duration motif, transform, phrase and recurrence references; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Stable motif identity and exact transforms; circular references refused. Map each task to requirements.
/speckit-analyze MG-153: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Stable motif identity and exact transforms; circular references refused. Resolve high-severity gaps before implementation.
/speckit-implement MG-153: Execute scoped tasks for Express pitch/interval/rest/duration motif, transform, phrase and recurrence references. Prove Stable motif identity and exact transforms; circular references refused; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-153: If installed, review all Motif language requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Stable motif identity and exact transforms; circular references refused.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-154 — Arrangement language

**Dependency:** MG-153. **Spec slug:** mg-154-arrangement-language. **Scope:** Express track roles, instrumentation, energy curves, density and section-specific strategies. **Acceptance:** Five-minute reference plan compiles with seven roles and exact boundaries.

```text
/speckit-specify MG-154 Arrangement language: Express track roles, instrumentation, energy curves, density and section-specific strategies. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five-minute reference plan compiles with seven roles and exact boundaries. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-154: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Arrangement language; clarify how to demonstrate Five-minute reference plan compiles with seven roles and exact boundaries. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-154: Inspect relevant existing modules and research register; design Express track roles, instrumentation, energy curves, density and section-specific strategies using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Five-minute reference plan compiles with seven roles and exact boundaries.
/speckit-checklist MG-154: Audit completeness and testability of Arrangement language, especially Five-minute reference plan compiles with seven roles and exact boundaries; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-154: Produce ordered test-first tasks for Express track roles, instrumentation, energy curves, density and section-specific strategies; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Five-minute reference plan compiles with seven roles and exact boundaries. Map each task to requirements.
/speckit-analyze MG-154: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Five-minute reference plan compiles with seven roles and exact boundaries. Resolve high-severity gaps before implementation.
/speckit-implement MG-154: Execute scoped tasks for Express track roles, instrumentation, energy curves, density and section-specific strategies. Prove Five-minute reference plan compiles with seven roles and exact boundaries; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-154: If installed, review all Arrangement language requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Five-minute reference plan compiles with seven roles and exact boundaries.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-155 — Exact note directives

**Dependency:** MG-154. **Spec slug:** mg-155-exact-note-directives. **Scope:** Allow explicit notes, velocity, articulation, controller and pitch bend patches with bounded regions. **Acceptance:** Valid MIDI and no unintended changes beyond region.

```text
/speckit-specify MG-155 Exact note directives: Allow explicit notes, velocity, articulation, controller and pitch bend patches with bounded regions. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Valid MIDI and no unintended changes beyond region. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-155: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Exact note directives; clarify how to demonstrate Valid MIDI and no unintended changes beyond region. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-155: Inspect relevant existing modules and research register; design Allow explicit notes, velocity, articulation, controller and pitch bend patches with bounded regions using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Valid MIDI and no unintended changes beyond region.
/speckit-checklist MG-155: Audit completeness and testability of Exact note directives, especially Valid MIDI and no unintended changes beyond region; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-155: Produce ordered test-first tasks for Allow explicit notes, velocity, articulation, controller and pitch bend patches with bounded regions; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Valid MIDI and no unintended changes beyond region. Map each task to requirements.
/speckit-analyze MG-155: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Valid MIDI and no unintended changes beyond region. Resolve high-severity gaps before implementation.
/speckit-implement MG-155: Execute scoped tasks for Allow explicit notes, velocity, articulation, controller and pitch bend patches with bounded regions. Prove Valid MIDI and no unintended changes beyond region; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-155: If installed, review all Exact note directives requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Valid MIDI and no unintended changes beyond region.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-156 — Canonical formatter

**Dependency:** MG-155. **Spec slug:** mg-156-canonical-formatter. **Scope:** Implement deterministic JSON and text formatting, comments/metadata policy and version migrations. **Acceptance:** Parse-format-parse equals AST; old versions migrate or refuse.

```text
/speckit-specify MG-156 Canonical formatter: Implement deterministic JSON and text formatting, comments/metadata policy and version migrations. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Parse-format-parse equals AST; old versions migrate or refuse. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-156: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Canonical formatter; clarify how to demonstrate Parse-format-parse equals AST; old versions migrate or refuse. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-156: Inspect relevant existing modules and research register; design Implement deterministic JSON and text formatting, comments/metadata policy and version migrations using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Parse-format-parse equals AST; old versions migrate or refuse.
/speckit-checklist MG-156: Audit completeness and testability of Canonical formatter, especially Parse-format-parse equals AST; old versions migrate or refuse; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-156: Produce ordered test-first tasks for Implement deterministic JSON and text formatting, comments/metadata policy and version migrations; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Parse-format-parse equals AST; old versions migrate or refuse. Map each task to requirements.
/speckit-analyze MG-156: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Parse-format-parse equals AST; old versions migrate or refuse. Resolve high-severity gaps before implementation.
/speckit-implement MG-156: Execute scoped tasks for Implement deterministic JSON and text formatting, comments/metadata policy and version migrations. Prove Parse-format-parse equals AST; old versions migrate or refuse; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-156: If installed, review all Canonical formatter requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Parse-format-parse equals AST; old versions migrate or refuse.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-157 — MGL compiler

**Dependency:** MG-156. **Spec slug:** mg-157-mgl-compiler. **Scope:** Compile validated AST to existing ComposeRequest and canonical Composition with diagnostics and source map. **Acceptance:** No duplicate score data model; same seed canonical MIDI stable.

```text
/speckit-specify MG-157 MGL compiler: Compile validated AST to existing ComposeRequest and canonical Composition with diagnostics and source map. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No duplicate score data model; same seed canonical MIDI stable. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-157: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MGL compiler; clarify how to demonstrate No duplicate score data model; same seed canonical MIDI stable. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-157: Inspect relevant existing modules and research register; design Compile validated AST to existing ComposeRequest and canonical Composition with diagnostics and source map using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No duplicate score data model; same seed canonical MIDI stable.
/speckit-checklist MG-157: Audit completeness and testability of MGL compiler, especially No duplicate score data model; same seed canonical MIDI stable; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-157: Produce ordered test-first tasks for Compile validated AST to existing ComposeRequest and canonical Composition with diagnostics and source map; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No duplicate score data model; same seed canonical MIDI stable. Map each task to requirements.
/speckit-analyze MG-157: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No duplicate score data model; same seed canonical MIDI stable. Resolve high-severity gaps before implementation.
/speckit-implement MG-157: Execute scoped tasks for Compile validated AST to existing ComposeRequest and canonical Composition with diagnostics and source map. Prove No duplicate score data model; same seed canonical MIDI stable; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-157: If installed, review all MGL compiler requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No duplicate score data model; same seed canonical MIDI stable.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-158 — MGL decompiler

**Dependency:** MG-157. **Spec slug:** mg-158-mgl-decompiler. **Scope:** Extract editable structure and exact-note fallbacks from existing projects/MIDI. **Acceptance:** Supported event roundtrip; unsupported expressive events clearly reported.

```text
/speckit-specify MG-158 MGL decompiler: Extract editable structure and exact-note fallbacks from existing projects/MIDI. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Supported event roundtrip; unsupported expressive events clearly reported. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-158: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MGL decompiler; clarify how to demonstrate Supported event roundtrip; unsupported expressive events clearly reported. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-158: Inspect relevant existing modules and research register; design Extract editable structure and exact-note fallbacks from existing projects/MIDI using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Supported event roundtrip; unsupported expressive events clearly reported.
/speckit-checklist MG-158: Audit completeness and testability of MGL decompiler, especially Supported event roundtrip; unsupported expressive events clearly reported; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-158: Produce ordered test-first tasks for Extract editable structure and exact-note fallbacks from existing projects/MIDI; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Supported event roundtrip; unsupported expressive events clearly reported. Map each task to requirements.
/speckit-analyze MG-158: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Supported event roundtrip; unsupported expressive events clearly reported. Resolve high-severity gaps before implementation.
/speckit-implement MG-158: Execute scoped tasks for Extract editable structure and exact-note fallbacks from existing projects/MIDI. Prove Supported event roundtrip; unsupported expressive events clearly reported; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-158: If installed, review all MGL decompiler requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Supported event roundtrip; unsupported expressive events clearly reported.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-159 — MGL patches

**Dependency:** MG-158. **Spec slug:** mg-159-mgl-patches. **Scope:** Typed operations for replace motif, revise chord, regenerate phrase and adjust track. **Acceptance:** Transactional patch, optimistic revision check, rollback and lock preservation.

```text
/speckit-specify MG-159 MGL patches: Typed operations for replace motif, revise chord, regenerate phrase and adjust track. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Transactional patch, optimistic revision check, rollback and lock preservation. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-159: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MGL patches; clarify how to demonstrate Transactional patch, optimistic revision check, rollback and lock preservation. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-159: Inspect relevant existing modules and research register; design Typed operations for replace motif, revise chord, regenerate phrase and adjust track using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Transactional patch, optimistic revision check, rollback and lock preservation.
/speckit-checklist MG-159: Audit completeness and testability of MGL patches, especially Transactional patch, optimistic revision check, rollback and lock preservation; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-159: Produce ordered test-first tasks for Typed operations for replace motif, revise chord, regenerate phrase and adjust track; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Transactional patch, optimistic revision check, rollback and lock preservation. Map each task to requirements.
/speckit-analyze MG-159: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Transactional patch, optimistic revision check, rollback and lock preservation. Resolve high-severity gaps before implementation.
/speckit-implement MG-159: Execute scoped tasks for Typed operations for replace motif, revise chord, regenerate phrase and adjust track. Prove Transactional patch, optimistic revision check, rollback and lock preservation; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-159: If installed, review all MGL patches requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Transactional patch, optimistic revision check, rollback and lock preservation.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-160 — MGL preview and dry run

**Dependency:** MG-159. **Spec slug:** mg-160-mgl-preview-and-dry-run. **Scope:** Produce resource estimate, semantic diff and diagnostics without executing generation. **Acceptance:** No score mutation during preview; bounded compile time.

```text
/speckit-specify MG-160 MGL preview and dry run: Produce resource estimate, semantic diff and diagnostics without executing generation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No score mutation during preview; bounded compile time. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-160: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MGL preview and dry run; clarify how to demonstrate No score mutation during preview; bounded compile time. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-160: Inspect relevant existing modules and research register; design Produce resource estimate, semantic diff and diagnostics without executing generation using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No score mutation during preview; bounded compile time.
/speckit-checklist MG-160: Audit completeness and testability of MGL preview and dry run, especially No score mutation during preview; bounded compile time; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-160: Produce ordered test-first tasks for Produce resource estimate, semantic diff and diagnostics without executing generation; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No score mutation during preview; bounded compile time. Map each task to requirements.
/speckit-analyze MG-160: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No score mutation during preview; bounded compile time. Resolve high-severity gaps before implementation.
/speckit-implement MG-160: Execute scoped tasks for Produce resource estimate, semantic diff and diagnostics without executing generation. Prove No score mutation during preview; bounded compile time; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-160: If installed, review all MGL preview and dry run requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No score mutation during preview; bounded compile time.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-161 — MGL CLI

**Dependency:** MG-160. **Spec slug:** mg-161-mgl-cli. **Scope:** Add compile, format, validate, inspect and patch commands using shared library. **Acceptance:** Headless native tests and invalid exit codes.

```text
/speckit-specify MG-161 MGL CLI: Add compile, format, validate, inspect and patch commands using shared library. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Headless native tests and invalid exit codes. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-161: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MGL CLI; clarify how to demonstrate Headless native tests and invalid exit codes. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-161: Inspect relevant existing modules and research register; design Add compile, format, validate, inspect and patch commands using shared library using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Headless native tests and invalid exit codes.
/speckit-checklist MG-161: Audit completeness and testability of MGL CLI, especially Headless native tests and invalid exit codes; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-161: Produce ordered test-first tasks for Add compile, format, validate, inspect and patch commands using shared library; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Headless native tests and invalid exit codes. Map each task to requirements.
/speckit-analyze MG-161: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Headless native tests and invalid exit codes. Resolve high-severity gaps before implementation.
/speckit-implement MG-161: Execute scoped tasks for Add compile, format, validate, inspect and patch commands using shared library. Prove Headless native tests and invalid exit codes; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-161: If installed, review all MGL CLI requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Headless native tests and invalid exit codes.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-162 — MGL studio editor

**Dependency:** MG-161. **Spec slug:** mg-162-mgl-studio-editor. **Scope:** Add syntax highlighting, completion, diagnostics, plan preview and reversible apply. **Acceptance:** Qt tests exercise valid/invalid edits and undo.

```text
/speckit-specify MG-162 MGL studio editor: Add syntax highlighting, completion, diagnostics, plan preview and reversible apply. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Qt tests exercise valid/invalid edits and undo. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-162: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MGL studio editor; clarify how to demonstrate Qt tests exercise valid/invalid edits and undo. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-162: Inspect relevant existing modules and research register; design Add syntax highlighting, completion, diagnostics, plan preview and reversible apply using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Qt tests exercise valid/invalid edits and undo.
/speckit-checklist MG-162: Audit completeness and testability of MGL studio editor, especially Qt tests exercise valid/invalid edits and undo; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-162: Produce ordered test-first tasks for Add syntax highlighting, completion, diagnostics, plan preview and reversible apply; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Qt tests exercise valid/invalid edits and undo. Map each task to requirements.
/speckit-analyze MG-162: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Qt tests exercise valid/invalid edits and undo. Resolve high-severity gaps before implementation.
/speckit-implement MG-162: Execute scoped tasks for Add syntax highlighting, completion, diagnostics, plan preview and reversible apply. Prove Qt tests exercise valid/invalid edits and undo; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-162: If installed, review all MGL studio editor requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Qt tests exercise valid/invalid edits and undo.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-163 — MGL schema tooling

**Dependency:** MG-162. **Spec slug:** mg-163-mgl-schema-tooling. **Scope:** Generate JSON schema and concise model-facing examples from canonical contracts. **Acceptance:** Schema version/hash pinned; examples tested by compiler.

```text
/speckit-specify MG-163 MGL schema tooling: Generate JSON schema and concise model-facing examples from canonical contracts. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Schema version/hash pinned; examples tested by compiler. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-163: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MGL schema tooling; clarify how to demonstrate Schema version/hash pinned; examples tested by compiler. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-163: Inspect relevant existing modules and research register; design Generate JSON schema and concise model-facing examples from canonical contracts using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Schema version/hash pinned; examples tested by compiler.
/speckit-checklist MG-163: Audit completeness and testability of MGL schema tooling, especially Schema version/hash pinned; examples tested by compiler; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-163: Produce ordered test-first tasks for Generate JSON schema and concise model-facing examples from canonical contracts; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Schema version/hash pinned; examples tested by compiler. Map each task to requirements.
/speckit-analyze MG-163: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Schema version/hash pinned; examples tested by compiler. Resolve high-severity gaps before implementation.
/speckit-implement MG-163: Execute scoped tasks for Generate JSON schema and concise model-facing examples from canonical contracts. Prove Schema version/hash pinned; examples tested by compiler; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-163: If installed, review all MGL schema tooling requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Schema version/hash pinned; examples tested by compiler.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-164 — MGL coverage

**Dependency:** MG-163. **Spec slug:** mg-164-mgl-coverage. **Scope:** Implement at least 100 meaningful constructs/fields only where useful, with documented semantics. **Acceptance:** Coverage matrix and conformance tests; no aliases counted.

```text
/speckit-specify MG-164 MGL coverage: Implement at least 100 meaningful constructs/fields only where useful, with documented semantics. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Coverage matrix and conformance tests; no aliases counted. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-164: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MGL coverage; clarify how to demonstrate Coverage matrix and conformance tests; no aliases counted. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-164: Inspect relevant existing modules and research register; design Implement at least 100 meaningful constructs/fields only where useful, with documented semantics using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Coverage matrix and conformance tests; no aliases counted.
/speckit-checklist MG-164: Audit completeness and testability of MGL coverage, especially Coverage matrix and conformance tests; no aliases counted; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-164: Produce ordered test-first tasks for Implement at least 100 meaningful constructs/fields only where useful, with documented semantics; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Coverage matrix and conformance tests; no aliases counted. Map each task to requirements.
/speckit-analyze MG-164: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Coverage matrix and conformance tests; no aliases counted. Resolve high-severity gaps before implementation.
/speckit-implement MG-164: Execute scoped tasks for Implement at least 100 meaningful constructs/fields only where useful, with documented semantics. Prove Coverage matrix and conformance tests; no aliases counted; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-164: If installed, review all MGL coverage requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Coverage matrix and conformance tests; no aliases counted.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-165 — MGL corpus

**Dependency:** MG-164. **Spec slug:** mg-165-mgl-corpus. **Scope:** Create original short exercises and five-minute song plans across genre families. **Acceptance:** All compile, validate and reproduce; no copyrighted fixtures.

```text
/speckit-specify MG-165 MGL corpus: Create original short exercises and five-minute song plans across genre families. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: All compile, validate and reproduce; no copyrighted fixtures. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-165: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MGL corpus; clarify how to demonstrate All compile, validate and reproduce; no copyrighted fixtures. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-165: Inspect relevant existing modules and research register; design Create original short exercises and five-minute song plans across genre families using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate All compile, validate and reproduce; no copyrighted fixtures.
/speckit-checklist MG-165: Audit completeness and testability of MGL corpus, especially All compile, validate and reproduce; no copyrighted fixtures; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-165: Produce ordered test-first tasks for Create original short exercises and five-minute song plans across genre families; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for All compile, validate and reproduce; no copyrighted fixtures. Map each task to requirements.
/speckit-analyze MG-165: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for All compile, validate and reproduce; no copyrighted fixtures. Resolve high-severity gaps before implementation.
/speckit-implement MG-165: Execute scoped tasks for Create original short exercises and five-minute song plans across genre families. Prove All compile, validate and reproduce; no copyrighted fixtures; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-165: If installed, review all MGL corpus requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains All compile, validate and reproduce; no copyrighted fixtures.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-166 — MGL robustness

**Dependency:** MG-165. **Spec slug:** mg-166-mgl-robustness. **Scope:** Fuzz lexer/parser/compiler, deep references and invalid tick math. **Acceptance:** Bounded failure, sanitization and regression of earlier MIDI behavior.

```text
/speckit-specify MG-166 MGL robustness: Fuzz lexer/parser/compiler, deep references and invalid tick math. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Bounded failure, sanitization and regression of earlier MIDI behavior. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-166: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MGL robustness; clarify how to demonstrate Bounded failure, sanitization and regression of earlier MIDI behavior. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-166: Inspect relevant existing modules and research register; design Fuzz lexer/parser/compiler, deep references and invalid tick math using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Bounded failure, sanitization and regression of earlier MIDI behavior.
/speckit-checklist MG-166: Audit completeness and testability of MGL robustness, especially Bounded failure, sanitization and regression of earlier MIDI behavior; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-166: Produce ordered test-first tasks for Fuzz lexer/parser/compiler, deep references and invalid tick math; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Bounded failure, sanitization and regression of earlier MIDI behavior. Map each task to requirements.
/speckit-analyze MG-166: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Bounded failure, sanitization and regression of earlier MIDI behavior. Resolve high-severity gaps before implementation.
/speckit-implement MG-166: Execute scoped tasks for Fuzz lexer/parser/compiler, deep references and invalid tick math. Prove Bounded failure, sanitization and regression of earlier MIDI behavior; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-166: If installed, review all MGL robustness requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Bounded failure, sanitization and regression of earlier MIDI behavior.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

### Phase — Provider transport and Claude integration

#### MG-167 — Provider abstraction

**Dependency:** MG-166. **Spec slug:** mg-167-provider-abstraction. **Scope:** Define provider capabilities, structured response, tool call, usage and typed failure contracts; preserve local fallback. **Acceptance:** Mock tests for Claude, local compatible and offline providers.

```text
/speckit-specify MG-167 Provider abstraction: Define provider capabilities, structured response, tool call, usage and typed failure contracts; preserve local fallback. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Mock tests for Claude, local compatible and offline providers. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-167: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Provider abstraction; clarify how to demonstrate Mock tests for Claude, local compatible and offline providers. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-167: Inspect relevant existing modules and research register; design Define provider capabilities, structured response, tool call, usage and typed failure contracts; preserve local fallback using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Mock tests for Claude, local compatible and offline providers.
/speckit-checklist MG-167: Audit completeness and testability of Provider abstraction, especially Mock tests for Claude, local compatible and offline providers; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-167: Produce ordered test-first tasks for Define provider capabilities, structured response, tool call, usage and typed failure contracts; preserve local fallback; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Mock tests for Claude, local compatible and offline providers. Map each task to requirements.
/speckit-analyze MG-167: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Mock tests for Claude, local compatible and offline providers. Resolve high-severity gaps before implementation.
/speckit-implement MG-167: Execute scoped tasks for Define provider capabilities, structured response, tool call, usage and typed failure contracts; preserve local fallback. Prove Mock tests for Claude, local compatible and offline providers; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-167: If installed, review all Provider abstraction requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Mock tests for Claude, local compatible and offline providers.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-168 — Claude Messages API

**Dependency:** MG-167. **Spec slug:** mg-168-claude-messages-api. **Scope:** Implement Qt Network adapter for official Anthropic Messages API, version headers and selected model. **Acceptance:** Mock contract tests against documented request/response shapes; real call separate.

```text
/speckit-specify MG-168 Claude Messages API: Implement Qt Network adapter for official Anthropic Messages API, version headers and selected model. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Mock contract tests against documented request/response shapes; real call separate. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-168: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Claude Messages API; clarify how to demonstrate Mock contract tests against documented request/response shapes; real call separate. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-168: Inspect relevant existing modules and research register; design Implement Qt Network adapter for official Anthropic Messages API, version headers and selected model using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Mock contract tests against documented request/response shapes; real call separate.
/speckit-checklist MG-168: Audit completeness and testability of Claude Messages API, especially Mock contract tests against documented request/response shapes; real call separate; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-168: Produce ordered test-first tasks for Implement Qt Network adapter for official Anthropic Messages API, version headers and selected model; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Mock contract tests against documented request/response shapes; real call separate. Map each task to requirements.
/speckit-analyze MG-168: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Mock contract tests against documented request/response shapes; real call separate. Resolve high-severity gaps before implementation.
/speckit-implement MG-168: Execute scoped tasks for Implement Qt Network adapter for official Anthropic Messages API, version headers and selected model. Prove Mock contract tests against documented request/response shapes; real call separate; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-168: If installed, review all Claude Messages API requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Mock contract tests against documented request/response shapes; real call separate.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-169 — Secure API credentials

**Dependency:** MG-168. **Spec slug:** mg-169-secure-api-credentials. **Scope:** Use Windows Credential Manager or DPAPI-backed storage, environment override for development, redacted logs. **Acceptance:** Secret never persisted in plaintext project/log; deletion and invalid key tests.

```text
/speckit-specify MG-169 Secure API credentials: Use Windows Credential Manager or DPAPI-backed storage, environment override for development, redacted logs. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Secret never persisted in plaintext project/log; deletion and invalid key tests. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-169: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Secure API credentials; clarify how to demonstrate Secret never persisted in plaintext project/log; deletion and invalid key tests. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-169: Inspect relevant existing modules and research register; design Use Windows Credential Manager or DPAPI-backed storage, environment override for development, redacted logs using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Secret never persisted in plaintext project/log; deletion and invalid key tests.
/speckit-checklist MG-169: Audit completeness and testability of Secure API credentials, especially Secret never persisted in plaintext project/log; deletion and invalid key tests; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-169: Produce ordered test-first tasks for Use Windows Credential Manager or DPAPI-backed storage, environment override for development, redacted logs; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Secret never persisted in plaintext project/log; deletion and invalid key tests. Map each task to requirements.
/speckit-analyze MG-169: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Secret never persisted in plaintext project/log; deletion and invalid key tests. Resolve high-severity gaps before implementation.
/speckit-implement MG-169: Execute scoped tasks for Use Windows Credential Manager or DPAPI-backed storage, environment override for development, redacted logs. Prove Secret never persisted in plaintext project/log; deletion and invalid key tests; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-169: If installed, review all Secure API credentials requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Secret never persisted in plaintext project/log; deletion and invalid key tests.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-170 — Endpoint policy

**Dependency:** MG-169. **Spec slug:** mg-170-endpoint-policy. **Scope:** Allow explicit HTTPS Anthropic endpoint and user-approved compatible HTTPS host, loopback HTTP only; disable unsafe redirects and TLS bypass. **Acceptance:** Reject scheme/host/userinfo/redirect/private-network surprises unless specifically approved local profile.

```text
/speckit-specify MG-170 Endpoint policy: Allow explicit HTTPS Anthropic endpoint and user-approved compatible HTTPS host, loopback HTTP only; disable unsafe redirects and TLS bypass. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Reject scheme/host/userinfo/redirect/private-network surprises unless specifically approved local profile. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-170: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Endpoint policy; clarify how to demonstrate Reject scheme/host/userinfo/redirect/private-network surprises unless specifically approved local profile. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-170: Inspect relevant existing modules and research register; design Allow explicit HTTPS Anthropic endpoint and user-approved compatible HTTPS host, loopback HTTP only; disable unsafe redirects and TLS bypass using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Reject scheme/host/userinfo/redirect/private-network surprises unless specifically approved local profile.
/speckit-checklist MG-170: Audit completeness and testability of Endpoint policy, especially Reject scheme/host/userinfo/redirect/private-network surprises unless specifically approved local profile; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-170: Produce ordered test-first tasks for Allow explicit HTTPS Anthropic endpoint and user-approved compatible HTTPS host, loopback HTTP only; disable unsafe redirects and TLS bypass; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Reject scheme/host/userinfo/redirect/private-network surprises unless specifically approved local profile. Map each task to requirements.
/speckit-analyze MG-170: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Reject scheme/host/userinfo/redirect/private-network surprises unless specifically approved local profile. Resolve high-severity gaps before implementation.
/speckit-implement MG-170: Execute scoped tasks for Allow explicit HTTPS Anthropic endpoint and user-approved compatible HTTPS host, loopback HTTP only; disable unsafe redirects and TLS bypass. Prove Reject scheme/host/userinfo/redirect/private-network surprises unless specifically approved local profile; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-170: If installed, review all Endpoint policy requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Reject scheme/host/userinfo/redirect/private-network surprises unless specifically approved local profile.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-171 — Network consent

**Dependency:** MG-170. **Spec slug:** mg-171-network-consent. **Scope:** Show destination, data categories, model, cost controls and per-session or persistent opt-in. **Acceptance:** No outbound request before affirmative opt-in; revoke cancels queued work.

```text
/speckit-specify MG-171 Network consent: Show destination, data categories, model, cost controls and per-session or persistent opt-in. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No outbound request before affirmative opt-in; revoke cancels queued work. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-171: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Network consent; clarify how to demonstrate No outbound request before affirmative opt-in; revoke cancels queued work. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-171: Inspect relevant existing modules and research register; design Show destination, data categories, model, cost controls and per-session or persistent opt-in using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No outbound request before affirmative opt-in; revoke cancels queued work.
/speckit-checklist MG-171: Audit completeness and testability of Network consent, especially No outbound request before affirmative opt-in; revoke cancels queued work; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-171: Produce ordered test-first tasks for Show destination, data categories, model, cost controls and per-session or persistent opt-in; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No outbound request before affirmative opt-in; revoke cancels queued work. Map each task to requirements.
/speckit-analyze MG-171: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No outbound request before affirmative opt-in; revoke cancels queued work. Resolve high-severity gaps before implementation.
/speckit-implement MG-171: Execute scoped tasks for Show destination, data categories, model, cost controls and per-session or persistent opt-in. Prove No outbound request before affirmative opt-in; revoke cancels queued work; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-171: If installed, review all Network consent requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No outbound request before affirmative opt-in; revoke cancels queued work.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-172 — Provider settings

**Dependency:** MG-171. **Spec slug:** mg-172-provider-settings. **Scope:** Qt model manager selects provider, model ID, endpoint, capability and limits. **Acceptance:** Offline default, no hardcoded model version, secure profile migration.

```text
/speckit-specify MG-172 Provider settings: Qt model manager selects provider, model ID, endpoint, capability and limits. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Offline default, no hardcoded model version, secure profile migration. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-172: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Provider settings; clarify how to demonstrate Offline default, no hardcoded model version, secure profile migration. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-172: Inspect relevant existing modules and research register; design Qt model manager selects provider, model ID, endpoint, capability and limits using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Offline default, no hardcoded model version, secure profile migration.
/speckit-checklist MG-172: Audit completeness and testability of Provider settings, especially Offline default, no hardcoded model version, secure profile migration; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-172: Produce ordered test-first tasks for Qt model manager selects provider, model ID, endpoint, capability and limits; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Offline default, no hardcoded model version, secure profile migration. Map each task to requirements.
/speckit-analyze MG-172: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Offline default, no hardcoded model version, secure profile migration. Resolve high-severity gaps before implementation.
/speckit-implement MG-172: Execute scoped tasks for Qt model manager selects provider, model ID, endpoint, capability and limits. Prove Offline default, no hardcoded model version, secure profile migration; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-172: If installed, review all Provider settings requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Offline default, no hardcoded model version, secure profile migration.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-173 — Structured outputs

**Dependency:** MG-172. **Spec slug:** mg-173-structured-outputs. **Scope:** Use provider schema-constrained output where supported, otherwise validate bounded JSON and repair. **Acceptance:** Invalid semantic plans fail even with schema-valid responses.

```text
/speckit-specify MG-173 Structured outputs: Use provider schema-constrained output where supported, otherwise validate bounded JSON and repair. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Invalid semantic plans fail even with schema-valid responses. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-173: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Structured outputs; clarify how to demonstrate Invalid semantic plans fail even with schema-valid responses. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-173: Inspect relevant existing modules and research register; design Use provider schema-constrained output where supported, otherwise validate bounded JSON and repair using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Invalid semantic plans fail even with schema-valid responses.
/speckit-checklist MG-173: Audit completeness and testability of Structured outputs, especially Invalid semantic plans fail even with schema-valid responses; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-173: Produce ordered test-first tasks for Use provider schema-constrained output where supported, otherwise validate bounded JSON and repair; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Invalid semantic plans fail even with schema-valid responses. Map each task to requirements.
/speckit-analyze MG-173: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Invalid semantic plans fail even with schema-valid responses. Resolve high-severity gaps before implementation.
/speckit-implement MG-173: Execute scoped tasks for Use provider schema-constrained output where supported, otherwise validate bounded JSON and repair. Prove Invalid semantic plans fail even with schema-valid responses; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-173: If installed, review all Structured outputs requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Invalid semantic plans fail even with schema-valid responses.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-174 — Strict tool use

**Dependency:** MG-173. **Spec slug:** mg-174-strict-tool-use. **Scope:** Implement Claude client tool definitions/results, correlation IDs, bounded loop and stop reasons. **Acceptance:** Mock multi-turn tool sequence and unknown tool refusal.

```text
/speckit-specify MG-174 Strict tool use: Implement Claude client tool definitions/results, correlation IDs, bounded loop and stop reasons. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Mock multi-turn tool sequence and unknown tool refusal. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-174: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Strict tool use; clarify how to demonstrate Mock multi-turn tool sequence and unknown tool refusal. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-174: Inspect relevant existing modules and research register; design Implement Claude client tool definitions/results, correlation IDs, bounded loop and stop reasons using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Mock multi-turn tool sequence and unknown tool refusal.
/speckit-checklist MG-174: Audit completeness and testability of Strict tool use, especially Mock multi-turn tool sequence and unknown tool refusal; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-174: Produce ordered test-first tasks for Implement Claude client tool definitions/results, correlation IDs, bounded loop and stop reasons; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Mock multi-turn tool sequence and unknown tool refusal. Map each task to requirements.
/speckit-analyze MG-174: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Mock multi-turn tool sequence and unknown tool refusal. Resolve high-severity gaps before implementation.
/speckit-implement MG-174: Execute scoped tasks for Implement Claude client tool definitions/results, correlation IDs, bounded loop and stop reasons. Prove Mock multi-turn tool sequence and unknown tool refusal; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-174: If installed, review all Strict tool use requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Mock multi-turn tool sequence and unknown tool refusal.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-175 — Streaming and cancellation

**Dependency:** MG-174. **Spec slug:** mg-175-streaming-and-cancellation. **Scope:** Parse supported provider streaming events, stop safely and handle partial responses. **Acceptance:** Fragmented streams, timeout, cancellation and no partial score commit.

```text
/speckit-specify MG-175 Streaming and cancellation: Parse supported provider streaming events, stop safely and handle partial responses. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Fragmented streams, timeout, cancellation and no partial score commit. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-175: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Streaming and cancellation; clarify how to demonstrate Fragmented streams, timeout, cancellation and no partial score commit. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-175: Inspect relevant existing modules and research register; design Parse supported provider streaming events, stop safely and handle partial responses using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Fragmented streams, timeout, cancellation and no partial score commit.
/speckit-checklist MG-175: Audit completeness and testability of Streaming and cancellation, especially Fragmented streams, timeout, cancellation and no partial score commit; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-175: Produce ordered test-first tasks for Parse supported provider streaming events, stop safely and handle partial responses; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Fragmented streams, timeout, cancellation and no partial score commit. Map each task to requirements.
/speckit-analyze MG-175: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Fragmented streams, timeout, cancellation and no partial score commit. Resolve high-severity gaps before implementation.
/speckit-implement MG-175: Execute scoped tasks for Parse supported provider streaming events, stop safely and handle partial responses. Prove Fragmented streams, timeout, cancellation and no partial score commit; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-175: If installed, review all Streaming and cancellation requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Fragmented streams, timeout, cancellation and no partial score commit.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-176 — Cost and rate budget

**Dependency:** MG-175. **Spec slug:** mg-176-cost-and-rate-budget. **Scope:** Track token usage, estimated cost from user-configured pricing, max calls/time and explicit approval over cap. **Acceptance:** 429 retry bounded, no hidden billable retry; unknown prices labeled.

```text
/speckit-specify MG-176 Cost and rate budget: Track token usage, estimated cost from user-configured pricing, max calls/time and explicit approval over cap. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: 429 retry bounded, no hidden billable retry; unknown prices labeled. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-176: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Cost and rate budget; clarify how to demonstrate 429 retry bounded, no hidden billable retry; unknown prices labeled. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-176: Inspect relevant existing modules and research register; design Track token usage, estimated cost from user-configured pricing, max calls/time and explicit approval over cap using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate 429 retry bounded, no hidden billable retry; unknown prices labeled.
/speckit-checklist MG-176: Audit completeness and testability of Cost and rate budget, especially 429 retry bounded, no hidden billable retry; unknown prices labeled; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-176: Produce ordered test-first tasks for Track token usage, estimated cost from user-configured pricing, max calls/time and explicit approval over cap; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for 429 retry bounded, no hidden billable retry; unknown prices labeled. Map each task to requirements.
/speckit-analyze MG-176: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for 429 retry bounded, no hidden billable retry; unknown prices labeled. Resolve high-severity gaps before implementation.
/speckit-implement MG-176: Execute scoped tasks for Track token usage, estimated cost from user-configured pricing, max calls/time and explicit approval over cap. Prove 429 retry bounded, no hidden billable retry; unknown prices labeled; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-176: If installed, review all Cost and rate budget requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains 429 retry bounded, no hidden billable retry; unknown prices labeled.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-177 — Provider resilience

**Dependency:** MG-176. **Spec slug:** mg-177-provider-resilience. **Scope:** Handle 401, 403, 429, 5xx, refusal, overload, invalid JSON and context exhaustion. **Acceptance:** Typed failures, backoff, no silent remote fallback.

```text
/speckit-specify MG-177 Provider resilience: Handle 401, 403, 429, 5xx, refusal, overload, invalid JSON and context exhaustion. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Typed failures, backoff, no silent remote fallback. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-177: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Provider resilience; clarify how to demonstrate Typed failures, backoff, no silent remote fallback. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-177: Inspect relevant existing modules and research register; design Handle 401, 403, 429, 5xx, refusal, overload, invalid JSON and context exhaustion using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Typed failures, backoff, no silent remote fallback.
/speckit-checklist MG-177: Audit completeness and testability of Provider resilience, especially Typed failures, backoff, no silent remote fallback; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-177: Produce ordered test-first tasks for Handle 401, 403, 429, 5xx, refusal, overload, invalid JSON and context exhaustion; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Typed failures, backoff, no silent remote fallback. Map each task to requirements.
/speckit-analyze MG-177: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Typed failures, backoff, no silent remote fallback. Resolve high-severity gaps before implementation.
/speckit-implement MG-177: Execute scoped tasks for Handle 401, 403, 429, 5xx, refusal, overload, invalid JSON and context exhaustion. Prove Typed failures, backoff, no silent remote fallback; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-177: If installed, review all Provider resilience requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Typed failures, backoff, no silent remote fallback.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-178 — Local Qwen / LM Studio

**Dependency:** MG-177. **Spec slug:** mg-178-local-qwen-lm-studio. **Scope:** Retain OpenAI-compatible localhost provider, optional explicit approved remote compatible backend. **Acceptance:** Mock loopback and remote policy tests; real local model separate.

```text
/speckit-specify MG-178 Local Qwen / LM Studio: Retain OpenAI-compatible localhost provider, optional explicit approved remote compatible backend. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Mock loopback and remote policy tests; real local model separate. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-178: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Local Qwen / LM Studio; clarify how to demonstrate Mock loopback and remote policy tests; real local model separate. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-178: Inspect relevant existing modules and research register; design Retain OpenAI-compatible localhost provider, optional explicit approved remote compatible backend using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Mock loopback and remote policy tests; real local model separate.
/speckit-checklist MG-178: Audit completeness and testability of Local Qwen / LM Studio, especially Mock loopback and remote policy tests; real local model separate; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-178: Produce ordered test-first tasks for Retain OpenAI-compatible localhost provider, optional explicit approved remote compatible backend; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Mock loopback and remote policy tests; real local model separate. Map each task to requirements.
/speckit-analyze MG-178: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Mock loopback and remote policy tests; real local model separate. Resolve high-severity gaps before implementation.
/speckit-implement MG-178: Execute scoped tasks for Retain OpenAI-compatible localhost provider, optional explicit approved remote compatible backend. Prove Mock loopback and remote policy tests; real local model separate; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-178: If installed, review all Local Qwen / LM Studio requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Mock loopback and remote policy tests; real local model separate.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-179 — Privacy and retention

**Dependency:** MG-178. **Spec slug:** mg-179-privacy-and-retention. **Scope:** Minimize transmitted score context, redact paths/metadata, disclose provider retention terms. **Acceptance:** Payload preview and local-only mode test; no telemetry.

```text
/speckit-specify MG-179 Privacy and retention: Minimize transmitted score context, redact paths/metadata, disclose provider retention terms. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Payload preview and local-only mode test; no telemetry. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-179: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Privacy and retention; clarify how to demonstrate Payload preview and local-only mode test; no telemetry. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-179: Inspect relevant existing modules and research register; design Minimize transmitted score context, redact paths/metadata, disclose provider retention terms using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Payload preview and local-only mode test; no telemetry.
/speckit-checklist MG-179: Audit completeness and testability of Privacy and retention, especially Payload preview and local-only mode test; no telemetry; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-179: Produce ordered test-first tasks for Minimize transmitted score context, redact paths/metadata, disclose provider retention terms; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Payload preview and local-only mode test; no telemetry. Map each task to requirements.
/speckit-analyze MG-179: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Payload preview and local-only mode test; no telemetry. Resolve high-severity gaps before implementation.
/speckit-implement MG-179: Execute scoped tasks for Minimize transmitted score context, redact paths/metadata, disclose provider retention terms. Prove Payload preview and local-only mode test; no telemetry; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-179: If installed, review all Privacy and retention requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Payload preview and local-only mode test; no telemetry.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-180 — Session audit and replay

**Dependency:** MG-179. **Spec slug:** mg-180-session-audit-and-replay. **Scope:** Record provider/model ID, request schema hash, tools, response hashes, usage and optionally encrypted transcript. **Acceptance:** Redacted replay reproduces accepted score; network output nondeterminism documented.

```text
/speckit-specify MG-180 Session audit and replay: Record provider/model ID, request schema hash, tools, response hashes, usage and optionally encrypted transcript. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Redacted replay reproduces accepted score; network output nondeterminism documented. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-180: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Session audit and replay; clarify how to demonstrate Redacted replay reproduces accepted score; network output nondeterminism documented. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-180: Inspect relevant existing modules and research register; design Record provider/model ID, request schema hash, tools, response hashes, usage and optionally encrypted transcript using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Redacted replay reproduces accepted score; network output nondeterminism documented.
/speckit-checklist MG-180: Audit completeness and testability of Session audit and replay, especially Redacted replay reproduces accepted score; network output nondeterminism documented; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-180: Produce ordered test-first tasks for Record provider/model ID, request schema hash, tools, response hashes, usage and optionally encrypted transcript; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Redacted replay reproduces accepted score; network output nondeterminism documented. Map each task to requirements.
/speckit-analyze MG-180: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Redacted replay reproduces accepted score; network output nondeterminism documented. Resolve high-severity gaps before implementation.
/speckit-implement MG-180: Execute scoped tasks for Record provider/model ID, request schema hash, tools, response hashes, usage and optionally encrypted transcript. Prove Redacted replay reproduces accepted score; network output nondeterminism documented; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-180: If installed, review all Session audit and replay requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Redacted replay reproduces accepted score; network output nondeterminism documented.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-181 — Actual provider smoke

**Dependency:** MG-180. **Spec slug:** mg-181-actual-provider-smoke. **Scope:** Run one small user-approved Claude request and one approved local Qwen request if available. **Acceptance:** Real model ID, usage, cost and output validated, or record precise owner blocker.

```text
/speckit-specify MG-181 Actual provider smoke: Run one small user-approved Claude request and one approved local Qwen request if available. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Real model ID, usage, cost and output validated, or record precise owner blocker. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-181: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Actual provider smoke; clarify how to demonstrate Real model ID, usage, cost and output validated, or record precise owner blocker. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-181: Inspect relevant existing modules and research register; design Run one small user-approved Claude request and one approved local Qwen request if available using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Real model ID, usage, cost and output validated, or record precise owner blocker.
/speckit-checklist MG-181: Audit completeness and testability of Actual provider smoke, especially Real model ID, usage, cost and output validated, or record precise owner blocker; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-181: Produce ordered test-first tasks for Run one small user-approved Claude request and one approved local Qwen request if available; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Real model ID, usage, cost and output validated, or record precise owner blocker. Map each task to requirements.
/speckit-analyze MG-181: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Real model ID, usage, cost and output validated, or record precise owner blocker. Resolve high-severity gaps before implementation.
/speckit-implement MG-181: Execute scoped tasks for Run one small user-approved Claude request and one approved local Qwen request if available. Prove Real model ID, usage, cost and output validated, or record precise owner blocker; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-181: If installed, review all Actual provider smoke requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Real model ID, usage, cost and output validated, or record precise owner blocker.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. **Separate real-validation:** real Claude and local Qwen run. 

### Phase — MCP musical toolkit and tool contracts

#### MG-182 — MCP protocol research

**Dependency:** MG-181. **Spec slug:** mg-182-mcp-protocol-research. **Scope:** Pin supported MCP revision and Claude Desktop/Code integration; select stdio JSON-RPC only initially. **Acceptance:** Official protocol source and compatibility matrix with tested versions.

```text
/speckit-specify MG-182 MCP protocol research: Pin supported MCP revision and Claude Desktop/Code integration; select stdio JSON-RPC only initially. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Official protocol source and compatibility matrix with tested versions. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-182: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MCP protocol research; clarify how to demonstrate Official protocol source and compatibility matrix with tested versions. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-182: Inspect relevant existing modules and research register; design Pin supported MCP revision and Claude Desktop/Code integration; select stdio JSON-RPC only initially using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Official protocol source and compatibility matrix with tested versions.
/speckit-checklist MG-182: Audit completeness and testability of MCP protocol research, especially Official protocol source and compatibility matrix with tested versions; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-182: Produce ordered test-first tasks for Pin supported MCP revision and Claude Desktop/Code integration; select stdio JSON-RPC only initially; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Official protocol source and compatibility matrix with tested versions. Map each task to requirements.
/speckit-analyze MG-182: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Official protocol source and compatibility matrix with tested versions. Resolve high-severity gaps before implementation.
/speckit-implement MG-182: Execute scoped tasks for Pin supported MCP revision and Claude Desktop/Code integration; select stdio JSON-RPC only initially. Prove Official protocol source and compatibility matrix with tested versions; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-182: If installed, review all MCP protocol research requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Official protocol source and compatibility matrix with tested versions.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-183 — Tool registry

**Dependency:** MG-182. **Spec slug:** mg-183-tool-registry. **Scope:** Define stable name, description, JSON input/output schemas, capabilities and side-effect class. **Acceptance:** Registry schema and duplicate name checks.

```text
/speckit-specify MG-183 Tool registry: Define stable name, description, JSON input/output schemas, capabilities and side-effect class. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Registry schema and duplicate name checks. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-183: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Tool registry; clarify how to demonstrate Registry schema and duplicate name checks. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-183: Inspect relevant existing modules and research register; design Define stable name, description, JSON input/output schemas, capabilities and side-effect class using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Registry schema and duplicate name checks.
/speckit-checklist MG-183: Audit completeness and testability of Tool registry, especially Registry schema and duplicate name checks; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-183: Produce ordered test-first tasks for Define stable name, description, JSON input/output schemas, capabilities and side-effect class; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Registry schema and duplicate name checks. Map each task to requirements.
/speckit-analyze MG-183: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Registry schema and duplicate name checks. Resolve high-severity gaps before implementation.
/speckit-implement MG-183: Execute scoped tasks for Define stable name, description, JSON input/output schemas, capabilities and side-effect class. Prove Registry schema and duplicate name checks; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-183: If installed, review all Tool registry requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Registry schema and duplicate name checks.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-184 — MCP stdio transport

**Dependency:** MG-183. **Spec slug:** mg-184-mcp-stdio-transport. **Scope:** Implement native C++ executable with initialize, lifecycle, tools/list and tools/call per supported protocol. **Acceptance:** Interoperability fixture and no stdout logging corruption.

```text
/speckit-specify MG-184 MCP stdio transport: Implement native C++ executable with initialize, lifecycle, tools/list and tools/call per supported protocol. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Interoperability fixture and no stdout logging corruption. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-184: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MCP stdio transport; clarify how to demonstrate Interoperability fixture and no stdout logging corruption. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-184: Inspect relevant existing modules and research register; design Implement native C++ executable with initialize, lifecycle, tools/list and tools/call per supported protocol using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Interoperability fixture and no stdout logging corruption.
/speckit-checklist MG-184: Audit completeness and testability of MCP stdio transport, especially Interoperability fixture and no stdout logging corruption; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-184: Produce ordered test-first tasks for Implement native C++ executable with initialize, lifecycle, tools/list and tools/call per supported protocol; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Interoperability fixture and no stdout logging corruption. Map each task to requirements.
/speckit-analyze MG-184: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Interoperability fixture and no stdout logging corruption. Resolve high-severity gaps before implementation.
/speckit-implement MG-184: Execute scoped tasks for Implement native C++ executable with initialize, lifecycle, tools/list and tools/call per supported protocol. Prove Interoperability fixture and no stdout logging corruption; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-184: If installed, review all MCP stdio transport requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Interoperability fixture and no stdout logging corruption.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-185 — Workspace sessions

**Dependency:** MG-184. **Spec slug:** mg-185-workspace-sessions. **Scope:** Expose opaque project IDs and revisions, allowed roots and temporary candidate storage. **Acceptance:** No arbitrary absolute path access or cross-session mutation.

```text
/speckit-specify MG-185 Workspace sessions: Expose opaque project IDs and revisions, allowed roots and temporary candidate storage. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No arbitrary absolute path access or cross-session mutation. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-185: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Workspace sessions; clarify how to demonstrate No arbitrary absolute path access or cross-session mutation. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-185: Inspect relevant existing modules and research register; design Expose opaque project IDs and revisions, allowed roots and temporary candidate storage using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No arbitrary absolute path access or cross-session mutation.
/speckit-checklist MG-185: Audit completeness and testability of Workspace sessions, especially No arbitrary absolute path access or cross-session mutation; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-185: Produce ordered test-first tasks for Expose opaque project IDs and revisions, allowed roots and temporary candidate storage; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No arbitrary absolute path access or cross-session mutation. Map each task to requirements.
/speckit-analyze MG-185: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No arbitrary absolute path access or cross-session mutation. Resolve high-severity gaps before implementation.
/speckit-implement MG-185: Execute scoped tasks for Expose opaque project IDs and revisions, allowed roots and temporary candidate storage. Prove No arbitrary absolute path access or cross-session mutation; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-185: If installed, review all Workspace sessions requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No arbitrary absolute path access or cross-session mutation.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-186 — Read-only inspection tools

**Dependency:** MG-185. **Spec slug:** mg-186-read-only-inspection-tools. **Scope:** Expose score summary, sections, notes, harmony, motifs, metric catalog and engine search. **Acceptance:** Schema validation, paging and bounded context.

```text
/speckit-specify MG-186 Read-only inspection tools: Expose score summary, sections, notes, harmony, motifs, metric catalog and engine search. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Schema validation, paging and bounded context. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-186: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Read-only inspection tools; clarify how to demonstrate Schema validation, paging and bounded context. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-186: Inspect relevant existing modules and research register; design Expose score summary, sections, notes, harmony, motifs, metric catalog and engine search using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Schema validation, paging and bounded context.
/speckit-checklist MG-186: Audit completeness and testability of Read-only inspection tools, especially Schema validation, paging and bounded context; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-186: Produce ordered test-first tasks for Expose score summary, sections, notes, harmony, motifs, metric catalog and engine search; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Schema validation, paging and bounded context. Map each task to requirements.
/speckit-analyze MG-186: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Schema validation, paging and bounded context. Resolve high-severity gaps before implementation.
/speckit-implement MG-186: Execute scoped tasks for Expose score summary, sections, notes, harmony, motifs, metric catalog and engine search. Prove Schema validation, paging and bounded context; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-186: If installed, review all Read-only inspection tools requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Schema validation, paging and bounded context.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-187 — Generator tools

**Dependency:** MG-186. **Spec slug:** mg-187-generator-tools. **Scope:** Expose registered generators via discover/run APIs with named typed convenience tools. **Acceptance:** Every existing strategy reachable; parameter validation and provenance.

```text
/speckit-specify MG-187 Generator tools: Expose registered generators via discover/run APIs with named typed convenience tools. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Every existing strategy reachable; parameter validation and provenance. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-187: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Generator tools; clarify how to demonstrate Every existing strategy reachable; parameter validation and provenance. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-187: Inspect relevant existing modules and research register; design Expose registered generators via discover/run APIs with named typed convenience tools using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Every existing strategy reachable; parameter validation and provenance.
/speckit-checklist MG-187: Audit completeness and testability of Generator tools, especially Every existing strategy reachable; parameter validation and provenance; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-187: Produce ordered test-first tasks for Expose registered generators via discover/run APIs with named typed convenience tools; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Every existing strategy reachable; parameter validation and provenance. Map each task to requirements.
/speckit-analyze MG-187: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Every existing strategy reachable; parameter validation and provenance. Resolve high-severity gaps before implementation.
/speckit-implement MG-187: Execute scoped tasks for Expose registered generators via discover/run APIs with named typed convenience tools. Prove Every existing strategy reachable; parameter validation and provenance; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-187: If installed, review all Generator tools requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Every existing strategy reachable; parameter validation and provenance.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-188 — Harmony tools

**Dependency:** MG-187. **Spec slug:** mg-188-harmony-tools. **Scope:** Expose chord generation, voicing, modulation, substitution and cadence planning. **Acceptance:** Known examples and lock refusal.

```text
/speckit-specify MG-188 Harmony tools: Expose chord generation, voicing, modulation, substitution and cadence planning. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known examples and lock refusal. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-188: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Harmony tools; clarify how to demonstrate Known examples and lock refusal. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-188: Inspect relevant existing modules and research register; design Expose chord generation, voicing, modulation, substitution and cadence planning using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Known examples and lock refusal.
/speckit-checklist MG-188: Audit completeness and testability of Harmony tools, especially Known examples and lock refusal; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-188: Produce ordered test-first tasks for Expose chord generation, voicing, modulation, substitution and cadence planning; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Known examples and lock refusal. Map each task to requirements.
/speckit-analyze MG-188: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Known examples and lock refusal. Resolve high-severity gaps before implementation.
/speckit-implement MG-188: Execute scoped tasks for Expose chord generation, voicing, modulation, substitution and cadence planning. Prove Known examples and lock refusal; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-188: If installed, review all Harmony tools requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Known examples and lock refusal.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-189 — Melody tools

**Dependency:** MG-188. **Spec slug:** mg-189-melody-tools. **Scope:** Expose motif generation, phrase development, constrained melody, variation and counterpoint. **Acceptance:** Exact spans, pitch range and deterministic seed.

```text
/speckit-specify MG-189 Melody tools: Expose motif generation, phrase development, constrained melody, variation and counterpoint. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Exact spans, pitch range and deterministic seed. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-189: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Melody tools; clarify how to demonstrate Exact spans, pitch range and deterministic seed. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-189: Inspect relevant existing modules and research register; design Expose motif generation, phrase development, constrained melody, variation and counterpoint using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Exact spans, pitch range and deterministic seed.
/speckit-checklist MG-189: Audit completeness and testability of Melody tools, especially Exact spans, pitch range and deterministic seed; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-189: Produce ordered test-first tasks for Expose motif generation, phrase development, constrained melody, variation and counterpoint; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Exact spans, pitch range and deterministic seed. Map each task to requirements.
/speckit-analyze MG-189: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Exact spans, pitch range and deterministic seed. Resolve high-severity gaps before implementation.
/speckit-implement MG-189: Execute scoped tasks for Expose motif generation, phrase development, constrained melody, variation and counterpoint. Prove Exact spans, pitch range and deterministic seed; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-189: If installed, review all Melody tools requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Exact spans, pitch range and deterministic seed.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-190 — Rhythm tools

**Dependency:** MG-189. **Spec slug:** mg-190-rhythm-tools. **Scope:** Expose drum, groove, accent, polyrhythm and fill operations. **Acceptance:** Meter and duration preserved.

```text
/speckit-specify MG-190 Rhythm tools: Expose drum, groove, accent, polyrhythm and fill operations. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Meter and duration preserved. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-190: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Rhythm tools; clarify how to demonstrate Meter and duration preserved. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-190: Inspect relevant existing modules and research register; design Expose drum, groove, accent, polyrhythm and fill operations using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Meter and duration preserved.
/speckit-checklist MG-190: Audit completeness and testability of Rhythm tools, especially Meter and duration preserved; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-190: Produce ordered test-first tasks for Expose drum, groove, accent, polyrhythm and fill operations; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Meter and duration preserved. Map each task to requirements.
/speckit-analyze MG-190: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Meter and duration preserved. Resolve high-severity gaps before implementation.
/speckit-implement MG-190: Execute scoped tasks for Expose drum, groove, accent, polyrhythm and fill operations. Prove Meter and duration preserved; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-190: If installed, review all Rhythm tools requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Meter and duration preserved.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-191 — Arrangement tools

**Dependency:** MG-190. **Spec slug:** mg-191-arrangement-tools. **Scope:** Expose orchestration, role assignment, sections, transitions and density. **Acceptance:** Seven-role test and change scope.

```text
/speckit-specify MG-191 Arrangement tools: Expose orchestration, role assignment, sections, transitions and density. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Seven-role test and change scope. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-191: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Arrangement tools; clarify how to demonstrate Seven-role test and change scope. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-191: Inspect relevant existing modules and research register; design Expose orchestration, role assignment, sections, transitions and density using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Seven-role test and change scope.
/speckit-checklist MG-191: Audit completeness and testability of Arrangement tools, especially Seven-role test and change scope; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-191: Produce ordered test-first tasks for Expose orchestration, role assignment, sections, transitions and density; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Seven-role test and change scope. Map each task to requirements.
/speckit-analyze MG-191: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Seven-role test and change scope. Resolve high-severity gaps before implementation.
/speckit-implement MG-191: Execute scoped tasks for Expose orchestration, role assignment, sections, transitions and density. Prove Seven-role test and change scope; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-191: If installed, review all Arrangement tools requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Seven-role test and change scope.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-192 — Evaluation tools

**Dependency:** MG-191. **Spec slug:** mg-192-evaluation-tools. **Scope:** Expose hard gate, metric vector, localized diagnoses, comparison and uncertainty. **Acceptance:** No aesthetic certainty claim; reject invalid score.

```text
/speckit-specify MG-192 Evaluation tools: Expose hard gate, metric vector, localized diagnoses, comparison and uncertainty. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No aesthetic certainty claim; reject invalid score. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-192: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Evaluation tools; clarify how to demonstrate No aesthetic certainty claim; reject invalid score. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-192: Inspect relevant existing modules and research register; design Expose hard gate, metric vector, localized diagnoses, comparison and uncertainty using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No aesthetic certainty claim; reject invalid score.
/speckit-checklist MG-192: Audit completeness and testability of Evaluation tools, especially No aesthetic certainty claim; reject invalid score; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-192: Produce ordered test-first tasks for Expose hard gate, metric vector, localized diagnoses, comparison and uncertainty; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No aesthetic certainty claim; reject invalid score. Map each task to requirements.
/speckit-analyze MG-192: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No aesthetic certainty claim; reject invalid score. Resolve high-severity gaps before implementation.
/speckit-implement MG-192: Execute scoped tasks for Expose hard gate, metric vector, localized diagnoses, comparison and uncertainty. Prove No aesthetic certainty claim; reject invalid score; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-192: If installed, review all Evaluation tools requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No aesthetic certainty claim; reject invalid score.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-193 — Evolution tools

**Dependency:** MG-192. **Spec slug:** mg-193-evolution-tools. **Scope:** Expose candidate generation, ranking, mutation, recombination and bounded search. **Acceptance:** Budget caps, lineage and deterministic replay.

```text
/speckit-specify MG-193 Evolution tools: Expose candidate generation, ranking, mutation, recombination and bounded search. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Budget caps, lineage and deterministic replay. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-193: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Evolution tools; clarify how to demonstrate Budget caps, lineage and deterministic replay. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-193: Inspect relevant existing modules and research register; design Expose candidate generation, ranking, mutation, recombination and bounded search using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Budget caps, lineage and deterministic replay.
/speckit-checklist MG-193: Audit completeness and testability of Evolution tools, especially Budget caps, lineage and deterministic replay; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-193: Produce ordered test-first tasks for Expose candidate generation, ranking, mutation, recombination and bounded search; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Budget caps, lineage and deterministic replay. Map each task to requirements.
/speckit-analyze MG-193: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Budget caps, lineage and deterministic replay. Resolve high-severity gaps before implementation.
/speckit-implement MG-193: Execute scoped tasks for Expose candidate generation, ranking, mutation, recombination and bounded search. Prove Budget caps, lineage and deterministic replay; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-193: If installed, review all Evolution tools requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Budget caps, lineage and deterministic replay.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-194 — Transactional edit tools

**Dependency:** MG-193. **Spec slug:** mg-194-transactional-edit-tools. **Scope:** Expose preview, apply patch, undo and revision compare. **Acceptance:** Atomic write and stale revision refusal.

```text
/speckit-specify MG-194 Transactional edit tools: Expose preview, apply patch, undo and revision compare. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Atomic write and stale revision refusal. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-194: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Transactional edit tools; clarify how to demonstrate Atomic write and stale revision refusal. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-194: Inspect relevant existing modules and research register; design Expose preview, apply patch, undo and revision compare using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Atomic write and stale revision refusal.
/speckit-checklist MG-194: Audit completeness and testability of Transactional edit tools, especially Atomic write and stale revision refusal; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-194: Produce ordered test-first tasks for Expose preview, apply patch, undo and revision compare; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Atomic write and stale revision refusal. Map each task to requirements.
/speckit-analyze MG-194: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Atomic write and stale revision refusal. Resolve high-severity gaps before implementation.
/speckit-implement MG-194: Execute scoped tasks for Expose preview, apply patch, undo and revision compare. Prove Atomic write and stale revision refusal; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-194: If installed, review all Transactional edit tools requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Atomic write and stale revision refusal.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-195 — Audio and export tools

**Dependency:** MG-194. **Spec slug:** mg-195-audio-and-export-tools. **Scope:** Expose approved local rendering, preview metadata and bounded export into workspace. **Acceptance:** No arbitrary file write; explicit confirmation for external export.

```text
/speckit-specify MG-195 Audio and export tools: Expose approved local rendering, preview metadata and bounded export into workspace. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No arbitrary file write; explicit confirmation for external export. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-195: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Audio and export tools; clarify how to demonstrate No arbitrary file write; explicit confirmation for external export. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-195: Inspect relevant existing modules and research register; design Expose approved local rendering, preview metadata and bounded export into workspace using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No arbitrary file write; explicit confirmation for external export.
/speckit-checklist MG-195: Audit completeness and testability of Audio and export tools, especially No arbitrary file write; explicit confirmation for external export; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-195: Produce ordered test-first tasks for Expose approved local rendering, preview metadata and bounded export into workspace; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No arbitrary file write; explicit confirmation for external export. Map each task to requirements.
/speckit-analyze MG-195: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No arbitrary file write; explicit confirmation for external export. Resolve high-severity gaps before implementation.
/speckit-implement MG-195: Execute scoped tasks for Expose approved local rendering, preview metadata and bounded export into workspace. Prove No arbitrary file write; explicit confirmation for external export; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-195: If installed, review all Audio and export tools requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No arbitrary file write; explicit confirmation for external export.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-196 — MCP permissions

**Dependency:** MG-195. **Spec slug:** mg-196-mcp-permissions. **Scope:** Classify read, candidate write, project mutation and export; user grants per capability. **Acceptance:** Unauthorized mutation denied, no shell/network/credential tool.

```text
/speckit-specify MG-196 MCP permissions: Classify read, candidate write, project mutation and export; user grants per capability. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Unauthorized mutation denied, no shell/network/credential tool. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-196: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MCP permissions; clarify how to demonstrate Unauthorized mutation denied, no shell/network/credential tool. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-196: Inspect relevant existing modules and research register; design Classify read, candidate write, project mutation and export; user grants per capability using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Unauthorized mutation denied, no shell/network/credential tool.
/speckit-checklist MG-196: Audit completeness and testability of MCP permissions, especially Unauthorized mutation denied, no shell/network/credential tool; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-196: Produce ordered test-first tasks for Classify read, candidate write, project mutation and export; user grants per capability; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Unauthorized mutation denied, no shell/network/credential tool. Map each task to requirements.
/speckit-analyze MG-196: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Unauthorized mutation denied, no shell/network/credential tool. Resolve high-severity gaps before implementation.
/speckit-implement MG-196: Execute scoped tasks for Classify read, candidate write, project mutation and export; user grants per capability. Prove Unauthorized mutation denied, no shell/network/credential tool; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-196: If installed, review all MCP permissions requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Unauthorized mutation denied, no shell/network/credential tool.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-197 — MCP resources and prompts

**Dependency:** MG-196. **Spec slug:** mg-197-mcp-resources-and-prompts. **Scope:** Expose versioned MGL guide, engine catalog and composer workflow through supported protocol. **Acceptance:** Host capability detection and prompt injection boundaries.

```text
/speckit-specify MG-197 MCP resources and prompts: Expose versioned MGL guide, engine catalog and composer workflow through supported protocol. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Host capability detection and prompt injection boundaries. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-197: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MCP resources and prompts; clarify how to demonstrate Host capability detection and prompt injection boundaries. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-197: Inspect relevant existing modules and research register; design Expose versioned MGL guide, engine catalog and composer workflow through supported protocol using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Host capability detection and prompt injection boundaries.
/speckit-checklist MG-197: Audit completeness and testability of MCP resources and prompts, especially Host capability detection and prompt injection boundaries; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-197: Produce ordered test-first tasks for Expose versioned MGL guide, engine catalog and composer workflow through supported protocol; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Host capability detection and prompt injection boundaries. Map each task to requirements.
/speckit-analyze MG-197: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Host capability detection and prompt injection boundaries. Resolve high-severity gaps before implementation.
/speckit-implement MG-197: Execute scoped tasks for Expose versioned MGL guide, engine catalog and composer workflow through supported protocol. Prove Host capability detection and prompt injection boundaries; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-197: If installed, review all MCP resources and prompts requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Host capability detection and prompt injection boundaries.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-198 — MCP host configuration

**Dependency:** MG-197. **Spec slug:** mg-198-mcp-host-configuration. **Scope:** Document actual Claude Desktop and Claude Code configuration, path quoting and local launch. **Acceptance:** Test with supported client when available; no claim without observed handshake.

```text
/speckit-specify MG-198 MCP host configuration: Document actual Claude Desktop and Claude Code configuration, path quoting and local launch. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Test with supported client when available; no claim without observed handshake. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-198: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MCP host configuration; clarify how to demonstrate Test with supported client when available; no claim without observed handshake. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-198: Inspect relevant existing modules and research register; design Document actual Claude Desktop and Claude Code configuration, path quoting and local launch using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Test with supported client when available; no claim without observed handshake.
/speckit-checklist MG-198: Audit completeness and testability of MCP host configuration, especially Test with supported client when available; no claim without observed handshake; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-198: Produce ordered test-first tasks for Document actual Claude Desktop and Claude Code configuration, path quoting and local launch; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Test with supported client when available; no claim without observed handshake. Map each task to requirements.
/speckit-analyze MG-198: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Test with supported client when available; no claim without observed handshake. Resolve high-severity gaps before implementation.
/speckit-implement MG-198: Execute scoped tasks for Document actual Claude Desktop and Claude Code configuration, path quoting and local launch. Prove Test with supported client when available; no claim without observed handshake; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-198: If installed, review all MCP host configuration requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Test with supported client when available; no claim without observed handshake.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-199 — Tool fuzz and quotas

**Dependency:** MG-198. **Spec slug:** mg-199-tool-fuzz-and-quotas. **Scope:** Bound request size, event counts, candidate count, concurrency, time and outputs. **Acceptance:** Adversarial JSON and timeout fixtures.

```text
/speckit-specify MG-199 Tool fuzz and quotas: Bound request size, event counts, candidate count, concurrency, time and outputs. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Adversarial JSON and timeout fixtures. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-199: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Tool fuzz and quotas; clarify how to demonstrate Adversarial JSON and timeout fixtures. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-199: Inspect relevant existing modules and research register; design Bound request size, event counts, candidate count, concurrency, time and outputs using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Adversarial JSON and timeout fixtures.
/speckit-checklist MG-199: Audit completeness and testability of Tool fuzz and quotas, especially Adversarial JSON and timeout fixtures; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-199: Produce ordered test-first tasks for Bound request size, event counts, candidate count, concurrency, time and outputs; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Adversarial JSON and timeout fixtures. Map each task to requirements.
/speckit-analyze MG-199: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Adversarial JSON and timeout fixtures. Resolve high-severity gaps before implementation.
/speckit-implement MG-199: Execute scoped tasks for Bound request size, event counts, candidate count, concurrency, time and outputs. Prove Adversarial JSON and timeout fixtures; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-199: If installed, review all Tool fuzz and quotas requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Adversarial JSON and timeout fixtures.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-200 — Tool count target

**Dependency:** MG-199. **Spec slug:** mg-200-tool-count-target. **Scope:** Deliver at least 100 meaningful callable operations or independently parameterized registered strategies with discoverability. **Acceptance:** Count distinct tool contracts separately from strategy count; no aliases or schema inflation.

```text
/speckit-specify MG-200 Tool count target: Deliver at least 100 meaningful callable operations or independently parameterized registered strategies with discoverability. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Count distinct tool contracts separately from strategy count; no aliases or schema inflation. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-200: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Tool count target; clarify how to demonstrate Count distinct tool contracts separately from strategy count; no aliases or schema inflation. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-200: Inspect relevant existing modules and research register; design Deliver at least 100 meaningful callable operations or independently parameterized registered strategies with discoverability using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Count distinct tool contracts separately from strategy count; no aliases or schema inflation.
/speckit-checklist MG-200: Audit completeness and testability of Tool count target, especially Count distinct tool contracts separately from strategy count; no aliases or schema inflation; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-200: Produce ordered test-first tasks for Deliver at least 100 meaningful callable operations or independently parameterized registered strategies with discoverability; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Count distinct tool contracts separately from strategy count; no aliases or schema inflation. Map each task to requirements.
/speckit-analyze MG-200: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Count distinct tool contracts separately from strategy count; no aliases or schema inflation. Resolve high-severity gaps before implementation.
/speckit-implement MG-200: Execute scoped tasks for Deliver at least 100 meaningful callable operations or independently parameterized registered strategies with discoverability. Prove Count distinct tool contracts separately from strategy count; no aliases or schema inflation; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-200: If installed, review all Tool count target requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Count distinct tool contracts separately from strategy count; no aliases or schema inflation.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-201 — MCP end-to-end

**Dependency:** MG-200. **Spec slug:** mg-201-mcp-end-to-end. **Scope:** Compose, analyze, revise and export original song through MCP with Claude client if authorized. **Acceptance:** Mock protocol and real client evidence separated; offline server works without cloud.

```text
/speckit-specify MG-201 MCP end-to-end: Compose, analyze, revise and export original song through MCP with Claude client if authorized. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Mock protocol and real client evidence separated; offline server works without cloud. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-201: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MCP end-to-end; clarify how to demonstrate Mock protocol and real client evidence separated; offline server works without cloud. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-201: Inspect relevant existing modules and research register; design Compose, analyze, revise and export original song through MCP with Claude client if authorized using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Mock protocol and real client evidence separated; offline server works without cloud.
/speckit-checklist MG-201: Audit completeness and testability of MCP end-to-end, especially Mock protocol and real client evidence separated; offline server works without cloud; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-201: Produce ordered test-first tasks for Compose, analyze, revise and export original song through MCP with Claude client if authorized; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Mock protocol and real client evidence separated; offline server works without cloud. Map each task to requirements.
/speckit-analyze MG-201: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Mock protocol and real client evidence separated; offline server works without cloud. Resolve high-severity gaps before implementation.
/speckit-implement MG-201: Execute scoped tasks for Compose, analyze, revise and export original song through MCP with Claude client if authorized. Prove Mock protocol and real client evidence separated; offline server works without cloud; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-201: If installed, review all MCP end-to-end requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Mock protocol and real client evidence separated; offline server works without cloud.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. **Separate real-validation:** real Claude MCP client session. 

### Phase — Composer orchestration and iterative musical intelligence

#### MG-202 — Composition state

**Dependency:** MG-201. **Spec slug:** mg-202-composition-state. **Scope:** Shared immutable plan, motif library, timeline, constraints and revision history. **Acceptance:** Every agent sees same snapshot and no stale overwrite.

```text
/speckit-specify MG-202 Composition state: Shared immutable plan, motif library, timeline, constraints and revision history. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Every agent sees same snapshot and no stale overwrite. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-202: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Composition state; clarify how to demonstrate Every agent sees same snapshot and no stale overwrite. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-202: Inspect relevant existing modules and research register; design Shared immutable plan, motif library, timeline, constraints and revision history using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Every agent sees same snapshot and no stale overwrite.
/speckit-checklist MG-202: Audit completeness and testability of Composition state, especially Every agent sees same snapshot and no stale overwrite; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-202: Produce ordered test-first tasks for Shared immutable plan, motif library, timeline, constraints and revision history; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Every agent sees same snapshot and no stale overwrite. Map each task to requirements.
/speckit-analyze MG-202: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Every agent sees same snapshot and no stale overwrite. Resolve high-severity gaps before implementation.
/speckit-implement MG-202: Execute scoped tasks for Shared immutable plan, motif library, timeline, constraints and revision history. Prove Every agent sees same snapshot and no stale overwrite; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-202: If installed, review all Composition state requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Every agent sees same snapshot and no stale overwrite.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-203 — Lead composer

**Dependency:** MG-202. **Spec slug:** mg-203-lead-composer. **Scope:** Plan genre, mood, tempo, form, energy and musical narrative. **Acceptance:** Long-form plan and explicit intent constraints.

```text
/speckit-specify MG-203 Lead composer: Plan genre, mood, tempo, form, energy and musical narrative. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Long-form plan and explicit intent constraints. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-203: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Lead composer; clarify how to demonstrate Long-form plan and explicit intent constraints. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-203: Inspect relevant existing modules and research register; design Plan genre, mood, tempo, form, energy and musical narrative using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Long-form plan and explicit intent constraints.
/speckit-checklist MG-203: Audit completeness and testability of Lead composer, especially Long-form plan and explicit intent constraints; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-203: Produce ordered test-first tasks for Plan genre, mood, tempo, form, energy and musical narrative; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Long-form plan and explicit intent constraints. Map each task to requirements.
/speckit-analyze MG-203: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Long-form plan and explicit intent constraints. Resolve high-severity gaps before implementation.
/speckit-implement MG-203: Execute scoped tasks for Plan genre, mood, tempo, form, energy and musical narrative. Prove Long-form plan and explicit intent constraints; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-203: If installed, review all Lead composer requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Long-form plan and explicit intent constraints.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-204 — Music theorist role

**Dependency:** MG-203. **Spec slug:** mg-204-music-theorist-role. **Scope:** Review harmonic grammar, tonal targets and exceptions. **Acceptance:** Explained review linked to bars and chords.

```text
/speckit-specify MG-204 Music theorist role: Review harmonic grammar, tonal targets and exceptions. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Explained review linked to bars and chords. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-204: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Music theorist role; clarify how to demonstrate Explained review linked to bars and chords. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-204: Inspect relevant existing modules and research register; design Review harmonic grammar, tonal targets and exceptions using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Explained review linked to bars and chords.
/speckit-checklist MG-204: Audit completeness and testability of Music theorist role, especially Explained review linked to bars and chords; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-204: Produce ordered test-first tasks for Review harmonic grammar, tonal targets and exceptions; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Explained review linked to bars and chords. Map each task to requirements.
/speckit-analyze MG-204: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Explained review linked to bars and chords. Resolve high-severity gaps before implementation.
/speckit-implement MG-204: Execute scoped tasks for Review harmonic grammar, tonal targets and exceptions. Prove Explained review linked to bars and chords; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-204: If installed, review all Music theorist role requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Explained review linked to bars and chords.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-205 — Melody specialist

**Dependency:** MG-204. **Spec slug:** mg-205-melody-specialist. **Scope:** Generate hooks, phrase arcs, contrasting themes and exact-note candidates. **Acceptance:** Motif preservation and constrained revision.

```text
/speckit-specify MG-205 Melody specialist: Generate hooks, phrase arcs, contrasting themes and exact-note candidates. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Motif preservation and constrained revision. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-205: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Melody specialist; clarify how to demonstrate Motif preservation and constrained revision. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-205: Inspect relevant existing modules and research register; design Generate hooks, phrase arcs, contrasting themes and exact-note candidates using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Motif preservation and constrained revision.
/speckit-checklist MG-205: Audit completeness and testability of Melody specialist, especially Motif preservation and constrained revision; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-205: Produce ordered test-first tasks for Generate hooks, phrase arcs, contrasting themes and exact-note candidates; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Motif preservation and constrained revision. Map each task to requirements.
/speckit-analyze MG-205: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Motif preservation and constrained revision. Resolve high-severity gaps before implementation.
/speckit-implement MG-205: Execute scoped tasks for Generate hooks, phrase arcs, contrasting themes and exact-note candidates. Prove Motif preservation and constrained revision; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-205: If installed, review all Melody specialist requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Motif preservation and constrained revision.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-206 — Harmony specialist

**Dependency:** MG-205. **Spec slug:** mg-206-harmony-specialist. **Scope:** Plan progressions, modulations, voicing and harmonic rhythm. **Acceptance:** Valid voicings and user locks.

```text
/speckit-specify MG-206 Harmony specialist: Plan progressions, modulations, voicing and harmonic rhythm. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Valid voicings and user locks. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-206: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Harmony specialist; clarify how to demonstrate Valid voicings and user locks. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-206: Inspect relevant existing modules and research register; design Plan progressions, modulations, voicing and harmonic rhythm using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Valid voicings and user locks.
/speckit-checklist MG-206: Audit completeness and testability of Harmony specialist, especially Valid voicings and user locks; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-206: Produce ordered test-first tasks for Plan progressions, modulations, voicing and harmonic rhythm; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Valid voicings and user locks. Map each task to requirements.
/speckit-analyze MG-206: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Valid voicings and user locks. Resolve high-severity gaps before implementation.
/speckit-implement MG-206: Execute scoped tasks for Plan progressions, modulations, voicing and harmonic rhythm. Prove Valid voicings and user locks; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-206: If installed, review all Harmony specialist requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Valid voicings and user locks.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-207 — Rhythm specialist

**Dependency:** MG-206. **Spec slug:** mg-207-rhythm-specialist. **Scope:** Plan groove, accents, meter and cross-track rhythmic relationships. **Acceptance:** Meter-aware fixtures and distinct candidate rhythms.

```text
/speckit-specify MG-207 Rhythm specialist: Plan groove, accents, meter and cross-track rhythmic relationships. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Meter-aware fixtures and distinct candidate rhythms. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-207: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Rhythm specialist; clarify how to demonstrate Meter-aware fixtures and distinct candidate rhythms. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-207: Inspect relevant existing modules and research register; design Plan groove, accents, meter and cross-track rhythmic relationships using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Meter-aware fixtures and distinct candidate rhythms.
/speckit-checklist MG-207: Audit completeness and testability of Rhythm specialist, especially Meter-aware fixtures and distinct candidate rhythms; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-207: Produce ordered test-first tasks for Plan groove, accents, meter and cross-track rhythmic relationships; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Meter-aware fixtures and distinct candidate rhythms. Map each task to requirements.
/speckit-analyze MG-207: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Meter-aware fixtures and distinct candidate rhythms. Resolve high-severity gaps before implementation.
/speckit-implement MG-207: Execute scoped tasks for Plan groove, accents, meter and cross-track rhythmic relationships. Prove Meter-aware fixtures and distinct candidate rhythms; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-207: If installed, review all Rhythm specialist requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Meter-aware fixtures and distinct candidate rhythms.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-208 — Bass specialist

**Dependency:** MG-207. **Spec slug:** mg-208-bass-specialist. **Scope:** Coordinate bass movement with harmony and kick without collisions. **Acceptance:** Register, rhythmic alignment and locked patterns.

```text
/speckit-specify MG-208 Bass specialist: Coordinate bass movement with harmony and kick without collisions. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Register, rhythmic alignment and locked patterns. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-208: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Bass specialist; clarify how to demonstrate Register, rhythmic alignment and locked patterns. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-208: Inspect relevant existing modules and research register; design Coordinate bass movement with harmony and kick without collisions using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Register, rhythmic alignment and locked patterns.
/speckit-checklist MG-208: Audit completeness and testability of Bass specialist, especially Register, rhythmic alignment and locked patterns; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-208: Produce ordered test-first tasks for Coordinate bass movement with harmony and kick without collisions; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Register, rhythmic alignment and locked patterns. Map each task to requirements.
/speckit-analyze MG-208: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Register, rhythmic alignment and locked patterns. Resolve high-severity gaps before implementation.
/speckit-implement MG-208: Execute scoped tasks for Coordinate bass movement with harmony and kick without collisions. Prove Register, rhythmic alignment and locked patterns; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-208: If installed, review all Bass specialist requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Register, rhythmic alignment and locked patterns.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-209 — Percussion specialist

**Dependency:** MG-208. **Spec slug:** mg-209-percussion-specialist. **Scope:** Create genre-sensitive grooves and fills with density control. **Acceptance:** Playable GM mapping and timing.

```text
/speckit-specify MG-209 Percussion specialist: Create genre-sensitive grooves and fills with density control. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Playable GM mapping and timing. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-209: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Percussion specialist; clarify how to demonstrate Playable GM mapping and timing. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-209: Inspect relevant existing modules and research register; design Create genre-sensitive grooves and fills with density control using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Playable GM mapping and timing.
/speckit-checklist MG-209: Audit completeness and testability of Percussion specialist, especially Playable GM mapping and timing; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-209: Produce ordered test-first tasks for Create genre-sensitive grooves and fills with density control; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Playable GM mapping and timing. Map each task to requirements.
/speckit-analyze MG-209: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Playable GM mapping and timing. Resolve high-severity gaps before implementation.
/speckit-implement MG-209: Execute scoped tasks for Create genre-sensitive grooves and fills with density control. Prove Playable GM mapping and timing; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-209: If installed, review all Percussion specialist requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Playable GM mapping and timing.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-210 — Counterpoint specialist

**Dependency:** MG-209. **Spec slug:** mg-210-counterpoint-specialist. **Scope:** Compose independent voices with controlled dissonance. **Acceptance:** Configurable style constraints and no unintended crossings.

```text
/speckit-specify MG-210 Counterpoint specialist: Compose independent voices with controlled dissonance. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Configurable style constraints and no unintended crossings. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-210: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Counterpoint specialist; clarify how to demonstrate Configurable style constraints and no unintended crossings. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-210: Inspect relevant existing modules and research register; design Compose independent voices with controlled dissonance using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Configurable style constraints and no unintended crossings.
/speckit-checklist MG-210: Audit completeness and testability of Counterpoint specialist, especially Configurable style constraints and no unintended crossings; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-210: Produce ordered test-first tasks for Compose independent voices with controlled dissonance; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Configurable style constraints and no unintended crossings. Map each task to requirements.
/speckit-analyze MG-210: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Configurable style constraints and no unintended crossings. Resolve high-severity gaps before implementation.
/speckit-implement MG-210: Execute scoped tasks for Compose independent voices with controlled dissonance. Prove Configurable style constraints and no unintended crossings; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-210: If installed, review all Counterpoint specialist requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Configurable style constraints and no unintended crossings.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-211 — Orchestrator role

**Dependency:** MG-210. **Spec slug:** mg-211-orchestrator-role. **Scope:** Coordinate instrumental color, range, texture and doubling. **Acceptance:** Role balance and instrument constraints.

```text
/speckit-specify MG-211 Orchestrator role: Coordinate instrumental color, range, texture and doubling. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Role balance and instrument constraints. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-211: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Orchestrator role; clarify how to demonstrate Role balance and instrument constraints. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-211: Inspect relevant existing modules and research register; design Coordinate instrumental color, range, texture and doubling using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Role balance and instrument constraints.
/speckit-checklist MG-211: Audit completeness and testability of Orchestrator role, especially Role balance and instrument constraints; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-211: Produce ordered test-first tasks for Coordinate instrumental color, range, texture and doubling; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Role balance and instrument constraints. Map each task to requirements.
/speckit-analyze MG-211: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Role balance and instrument constraints. Resolve high-severity gaps before implementation.
/speckit-implement MG-211: Execute scoped tasks for Coordinate instrumental color, range, texture and doubling. Prove Role balance and instrument constraints; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-211: If installed, review all Orchestrator role requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Role balance and instrument constraints.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-212 — Expression specialist

**Dependency:** MG-211. **Spec slug:** mg-212-expression-specialist. **Scope:** Design articulation, phrasing, velocity and timing curves. **Acceptance:** No arbitrary jitter, deterministic bounded application.

```text
/speckit-specify MG-212 Expression specialist: Design articulation, phrasing, velocity and timing curves. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No arbitrary jitter, deterministic bounded application. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-212: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Expression specialist; clarify how to demonstrate No arbitrary jitter, deterministic bounded application. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-212: Inspect relevant existing modules and research register; design Design articulation, phrasing, velocity and timing curves using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No arbitrary jitter, deterministic bounded application.
/speckit-checklist MG-212: Audit completeness and testability of Expression specialist, especially No arbitrary jitter, deterministic bounded application; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-212: Produce ordered test-first tasks for Design articulation, phrasing, velocity and timing curves; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No arbitrary jitter, deterministic bounded application. Map each task to requirements.
/speckit-analyze MG-212: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No arbitrary jitter, deterministic bounded application. Resolve high-severity gaps before implementation.
/speckit-implement MG-212: Execute scoped tasks for Design articulation, phrasing, velocity and timing curves. Prove No arbitrary jitter, deterministic bounded application; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-212: If installed, review all Expression specialist requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No arbitrary jitter, deterministic bounded application.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-213 — Transition specialist

**Dependency:** MG-212. **Spec slug:** mg-213-transition-specialist. **Scope:** Bridge section changes with pickups, fills, harmonic connection and silence. **Acceptance:** No out-of-range events and boundary analysis.

```text
/speckit-specify MG-213 Transition specialist: Bridge section changes with pickups, fills, harmonic connection and silence. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No out-of-range events and boundary analysis. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-213: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Transition specialist; clarify how to demonstrate No out-of-range events and boundary analysis. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-213: Inspect relevant existing modules and research register; design Bridge section changes with pickups, fills, harmonic connection and silence using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No out-of-range events and boundary analysis.
/speckit-checklist MG-213: Audit completeness and testability of Transition specialist, especially No out-of-range events and boundary analysis; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-213: Produce ordered test-first tasks for Bridge section changes with pickups, fills, harmonic connection and silence; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No out-of-range events and boundary analysis. Map each task to requirements.
/speckit-analyze MG-213: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No out-of-range events and boundary analysis. Resolve high-severity gaps before implementation.
/speckit-implement MG-213: Execute scoped tasks for Bridge section changes with pickups, fills, harmonic connection and silence. Prove No out-of-range events and boundary analysis; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-213: If installed, review all Transition specialist requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No out-of-range events and boundary analysis.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-214 — Form specialist

**Dependency:** MG-213. **Spec slug:** mg-214-form-specialist. **Scope:** Plan theme return, contrasting section, development and climax. **Acceptance:** Recurrence constraints and form-aware checks.

```text
/speckit-specify MG-214 Form specialist: Plan theme return, contrasting section, development and climax. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Recurrence constraints and form-aware checks. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-214: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Form specialist; clarify how to demonstrate Recurrence constraints and form-aware checks. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-214: Inspect relevant existing modules and research register; design Plan theme return, contrasting section, development and climax using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Recurrence constraints and form-aware checks.
/speckit-checklist MG-214: Audit completeness and testability of Form specialist, especially Recurrence constraints and form-aware checks; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-214: Produce ordered test-first tasks for Plan theme return, contrasting section, development and climax; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Recurrence constraints and form-aware checks. Map each task to requirements.
/speckit-analyze MG-214: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Recurrence constraints and form-aware checks. Resolve high-severity gaps before implementation.
/speckit-implement MG-214: Execute scoped tasks for Plan theme return, contrasting section, development and climax. Prove Recurrence constraints and form-aware checks; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-214: If installed, review all Form specialist requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Recurrence constraints and form-aware checks.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-215 — Genre specialist

**Dependency:** MG-214. **Spec slug:** mg-215-genre-specialist. **Scope:** Select and adapt genre profiles without artist imitation. **Acceptance:** Explicit style targets and transparent exceptions.

```text
/speckit-specify MG-215 Genre specialist: Select and adapt genre profiles without artist imitation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Explicit style targets and transparent exceptions. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-215: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Genre specialist; clarify how to demonstrate Explicit style targets and transparent exceptions. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-215: Inspect relevant existing modules and research register; design Select and adapt genre profiles without artist imitation using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Explicit style targets and transparent exceptions.
/speckit-checklist MG-215: Audit completeness and testability of Genre specialist, especially Explicit style targets and transparent exceptions; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-215: Produce ordered test-first tasks for Select and adapt genre profiles without artist imitation; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Explicit style targets and transparent exceptions. Map each task to requirements.
/speckit-analyze MG-215: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Explicit style targets and transparent exceptions. Resolve high-severity gaps before implementation.
/speckit-implement MG-215: Execute scoped tasks for Select and adapt genre profiles without artist imitation. Prove Explicit style targets and transparent exceptions; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-215: If installed, review all Genre specialist requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Explicit style targets and transparent exceptions.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-216 — Independent critic

**Dependency:** MG-215. **Spec slug:** mg-216-independent-critic. **Scope:** Analyze actual score summaries/metrics and identify specific bar-level problems. **Acceptance:** Structured actionable critiques, no claim of hearing audio.

```text
/speckit-specify MG-216 Independent critic: Analyze actual score summaries/metrics and identify specific bar-level problems. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Structured actionable critiques, no claim of hearing audio. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-216: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Independent critic; clarify how to demonstrate Structured actionable critiques, no claim of hearing audio. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-216: Inspect relevant existing modules and research register; design Analyze actual score summaries/metrics and identify specific bar-level problems using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Structured actionable critiques, no claim of hearing audio.
/speckit-checklist MG-216: Audit completeness and testability of Independent critic, especially Structured actionable critiques, no claim of hearing audio; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-216: Produce ordered test-first tasks for Analyze actual score summaries/metrics and identify specific bar-level problems; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Structured actionable critiques, no claim of hearing audio. Map each task to requirements.
/speckit-analyze MG-216: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Structured actionable critiques, no claim of hearing audio. Resolve high-severity gaps before implementation.
/speckit-implement MG-216: Execute scoped tasks for Analyze actual score summaries/metrics and identify specific bar-level problems. Prove Structured actionable critiques, no claim of hearing audio; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-216: If installed, review all Independent critic requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Structured actionable critiques, no claim of hearing audio.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-217 — Revision specialist

**Dependency:** MG-216. **Spec slug:** mg-217-revision-specialist. **Scope:** Propose minimal patches, compare variants and protect user intent. **Acceptance:** Locked data untouched; reject score regressions per constraints.

```text
/speckit-specify MG-217 Revision specialist: Propose minimal patches, compare variants and protect user intent. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Locked data untouched; reject score regressions per constraints. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-217: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Revision specialist; clarify how to demonstrate Locked data untouched; reject score regressions per constraints. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-217: Inspect relevant existing modules and research register; design Propose minimal patches, compare variants and protect user intent using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Locked data untouched; reject score regressions per constraints.
/speckit-checklist MG-217: Audit completeness and testability of Revision specialist, especially Locked data untouched; reject score regressions per constraints; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-217: Produce ordered test-first tasks for Propose minimal patches, compare variants and protect user intent; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Locked data untouched; reject score regressions per constraints. Map each task to requirements.
/speckit-analyze MG-217: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Locked data untouched; reject score regressions per constraints. Resolve high-severity gaps before implementation.
/speckit-implement MG-217: Execute scoped tasks for Propose minimal patches, compare variants and protect user intent. Prove Locked data untouched; reject score regressions per constraints; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-217: If installed, review all Revision specialist requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Locked data untouched; reject score regressions per constraints.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-218 — Agent coordination

**Dependency:** MG-217. **Spec slug:** mg-218-agent-coordination. **Scope:** Define 20 meaningful role profiles including reviewer, rhythmic analyst, harmonic analyst and mix/texture reviewer; sequential default, bounded parallel optional. **Acceptance:** Role contracts, deterministic merge rules and conflicting proposal tests.

```text
/speckit-specify MG-218 Agent coordination: Define 20 meaningful role profiles including reviewer, rhythmic analyst, harmonic analyst and mix/texture reviewer; sequential default, bounded parallel optional. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Role contracts, deterministic merge rules and conflicting proposal tests. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-218: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Agent coordination; clarify how to demonstrate Role contracts, deterministic merge rules and conflicting proposal tests. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-218: Inspect relevant existing modules and research register; design Define 20 meaningful role profiles including reviewer, rhythmic analyst, harmonic analyst and mix/texture reviewer; sequential default, bounded parallel optional using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Role contracts, deterministic merge rules and conflicting proposal tests.
/speckit-checklist MG-218: Audit completeness and testability of Agent coordination, especially Role contracts, deterministic merge rules and conflicting proposal tests; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-218: Produce ordered test-first tasks for Define 20 meaningful role profiles including reviewer, rhythmic analyst, harmonic analyst and mix/texture reviewer; sequential default, bounded parallel optional; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Role contracts, deterministic merge rules and conflicting proposal tests. Map each task to requirements.
/speckit-analyze MG-218: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Role contracts, deterministic merge rules and conflicting proposal tests. Resolve high-severity gaps before implementation.
/speckit-implement MG-218: Execute scoped tasks for Define 20 meaningful role profiles including reviewer, rhythmic analyst, harmonic analyst and mix/texture reviewer; sequential default, bounded parallel optional. Prove Role contracts, deterministic merge rules and conflicting proposal tests; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-218: If installed, review all Agent coordination requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Role contracts, deterministic merge rules and conflicting proposal tests.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-219 — Critique iteration

**Dependency:** MG-218. **Spec slug:** mg-219-critique-iteration. **Scope:** Generate candidate, analyze, critique, revise, accept/reject with budget and stagnation stop. **Acceptance:** Traceable before/after and rollback; no unbounded autonomous calls.

```text
/speckit-specify MG-219 Critique iteration: Generate candidate, analyze, critique, revise, accept/reject with budget and stagnation stop. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Traceable before/after and rollback; no unbounded autonomous calls. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-219: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Critique iteration; clarify how to demonstrate Traceable before/after and rollback; no unbounded autonomous calls. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-219: Inspect relevant existing modules and research register; design Generate candidate, analyze, critique, revise, accept/reject with budget and stagnation stop using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Traceable before/after and rollback; no unbounded autonomous calls.
/speckit-checklist MG-219: Audit completeness and testability of Critique iteration, especially Traceable before/after and rollback; no unbounded autonomous calls; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-219: Produce ordered test-first tasks for Generate candidate, analyze, critique, revise, accept/reject with budget and stagnation stop; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Traceable before/after and rollback; no unbounded autonomous calls. Map each task to requirements.
/speckit-analyze MG-219: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Traceable before/after and rollback; no unbounded autonomous calls. Resolve high-severity gaps before implementation.
/speckit-implement MG-219: Execute scoped tasks for Generate candidate, analyze, critique, revise, accept/reject with budget and stagnation stop. Prove Traceable before/after and rollback; no unbounded autonomous calls; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-219: If installed, review all Critique iteration requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Traceable before/after and rollback; no unbounded autonomous calls.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-220 — Context compression

**Dependency:** MG-219. **Spec slug:** mg-220-context-compression. **Scope:** Summarize long compositions by motif, bar features and section anchors with exact-note retrieval. **Acceptance:** No loss of lock/reference IDs; bounded context.

```text
/speckit-specify MG-220 Context compression: Summarize long compositions by motif, bar features and section anchors with exact-note retrieval. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No loss of lock/reference IDs; bounded context. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-220: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Context compression; clarify how to demonstrate No loss of lock/reference IDs; bounded context. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-220: Inspect relevant existing modules and research register; design Summarize long compositions by motif, bar features and section anchors with exact-note retrieval using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No loss of lock/reference IDs; bounded context.
/speckit-checklist MG-220: Audit completeness and testability of Context compression, especially No loss of lock/reference IDs; bounded context; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-220: Produce ordered test-first tasks for Summarize long compositions by motif, bar features and section anchors with exact-note retrieval; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No loss of lock/reference IDs; bounded context. Map each task to requirements.
/speckit-analyze MG-220: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No loss of lock/reference IDs; bounded context. Resolve high-severity gaps before implementation.
/speckit-implement MG-220: Execute scoped tasks for Summarize long compositions by motif, bar features and section anchors with exact-note retrieval. Prove No loss of lock/reference IDs; bounded context; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-220: If installed, review all Context compression requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No loss of lock/reference IDs; bounded context.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-221 — Composer session UI

**Dependency:** MG-220. **Spec slug:** mg-221-composer-session-ui. **Scope:** Show plan, agent decisions, tool calls, proposed edits, costs, cancellation and accept/reject. **Acceptance:** Qt journey covers offline and mock remote workflow.

```text
/speckit-specify MG-221 Composer session UI: Show plan, agent decisions, tool calls, proposed edits, costs, cancellation and accept/reject. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Qt journey covers offline and mock remote workflow. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-221: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Composer session UI; clarify how to demonstrate Qt journey covers offline and mock remote workflow. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-221: Inspect relevant existing modules and research register; design Show plan, agent decisions, tool calls, proposed edits, costs, cancellation and accept/reject using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Qt journey covers offline and mock remote workflow.
/speckit-checklist MG-221: Audit completeness and testability of Composer session UI, especially Qt journey covers offline and mock remote workflow; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-221: Produce ordered test-first tasks for Show plan, agent decisions, tool calls, proposed edits, costs, cancellation and accept/reject; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Qt journey covers offline and mock remote workflow. Map each task to requirements.
/speckit-analyze MG-221: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Qt journey covers offline and mock remote workflow. Resolve high-severity gaps before implementation.
/speckit-implement MG-221: Execute scoped tasks for Show plan, agent decisions, tool calls, proposed edits, costs, cancellation and accept/reject. Prove Qt journey covers offline and mock remote workflow; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-221: If installed, review all Composer session UI requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Qt journey covers offline and mock remote workflow.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

### Phase — New generation strategies: melody, harmony and rhythm

#### MG-222 — Constrained melody search

**Dependency:** MG-221. **Spec slug:** mg-222-constrained-melody-search. **Scope:** Implement bounded dynamic programming, forward-checking, bidirectional phrase completion, cadence-targeted search, exact-endpoint search, interval-budget search and rhythm-conditioned search. **Acceptance:** Seven distinct strategies with feasibility oracle, impossible constraints and seed tests.

```text
/speckit-specify MG-222 Constrained melody search: Implement bounded dynamic programming, forward-checking, bidirectional phrase completion, cadence-targeted search, exact-endpoint search, interval-budget search and rhythm-conditioned search. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Seven distinct strategies with feasibility oracle, impossible constraints and seed tests. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-222: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Constrained melody search; clarify how to demonstrate Seven distinct strategies with feasibility oracle, impossible constraints and seed tests. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-222: Inspect relevant existing modules and research register; design Implement bounded dynamic programming, forward-checking, bidirectional phrase completion, cadence-targeted search, exact-endpoint search, interval-budget search and rhythm-conditioned search using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Seven distinct strategies with feasibility oracle, impossible constraints and seed tests.
/speckit-checklist MG-222: Audit completeness and testability of Constrained melody search, especially Seven distinct strategies with feasibility oracle, impossible constraints and seed tests; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-222: Produce ordered test-first tasks for Implement bounded dynamic programming, forward-checking, bidirectional phrase completion, cadence-targeted search, exact-endpoint search, interval-budget search and rhythm-conditioned search; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Seven distinct strategies with feasibility oracle, impossible constraints and seed tests. Map each task to requirements.
/speckit-analyze MG-222: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Seven distinct strategies with feasibility oracle, impossible constraints and seed tests. Resolve high-severity gaps before implementation.
/speckit-implement MG-222: Execute scoped tasks for Implement bounded dynamic programming, forward-checking, bidirectional phrase completion, cadence-targeted search, exact-endpoint search, interval-budget search and rhythm-conditioned search. Prove Seven distinct strategies with feasibility oracle, impossible constraints and seed tests; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-222: If installed, review all Constrained melody search requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Seven distinct strategies with feasibility oracle, impossible constraints and seed tests.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-223 — Motivic transformation library

**Dependency:** MG-222. **Spec slug:** mg-223-motivic-transformation-library. **Scope:** Implement interval expansion/contraction, pitch rotation, rhythmic rotation, fragmentation, recombination, interpolation, displacement, augmentation/diminution variants and metric reinterpretation. **Acceptance:** Ten useful transforms with semantic identities and lock-aware fixtures.

```text
/speckit-specify MG-223 Motivic transformation library: Implement interval expansion/contraction, pitch rotation, rhythmic rotation, fragmentation, recombination, interpolation, displacement, augmentation/diminution variants and metric reinterpretation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Ten useful transforms with semantic identities and lock-aware fixtures. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-223: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Motivic transformation library; clarify how to demonstrate Ten useful transforms with semantic identities and lock-aware fixtures. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-223: Inspect relevant existing modules and research register; design Implement interval expansion/contraction, pitch rotation, rhythmic rotation, fragmentation, recombination, interpolation, displacement, augmentation/diminution variants and metric reinterpretation using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Ten useful transforms with semantic identities and lock-aware fixtures.
/speckit-checklist MG-223: Audit completeness and testability of Motivic transformation library, especially Ten useful transforms with semantic identities and lock-aware fixtures; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-223: Produce ordered test-first tasks for Implement interval expansion/contraction, pitch rotation, rhythmic rotation, fragmentation, recombination, interpolation, displacement, augmentation/diminution variants and metric reinterpretation; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Ten useful transforms with semantic identities and lock-aware fixtures. Map each task to requirements.
/speckit-analyze MG-223: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Ten useful transforms with semantic identities and lock-aware fixtures. Resolve high-severity gaps before implementation.
/speckit-implement MG-223: Execute scoped tasks for Implement interval expansion/contraction, pitch rotation, rhythmic rotation, fragmentation, recombination, interpolation, displacement, augmentation/diminution variants and metric reinterpretation. Prove Ten useful transforms with semantic identities and lock-aware fixtures; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-223: If installed, review all Motivic transformation library requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Ten useful transforms with semantic identities and lock-aware fixtures.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-224 — Phrase architecture

**Dependency:** MG-223. **Spec slug:** mg-224-phrase-architecture. **Scope:** Implement sentence form, period with contrasting consequent, compound period, rounded phrase, sequence-to-cadence, antecedent expansion, elision and phrase truncation. **Acceptance:** Eight distinguishable phrase structures with phrase-length and cadence tests.

```text
/speckit-specify MG-224 Phrase architecture: Implement sentence form, period with contrasting consequent, compound period, rounded phrase, sequence-to-cadence, antecedent expansion, elision and phrase truncation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Eight distinguishable phrase structures with phrase-length and cadence tests. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-224: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Phrase architecture; clarify how to demonstrate Eight distinguishable phrase structures with phrase-length and cadence tests. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-224: Inspect relevant existing modules and research register; design Implement sentence form, period with contrasting consequent, compound period, rounded phrase, sequence-to-cadence, antecedent expansion, elision and phrase truncation using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Eight distinguishable phrase structures with phrase-length and cadence tests.
/speckit-checklist MG-224: Audit completeness and testability of Phrase architecture, especially Eight distinguishable phrase structures with phrase-length and cadence tests; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-224: Produce ordered test-first tasks for Implement sentence form, period with contrasting consequent, compound period, rounded phrase, sequence-to-cadence, antecedent expansion, elision and phrase truncation; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Eight distinguishable phrase structures with phrase-length and cadence tests. Map each task to requirements.
/speckit-analyze MG-224: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Eight distinguishable phrase structures with phrase-length and cadence tests. Resolve high-severity gaps before implementation.
/speckit-implement MG-224: Execute scoped tasks for Implement sentence form, period with contrasting consequent, compound period, rounded phrase, sequence-to-cadence, antecedent expansion, elision and phrase truncation. Prove Eight distinguishable phrase structures with phrase-length and cadence tests; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-224: If installed, review all Phrase architecture requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Eight distinguishable phrase structures with phrase-length and cadence tests.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-225 — Melodic expectation

**Dependency:** MG-224. **Spec slug:** mg-225-melodic-expectation. **Scope:** Implement bounded implication-realization-inspired candidates, leap compensation, phrase arch with focal note, controlled surprise and repetition avoidance using original rules. **Acceptance:** Five independently reviewed variants, not replication of proprietary engines.

```text
/speckit-specify MG-225 Melodic expectation: Implement bounded implication-realization-inspired candidates, leap compensation, phrase arch with focal note, controlled surprise and repetition avoidance using original rules. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five independently reviewed variants, not replication of proprietary engines. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-225: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Melodic expectation; clarify how to demonstrate Five independently reviewed variants, not replication of proprietary engines. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-225: Inspect relevant existing modules and research register; design Implement bounded implication-realization-inspired candidates, leap compensation, phrase arch with focal note, controlled surprise and repetition avoidance using original rules using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Five independently reviewed variants, not replication of proprietary engines.
/speckit-checklist MG-225: Audit completeness and testability of Melodic expectation, especially Five independently reviewed variants, not replication of proprietary engines; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-225: Produce ordered test-first tasks for Implement bounded implication-realization-inspired candidates, leap compensation, phrase arch with focal note, controlled surprise and repetition avoidance using original rules; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Five independently reviewed variants, not replication of proprietary engines. Map each task to requirements.
/speckit-analyze MG-225: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Five independently reviewed variants, not replication of proprietary engines. Resolve high-severity gaps before implementation.
/speckit-implement MG-225: Execute scoped tasks for Implement bounded implication-realization-inspired candidates, leap compensation, phrase arch with focal note, controlled surprise and repetition avoidance using original rules. Prove Five independently reviewed variants, not replication of proprietary engines; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-225: If installed, review all Melodic expectation requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Five independently reviewed variants, not replication of proprietary engines.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-226 — Voice-leading optimization

**Dependency:** MG-225. **Spec slug:** mg-226-voice-leading-optimization. **Scope:** Implement shortest-path chord voicing, assignment-based voice motion, common-tone retention, contrary outer voices, register-aware voicing and spacing targets. **Acceptance:** Six strategies with brute-force small oracle and explicit infeasibility.

```text
/speckit-specify MG-226 Voice-leading optimization: Implement shortest-path chord voicing, assignment-based voice motion, common-tone retention, contrary outer voices, register-aware voicing and spacing targets. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six strategies with brute-force small oracle and explicit infeasibility. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-226: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Voice-leading optimization; clarify how to demonstrate Six strategies with brute-force small oracle and explicit infeasibility. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-226: Inspect relevant existing modules and research register; design Implement shortest-path chord voicing, assignment-based voice motion, common-tone retention, contrary outer voices, register-aware voicing and spacing targets using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six strategies with brute-force small oracle and explicit infeasibility.
/speckit-checklist MG-226: Audit completeness and testability of Voice-leading optimization, especially Six strategies with brute-force small oracle and explicit infeasibility; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-226: Produce ordered test-first tasks for Implement shortest-path chord voicing, assignment-based voice motion, common-tone retention, contrary outer voices, register-aware voicing and spacing targets; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six strategies with brute-force small oracle and explicit infeasibility. Map each task to requirements.
/speckit-analyze MG-226: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six strategies with brute-force small oracle and explicit infeasibility. Resolve high-severity gaps before implementation.
/speckit-implement MG-226: Execute scoped tasks for Implement shortest-path chord voicing, assignment-based voice motion, common-tone retention, contrary outer voices, register-aware voicing and spacing targets. Prove Six strategies with brute-force small oracle and explicit infeasibility; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-226: If installed, review all Voice-leading optimization requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six strategies with brute-force small oracle and explicit infeasibility.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-227 — Harmonic progressions

**Dependency:** MG-226. **Spec slug:** mg-227-harmonic-progressions. **Scope:** Implement circle-of-fifths, descending thirds, ascending fifths, pedal-point reharmonization, modal interchange, secondary-dominant chain, deceptive cadence and chromatic approach. **Acceptance:** Eight distinct harmonization strategies with harmonic map tests.

```text
/speckit-specify MG-227 Harmonic progressions: Implement circle-of-fifths, descending thirds, ascending fifths, pedal-point reharmonization, modal interchange, secondary-dominant chain, deceptive cadence and chromatic approach. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Eight distinct harmonization strategies with harmonic map tests. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-227: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Harmonic progressions; clarify how to demonstrate Eight distinct harmonization strategies with harmonic map tests. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-227: Inspect relevant existing modules and research register; design Implement circle-of-fifths, descending thirds, ascending fifths, pedal-point reharmonization, modal interchange, secondary-dominant chain, deceptive cadence and chromatic approach using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Eight distinct harmonization strategies with harmonic map tests.
/speckit-checklist MG-227: Audit completeness and testability of Harmonic progressions, especially Eight distinct harmonization strategies with harmonic map tests; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-227: Produce ordered test-first tasks for Implement circle-of-fifths, descending thirds, ascending fifths, pedal-point reharmonization, modal interchange, secondary-dominant chain, deceptive cadence and chromatic approach; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Eight distinct harmonization strategies with harmonic map tests. Map each task to requirements.
/speckit-analyze MG-227: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Eight distinct harmonization strategies with harmonic map tests. Resolve high-severity gaps before implementation.
/speckit-implement MG-227: Execute scoped tasks for Implement circle-of-fifths, descending thirds, ascending fifths, pedal-point reharmonization, modal interchange, secondary-dominant chain, deceptive cadence and chromatic approach. Prove Eight distinct harmonization strategies with harmonic map tests; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-227: If installed, review all Harmonic progressions requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Eight distinct harmonization strategies with harmonic map tests.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-228 — Tonal motion

**Dependency:** MG-227. **Spec slug:** mg-228-tonal-motion. **Scope:** Implement pivot modulation, common-tone modulation, direct modulation, sequential modulation, tonicization and return-to-tonic plan. **Acceptance:** Six strategies, explicit key segments and cadence boundaries.

```text
/speckit-specify MG-228 Tonal motion: Implement pivot modulation, common-tone modulation, direct modulation, sequential modulation, tonicization and return-to-tonic plan. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six strategies, explicit key segments and cadence boundaries. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-228: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Tonal motion; clarify how to demonstrate Six strategies, explicit key segments and cadence boundaries. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-228: Inspect relevant existing modules and research register; design Implement pivot modulation, common-tone modulation, direct modulation, sequential modulation, tonicization and return-to-tonic plan using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six strategies, explicit key segments and cadence boundaries.
/speckit-checklist MG-228: Audit completeness and testability of Tonal motion, especially Six strategies, explicit key segments and cadence boundaries; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-228: Produce ordered test-first tasks for Implement pivot modulation, common-tone modulation, direct modulation, sequential modulation, tonicization and return-to-tonic plan; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six strategies, explicit key segments and cadence boundaries. Map each task to requirements.
/speckit-analyze MG-228: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six strategies, explicit key segments and cadence boundaries. Resolve high-severity gaps before implementation.
/speckit-implement MG-228: Execute scoped tasks for Implement pivot modulation, common-tone modulation, direct modulation, sequential modulation, tonicization and return-to-tonic plan. Prove Six strategies, explicit key segments and cadence boundaries; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-228: If installed, review all Tonal motion requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six strategies, explicit key segments and cadence boundaries.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-229 — Counterpoint expansion

**Dependency:** MG-228. **Spec slug:** mg-229-counterpoint-expansion. **Scope:** Implement second-species, third-species, fourth-species suspension, florid, invertible two-part, contrary-motion and rhythmic imitation. **Acceptance:** Seven strategies with style-dependent rules, playable range and independence.

```text
/speckit-specify MG-229 Counterpoint expansion: Implement second-species, third-species, fourth-species suspension, florid, invertible two-part, contrary-motion and rhythmic imitation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Seven strategies with style-dependent rules, playable range and independence. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-229: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Counterpoint expansion; clarify how to demonstrate Seven strategies with style-dependent rules, playable range and independence. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-229: Inspect relevant existing modules and research register; design Implement second-species, third-species, fourth-species suspension, florid, invertible two-part, contrary-motion and rhythmic imitation using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Seven strategies with style-dependent rules, playable range and independence.
/speckit-checklist MG-229: Audit completeness and testability of Counterpoint expansion, especially Seven strategies with style-dependent rules, playable range and independence; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-229: Produce ordered test-first tasks for Implement second-species, third-species, fourth-species suspension, florid, invertible two-part, contrary-motion and rhythmic imitation; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Seven strategies with style-dependent rules, playable range and independence. Map each task to requirements.
/speckit-analyze MG-229: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Seven strategies with style-dependent rules, playable range and independence. Resolve high-severity gaps before implementation.
/speckit-implement MG-229: Execute scoped tasks for Implement second-species, third-species, fourth-species suspension, florid, invertible two-part, contrary-motion and rhythmic imitation. Prove Seven strategies with style-dependent rules, playable range and independence; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-229: If installed, review all Counterpoint expansion requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Seven strategies with style-dependent rules, playable range and independence.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-230 — Canonic and fugal forms

**Dependency:** MG-229. **Spec slug:** mg-230-canonic-and-fugal-forms. **Scope:** Implement delayed canon, interval canon, diminution canon, augmentation canon, stretto and subject/countersubject exposition. **Acceptance:** Six distinct forms with interval/time relationship oracles.

```text
/speckit-specify MG-230 Canonic and fugal forms: Implement delayed canon, interval canon, diminution canon, augmentation canon, stretto and subject/countersubject exposition. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six distinct forms with interval/time relationship oracles. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-230: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Canonic and fugal forms; clarify how to demonstrate Six distinct forms with interval/time relationship oracles. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-230: Inspect relevant existing modules and research register; design Implement delayed canon, interval canon, diminution canon, augmentation canon, stretto and subject/countersubject exposition using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six distinct forms with interval/time relationship oracles.
/speckit-checklist MG-230: Audit completeness and testability of Canonic and fugal forms, especially Six distinct forms with interval/time relationship oracles; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-230: Produce ordered test-first tasks for Implement delayed canon, interval canon, diminution canon, augmentation canon, stretto and subject/countersubject exposition; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six distinct forms with interval/time relationship oracles. Map each task to requirements.
/speckit-analyze MG-230: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six distinct forms with interval/time relationship oracles. Resolve high-severity gaps before implementation.
/speckit-implement MG-230: Execute scoped tasks for Implement delayed canon, interval canon, diminution canon, augmentation canon, stretto and subject/countersubject exposition. Prove Six distinct forms with interval/time relationship oracles; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-230: If installed, review all Canonic and fugal forms requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six distinct forms with interval/time relationship oracles.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-231 — Rhythm grammar

**Dependency:** MG-230. **Spec slug:** mg-231-rhythm-grammar. **Scope:** Implement additive groupings, metric displacement, complementary rhythms, hocket, hemiola, cross-rhythm and alternating density. **Acceptance:** Seven strategies with exact rational pulse and accent fixtures.

```text
/speckit-specify MG-231 Rhythm grammar: Implement additive groupings, metric displacement, complementary rhythms, hocket, hemiola, cross-rhythm and alternating density. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Seven strategies with exact rational pulse and accent fixtures. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-231: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Rhythm grammar; clarify how to demonstrate Seven strategies with exact rational pulse and accent fixtures. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-231: Inspect relevant existing modules and research register; design Implement additive groupings, metric displacement, complementary rhythms, hocket, hemiola, cross-rhythm and alternating density using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Seven strategies with exact rational pulse and accent fixtures.
/speckit-checklist MG-231: Audit completeness and testability of Rhythm grammar, especially Seven strategies with exact rational pulse and accent fixtures; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-231: Produce ordered test-first tasks for Implement additive groupings, metric displacement, complementary rhythms, hocket, hemiola, cross-rhythm and alternating density; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Seven strategies with exact rational pulse and accent fixtures. Map each task to requirements.
/speckit-analyze MG-231: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Seven strategies with exact rational pulse and accent fixtures. Resolve high-severity gaps before implementation.
/speckit-implement MG-231: Execute scoped tasks for Implement additive groupings, metric displacement, complementary rhythms, hocket, hemiola, cross-rhythm and alternating density. Prove Seven strategies with exact rational pulse and accent fixtures; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-231: If installed, review all Rhythm grammar requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Seven strategies with exact rational pulse and accent fixtures.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-232 — Groove algorithms

**Dependency:** MG-231. **Spec slug:** mg-232-groove-algorithms. **Scope:** Implement accent redistribution, correlated timing deviations, laid-back bass, push-pull ensemble, swing ratio curve and ghost-note variation. **Acceptance:** Six distinct approaches; zero amount identity and bounded timing.

```text
/speckit-specify MG-232 Groove algorithms: Implement accent redistribution, correlated timing deviations, laid-back bass, push-pull ensemble, swing ratio curve and ghost-note variation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six distinct approaches; zero amount identity and bounded timing. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-232: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Groove algorithms; clarify how to demonstrate Six distinct approaches; zero amount identity and bounded timing. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-232: Inspect relevant existing modules and research register; design Implement accent redistribution, correlated timing deviations, laid-back bass, push-pull ensemble, swing ratio curve and ghost-note variation using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six distinct approaches; zero amount identity and bounded timing.
/speckit-checklist MG-232: Audit completeness and testability of Groove algorithms, especially Six distinct approaches; zero amount identity and bounded timing; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-232: Produce ordered test-first tasks for Implement accent redistribution, correlated timing deviations, laid-back bass, push-pull ensemble, swing ratio curve and ghost-note variation; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six distinct approaches; zero amount identity and bounded timing. Map each task to requirements.
/speckit-analyze MG-232: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six distinct approaches; zero amount identity and bounded timing. Resolve high-severity gaps before implementation.
/speckit-implement MG-232: Execute scoped tasks for Implement accent redistribution, correlated timing deviations, laid-back bass, push-pull ensemble, swing ratio curve and ghost-note variation. Prove Six distinct approaches; zero amount identity and bounded timing; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-232: If installed, review all Groove algorithms requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six distinct approaches; zero amount identity and bounded timing.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-233 — Percussion composition

**Dependency:** MG-232. **Spec slug:** mg-233-percussion-composition. **Scope:** Implement call-response drum phrases, orchestrated tom fills, brush-inspired accents, breakbeat variation, ostinato development and phrase-boundary fills. **Acceptance:** Six distinct strategies and correct GM note mapping.

```text
/speckit-specify MG-233 Percussion composition: Implement call-response drum phrases, orchestrated tom fills, brush-inspired accents, breakbeat variation, ostinato development and phrase-boundary fills. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six distinct strategies and correct GM note mapping. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-233: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Percussion composition; clarify how to demonstrate Six distinct strategies and correct GM note mapping. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-233: Inspect relevant existing modules and research register; design Implement call-response drum phrases, orchestrated tom fills, brush-inspired accents, breakbeat variation, ostinato development and phrase-boundary fills using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six distinct strategies and correct GM note mapping.
/speckit-checklist MG-233: Audit completeness and testability of Percussion composition, especially Six distinct strategies and correct GM note mapping; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-233: Produce ordered test-first tasks for Implement call-response drum phrases, orchestrated tom fills, brush-inspired accents, breakbeat variation, ostinato development and phrase-boundary fills; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six distinct strategies and correct GM note mapping. Map each task to requirements.
/speckit-analyze MG-233: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six distinct strategies and correct GM note mapping. Resolve high-severity gaps before implementation.
/speckit-implement MG-233: Execute scoped tasks for Implement call-response drum phrases, orchestrated tom fills, brush-inspired accents, breakbeat variation, ostinato development and phrase-boundary fills. Prove Six distinct strategies and correct GM note mapping; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-233: If installed, review all Percussion composition requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six distinct strategies and correct GM note mapping.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-234 — Bass interaction

**Dependency:** MG-233. **Spec slug:** mg-234-bass-interaction. **Scope:** Implement contrary-to-lead bass, syncopated anticipations, chromatic approach walking, delayed-root bass, pedal-to-walking transition and call-response bass. **Acceptance:** Six strategies with chord/pulse constraints.

```text
/speckit-specify MG-234 Bass interaction: Implement contrary-to-lead bass, syncopated anticipations, chromatic approach walking, delayed-root bass, pedal-to-walking transition and call-response bass. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six strategies with chord/pulse constraints. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-234: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Bass interaction; clarify how to demonstrate Six strategies with chord/pulse constraints. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-234: Inspect relevant existing modules and research register; design Implement contrary-to-lead bass, syncopated anticipations, chromatic approach walking, delayed-root bass, pedal-to-walking transition and call-response bass using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six strategies with chord/pulse constraints.
/speckit-checklist MG-234: Audit completeness and testability of Bass interaction, especially Six strategies with chord/pulse constraints; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-234: Produce ordered test-first tasks for Implement contrary-to-lead bass, syncopated anticipations, chromatic approach walking, delayed-root bass, pedal-to-walking transition and call-response bass; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six strategies with chord/pulse constraints. Map each task to requirements.
/speckit-analyze MG-234: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six strategies with chord/pulse constraints. Resolve high-severity gaps before implementation.
/speckit-implement MG-234: Execute scoped tasks for Implement contrary-to-lead bass, syncopated anticipations, chromatic approach walking, delayed-root bass, pedal-to-walking transition and call-response bass. Prove Six strategies with chord/pulse constraints; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-234: If installed, review all Bass interaction requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six strategies with chord/pulse constraints.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-235 — Accompaniment textures

**Dependency:** MG-234. **Spec slug:** mg-235-accompaniment-textures. **Scope:** Implement stride, ragtime-style alternating accompaniment, waltz, ostinato development, broken chord contrary motion and sparse comping response. **Acceptance:** Six genre-neutral or idiomatic strategies, no copied repertoire.

```text
/speckit-specify MG-235 Accompaniment textures: Implement stride, ragtime-style alternating accompaniment, waltz, ostinato development, broken chord contrary motion and sparse comping response. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six genre-neutral or idiomatic strategies, no copied repertoire. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-235: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Accompaniment textures; clarify how to demonstrate Six genre-neutral or idiomatic strategies, no copied repertoire. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-235: Inspect relevant existing modules and research register; design Implement stride, ragtime-style alternating accompaniment, waltz, ostinato development, broken chord contrary motion and sparse comping response using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six genre-neutral or idiomatic strategies, no copied repertoire.
/speckit-checklist MG-235: Audit completeness and testability of Accompaniment textures, especially Six genre-neutral or idiomatic strategies, no copied repertoire; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-235: Produce ordered test-first tasks for Implement stride, ragtime-style alternating accompaniment, waltz, ostinato development, broken chord contrary motion and sparse comping response; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six genre-neutral or idiomatic strategies, no copied repertoire. Map each task to requirements.
/speckit-analyze MG-235: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six genre-neutral or idiomatic strategies, no copied repertoire. Resolve high-severity gaps before implementation.
/speckit-implement MG-235: Execute scoped tasks for Implement stride, ragtime-style alternating accompaniment, waltz, ostinato development, broken chord contrary motion and sparse comping response. Prove Six genre-neutral or idiomatic strategies, no copied repertoire; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-235: If installed, review all Accompaniment textures requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six genre-neutral or idiomatic strategies, no copied repertoire.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-236 — Arpeggio extensions

**Dependency:** MG-235. **Spec slug:** mg-236-arpeggio-extensions. **Scope:** Implement pendulum with skipped endpoints, alternating inversion, rhythmic masking, register exchange, interleaved chord sets and phase-shifted arpeggiation. **Acceptance:** Six distinct strategies with order/duration tests.

```text
/speckit-specify MG-236 Arpeggio extensions: Implement pendulum with skipped endpoints, alternating inversion, rhythmic masking, register exchange, interleaved chord sets and phase-shifted arpeggiation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six distinct strategies with order/duration tests. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-236: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Arpeggio extensions; clarify how to demonstrate Six distinct strategies with order/duration tests. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-236: Inspect relevant existing modules and research register; design Implement pendulum with skipped endpoints, alternating inversion, rhythmic masking, register exchange, interleaved chord sets and phase-shifted arpeggiation using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six distinct strategies with order/duration tests.
/speckit-checklist MG-236: Audit completeness and testability of Arpeggio extensions, especially Six distinct strategies with order/duration tests; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-236: Produce ordered test-first tasks for Implement pendulum with skipped endpoints, alternating inversion, rhythmic masking, register exchange, interleaved chord sets and phase-shifted arpeggiation; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six distinct strategies with order/duration tests. Map each task to requirements.
/speckit-analyze MG-236: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six distinct strategies with order/duration tests. Resolve high-severity gaps before implementation.
/speckit-implement MG-236: Execute scoped tasks for Implement pendulum with skipped endpoints, alternating inversion, rhythmic masking, register exchange, interleaved chord sets and phase-shifted arpeggiation. Prove Six distinct strategies with order/duration tests; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-236: If installed, review all Arpeggio extensions requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six distinct strategies with order/duration tests.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

### Phase — New generation strategies: math, arrangement and expressive production

#### MG-237 — Integer sequence research

**Dependency:** MG-236. **Spec slug:** mg-237-integer-sequence-research. **Scope:** Implement prime-gap, Golomb, van der Corput, Beatty, Stern-Brocot and Rudin-Shapiro mappings within musical constraints. **Acceptance:** Six bounded strategies with known reference sequences.

```text
/speckit-specify MG-237 Integer sequence research: Implement prime-gap, Golomb, van der Corput, Beatty, Stern-Brocot and Rudin-Shapiro mappings within musical constraints. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six bounded strategies with known reference sequences. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-237: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Integer sequence research; clarify how to demonstrate Six bounded strategies with known reference sequences. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-237: Inspect relevant existing modules and research register; design Implement prime-gap, Golomb, van der Corput, Beatty, Stern-Brocot and Rudin-Shapiro mappings within musical constraints using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six bounded strategies with known reference sequences.
/speckit-checklist MG-237: Audit completeness and testability of Integer sequence research, especially Six bounded strategies with known reference sequences; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-237: Produce ordered test-first tasks for Implement prime-gap, Golomb, van der Corput, Beatty, Stern-Brocot and Rudin-Shapiro mappings within musical constraints; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six bounded strategies with known reference sequences. Map each task to requirements.
/speckit-analyze MG-237: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six bounded strategies with known reference sequences. Resolve high-severity gaps before implementation.
/speckit-implement MG-237: Execute scoped tasks for Implement prime-gap, Golomb, van der Corput, Beatty, Stern-Brocot and Rudin-Shapiro mappings within musical constraints. Prove Six bounded strategies with known reference sequences; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-237: If installed, review all Integer sequence research requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six bounded strategies with known reference sequences.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-238 — Dynamical systems research

**Dependency:** MG-237. **Spec slug:** mg-238-dynamical-systems-research. **Scope:** Implement Rössler, Thomas, Ikeda, tent, circle and standard-map musical mappings. **Acceptance:** Six finite bounded deterministic strategies, independent numeric references.

```text
/speckit-specify MG-238 Dynamical systems research: Implement Rössler, Thomas, Ikeda, tent, circle and standard-map musical mappings. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six finite bounded deterministic strategies, independent numeric references. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-238: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Dynamical systems research; clarify how to demonstrate Six finite bounded deterministic strategies, independent numeric references. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-238: Inspect relevant existing modules and research register; design Implement Rössler, Thomas, Ikeda, tent, circle and standard-map musical mappings using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six finite bounded deterministic strategies, independent numeric references.
/speckit-checklist MG-238: Audit completeness and testability of Dynamical systems research, especially Six finite bounded deterministic strategies, independent numeric references; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-238: Produce ordered test-first tasks for Implement Rössler, Thomas, Ikeda, tent, circle and standard-map musical mappings; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six finite bounded deterministic strategies, independent numeric references. Map each task to requirements.
/speckit-analyze MG-238: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six finite bounded deterministic strategies, independent numeric references. Resolve high-severity gaps before implementation.
/speckit-implement MG-238: Execute scoped tasks for Implement Rössler, Thomas, Ikeda, tent, circle and standard-map musical mappings. Prove Six finite bounded deterministic strategies, independent numeric references; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-238: If installed, review all Dynamical systems research requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six finite bounded deterministic strategies, independent numeric references.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-239 — Reaction-diffusion and automata

**Dependency:** MG-238. **Spec slug:** mg-239-reaction-diffusion-and-automata. **Scope:** Implement Gray-Scott-inspired rhythm mapping, excitable media, reversible elementary automata, cyclic automata and coupled cell rhythms. **Acceptance:** Five strategies with bounded grids and reference steps.

```text
/speckit-specify MG-239 Reaction-diffusion and automata: Implement Gray-Scott-inspired rhythm mapping, excitable media, reversible elementary automata, cyclic automata and coupled cell rhythms. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five strategies with bounded grids and reference steps. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-239: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Reaction-diffusion and automata; clarify how to demonstrate Five strategies with bounded grids and reference steps. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-239: Inspect relevant existing modules and research register; design Implement Gray-Scott-inspired rhythm mapping, excitable media, reversible elementary automata, cyclic automata and coupled cell rhythms using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Five strategies with bounded grids and reference steps.
/speckit-checklist MG-239: Audit completeness and testability of Reaction-diffusion and automata, especially Five strategies with bounded grids and reference steps; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-239: Produce ordered test-first tasks for Implement Gray-Scott-inspired rhythm mapping, excitable media, reversible elementary automata, cyclic automata and coupled cell rhythms; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Five strategies with bounded grids and reference steps. Map each task to requirements.
/speckit-analyze MG-239: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Five strategies with bounded grids and reference steps. Resolve high-severity gaps before implementation.
/speckit-implement MG-239: Execute scoped tasks for Implement Gray-Scott-inspired rhythm mapping, excitable media, reversible elementary automata, cyclic automata and coupled cell rhythms. Prove Five strategies with bounded grids and reference steps; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-239: If installed, review all Reaction-diffusion and automata requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Five strategies with bounded grids and reference steps.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-240 — Graph-based composition

**Dependency:** MG-239. **Spec slug:** mg-240-graph-based-composition. **Scope:** Implement scale-degree graph walk, chord-transition graph, shortest-path motif connection, Eulerian phrase traversal and spanning-tree thematic form. **Acceptance:** Five strategies with graph oracle and disconnected failure.

```text
/speckit-specify MG-240 Graph-based composition: Implement scale-degree graph walk, chord-transition graph, shortest-path motif connection, Eulerian phrase traversal and spanning-tree thematic form. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five strategies with graph oracle and disconnected failure. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-240: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Graph-based composition; clarify how to demonstrate Five strategies with graph oracle and disconnected failure. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-240: Inspect relevant existing modules and research register; design Implement scale-degree graph walk, chord-transition graph, shortest-path motif connection, Eulerian phrase traversal and spanning-tree thematic form using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Five strategies with graph oracle and disconnected failure.
/speckit-checklist MG-240: Audit completeness and testability of Graph-based composition, especially Five strategies with graph oracle and disconnected failure; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-240: Produce ordered test-first tasks for Implement scale-degree graph walk, chord-transition graph, shortest-path motif connection, Eulerian phrase traversal and spanning-tree thematic form; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Five strategies with graph oracle and disconnected failure. Map each task to requirements.
/speckit-analyze MG-240: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Five strategies with graph oracle and disconnected failure. Resolve high-severity gaps before implementation.
/speckit-implement MG-240: Execute scoped tasks for Implement scale-degree graph walk, chord-transition graph, shortest-path motif connection, Eulerian phrase traversal and spanning-tree thematic form. Prove Five strategies with graph oracle and disconnected failure; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-240: If installed, review all Graph-based composition requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Five strategies with graph oracle and disconnected failure.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-241 — Stochastic phrase design

**Dependency:** MG-240. **Spec slug:** mg-241-stochastic-phrase-design. **Scope:** Implement constrained first-order sampling with backward feasibility, renewal processes, correlated random walk, weighted grammar and duration-conditioned sampling. **Acceptance:** Five strategies using original fixtures, no learned commercial corpus.

```text
/speckit-specify MG-241 Stochastic phrase design: Implement constrained first-order sampling with backward feasibility, renewal processes, correlated random walk, weighted grammar and duration-conditioned sampling. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five strategies using original fixtures, no learned commercial corpus. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-241: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Stochastic phrase design; clarify how to demonstrate Five strategies using original fixtures, no learned commercial corpus. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-241: Inspect relevant existing modules and research register; design Implement constrained first-order sampling with backward feasibility, renewal processes, correlated random walk, weighted grammar and duration-conditioned sampling using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Five strategies using original fixtures, no learned commercial corpus.
/speckit-checklist MG-241: Audit completeness and testability of Stochastic phrase design, especially Five strategies using original fixtures, no learned commercial corpus; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-241: Produce ordered test-first tasks for Implement constrained first-order sampling with backward feasibility, renewal processes, correlated random walk, weighted grammar and duration-conditioned sampling; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Five strategies using original fixtures, no learned commercial corpus. Map each task to requirements.
/speckit-analyze MG-241: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Five strategies using original fixtures, no learned commercial corpus. Resolve high-severity gaps before implementation.
/speckit-implement MG-241: Execute scoped tasks for Implement constrained first-order sampling with backward feasibility, renewal processes, correlated random walk, weighted grammar and duration-conditioned sampling. Prove Five strategies using original fixtures, no learned commercial corpus; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-241: If installed, review all Stochastic phrase design requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Five strategies using original fixtures, no learned commercial corpus.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-242 — Spectral and acoustic mappings

**Dependency:** MG-241. **Spec slug:** mg-242-spectral-and-acoustic-mappings. **Scope:** Implement harmonic partial ranking, inharmonic partial mapping, modal vibration contours, interference rhythms and beat-frequency accents. **Acceptance:** Five strategies with controlled pitch quantization.

```text
/speckit-specify MG-242 Spectral and acoustic mappings: Implement harmonic partial ranking, inharmonic partial mapping, modal vibration contours, interference rhythms and beat-frequency accents. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five strategies with controlled pitch quantization. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-242: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Spectral and acoustic mappings; clarify how to demonstrate Five strategies with controlled pitch quantization. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-242: Inspect relevant existing modules and research register; design Implement harmonic partial ranking, inharmonic partial mapping, modal vibration contours, interference rhythms and beat-frequency accents using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Five strategies with controlled pitch quantization.
/speckit-checklist MG-242: Audit completeness and testability of Spectral and acoustic mappings, especially Five strategies with controlled pitch quantization; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-242: Produce ordered test-first tasks for Implement harmonic partial ranking, inharmonic partial mapping, modal vibration contours, interference rhythms and beat-frequency accents; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Five strategies with controlled pitch quantization. Map each task to requirements.
/speckit-analyze MG-242: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Five strategies with controlled pitch quantization. Resolve high-severity gaps before implementation.
/speckit-implement MG-242: Execute scoped tasks for Implement harmonic partial ranking, inharmonic partial mapping, modal vibration contours, interference rhythms and beat-frequency accents. Prove Five strategies with controlled pitch quantization; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-242: If installed, review all Spectral and acoustic mappings requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Five strategies with controlled pitch quantization.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-243 — Minimalism and phase

**Dependency:** MG-242. **Spec slug:** mg-243-minimalism-and-phase. **Scope:** Implement additive process, subtractive process, gradual phase shift, rhythmic permutation and register accumulation. **Acceptance:** Five distinctive transformations with bounded phase cycles.

```text
/speckit-specify MG-243 Minimalism and phase: Implement additive process, subtractive process, gradual phase shift, rhythmic permutation and register accumulation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five distinctive transformations with bounded phase cycles. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-243: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Minimalism and phase; clarify how to demonstrate Five distinctive transformations with bounded phase cycles. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-243: Inspect relevant existing modules and research register; design Implement additive process, subtractive process, gradual phase shift, rhythmic permutation and register accumulation using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Five distinctive transformations with bounded phase cycles.
/speckit-checklist MG-243: Audit completeness and testability of Minimalism and phase, especially Five distinctive transformations with bounded phase cycles; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-243: Produce ordered test-first tasks for Implement additive process, subtractive process, gradual phase shift, rhythmic permutation and register accumulation; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Five distinctive transformations with bounded phase cycles. Map each task to requirements.
/speckit-analyze MG-243: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Five distinctive transformations with bounded phase cycles. Resolve high-severity gaps before implementation.
/speckit-implement MG-243: Execute scoped tasks for Implement additive process, subtractive process, gradual phase shift, rhythmic permutation and register accumulation. Prove Five distinctive transformations with bounded phase cycles; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-243: If installed, review all Minimalism and phase requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Five distinctive transformations with bounded phase cycles.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-244 — Algorithmic form

**Dependency:** MG-243. **Spec slug:** mg-244-algorithmic-form. **Scope:** Implement rondo, variation set, arch form, sonata-inspired exposition/development/recapitulation, passacaglia and ground bass development. **Acceptance:** Six form strategies, theme return and exact duration.

```text
/speckit-specify MG-244 Algorithmic form: Implement rondo, variation set, arch form, sonata-inspired exposition/development/recapitulation, passacaglia and ground bass development. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six form strategies, theme return and exact duration. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-244: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Algorithmic form; clarify how to demonstrate Six form strategies, theme return and exact duration. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-244: Inspect relevant existing modules and research register; design Implement rondo, variation set, arch form, sonata-inspired exposition/development/recapitulation, passacaglia and ground bass development using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six form strategies, theme return and exact duration.
/speckit-checklist MG-244: Audit completeness and testability of Algorithmic form, especially Six form strategies, theme return and exact duration; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-244: Produce ordered test-first tasks for Implement rondo, variation set, arch form, sonata-inspired exposition/development/recapitulation, passacaglia and ground bass development; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six form strategies, theme return and exact duration. Map each task to requirements.
/speckit-analyze MG-244: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six form strategies, theme return and exact duration. Resolve high-severity gaps before implementation.
/speckit-implement MG-244: Execute scoped tasks for Implement rondo, variation set, arch form, sonata-inspired exposition/development/recapitulation, passacaglia and ground bass development. Prove Six form strategies, theme return and exact duration; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-244: If installed, review all Algorithmic form requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six form strategies, theme return and exact duration.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-245 — Narrative energy planning

**Dependency:** MG-244. **Spec slug:** mg-245-narrative-energy-planning. **Scope:** Implement piecewise tension/energy targets, density staging, delayed climax, multiple climaxes and controlled release. **Acceptance:** Five arrangement strategies with target curve comparisons.

```text
/speckit-specify MG-245 Narrative energy planning: Implement piecewise tension/energy targets, density staging, delayed climax, multiple climaxes and controlled release. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five arrangement strategies with target curve comparisons. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-245: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Narrative energy planning; clarify how to demonstrate Five arrangement strategies with target curve comparisons. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-245: Inspect relevant existing modules and research register; design Implement piecewise tension/energy targets, density staging, delayed climax, multiple climaxes and controlled release using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Five arrangement strategies with target curve comparisons.
/speckit-checklist MG-245: Audit completeness and testability of Narrative energy planning, especially Five arrangement strategies with target curve comparisons; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-245: Produce ordered test-first tasks for Implement piecewise tension/energy targets, density staging, delayed climax, multiple climaxes and controlled release; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Five arrangement strategies with target curve comparisons. Map each task to requirements.
/speckit-analyze MG-245: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Five arrangement strategies with target curve comparisons. Resolve high-severity gaps before implementation.
/speckit-implement MG-245: Execute scoped tasks for Implement piecewise tension/energy targets, density staging, delayed climax, multiple climaxes and controlled release. Prove Five arrangement strategies with target curve comparisons; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-245: If installed, review all Narrative energy planning requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Five arrangement strategies with target curve comparisons.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-246 — Orchestration textures

**Dependency:** MG-245. **Spec slug:** mg-246-orchestration-textures. **Scope:** Implement register partition, timbral handoff, octave doubling, antiphonal sections, sparse-to-dense layering and melody foregrounding. **Acceptance:** Six strategies with range, density and role tests.

```text
/speckit-specify MG-246 Orchestration textures: Implement register partition, timbral handoff, octave doubling, antiphonal sections, sparse-to-dense layering and melody foregrounding. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six strategies with range, density and role tests. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-246: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Orchestration textures; clarify how to demonstrate Six strategies with range, density and role tests. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-246: Inspect relevant existing modules and research register; design Implement register partition, timbral handoff, octave doubling, antiphonal sections, sparse-to-dense layering and melody foregrounding using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six strategies with range, density and role tests.
/speckit-checklist MG-246: Audit completeness and testability of Orchestration textures, especially Six strategies with range, density and role tests; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-246: Produce ordered test-first tasks for Implement register partition, timbral handoff, octave doubling, antiphonal sections, sparse-to-dense layering and melody foregrounding; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six strategies with range, density and role tests. Map each task to requirements.
/speckit-analyze MG-246: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six strategies with range, density and role tests. Resolve high-severity gaps before implementation.
/speckit-implement MG-246: Execute scoped tasks for Implement register partition, timbral handoff, octave doubling, antiphonal sections, sparse-to-dense layering and melody foregrounding. Prove Six strategies with range, density and role tests; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-246: If installed, review all Orchestration textures requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six strategies with range, density and role tests.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-247 — Instrument idioms

**Dependency:** MG-246. **Spec slug:** mg-247-instrument-idioms. **Scope:** Implement piano hand allocation, string section divisi, guitar-friendly voicing, wind breath rests and brass call-response. **Acceptance:** Five strategies with practical constraints and exceptions.

```text
/speckit-specify MG-247 Instrument idioms: Implement piano hand allocation, string section divisi, guitar-friendly voicing, wind breath rests and brass call-response. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five strategies with practical constraints and exceptions. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-247: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Instrument idioms; clarify how to demonstrate Five strategies with practical constraints and exceptions. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-247: Inspect relevant existing modules and research register; design Implement piano hand allocation, string section divisi, guitar-friendly voicing, wind breath rests and brass call-response using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Five strategies with practical constraints and exceptions.
/speckit-checklist MG-247: Audit completeness and testability of Instrument idioms, especially Five strategies with practical constraints and exceptions; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-247: Produce ordered test-first tasks for Implement piano hand allocation, string section divisi, guitar-friendly voicing, wind breath rests and brass call-response; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Five strategies with practical constraints and exceptions. Map each task to requirements.
/speckit-analyze MG-247: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Five strategies with practical constraints and exceptions. Resolve high-severity gaps before implementation.
/speckit-implement MG-247: Execute scoped tasks for Implement piano hand allocation, string section divisi, guitar-friendly voicing, wind breath rests and brass call-response. Prove Five strategies with practical constraints and exceptions; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-247: If installed, review all Instrument idioms requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Five strategies with practical constraints and exceptions.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-248 — Expression generation

**Dependency:** MG-247. **Spec slug:** mg-248-expression-generation. **Scope:** Implement phrase crescendo, cadence ritardando, articulation contrast, accent shaping, rubato compensation and coordinated ensemble timing. **Acceptance:** Six strategies preserving note lifecycle and global duration.

```text
/speckit-specify MG-248 Expression generation: Implement phrase crescendo, cadence ritardando, articulation contrast, accent shaping, rubato compensation and coordinated ensemble timing. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six strategies preserving note lifecycle and global duration. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-248: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Expression generation; clarify how to demonstrate Six strategies preserving note lifecycle and global duration. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-248: Inspect relevant existing modules and research register; design Implement phrase crescendo, cadence ritardando, articulation contrast, accent shaping, rubato compensation and coordinated ensemble timing using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Six strategies preserving note lifecycle and global duration.
/speckit-checklist MG-248: Audit completeness and testability of Expression generation, especially Six strategies preserving note lifecycle and global duration; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-248: Produce ordered test-first tasks for Implement phrase crescendo, cadence ritardando, articulation contrast, accent shaping, rubato compensation and coordinated ensemble timing; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Six strategies preserving note lifecycle and global duration. Map each task to requirements.
/speckit-analyze MG-248: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Six strategies preserving note lifecycle and global duration. Resolve high-severity gaps before implementation.
/speckit-implement MG-248: Execute scoped tasks for Implement phrase crescendo, cadence ritardando, articulation contrast, accent shaping, rubato compensation and coordinated ensemble timing. Prove Six strategies preserving note lifecycle and global duration; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-248: If installed, review all Expression generation requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Six strategies preserving note lifecycle and global duration.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-249 — Transition generation

**Dependency:** MG-248. **Spec slug:** mg-249-transition-generation. **Scope:** Implement harmonic pivot bridge, rhythmic thinning, motif pickup, drum fill, dropout, register sweep and energy ramp. **Acceptance:** Seven strategies respecting exact transition window.

```text
/speckit-specify MG-249 Transition generation: Implement harmonic pivot bridge, rhythmic thinning, motif pickup, drum fill, dropout, register sweep and energy ramp. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Seven strategies respecting exact transition window. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-249: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Transition generation; clarify how to demonstrate Seven strategies respecting exact transition window. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-249: Inspect relevant existing modules and research register; design Implement harmonic pivot bridge, rhythmic thinning, motif pickup, drum fill, dropout, register sweep and energy ramp using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Seven strategies respecting exact transition window.
/speckit-checklist MG-249: Audit completeness and testability of Transition generation, especially Seven strategies respecting exact transition window; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-249: Produce ordered test-first tasks for Implement harmonic pivot bridge, rhythmic thinning, motif pickup, drum fill, dropout, register sweep and energy ramp; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Seven strategies respecting exact transition window. Map each task to requirements.
/speckit-analyze MG-249: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Seven strategies respecting exact transition window. Resolve high-severity gaps before implementation.
/speckit-implement MG-249: Execute scoped tasks for Implement harmonic pivot bridge, rhythmic thinning, motif pickup, drum fill, dropout, register sweep and energy ramp. Prove Seven strategies respecting exact transition window; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-249: If installed, review all Transition generation requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Seven strategies respecting exact transition window.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-250 — Genre profiles

**Dependency:** MG-249. **Spec slug:** mg-250-genre-profiles. **Scope:** Add at least 40 meaningful additional profiles including electronic, acoustic, jazz, classical, ambient and experimental styles. **Acceptance:** 50 total profiles with distinct documented form, groove, harmony, roles and tests; no artist cloning.

```text
/speckit-specify MG-250 Genre profiles: Add at least 40 meaningful additional profiles including electronic, acoustic, jazz, classical, ambient and experimental styles. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: 50 total profiles with distinct documented form, groove, harmony, roles and tests; no artist cloning. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-250: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Genre profiles; clarify how to demonstrate 50 total profiles with distinct documented form, groove, harmony, roles and tests; no artist cloning. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-250: Inspect relevant existing modules and research register; design Add at least 40 meaningful additional profiles including electronic, acoustic, jazz, classical, ambient and experimental styles using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate 50 total profiles with distinct documented form, groove, harmony, roles and tests; no artist cloning.
/speckit-checklist MG-250: Audit completeness and testability of Genre profiles, especially 50 total profiles with distinct documented form, groove, harmony, roles and tests; no artist cloning; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-250: Produce ordered test-first tasks for Add at least 40 meaningful additional profiles including electronic, acoustic, jazz, classical, ambient and experimental styles; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for 50 total profiles with distinct documented form, groove, harmony, roles and tests; no artist cloning. Map each task to requirements.
/speckit-analyze MG-250: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for 50 total profiles with distinct documented form, groove, harmony, roles and tests; no artist cloning. Resolve high-severity gaps before implementation.
/speckit-implement MG-250: Execute scoped tasks for Add at least 40 meaningful additional profiles including electronic, acoustic, jazz, classical, ambient and experimental styles. Prove 50 total profiles with distinct documented form, groove, harmony, roles and tests; no artist cloning; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-250: If installed, review all Genre profiles requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains 50 total profiles with distinct documented form, groove, harmony, roles and tests; no artist cloning.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-251 — Arrangement template catalog

**Dependency:** MG-250. **Spec slug:** mg-251-arrangement-template-catalog. **Scope:** Add at least 100 meaningful form templates covering 1–20 minute songs and multiple meters. **Acceptance:** All compile, duration validated, no duplicate aliases.

```text
/speckit-specify MG-251 Arrangement template catalog: Add at least 100 meaningful form templates covering 1–20 minute songs and multiple meters. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: All compile, duration validated, no duplicate aliases. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-251: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Arrangement template catalog; clarify how to demonstrate All compile, duration validated, no duplicate aliases. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-251: Inspect relevant existing modules and research register; design Add at least 100 meaningful form templates covering 1–20 minute songs and multiple meters using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate All compile, duration validated, no duplicate aliases.
/speckit-checklist MG-251: Audit completeness and testability of Arrangement template catalog, especially All compile, duration validated, no duplicate aliases; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-251: Produce ordered test-first tasks for Add at least 100 meaningful form templates covering 1–20 minute songs and multiple meters; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for All compile, duration validated, no duplicate aliases. Map each task to requirements.
/speckit-analyze MG-251: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for All compile, duration validated, no duplicate aliases. Resolve high-severity gaps before implementation.
/speckit-implement MG-251: Execute scoped tasks for Add at least 100 meaningful form templates covering 1–20 minute songs and multiple meters. Prove All compile, duration validated, no duplicate aliases; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-251: If installed, review all Arrangement template catalog requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains All compile, duration validated, no duplicate aliases.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-252 — Catalog integration

**Dependency:** MG-251. **Spec slug:** mg-252-catalog-integration. **Scope:** Register and document all new strategies with stable IDs, parameter schemas, provenance, fixtures and opt-in defaults. **Acceptance:** At least 250 total valid distinct strategies, old fixture hashes preserved unless explicit version bump.

```text
/speckit-specify MG-252 Catalog integration: Register and document all new strategies with stable IDs, parameter schemas, provenance, fixtures and opt-in defaults. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: At least 250 total valid distinct strategies, old fixture hashes preserved unless explicit version bump. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-252: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Catalog integration; clarify how to demonstrate At least 250 total valid distinct strategies, old fixture hashes preserved unless explicit version bump. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-252: Inspect relevant existing modules and research register; design Register and document all new strategies with stable IDs, parameter schemas, provenance, fixtures and opt-in defaults using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate At least 250 total valid distinct strategies, old fixture hashes preserved unless explicit version bump.
/speckit-checklist MG-252: Audit completeness and testability of Catalog integration, especially At least 250 total valid distinct strategies, old fixture hashes preserved unless explicit version bump; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-252: Produce ordered test-first tasks for Register and document all new strategies with stable IDs, parameter schemas, provenance, fixtures and opt-in defaults; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for At least 250 total valid distinct strategies, old fixture hashes preserved unless explicit version bump. Map each task to requirements.
/speckit-analyze MG-252: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for At least 250 total valid distinct strategies, old fixture hashes preserved unless explicit version bump. Resolve high-severity gaps before implementation.
/speckit-implement MG-252: Execute scoped tasks for Register and document all new strategies with stable IDs, parameter schemas, provenance, fixtures and opt-in defaults. Prove At least 250 total valid distinct strategies, old fixture hashes preserved unless explicit version bump; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-252: If installed, review all Catalog integration requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains At least 250 total valid distinct strategies, old fixture hashes preserved unless explicit version bump.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-253 — Multi-seed semantic diversity

**Dependency:** MG-252. **Spec slug:** mg-253-multi-seed-semantic-diversity. **Scope:** Evaluate each new strategy across multiple keys/meters/ranges/seeds and compare semantics, not merely different hashes. **Acceptance:** Coverage matrix and alias audit; unstable strategies disabled with reason.

```text
/speckit-specify MG-253 Multi-seed semantic diversity: Evaluate each new strategy across multiple keys/meters/ranges/seeds and compare semantics, not merely different hashes. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Coverage matrix and alias audit; unstable strategies disabled with reason. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-253: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Multi-seed semantic diversity; clarify how to demonstrate Coverage matrix and alias audit; unstable strategies disabled with reason. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-253: Inspect relevant existing modules and research register; design Evaluate each new strategy across multiple keys/meters/ranges/seeds and compare semantics, not merely different hashes using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Coverage matrix and alias audit; unstable strategies disabled with reason.
/speckit-checklist MG-253: Audit completeness and testability of Multi-seed semantic diversity, especially Coverage matrix and alias audit; unstable strategies disabled with reason; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-253: Produce ordered test-first tasks for Evaluate each new strategy across multiple keys/meters/ranges/seeds and compare semantics, not merely different hashes; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Coverage matrix and alias audit; unstable strategies disabled with reason. Map each task to requirements.
/speckit-analyze MG-253: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Coverage matrix and alias audit; unstable strategies disabled with reason. Resolve high-severity gaps before implementation.
/speckit-implement MG-253: Execute scoped tasks for Evaluate each new strategy across multiple keys/meters/ranges/seeds and compare semantics, not merely different hashes. Prove Coverage matrix and alias audit; unstable strategies disabled with reason; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-253: If installed, review all Multi-seed semantic diversity requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Coverage matrix and alias audit; unstable strategies disabled with reason.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-254 — Advanced generator composition

**Dependency:** MG-253. **Spec slug:** mg-254-advanced-generator-composition. **Scope:** Allow pipelines of motif, harmony, rhythm, arrangement and expression transformations with typed compatibility. **Acceptance:** Pipeline order, provenance and bounded failure tests.

```text
/speckit-specify MG-254 Advanced generator composition: Allow pipelines of motif, harmony, rhythm, arrangement and expression transformations with typed compatibility. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Pipeline order, provenance and bounded failure tests. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-254: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Advanced generator composition; clarify how to demonstrate Pipeline order, provenance and bounded failure tests. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-254: Inspect relevant existing modules and research register; design Allow pipelines of motif, harmony, rhythm, arrangement and expression transformations with typed compatibility using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Pipeline order, provenance and bounded failure tests.
/speckit-checklist MG-254: Audit completeness and testability of Advanced generator composition, especially Pipeline order, provenance and bounded failure tests; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-254: Produce ordered test-first tasks for Allow pipelines of motif, harmony, rhythm, arrangement and expression transformations with typed compatibility; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Pipeline order, provenance and bounded failure tests. Map each task to requirements.
/speckit-analyze MG-254: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Pipeline order, provenance and bounded failure tests. Resolve high-severity gaps before implementation.
/speckit-implement MG-254: Execute scoped tasks for Allow pipelines of motif, harmony, rhythm, arrangement and expression transformations with typed compatibility. Prove Pipeline order, provenance and bounded failure tests; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-254: If installed, review all Advanced generator composition requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Pipeline order, provenance and bounded failure tests.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-255 — Generator discovery lab

**Dependency:** MG-254. **Spec slug:** mg-255-generator-discovery-lab. **Scope:** Claude-assisted research -> independent implementation -> tests -> candidate batch -> review -> promotion with explicit isolation. **Acceptance:** At least five documented successful research cycles; no unchecked executable code.

```text
/speckit-specify MG-255 Generator discovery lab: Claude-assisted research -> independent implementation -> tests -> candidate batch -> review -> promotion with explicit isolation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: At least five documented successful research cycles; no unchecked executable code. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-255: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Generator discovery lab; clarify how to demonstrate At least five documented successful research cycles; no unchecked executable code. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-255: Inspect relevant existing modules and research register; design Claude-assisted research -> independent implementation -> tests -> candidate batch -> review -> promotion with explicit isolation using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate At least five documented successful research cycles; no unchecked executable code.
/speckit-checklist MG-255: Audit completeness and testability of Generator discovery lab, especially At least five documented successful research cycles; no unchecked executable code; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-255: Produce ordered test-first tasks for Claude-assisted research -> independent implementation -> tests -> candidate batch -> review -> promotion with explicit isolation; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for At least five documented successful research cycles; no unchecked executable code. Map each task to requirements.
/speckit-analyze MG-255: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for At least five documented successful research cycles; no unchecked executable code. Resolve high-severity gaps before implementation.
/speckit-implement MG-255: Execute scoped tasks for Claude-assisted research -> independent implementation -> tests -> candidate batch -> review -> promotion with explicit isolation. Prove At least five documented successful research cycles; no unchecked executable code; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-255: If installed, review all Generator discovery lab requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains At least five documented successful research cycles; no unchecked executable code.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-256 — Generator UX

**Dependency:** MG-255. **Spec slug:** mg-256-generator-ux. **Scope:** Expose new strategies, parameter controls, search, preview, role filtering and pinned seeds in GUI and CLI. **Acceptance:** Native Qt interaction and headless tests for selection and export.

```text
/speckit-specify MG-256 Generator UX: Expose new strategies, parameter controls, search, preview, role filtering and pinned seeds in GUI and CLI. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Native Qt interaction and headless tests for selection and export. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-256: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Generator UX; clarify how to demonstrate Native Qt interaction and headless tests for selection and export. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-256: Inspect relevant existing modules and research register; design Expose new strategies, parameter controls, search, preview, role filtering and pinned seeds in GUI and CLI using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Native Qt interaction and headless tests for selection and export.
/speckit-checklist MG-256: Audit completeness and testability of Generator UX, especially Native Qt interaction and headless tests for selection and export; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-256: Produce ordered test-first tasks for Expose new strategies, parameter controls, search, preview, role filtering and pinned seeds in GUI and CLI; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Native Qt interaction and headless tests for selection and export. Map each task to requirements.
/speckit-analyze MG-256: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Native Qt interaction and headless tests for selection and export. Resolve high-severity gaps before implementation.
/speckit-implement MG-256: Execute scoped tasks for Expose new strategies, parameter controls, search, preview, role filtering and pinned seeds in GUI and CLI. Prove Native Qt interaction and headless tests for selection and export; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-256: If installed, review all Generator UX requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Native Qt interaction and headless tests for selection and export.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

### Phase — Evaluation research and metric implementation

#### MG-257 — Metric baseline audit

**Dependency:** MG-256. **Spec slug:** mg-257-metric-baseline-audit. **Scope:** Inventory 39 existing metrics with formulas, polarity, units, confidence and overlap; distinguish raw descriptors from preference scores. **Acceptance:** No silent metric renaming; baseline report and versioned schema.

```text
/speckit-specify MG-257 Metric baseline audit: Inventory 39 existing metrics with formulas, polarity, units, confidence and overlap; distinguish raw descriptors from preference scores. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No silent metric renaming; baseline report and versioned schema. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-257: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Metric baseline audit; clarify how to demonstrate No silent metric renaming; baseline report and versioned schema. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-257: Inspect relevant existing modules and research register; design Inventory 39 existing metrics with formulas, polarity, units, confidence and overlap; distinguish raw descriptors from preference scores using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No silent metric renaming; baseline report and versioned schema.
/speckit-checklist MG-257: Audit completeness and testability of Metric baseline audit, especially No silent metric renaming; baseline report and versioned schema; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-257: Produce ordered test-first tasks for Inventory 39 existing metrics with formulas, polarity, units, confidence and overlap; distinguish raw descriptors from preference scores; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No silent metric renaming; baseline report and versioned schema. Map each task to requirements.
/speckit-analyze MG-257: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No silent metric renaming; baseline report and versioned schema. Resolve high-severity gaps before implementation.
/speckit-implement MG-257: Execute scoped tasks for Inventory 39 existing metrics with formulas, polarity, units, confidence and overlap; distinguish raw descriptors from preference scores. Prove No silent metric renaming; baseline report and versioned schema; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-257: If installed, review all Metric baseline audit requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No silent metric renaming; baseline report and versioned schema.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-258 — Pitch statistics

**Dependency:** MG-257. **Spec slug:** mg-258-pitch-statistics. **Scope:** Add pitch range, pitch-class entropy, pitch-class transition entropy, unique pitch count, repeated-pitch ratio and register histogram distance if absent. **Acceptance:** Analytic fixtures, transposition tests and unknown handling.

```text
/speckit-specify MG-258 Pitch statistics: Add pitch range, pitch-class entropy, pitch-class transition entropy, unique pitch count, repeated-pitch ratio and register histogram distance if absent. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Analytic fixtures, transposition tests and unknown handling. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-258: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Pitch statistics; clarify how to demonstrate Analytic fixtures, transposition tests and unknown handling. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-258: Inspect relevant existing modules and research register; design Add pitch range, pitch-class entropy, pitch-class transition entropy, unique pitch count, repeated-pitch ratio and register histogram distance if absent using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Analytic fixtures, transposition tests and unknown handling.
/speckit-checklist MG-258: Audit completeness and testability of Pitch statistics, especially Analytic fixtures, transposition tests and unknown handling; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-258: Produce ordered test-first tasks for Add pitch range, pitch-class entropy, pitch-class transition entropy, unique pitch count, repeated-pitch ratio and register histogram distance if absent; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Analytic fixtures, transposition tests and unknown handling. Map each task to requirements.
/speckit-analyze MG-258: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Analytic fixtures, transposition tests and unknown handling. Resolve high-severity gaps before implementation.
/speckit-implement MG-258: Execute scoped tasks for Add pitch range, pitch-class entropy, pitch-class transition entropy, unique pitch count, repeated-pitch ratio and register histogram distance if absent. Prove Analytic fixtures, transposition tests and unknown handling; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-258: If installed, review all Pitch statistics requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Analytic fixtures, transposition tests and unknown handling.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-259 — Interval descriptors

**Dependency:** MG-258. **Spec slug:** mg-259-interval-descriptors. **Scope:** Add interval entropy, mean absolute interval, leap ratio, direction reversals, repeated interval n-gram and leap recovery. **Acceptance:** Exact toy melody oracles; monophonic policy documented.

```text
/speckit-specify MG-259 Interval descriptors: Add interval entropy, mean absolute interval, leap ratio, direction reversals, repeated interval n-gram and leap recovery. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Exact toy melody oracles; monophonic policy documented. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-259: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Interval descriptors; clarify how to demonstrate Exact toy melody oracles; monophonic policy documented. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-259: Inspect relevant existing modules and research register; design Add interval entropy, mean absolute interval, leap ratio, direction reversals, repeated interval n-gram and leap recovery using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Exact toy melody oracles; monophonic policy documented.
/speckit-checklist MG-259: Audit completeness and testability of Interval descriptors, especially Exact toy melody oracles; monophonic policy documented; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-259: Produce ordered test-first tasks for Add interval entropy, mean absolute interval, leap ratio, direction reversals, repeated interval n-gram and leap recovery; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Exact toy melody oracles; monophonic policy documented. Map each task to requirements.
/speckit-analyze MG-259: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Exact toy melody oracles; monophonic policy documented. Resolve high-severity gaps before implementation.
/speckit-implement MG-259: Execute scoped tasks for Add interval entropy, mean absolute interval, leap ratio, direction reversals, repeated interval n-gram and leap recovery. Prove Exact toy melody oracles; monophonic policy documented; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-259: If installed, review all Interval descriptors requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Exact toy melody oracles; monophonic policy documented.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-260 — Harmonic descriptors

**Dependency:** MG-259. **Spec slug:** mg-260-harmonic-descriptors. **Scope:** Add chord-tone weighted duration, accented nonchord resolution, harmonic rhythm variance, common-tone retention, chord progression entropy and cadence coverage where novel. **Acceptance:** Synthetic harmony comparisons and intentional dissonance settings.

```text
/speckit-specify MG-260 Harmonic descriptors: Add chord-tone weighted duration, accented nonchord resolution, harmonic rhythm variance, common-tone retention, chord progression entropy and cadence coverage where novel. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Synthetic harmony comparisons and intentional dissonance settings. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-260: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Harmonic descriptors; clarify how to demonstrate Synthetic harmony comparisons and intentional dissonance settings. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-260: Inspect relevant existing modules and research register; design Add chord-tone weighted duration, accented nonchord resolution, harmonic rhythm variance, common-tone retention, chord progression entropy and cadence coverage where novel using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Synthetic harmony comparisons and intentional dissonance settings.
/speckit-checklist MG-260: Audit completeness and testability of Harmonic descriptors, especially Synthetic harmony comparisons and intentional dissonance settings; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-260: Produce ordered test-first tasks for Add chord-tone weighted duration, accented nonchord resolution, harmonic rhythm variance, common-tone retention, chord progression entropy and cadence coverage where novel; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Synthetic harmony comparisons and intentional dissonance settings. Map each task to requirements.
/speckit-analyze MG-260: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Synthetic harmony comparisons and intentional dissonance settings. Resolve high-severity gaps before implementation.
/speckit-implement MG-260: Execute scoped tasks for Add chord-tone weighted duration, accented nonchord resolution, harmonic rhythm variance, common-tone retention, chord progression entropy and cadence coverage where novel. Prove Synthetic harmony comparisons and intentional dissonance settings; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-260: If installed, review all Harmonic descriptors requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Synthetic harmony comparisons and intentional dissonance settings.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-261 — Voice-leading descriptors

**Dependency:** MG-260. **Spec slug:** mg-261-voice-leading-descriptors. **Scope:** Add assignment cost, outer-voice contrary motion, voice crossing, spacing, unresolved tendency tones and parallel interval rate. **Acceptance:** Brute-force voicing oracle and style-aware interpretation.

```text
/speckit-specify MG-261 Voice-leading descriptors: Add assignment cost, outer-voice contrary motion, voice crossing, spacing, unresolved tendency tones and parallel interval rate. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Brute-force voicing oracle and style-aware interpretation. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-261: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Voice-leading descriptors; clarify how to demonstrate Brute-force voicing oracle and style-aware interpretation. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-261: Inspect relevant existing modules and research register; design Add assignment cost, outer-voice contrary motion, voice crossing, spacing, unresolved tendency tones and parallel interval rate using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Brute-force voicing oracle and style-aware interpretation.
/speckit-checklist MG-261: Audit completeness and testability of Voice-leading descriptors, especially Brute-force voicing oracle and style-aware interpretation; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-261: Produce ordered test-first tasks for Add assignment cost, outer-voice contrary motion, voice crossing, spacing, unresolved tendency tones and parallel interval rate; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Brute-force voicing oracle and style-aware interpretation. Map each task to requirements.
/speckit-analyze MG-261: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Brute-force voicing oracle and style-aware interpretation. Resolve high-severity gaps before implementation.
/speckit-implement MG-261: Execute scoped tasks for Add assignment cost, outer-voice contrary motion, voice crossing, spacing, unresolved tendency tones and parallel interval rate. Prove Brute-force voicing oracle and style-aware interpretation; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-261: If installed, review all Voice-leading descriptors requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Brute-force voicing oracle and style-aware interpretation.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-262 — Tonal tension descriptors

**Dependency:** MG-261. **Spec slug:** mg-262-tonal-tension-descriptors. **Scope:** Research independently implement pitch-class dispersion, tonal centroid motion, distance to key, tension curve correlation and resolution lag; evaluate legal status before reproducing specific algorithms. **Acceptance:** Known examples, no perception guarantee, source attribution.

```text
/speckit-specify MG-262 Tonal tension descriptors: Research independently implement pitch-class dispersion, tonal centroid motion, distance to key, tension curve correlation and resolution lag; evaluate legal status before reproducing specific algorithms. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known examples, no perception guarantee, source attribution. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-262: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Tonal tension descriptors; clarify how to demonstrate Known examples, no perception guarantee, source attribution. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-262: Inspect relevant existing modules and research register; design Research independently implement pitch-class dispersion, tonal centroid motion, distance to key, tension curve correlation and resolution lag; evaluate legal status before reproducing specific algorithms using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Known examples, no perception guarantee, source attribution.
/speckit-checklist MG-262: Audit completeness and testability of Tonal tension descriptors, especially Known examples, no perception guarantee, source attribution; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-262: Produce ordered test-first tasks for Research independently implement pitch-class dispersion, tonal centroid motion, distance to key, tension curve correlation and resolution lag; evaluate legal status before reproducing specific algorithms; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Known examples, no perception guarantee, source attribution. Map each task to requirements.
/speckit-analyze MG-262: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Known examples, no perception guarantee, source attribution. Resolve high-severity gaps before implementation.
/speckit-implement MG-262: Execute scoped tasks for Research independently implement pitch-class dispersion, tonal centroid motion, distance to key, tension curve correlation and resolution lag; evaluate legal status before reproducing specific algorithms. Prove Known examples, no perception guarantee, source attribution; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-262: If installed, review all Tonal tension descriptors requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Known examples, no perception guarantee, source attribution.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-263 — Rhythmic descriptors

**Dependency:** MG-262. **Spec slug:** mg-263-rhythmic-descriptors. **Scope:** Add onset entropy, inter-onset histogram, duration entropy, syncopation estimate, onset-pattern similarity and metric accent alignment. **Acceptance:** Known rhythm fixtures across meters and swing.

```text
/speckit-specify MG-263 Rhythmic descriptors: Add onset entropy, inter-onset histogram, duration entropy, syncopation estimate, onset-pattern similarity and metric accent alignment. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known rhythm fixtures across meters and swing. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-263: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Rhythmic descriptors; clarify how to demonstrate Known rhythm fixtures across meters and swing. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-263: Inspect relevant existing modules and research register; design Add onset entropy, inter-onset histogram, duration entropy, syncopation estimate, onset-pattern similarity and metric accent alignment using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Known rhythm fixtures across meters and swing.
/speckit-checklist MG-263: Audit completeness and testability of Rhythmic descriptors, especially Known rhythm fixtures across meters and swing; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-263: Produce ordered test-first tasks for Add onset entropy, inter-onset histogram, duration entropy, syncopation estimate, onset-pattern similarity and metric accent alignment; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Known rhythm fixtures across meters and swing. Map each task to requirements.
/speckit-analyze MG-263: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Known rhythm fixtures across meters and swing. Resolve high-severity gaps before implementation.
/speckit-implement MG-263: Execute scoped tasks for Add onset entropy, inter-onset histogram, duration entropy, syncopation estimate, onset-pattern similarity and metric accent alignment. Prove Known rhythm fixtures across meters and swing; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-263: If installed, review all Rhythmic descriptors requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Known rhythm fixtures across meters and swing.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-264 — Cross-track groove descriptors

**Dependency:** MG-263. **Spec slug:** mg-264-cross-track-groove-descriptors. **Scope:** Add kick-bass alignment, complementary onset coverage, accent agreement, onset collision density and intertrack timing deviation. **Acceptance:** Synthetic multitrack tests; genre-conditioned targets.

```text
/speckit-specify MG-264 Cross-track groove descriptors: Add kick-bass alignment, complementary onset coverage, accent agreement, onset collision density and intertrack timing deviation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Synthetic multitrack tests; genre-conditioned targets. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-264: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Cross-track groove descriptors; clarify how to demonstrate Synthetic multitrack tests; genre-conditioned targets. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-264: Inspect relevant existing modules and research register; design Add kick-bass alignment, complementary onset coverage, accent agreement, onset collision density and intertrack timing deviation using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Synthetic multitrack tests; genre-conditioned targets.
/speckit-checklist MG-264: Audit completeness and testability of Cross-track groove descriptors, especially Synthetic multitrack tests; genre-conditioned targets; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-264: Produce ordered test-first tasks for Add kick-bass alignment, complementary onset coverage, accent agreement, onset collision density and intertrack timing deviation; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Synthetic multitrack tests; genre-conditioned targets. Map each task to requirements.
/speckit-analyze MG-264: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Synthetic multitrack tests; genre-conditioned targets. Resolve high-severity gaps before implementation.
/speckit-implement MG-264: Execute scoped tasks for Add kick-bass alignment, complementary onset coverage, accent agreement, onset collision density and intertrack timing deviation. Prove Synthetic multitrack tests; genre-conditioned targets; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-264: If installed, review all Cross-track groove descriptors requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Synthetic multitrack tests; genre-conditioned targets.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-265 — Texture descriptors

**Dependency:** MG-264. **Spec slug:** mg-265-texture-descriptors. **Scope:** Add polyphony mean/variance, empty beat rate, sustained overlap, register occupancy, active track count variance and density arc. **Acceptance:** Empty/monophonic/polyphonic fixtures; no assumption higher better.

```text
/speckit-specify MG-265 Texture descriptors: Add polyphony mean/variance, empty beat rate, sustained overlap, register occupancy, active track count variance and density arc. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Empty/monophonic/polyphonic fixtures; no assumption higher better. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-265: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Texture descriptors; clarify how to demonstrate Empty/monophonic/polyphonic fixtures; no assumption higher better. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-265: Inspect relevant existing modules and research register; design Add polyphony mean/variance, empty beat rate, sustained overlap, register occupancy, active track count variance and density arc using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Empty/monophonic/polyphonic fixtures; no assumption higher better.
/speckit-checklist MG-265: Audit completeness and testability of Texture descriptors, especially Empty/monophonic/polyphonic fixtures; no assumption higher better; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-265: Produce ordered test-first tasks for Add polyphony mean/variance, empty beat rate, sustained overlap, register occupancy, active track count variance and density arc; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Empty/monophonic/polyphonic fixtures; no assumption higher better. Map each task to requirements.
/speckit-analyze MG-265: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Empty/monophonic/polyphonic fixtures; no assumption higher better. Resolve high-severity gaps before implementation.
/speckit-implement MG-265: Execute scoped tasks for Add polyphony mean/variance, empty beat rate, sustained overlap, register occupancy, active track count variance and density arc. Prove Empty/monophonic/polyphonic fixtures; no assumption higher better; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-265: If installed, review all Texture descriptors requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Empty/monophonic/polyphonic fixtures; no assumption higher better.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-266 — Form and recurrence metrics

**Dependency:** MG-265. **Spec slug:** mg-266-form-and-recurrence-metrics. **Scope:** Add transposition-normalized self-similarity matrix, repeated block coverage, section contrast, motif recurrence, boundary novelty and phrase-length distribution. **Acceptance:** Known AABA vs shuffled examples; quadratic work capped.

```text
/speckit-specify MG-266 Form and recurrence metrics: Add transposition-normalized self-similarity matrix, repeated block coverage, section contrast, motif recurrence, boundary novelty and phrase-length distribution. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known AABA vs shuffled examples; quadratic work capped. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-266: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Form and recurrence metrics; clarify how to demonstrate Known AABA vs shuffled examples; quadratic work capped. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-266: Inspect relevant existing modules and research register; design Add transposition-normalized self-similarity matrix, repeated block coverage, section contrast, motif recurrence, boundary novelty and phrase-length distribution using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Known AABA vs shuffled examples; quadratic work capped.
/speckit-checklist MG-266: Audit completeness and testability of Form and recurrence metrics, especially Known AABA vs shuffled examples; quadratic work capped; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-266: Produce ordered test-first tasks for Add transposition-normalized self-similarity matrix, repeated block coverage, section contrast, motif recurrence, boundary novelty and phrase-length distribution; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Known AABA vs shuffled examples; quadratic work capped. Map each task to requirements.
/speckit-analyze MG-266: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Known AABA vs shuffled examples; quadratic work capped. Resolve high-severity gaps before implementation.
/speckit-implement MG-266: Execute scoped tasks for Add transposition-normalized self-similarity matrix, repeated block coverage, section contrast, motif recurrence, boundary novelty and phrase-length distribution. Prove Known AABA vs shuffled examples; quadratic work capped; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-266: If installed, review all Form and recurrence metrics requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Known AABA vs shuffled examples; quadratic work capped.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-267 — Development metrics

**Dependency:** MG-266. **Spec slug:** mg-267-development-metrics. **Scope:** Add motif edit distance, transformation diversity, thematic return timing, melodic novelty ratio and repetition balance. **Acceptance:** Known transforms and original/shuffled controls.

```text
/speckit-specify MG-267 Development metrics: Add motif edit distance, transformation diversity, thematic return timing, melodic novelty ratio and repetition balance. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known transforms and original/shuffled controls. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-267: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Development metrics; clarify how to demonstrate Known transforms and original/shuffled controls. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-267: Inspect relevant existing modules and research register; design Add motif edit distance, transformation diversity, thematic return timing, melodic novelty ratio and repetition balance using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Known transforms and original/shuffled controls.
/speckit-checklist MG-267: Audit completeness and testability of Development metrics, especially Known transforms and original/shuffled controls; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-267: Produce ordered test-first tasks for Add motif edit distance, transformation diversity, thematic return timing, melodic novelty ratio and repetition balance; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Known transforms and original/shuffled controls. Map each task to requirements.
/speckit-analyze MG-267: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Known transforms and original/shuffled controls. Resolve high-severity gaps before implementation.
/speckit-implement MG-267: Execute scoped tasks for Add motif edit distance, transformation diversity, thematic return timing, melodic novelty ratio and repetition balance. Prove Known transforms and original/shuffled controls; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-267: If installed, review all Development metrics requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Known transforms and original/shuffled controls.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-268 — Expressive descriptors

**Dependency:** MG-267. **Spec slug:** mg-268-expressive-descriptors. **Scope:** Add velocity contour correlation, dynamic range, articulation ratio, tempo deviation, phrase-end timing and accent consistency. **Acceptance:** Known dynamics fixtures and meaningful missing-data handling.

```text
/speckit-specify MG-268 Expressive descriptors: Add velocity contour correlation, dynamic range, articulation ratio, tempo deviation, phrase-end timing and accent consistency. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known dynamics fixtures and meaningful missing-data handling. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-268: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Expressive descriptors; clarify how to demonstrate Known dynamics fixtures and meaningful missing-data handling. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-268: Inspect relevant existing modules and research register; design Add velocity contour correlation, dynamic range, articulation ratio, tempo deviation, phrase-end timing and accent consistency using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Known dynamics fixtures and meaningful missing-data handling.
/speckit-checklist MG-268: Audit completeness and testability of Expressive descriptors, especially Known dynamics fixtures and meaningful missing-data handling; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-268: Produce ordered test-first tasks for Add velocity contour correlation, dynamic range, articulation ratio, tempo deviation, phrase-end timing and accent consistency; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Known dynamics fixtures and meaningful missing-data handling. Map each task to requirements.
/speckit-analyze MG-268: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Known dynamics fixtures and meaningful missing-data handling. Resolve high-severity gaps before implementation.
/speckit-implement MG-268: Execute scoped tasks for Add velocity contour correlation, dynamic range, articulation ratio, tempo deviation, phrase-end timing and accent consistency. Prove Known dynamics fixtures and meaningful missing-data handling; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-268: If installed, review all Expressive descriptors requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Known dynamics fixtures and meaningful missing-data handling.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-269 — Audio preview descriptors

**Dependency:** MG-268. **Spec slug:** mg-269-audio-preview-descriptors. **Scope:** Add RMS, crest factor, silence fraction, transient density, peak/clipping and spectral centroid using same instrument renders. **Acceptance:** Analytic PCM fixtures; distinguish timbre from composition.

```text
/speckit-specify MG-269 Audio preview descriptors: Add RMS, crest factor, silence fraction, transient density, peak/clipping and spectral centroid using same instrument renders. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Analytic PCM fixtures; distinguish timbre from composition. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-269: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Audio preview descriptors; clarify how to demonstrate Analytic PCM fixtures; distinguish timbre from composition. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-269: Inspect relevant existing modules and research register; design Add RMS, crest factor, silence fraction, transient density, peak/clipping and spectral centroid using same instrument renders using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Analytic PCM fixtures; distinguish timbre from composition.
/speckit-checklist MG-269: Audit completeness and testability of Audio preview descriptors, especially Analytic PCM fixtures; distinguish timbre from composition; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-269: Produce ordered test-first tasks for Add RMS, crest factor, silence fraction, transient density, peak/clipping and spectral centroid using same instrument renders; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Analytic PCM fixtures; distinguish timbre from composition. Map each task to requirements.
/speckit-analyze MG-269: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Analytic PCM fixtures; distinguish timbre from composition. Resolve high-severity gaps before implementation.
/speckit-implement MG-269: Execute scoped tasks for Add RMS, crest factor, silence fraction, transient density, peak/clipping and spectral centroid using same instrument renders. Prove Analytic PCM fixtures; distinguish timbre from composition; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-269: If installed, review all Audio preview descriptors requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Analytic PCM fixtures; distinguish timbre from composition.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-270 — Originality and diversity

**Dependency:** MG-269. **Spec slug:** mg-270-originality-and-diversity. **Scope:** Add transposition/tempo-invariant fingerprint matching, within-batch duplicate rates, nearest-neighbor distances and coverage. **Acceptance:** Original synthetic overlap fixtures, no legal conclusion.

```text
/speckit-specify MG-270 Originality and diversity: Add transposition/tempo-invariant fingerprint matching, within-batch duplicate rates, nearest-neighbor distances and coverage. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Original synthetic overlap fixtures, no legal conclusion. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-270: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Originality and diversity; clarify how to demonstrate Original synthetic overlap fixtures, no legal conclusion. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-270: Inspect relevant existing modules and research register; design Add transposition/tempo-invariant fingerprint matching, within-batch duplicate rates, nearest-neighbor distances and coverage using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Original synthetic overlap fixtures, no legal conclusion.
/speckit-checklist MG-270: Audit completeness and testability of Originality and diversity, especially Original synthetic overlap fixtures, no legal conclusion; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-270: Produce ordered test-first tasks for Add transposition/tempo-invariant fingerprint matching, within-batch duplicate rates, nearest-neighbor distances and coverage; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Original synthetic overlap fixtures, no legal conclusion. Map each task to requirements.
/speckit-analyze MG-270: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Original synthetic overlap fixtures, no legal conclusion. Resolve high-severity gaps before implementation.
/speckit-implement MG-270: Execute scoped tasks for Add transposition/tempo-invariant fingerprint matching, within-batch duplicate rates, nearest-neighbor distances and coverage. Prove Original synthetic overlap fixtures, no legal conclusion; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-270: If installed, review all Originality and diversity requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Original synthetic overlap fixtures, no legal conclusion.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-271 — Prompt and structure adherence

**Dependency:** MG-270. **Spec slug:** mg-271-prompt-and-structure-adherence. **Scope:** Extend typed constraint evaluation to section energy, duration, role, motif return, key shifts and explicit exclusions. **Acceptance:** Mismatch report identifies exact region and hard/soft category.

```text
/speckit-specify MG-271 Prompt and structure adherence: Extend typed constraint evaluation to section energy, duration, role, motif return, key shifts and explicit exclusions. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Mismatch report identifies exact region and hard/soft category. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-271: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Prompt and structure adherence; clarify how to demonstrate Mismatch report identifies exact region and hard/soft category. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-271: Inspect relevant existing modules and research register; design Extend typed constraint evaluation to section energy, duration, role, motif return, key shifts and explicit exclusions using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Mismatch report identifies exact region and hard/soft category.
/speckit-checklist MG-271: Audit completeness and testability of Prompt and structure adherence, especially Mismatch report identifies exact region and hard/soft category; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-271: Produce ordered test-first tasks for Extend typed constraint evaluation to section energy, duration, role, motif return, key shifts and explicit exclusions; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Mismatch report identifies exact region and hard/soft category. Map each task to requirements.
/speckit-analyze MG-271: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Mismatch report identifies exact region and hard/soft category. Resolve high-severity gaps before implementation.
/speckit-implement MG-271: Execute scoped tasks for Extend typed constraint evaluation to section energy, duration, role, motif return, key shifts and explicit exclusions. Prove Mismatch report identifies exact region and hard/soft category; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-271: If installed, review all Prompt and structure adherence requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Mismatch report identifies exact region and hard/soft category.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-272 — Metric localization

**Dependency:** MG-271. **Spec slug:** mg-272-metric-localization. **Scope:** Return bar/track/phrase slices, supporting note IDs, confidence and diagnostic suggestions. **Acceptance:** Localized fixture identifies planted defect without global mutation.

```text
/speckit-specify MG-272 Metric localization: Return bar/track/phrase slices, supporting note IDs, confidence and diagnostic suggestions. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Localized fixture identifies planted defect without global mutation. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-272: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Metric localization; clarify how to demonstrate Localized fixture identifies planted defect without global mutation. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-272: Inspect relevant existing modules and research register; design Return bar/track/phrase slices, supporting note IDs, confidence and diagnostic suggestions using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Localized fixture identifies planted defect without global mutation.
/speckit-checklist MG-272: Audit completeness and testability of Metric localization, especially Localized fixture identifies planted defect without global mutation; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-272: Produce ordered test-first tasks for Return bar/track/phrase slices, supporting note IDs, confidence and diagnostic suggestions; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Localized fixture identifies planted defect without global mutation. Map each task to requirements.
/speckit-analyze MG-272: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Localized fixture identifies planted defect without global mutation. Resolve high-severity gaps before implementation.
/speckit-implement MG-272: Execute scoped tasks for Return bar/track/phrase slices, supporting note IDs, confidence and diagnostic suggestions. Prove Localized fixture identifies planted defect without global mutation; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-272: If installed, review all Metric localization requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Localized fixture identifies planted defect without global mutation.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-273 — Metric calibration

**Dependency:** MG-272. **Spec slug:** mg-273-metric-calibration. **Scope:** Use original/admissible reference music, genre-specific target distributions and sensitivity sweeps. **Acceptance:** Held-out calibration, no maximize-everything objective; confidence reported.

```text
/speckit-specify MG-273 Metric calibration: Use original/admissible reference music, genre-specific target distributions and sensitivity sweeps. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Held-out calibration, no maximize-everything objective; confidence reported. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-273: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Metric calibration; clarify how to demonstrate Held-out calibration, no maximize-everything objective; confidence reported. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-273: Inspect relevant existing modules and research register; design Use original/admissible reference music, genre-specific target distributions and sensitivity sweeps using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Held-out calibration, no maximize-everything objective; confidence reported.
/speckit-checklist MG-273: Audit completeness and testability of Metric calibration, especially Held-out calibration, no maximize-everything objective; confidence reported; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-273: Produce ordered test-first tasks for Use original/admissible reference music, genre-specific target distributions and sensitivity sweeps; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Held-out calibration, no maximize-everything objective; confidence reported. Map each task to requirements.
/speckit-analyze MG-273: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Held-out calibration, no maximize-everything objective; confidence reported. Resolve high-severity gaps before implementation.
/speckit-implement MG-273: Execute scoped tasks for Use original/admissible reference music, genre-specific target distributions and sensitivity sweeps. Prove Held-out calibration, no maximize-everything objective; confidence reported; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-273: If installed, review all Metric calibration requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Held-out calibration, no maximize-everything objective; confidence reported.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-274 — Multiobjective ranking

**Dependency:** MG-273. **Spec slug:** mg-274-multiobjective-ranking. **Scope:** Implement Pareto front, diversity archive, normalized metrics and preference-aware scoring. **Acceptance:** Synthetic dominance oracle and unknown metric handling.

```text
/speckit-specify MG-274 Multiobjective ranking: Implement Pareto front, diversity archive, normalized metrics and preference-aware scoring. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Synthetic dominance oracle and unknown metric handling. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-274: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Multiobjective ranking; clarify how to demonstrate Synthetic dominance oracle and unknown metric handling. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-274: Inspect relevant existing modules and research register; design Implement Pareto front, diversity archive, normalized metrics and preference-aware scoring using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Synthetic dominance oracle and unknown metric handling.
/speckit-checklist MG-274: Audit completeness and testability of Multiobjective ranking, especially Synthetic dominance oracle and unknown metric handling; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-274: Produce ordered test-first tasks for Implement Pareto front, diversity archive, normalized metrics and preference-aware scoring; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Synthetic dominance oracle and unknown metric handling. Map each task to requirements.
/speckit-analyze MG-274: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Synthetic dominance oracle and unknown metric handling. Resolve high-severity gaps before implementation.
/speckit-implement MG-274: Execute scoped tasks for Implement Pareto front, diversity archive, normalized metrics and preference-aware scoring. Prove Synthetic dominance oracle and unknown metric handling; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-274: If installed, review all Multiobjective ranking requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Synthetic dominance oracle and unknown metric handling.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-275 — Metric catalog target

**Dependency:** MG-274. **Spec slug:** mg-275-metric-catalog-target. **Scope:** Register at least 100 distinct meaningful metrics total after dedup, with formula, bounds, direction, confidence, source and tests. **Acceptance:** Count unique IDs and coverage; metric estimates not claims of quality.

```text
/speckit-specify MG-275 Metric catalog target: Register at least 100 distinct meaningful metrics total after dedup, with formula, bounds, direction, confidence, source and tests. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Count unique IDs and coverage; metric estimates not claims of quality. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-275: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Metric catalog target; clarify how to demonstrate Count unique IDs and coverage; metric estimates not claims of quality. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-275: Inspect relevant existing modules and research register; design Register at least 100 distinct meaningful metrics total after dedup, with formula, bounds, direction, confidence, source and tests using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Count unique IDs and coverage; metric estimates not claims of quality.
/speckit-checklist MG-275: Audit completeness and testability of Metric catalog target, especially Count unique IDs and coverage; metric estimates not claims of quality; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-275: Produce ordered test-first tasks for Register at least 100 distinct meaningful metrics total after dedup, with formula, bounds, direction, confidence, source and tests; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Count unique IDs and coverage; metric estimates not claims of quality. Map each task to requirements.
/speckit-analyze MG-275: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Count unique IDs and coverage; metric estimates not claims of quality. Resolve high-severity gaps before implementation.
/speckit-implement MG-275: Execute scoped tasks for Register at least 100 distinct meaningful metrics total after dedup, with formula, bounds, direction, confidence, source and tests. Prove Count unique IDs and coverage; metric estimates not claims of quality; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-275: If installed, review all Metric catalog target requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Count unique IDs and coverage; metric estimates not claims of quality.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-276 — Evaluation visualization

**Dependency:** MG-275. **Spec slug:** mg-276-evaluation-visualization. **Scope:** Add self-similarity heatmap, tension/energy curves, per-track metric breakdown and candidate differences. **Acceptance:** Qt model and rendered plot tests; export JSON/CSV.

```text
/speckit-specify MG-276 Evaluation visualization: Add self-similarity heatmap, tension/energy curves, per-track metric breakdown and candidate differences. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Qt model and rendered plot tests; export JSON/CSV. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-276: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Evaluation visualization; clarify how to demonstrate Qt model and rendered plot tests; export JSON/CSV. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-276: Inspect relevant existing modules and research register; design Add self-similarity heatmap, tension/energy curves, per-track metric breakdown and candidate differences using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Qt model and rendered plot tests; export JSON/CSV.
/speckit-checklist MG-276: Audit completeness and testability of Evaluation visualization, especially Qt model and rendered plot tests; export JSON/CSV; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-276: Produce ordered test-first tasks for Add self-similarity heatmap, tension/energy curves, per-track metric breakdown and candidate differences; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Qt model and rendered plot tests; export JSON/CSV. Map each task to requirements.
/speckit-analyze MG-276: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Qt model and rendered plot tests; export JSON/CSV. Resolve high-severity gaps before implementation.
/speckit-implement MG-276: Execute scoped tasks for Add self-similarity heatmap, tension/energy curves, per-track metric breakdown and candidate differences. Prove Qt model and rendered plot tests; export JSON/CSV; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-276: If installed, review all Evaluation visualization requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Qt model and rendered plot tests; export JSON/CSV.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

### Phase — Evolution, human evaluation and musical research

#### MG-277 — Mutation catalog

**Dependency:** MG-276. **Spec slug:** mg-277-mutation-catalog. **Scope:** Expand to at least 50 meaningful musical mutation operations across motif, rhythm, harmony, arrangement and expression. **Acceptance:** Each mutation has invariant, seed and lock tests.

```text
/speckit-specify MG-277 Mutation catalog: Expand to at least 50 meaningful musical mutation operations across motif, rhythm, harmony, arrangement and expression. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Each mutation has invariant, seed and lock tests. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-277: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Mutation catalog; clarify how to demonstrate Each mutation has invariant, seed and lock tests. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-277: Inspect relevant existing modules and research register; design Expand to at least 50 meaningful musical mutation operations across motif, rhythm, harmony, arrangement and expression using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Each mutation has invariant, seed and lock tests.
/speckit-checklist MG-277: Audit completeness and testability of Mutation catalog, especially Each mutation has invariant, seed and lock tests; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-277: Produce ordered test-first tasks for Expand to at least 50 meaningful musical mutation operations across motif, rhythm, harmony, arrangement and expression; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Each mutation has invariant, seed and lock tests. Map each task to requirements.
/speckit-analyze MG-277: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Each mutation has invariant, seed and lock tests. Resolve high-severity gaps before implementation.
/speckit-implement MG-277: Execute scoped tasks for Expand to at least 50 meaningful musical mutation operations across motif, rhythm, harmony, arrangement and expression. Prove Each mutation has invariant, seed and lock tests; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-277: If installed, review all Mutation catalog requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Each mutation has invariant, seed and lock tests.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-278 — Crossover catalog

**Dependency:** MG-277. **Spec slug:** mg-278-crossover-catalog. **Scope:** Add section, phrase, rhythm, harmonic and motif crossover with alignment and repair. **Acceptance:** No invalid score; provenance retained.

```text
/speckit-specify MG-278 Crossover catalog: Add section, phrase, rhythm, harmonic and motif crossover with alignment and repair. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No invalid score; provenance retained. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-278: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Crossover catalog; clarify how to demonstrate No invalid score; provenance retained. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-278: Inspect relevant existing modules and research register; design Add section, phrase, rhythm, harmonic and motif crossover with alignment and repair using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No invalid score; provenance retained.
/speckit-checklist MG-278: Audit completeness and testability of Crossover catalog, especially No invalid score; provenance retained; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-278: Produce ordered test-first tasks for Add section, phrase, rhythm, harmonic and motif crossover with alignment and repair; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No invalid score; provenance retained. Map each task to requirements.
/speckit-analyze MG-278: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No invalid score; provenance retained. Resolve high-severity gaps before implementation.
/speckit-implement MG-278: Execute scoped tasks for Add section, phrase, rhythm, harmonic and motif crossover with alignment and repair. Prove No invalid score; provenance retained; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-278: If installed, review all Crossover catalog requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No invalid score; provenance retained.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-279 — Diversity search

**Dependency:** MG-278. **Spec slug:** mg-279-diversity-search. **Scope:** Implement novelty archive, quality-diversity grid and crowding as simple independently implemented research candidates. **Acceptance:** Toy search oracle and diversity report.

```text
/speckit-specify MG-279 Diversity search: Implement novelty archive, quality-diversity grid and crowding as simple independently implemented research candidates. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Toy search oracle and diversity report. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-279: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Diversity search; clarify how to demonstrate Toy search oracle and diversity report. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-279: Inspect relevant existing modules and research register; design Implement novelty archive, quality-diversity grid and crowding as simple independently implemented research candidates using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Toy search oracle and diversity report.
/speckit-checklist MG-279: Audit completeness and testability of Diversity search, especially Toy search oracle and diversity report; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-279: Produce ordered test-first tasks for Implement novelty archive, quality-diversity grid and crowding as simple independently implemented research candidates; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Toy search oracle and diversity report. Map each task to requirements.
/speckit-analyze MG-279: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Toy search oracle and diversity report. Resolve high-severity gaps before implementation.
/speckit-implement MG-279: Execute scoped tasks for Implement novelty archive, quality-diversity grid and crowding as simple independently implemented research candidates. Prove Toy search oracle and diversity report; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-279: If installed, review all Diversity search requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Toy search oracle and diversity report.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-280 — Local refinement

**Dependency:** MG-279. **Spec slug:** mg-280-local-refinement. **Scope:** Implement region-specific hill climbing, bounded beam refinement, simulated annealing and Pareto acceptance. **Acceptance:** Known objective tests and preserved constraints.

```text
/speckit-specify MG-280 Local refinement: Implement region-specific hill climbing, bounded beam refinement, simulated annealing and Pareto acceptance. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known objective tests and preserved constraints. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-280: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Local refinement; clarify how to demonstrate Known objective tests and preserved constraints. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-280: Inspect relevant existing modules and research register; design Implement region-specific hill climbing, bounded beam refinement, simulated annealing and Pareto acceptance using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Known objective tests and preserved constraints.
/speckit-checklist MG-280: Audit completeness and testability of Local refinement, especially Known objective tests and preserved constraints; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-280: Produce ordered test-first tasks for Implement region-specific hill climbing, bounded beam refinement, simulated annealing and Pareto acceptance; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Known objective tests and preserved constraints. Map each task to requirements.
/speckit-analyze MG-280: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Known objective tests and preserved constraints. Resolve high-severity gaps before implementation.
/speckit-implement MG-280: Execute scoped tasks for Implement region-specific hill climbing, bounded beam refinement, simulated annealing and Pareto acceptance. Prove Known objective tests and preserved constraints; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-280: If installed, review all Local refinement requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Known objective tests and preserved constraints.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-281 — Critic-guided evolution

**Dependency:** MG-280. **Spec slug:** mg-281-critic-guided-evolution. **Scope:** Convert structured Claude critique to localized candidate operators, compare to random mutation. **Acceptance:** Ablation with equal budgets; real provider results separately.

```text
/speckit-specify MG-281 Critic-guided evolution: Convert structured Claude critique to localized candidate operators, compare to random mutation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Ablation with equal budgets; real provider results separately. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-281: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Critic-guided evolution; clarify how to demonstrate Ablation with equal budgets; real provider results separately. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-281: Inspect relevant existing modules and research register; design Convert structured Claude critique to localized candidate operators, compare to random mutation using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Ablation with equal budgets; real provider results separately.
/speckit-checklist MG-281: Audit completeness and testability of Critic-guided evolution, especially Ablation with equal budgets; real provider results separately; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-281: Produce ordered test-first tasks for Convert structured Claude critique to localized candidate operators, compare to random mutation; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Ablation with equal budgets; real provider results separately. Map each task to requirements.
/speckit-analyze MG-281: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Ablation with equal budgets; real provider results separately. Resolve high-severity gaps before implementation.
/speckit-implement MG-281: Execute scoped tasks for Convert structured Claude critique to localized candidate operators, compare to random mutation. Prove Ablation with equal budgets; real provider results separately; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-281: If installed, review all Critic-guided evolution requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Ablation with equal budgets; real provider results separately.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-282 — Campaign improvements

**Dependency:** MG-281. **Spec slug:** mg-282-campaign-improvements. **Scope:** Add per-job resource budgets, checkpoint lineage, resumable agent stages and export of finalists. **Acceptance:** Interrupted and resumed match deterministic baseline.

```text
/speckit-specify MG-282 Campaign improvements: Add per-job resource budgets, checkpoint lineage, resumable agent stages and export of finalists. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Interrupted and resumed match deterministic baseline. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-282: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Campaign improvements; clarify how to demonstrate Interrupted and resumed match deterministic baseline. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-282: Inspect relevant existing modules and research register; design Add per-job resource budgets, checkpoint lineage, resumable agent stages and export of finalists using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Interrupted and resumed match deterministic baseline.
/speckit-checklist MG-282: Audit completeness and testability of Campaign improvements, especially Interrupted and resumed match deterministic baseline; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-282: Produce ordered test-first tasks for Add per-job resource budgets, checkpoint lineage, resumable agent stages and export of finalists; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Interrupted and resumed match deterministic baseline. Map each task to requirements.
/speckit-analyze MG-282: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Interrupted and resumed match deterministic baseline. Resolve high-severity gaps before implementation.
/speckit-implement MG-282: Execute scoped tasks for Add per-job resource budgets, checkpoint lineage, resumable agent stages and export of finalists. Prove Interrupted and resumed match deterministic baseline; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-282: If installed, review all Campaign improvements requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Interrupted and resumed match deterministic baseline.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-283 — Preference modeling

**Dependency:** MG-282. **Spec slug:** mg-283-preference-modeling. **Scope:** Extend local A/B feedback, user genre preferences, regularized ranking and reset/export. **Acceptance:** Synthetic preference ranking tests and no remote upload.

```text
/speckit-specify MG-283 Preference modeling: Extend local A/B feedback, user genre preferences, regularized ranking and reset/export. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Synthetic preference ranking tests and no remote upload. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-283: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Preference modeling; clarify how to demonstrate Synthetic preference ranking tests and no remote upload. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-283: Inspect relevant existing modules and research register; design Extend local A/B feedback, user genre preferences, regularized ranking and reset/export using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Synthetic preference ranking tests and no remote upload.
/speckit-checklist MG-283: Audit completeness and testability of Preference modeling, especially Synthetic preference ranking tests and no remote upload; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-283: Produce ordered test-first tasks for Extend local A/B feedback, user genre preferences, regularized ranking and reset/export; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Synthetic preference ranking tests and no remote upload. Map each task to requirements.
/speckit-analyze MG-283: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Synthetic preference ranking tests and no remote upload. Resolve high-severity gaps before implementation.
/speckit-implement MG-283: Execute scoped tasks for Extend local A/B feedback, user genre preferences, regularized ranking and reset/export. Prove Synthetic preference ranking tests and no remote upload; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-283: If installed, review all Preference modeling requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Synthetic preference ranking tests and no remote upload.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-284 — Blind listening protocol

**Dependency:** MG-283. **Spec slug:** mg-284-blind-listening-protocol. **Scope:** Design randomized counterbalanced trials using same instruments, loudness matching and original prompts. **Acceptance:** Trial manifest and data export, no fake participants.

```text
/speckit-specify MG-284 Blind listening protocol: Design randomized counterbalanced trials using same instruments, loudness matching and original prompts. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Trial manifest and data export, no fake participants. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-284: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Blind listening protocol; clarify how to demonstrate Trial manifest and data export, no fake participants. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-284: Inspect relevant existing modules and research register; design Design randomized counterbalanced trials using same instruments, loudness matching and original prompts using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Trial manifest and data export, no fake participants.
/speckit-checklist MG-284: Audit completeness and testability of Blind listening protocol, especially Trial manifest and data export, no fake participants; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-284: Produce ordered test-first tasks for Design randomized counterbalanced trials using same instruments, loudness matching and original prompts; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Trial manifest and data export, no fake participants. Map each task to requirements.
/speckit-analyze MG-284: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Trial manifest and data export, no fake participants. Resolve high-severity gaps before implementation.
/speckit-implement MG-284: Execute scoped tasks for Design randomized counterbalanced trials using same instruments, loudness matching and original prompts. Prove Trial manifest and data export, no fake participants; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-284: If installed, review all Blind listening protocol requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Trial manifest and data export, no fake participants.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-285 — Human evaluation study

**Dependency:** MG-284. **Spec slug:** mg-285-human-evaluation-study. **Scope:** Collect owner/volunteer listening on melody, coherence, groove, emotion, arrangement, overall preference and usability. **Acceptance:** Actual consented responses or blocked; uncertainty and sample limitations reported.

```text
/speckit-specify MG-285 Human evaluation study: Collect owner/volunteer listening on melody, coherence, groove, emotion, arrangement, overall preference and usability. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Actual consented responses or blocked; uncertainty and sample limitations reported. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-285: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Human evaluation study; clarify how to demonstrate Actual consented responses or blocked; uncertainty and sample limitations reported. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-285: Inspect relevant existing modules and research register; design Collect owner/volunteer listening on melody, coherence, groove, emotion, arrangement, overall preference and usability using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Actual consented responses or blocked; uncertainty and sample limitations reported.
/speckit-checklist MG-285: Audit completeness and testability of Human evaluation study, especially Actual consented responses or blocked; uncertainty and sample limitations reported; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-285: Produce ordered test-first tasks for Collect owner/volunteer listening on melody, coherence, groove, emotion, arrangement, overall preference and usability; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Actual consented responses or blocked; uncertainty and sample limitations reported. Map each task to requirements.
/speckit-analyze MG-285: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Actual consented responses or blocked; uncertainty and sample limitations reported. Resolve high-severity gaps before implementation.
/speckit-implement MG-285: Execute scoped tasks for Collect owner/volunteer listening on melody, coherence, groove, emotion, arrangement, overall preference and usability. Prove Actual consented responses or blocked; uncertainty and sample limitations reported; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-285: If installed, review all Human evaluation study requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Actual consented responses or blocked; uncertainty and sample limitations reported.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. **Separate real-validation:** human blind listening. 

#### MG-286 — Comparative benchmark

**Dependency:** MG-285. **Spec slug:** mg-286-comparative-benchmark. **Scope:** Compare procedural baseline, advanced algorithms, local LLM, Claude direct MGL, Claude tools and critique/evolution under matched budgets. **Acceptance:** Held-out prompts, paired scores, costs, time and actual real-model results or blockers.

```text
/speckit-specify MG-286 Comparative benchmark: Compare procedural baseline, advanced algorithms, local LLM, Claude direct MGL, Claude tools and critique/evolution under matched budgets. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Held-out prompts, paired scores, costs, time and actual real-model results or blockers. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-286: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Comparative benchmark; clarify how to demonstrate Held-out prompts, paired scores, costs, time and actual real-model results or blockers. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-286: Inspect relevant existing modules and research register; design Compare procedural baseline, advanced algorithms, local LLM, Claude direct MGL, Claude tools and critique/evolution under matched budgets using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Held-out prompts, paired scores, costs, time and actual real-model results or blockers.
/speckit-checklist MG-286: Audit completeness and testability of Comparative benchmark, especially Held-out prompts, paired scores, costs, time and actual real-model results or blockers; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-286: Produce ordered test-first tasks for Compare procedural baseline, advanced algorithms, local LLM, Claude direct MGL, Claude tools and critique/evolution under matched budgets; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Held-out prompts, paired scores, costs, time and actual real-model results or blockers. Map each task to requirements.
/speckit-analyze MG-286: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Held-out prompts, paired scores, costs, time and actual real-model results or blockers. Resolve high-severity gaps before implementation.
/speckit-implement MG-286: Execute scoped tasks for Compare procedural baseline, advanced algorithms, local LLM, Claude direct MGL, Claude tools and critique/evolution under matched budgets. Prove Held-out prompts, paired scores, costs, time and actual real-model results or blockers; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-286: If installed, review all Comparative benchmark requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Held-out prompts, paired scores, costs, time and actual real-model results or blockers.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. **Separate real-validation:** real model and human comparison. 

#### MG-287 — Metric validity study

**Dependency:** MG-286. **Spec slug:** mg-287-metric-validity-study. **Scope:** Compare metric correlations against human judgments, inter-rater reliability, rank stability and gaming sensitivity. **Acceptance:** Report uncertainty and failure cases; no invented subjective evidence.

```text
/speckit-specify MG-287 Metric validity study: Compare metric correlations against human judgments, inter-rater reliability, rank stability and gaming sensitivity. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Report uncertainty and failure cases; no invented subjective evidence. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-287: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Metric validity study; clarify how to demonstrate Report uncertainty and failure cases; no invented subjective evidence. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-287: Inspect relevant existing modules and research register; design Compare metric correlations against human judgments, inter-rater reliability, rank stability and gaming sensitivity using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Report uncertainty and failure cases; no invented subjective evidence.
/speckit-checklist MG-287: Audit completeness and testability of Metric validity study, especially Report uncertainty and failure cases; no invented subjective evidence; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-287: Produce ordered test-first tasks for Compare metric correlations against human judgments, inter-rater reliability, rank stability and gaming sensitivity; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Report uncertainty and failure cases; no invented subjective evidence. Map each task to requirements.
/speckit-analyze MG-287: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Report uncertainty and failure cases; no invented subjective evidence. Resolve high-severity gaps before implementation.
/speckit-implement MG-287: Execute scoped tasks for Compare metric correlations against human judgments, inter-rater reliability, rank stability and gaming sensitivity. Prove Report uncertainty and failure cases; no invented subjective evidence; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-287: If installed, review all Metric validity study requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Report uncertainty and failure cases; no invented subjective evidence.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. **Separate real-validation:** human metric validation. 

#### MG-288 — Musical regression library

**Dependency:** MG-287. **Spec slug:** mg-288-musical-regression-library. **Scope:** Store original fixtures for good/bad contrasts, over-repetition, incoherence, empty tracks, awkward voice-leading and timing. **Acceptance:** Tests show metric sensitivity and preserve intentional exceptions.

```text
/speckit-specify MG-288 Musical regression library: Store original fixtures for good/bad contrasts, over-repetition, incoherence, empty tracks, awkward voice-leading and timing. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Tests show metric sensitivity and preserve intentional exceptions. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-288: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Musical regression library; clarify how to demonstrate Tests show metric sensitivity and preserve intentional exceptions. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-288: Inspect relevant existing modules and research register; design Store original fixtures for good/bad contrasts, over-repetition, incoherence, empty tracks, awkward voice-leading and timing using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Tests show metric sensitivity and preserve intentional exceptions.
/speckit-checklist MG-288: Audit completeness and testability of Musical regression library, especially Tests show metric sensitivity and preserve intentional exceptions; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-288: Produce ordered test-first tasks for Store original fixtures for good/bad contrasts, over-repetition, incoherence, empty tracks, awkward voice-leading and timing; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Tests show metric sensitivity and preserve intentional exceptions. Map each task to requirements.
/speckit-analyze MG-288: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Tests show metric sensitivity and preserve intentional exceptions. Resolve high-severity gaps before implementation.
/speckit-implement MG-288: Execute scoped tasks for Store original fixtures for good/bad contrasts, over-repetition, incoherence, empty tracks, awkward voice-leading and timing. Prove Tests show metric sensitivity and preserve intentional exceptions; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-288: If installed, review all Musical regression library requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Tests show metric sensitivity and preserve intentional exceptions.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-289 — Performance profiling

**Dependency:** MG-288. **Spec slug:** mg-289-performance-profiling. **Scope:** Profile new generation, MGL, metric and orchestration workloads on native MSVC and optional A6000 local inference. **Acceptance:** Measured p50/p95, memory and costs, no extrapolated claims.

```text
/speckit-specify MG-289 Performance profiling: Profile new generation, MGL, metric and orchestration workloads on native MSVC and optional A6000 local inference. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Measured p50/p95, memory and costs, no extrapolated claims. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-289: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Performance profiling; clarify how to demonstrate Measured p50/p95, memory and costs, no extrapolated claims. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-289: Inspect relevant existing modules and research register; design Profile new generation, MGL, metric and orchestration workloads on native MSVC and optional A6000 local inference using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Measured p50/p95, memory and costs, no extrapolated claims.
/speckit-checklist MG-289: Audit completeness and testability of Performance profiling, especially Measured p50/p95, memory and costs, no extrapolated claims; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-289: Produce ordered test-first tasks for Profile new generation, MGL, metric and orchestration workloads on native MSVC and optional A6000 local inference; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Measured p50/p95, memory and costs, no extrapolated claims. Map each task to requirements.
/speckit-analyze MG-289: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Measured p50/p95, memory and costs, no extrapolated claims. Resolve high-severity gaps before implementation.
/speckit-implement MG-289: Execute scoped tasks for Profile new generation, MGL, metric and orchestration workloads on native MSVC and optional A6000 local inference. Prove Measured p50/p95, memory and costs, no extrapolated claims; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-289: If installed, review all Performance profiling requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Measured p50/p95, memory and costs, no extrapolated claims.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-290 — Research iteration

**Dependency:** MG-289. **Spec slug:** mg-290-research-iteration. **Scope:** Repeat source review, prioritize evidence-based improvements, independently criticize results and update next experiments. **Acceptance:** Research report with claims, counterevidence and reproducible artifacts.

```text
/speckit-specify MG-290 Research iteration: Repeat source review, prioritize evidence-based improvements, independently criticize results and update next experiments. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Research report with claims, counterevidence and reproducible artifacts. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-290: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Research iteration; clarify how to demonstrate Research report with claims, counterevidence and reproducible artifacts. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-290: Inspect relevant existing modules and research register; design Repeat source review, prioritize evidence-based improvements, independently criticize results and update next experiments using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Research report with claims, counterevidence and reproducible artifacts.
/speckit-checklist MG-290: Audit completeness and testability of Research iteration, especially Research report with claims, counterevidence and reproducible artifacts; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-290: Produce ordered test-first tasks for Repeat source review, prioritize evidence-based improvements, independently criticize results and update next experiments; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Research report with claims, counterevidence and reproducible artifacts. Map each task to requirements.
/speckit-analyze MG-290: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Research report with claims, counterevidence and reproducible artifacts. Resolve high-severity gaps before implementation.
/speckit-implement MG-290: Execute scoped tasks for Repeat source review, prioritize evidence-based improvements, independently criticize results and update next experiments. Prove Research report with claims, counterevidence and reproducible artifacts; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-290: If installed, review all Research iteration requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Research report with claims, counterevidence and reproducible artifacts.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-291 — Quality release gate

**Dependency:** MG-290. **Spec slug:** mg-291-quality-release-gate. **Scope:** Define minimum usability and listening evidence required before claiming good music; release may remain research preview. **Acceptance:** Explicit human and technical gates, unresolved limitations shown.

```text
/speckit-specify MG-291 Quality release gate: Define minimum usability and listening evidence required before claiming good music; release may remain research preview. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Explicit human and technical gates, unresolved limitations shown. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-291: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Quality release gate; clarify how to demonstrate Explicit human and technical gates, unresolved limitations shown. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-291: Inspect relevant existing modules and research register; design Define minimum usability and listening evidence required before claiming good music; release may remain research preview using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Explicit human and technical gates, unresolved limitations shown.
/speckit-checklist MG-291: Audit completeness and testability of Quality release gate, especially Explicit human and technical gates, unresolved limitations shown; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-291: Produce ordered test-first tasks for Define minimum usability and listening evidence required before claiming good music; release may remain research preview; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Explicit human and technical gates, unresolved limitations shown. Map each task to requirements.
/speckit-analyze MG-291: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Explicit human and technical gates, unresolved limitations shown. Resolve high-severity gaps before implementation.
/speckit-implement MG-291: Execute scoped tasks for Define minimum usability and listening evidence required before claiming good music; release may remain research preview. Prove Explicit human and technical gates, unresolved limitations shown; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-291: If installed, review all Quality release gate requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Explicit human and technical gates, unresolved limitations shown.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

### Phase — Studio, rendering and release integration

#### MG-292 — Provider studio UX

**Dependency:** MG-291. **Spec slug:** mg-292-provider-studio-ux. **Scope:** Integrate Claude/local/offline selection, consent, credential management, model status, cost and transcript settings. **Acceptance:** Qt offline/mock/provider workflows with no background network.

```text
/speckit-specify MG-292 Provider studio UX: Integrate Claude/local/offline selection, consent, credential management, model status, cost and transcript settings. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Qt offline/mock/provider workflows with no background network. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-292: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Provider studio UX; clarify how to demonstrate Qt offline/mock/provider workflows with no background network. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-292: Inspect relevant existing modules and research register; design Integrate Claude/local/offline selection, consent, credential management, model status, cost and transcript settings using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Qt offline/mock/provider workflows with no background network.
/speckit-checklist MG-292: Audit completeness and testability of Provider studio UX, especially Qt offline/mock/provider workflows with no background network; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-292: Produce ordered test-first tasks for Integrate Claude/local/offline selection, consent, credential management, model status, cost and transcript settings; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Qt offline/mock/provider workflows with no background network. Map each task to requirements.
/speckit-analyze MG-292: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Qt offline/mock/provider workflows with no background network. Resolve high-severity gaps before implementation.
/speckit-implement MG-292: Execute scoped tasks for Integrate Claude/local/offline selection, consent, credential management, model status, cost and transcript settings. Prove Qt offline/mock/provider workflows with no background network; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-292: If installed, review all Provider studio UX requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Qt offline/mock/provider workflows with no background network.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-293 — Composer workbench

**Dependency:** MG-292. **Spec slug:** mg-293-composer-workbench. **Scope:** Add MGL plan view, agent proposals, tool browser, audition, compare, revise and approve. **Acceptance:** End-to-end native Qt journey preserves undo and locks.

```text
/speckit-specify MG-293 Composer workbench: Add MGL plan view, agent proposals, tool browser, audition, compare, revise and approve. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: End-to-end native Qt journey preserves undo and locks. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-293: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Composer workbench; clarify how to demonstrate End-to-end native Qt journey preserves undo and locks. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-293: Inspect relevant existing modules and research register; design Add MGL plan view, agent proposals, tool browser, audition, compare, revise and approve using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate End-to-end native Qt journey preserves undo and locks.
/speckit-checklist MG-293: Audit completeness and testability of Composer workbench, especially End-to-end native Qt journey preserves undo and locks; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-293: Produce ordered test-first tasks for Add MGL plan view, agent proposals, tool browser, audition, compare, revise and approve; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for End-to-end native Qt journey preserves undo and locks. Map each task to requirements.
/speckit-analyze MG-293: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for End-to-end native Qt journey preserves undo and locks. Resolve high-severity gaps before implementation.
/speckit-implement MG-293: Execute scoped tasks for Add MGL plan view, agent proposals, tool browser, audition, compare, revise and approve. Prove End-to-end native Qt journey preserves undo and locks; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-293: If installed, review all Composer workbench requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains End-to-end native Qt journey preserves undo and locks.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-294 — Instrument preview

**Dependency:** MG-293. **Spec slug:** mg-294-instrument-preview. **Scope:** Research approved FluidSynth/SoundFont or original improved synth, independent of symbolic engine. **Acceptance:** License review, same-instrument listening render, local speaker check separate.

```text
/speckit-specify MG-294 Instrument preview: Research approved FluidSynth/SoundFont or original improved synth, independent of symbolic engine. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: License review, same-instrument listening render, local speaker check separate. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-294: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Instrument preview; clarify how to demonstrate License review, same-instrument listening render, local speaker check separate. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-294: Inspect relevant existing modules and research register; design Research approved FluidSynth/SoundFont or original improved synth, independent of symbolic engine using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate License review, same-instrument listening render, local speaker check separate.
/speckit-checklist MG-294: Audit completeness and testability of Instrument preview, especially License review, same-instrument listening render, local speaker check separate; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-294: Produce ordered test-first tasks for Research approved FluidSynth/SoundFont or original improved synth, independent of symbolic engine; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for License review, same-instrument listening render, local speaker check separate. Map each task to requirements.
/speckit-analyze MG-294: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for License review, same-instrument listening render, local speaker check separate. Resolve high-severity gaps before implementation.
/speckit-implement MG-294: Execute scoped tasks for Research approved FluidSynth/SoundFont or original improved synth, independent of symbolic engine. Prove License review, same-instrument listening render, local speaker check separate; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-294: If installed, review all Instrument preview requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains License review, same-instrument listening render, local speaker check separate.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. **Separate real-validation:** real speaker and approved instrument validation. 

#### MG-295 — MIDI production enhancements

**Dependency:** MG-294. **Spec slug:** mg-295-midi-production-enhancements. **Scope:** Add articulation mapping, controller lanes, per-track export, stem metadata and DAW import checklist. **Acceptance:** Independent MIDI parser and actual DAW import if available.

```text
/speckit-specify MG-295 MIDI production enhancements: Add articulation mapping, controller lanes, per-track export, stem metadata and DAW import checklist. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Independent MIDI parser and actual DAW import if available. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-295: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for MIDI production enhancements; clarify how to demonstrate Independent MIDI parser and actual DAW import if available. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-295: Inspect relevant existing modules and research register; design Add articulation mapping, controller lanes, per-track export, stem metadata and DAW import checklist using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Independent MIDI parser and actual DAW import if available.
/speckit-checklist MG-295: Audit completeness and testability of MIDI production enhancements, especially Independent MIDI parser and actual DAW import if available; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-295: Produce ordered test-first tasks for Add articulation mapping, controller lanes, per-track export, stem metadata and DAW import checklist; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Independent MIDI parser and actual DAW import if available. Map each task to requirements.
/speckit-analyze MG-295: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Independent MIDI parser and actual DAW import if available. Resolve high-severity gaps before implementation.
/speckit-implement MG-295: Execute scoped tasks for Add articulation mapping, controller lanes, per-track export, stem metadata and DAW import checklist. Prove Independent MIDI parser and actual DAW import if available; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-295: If installed, review all MIDI production enhancements requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Independent MIDI parser and actual DAW import if available.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. **Separate real-validation:** actual DAW import. 

#### MG-296 — VisualCore/projectM interchange

**Dependency:** MG-295. **Spec slug:** mg-296-visualcore-projectm-interchange. **Scope:** Preserve existing visual metadata export and validate optional real integration with local projects. **Acceptance:** Timestamp alignment test and observed integration separate.

```text
/speckit-specify MG-296 VisualCore/projectM interchange: Preserve existing visual metadata export and validate optional real integration with local projects. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Timestamp alignment test and observed integration separate. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-296: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for VisualCore/projectM interchange; clarify how to demonstrate Timestamp alignment test and observed integration separate. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-296: Inspect relevant existing modules and research register; design Preserve existing visual metadata export and validate optional real integration with local projects using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Timestamp alignment test and observed integration separate.
/speckit-checklist MG-296: Audit completeness and testability of VisualCore/projectM interchange, especially Timestamp alignment test and observed integration separate; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-296: Produce ordered test-first tasks for Preserve existing visual metadata export and validate optional real integration with local projects; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Timestamp alignment test and observed integration separate. Map each task to requirements.
/speckit-analyze MG-296: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Timestamp alignment test and observed integration separate. Resolve high-severity gaps before implementation.
/speckit-implement MG-296: Execute scoped tasks for Preserve existing visual metadata export and validate optional real integration with local projects. Prove Timestamp alignment test and observed integration separate; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-296: If installed, review all VisualCore/projectM interchange requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Timestamp alignment test and observed integration separate.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. **Separate real-validation:** real VisualCore/projectM integration. 

#### MG-297 — Offline release regression

**Dependency:** MG-296. **Spec slug:** mg-297-offline-release-regression. **Scope:** Run complete native Debug/Release/Qt-free build, CTest, package and offline no-network verification. **Acceptance:** Raw logs and clean regression, all new evidence mapped.

```text
/speckit-specify MG-297 Offline release regression: Run complete native Debug/Release/Qt-free build, CTest, package and offline no-network verification. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Raw logs and clean regression, all new evidence mapped. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-297: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Offline release regression; clarify how to demonstrate Raw logs and clean regression, all new evidence mapped. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-297: Inspect relevant existing modules and research register; design Run complete native Debug/Release/Qt-free build, CTest, package and offline no-network verification using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Raw logs and clean regression, all new evidence mapped.
/speckit-checklist MG-297: Audit completeness and testability of Offline release regression, especially Raw logs and clean regression, all new evidence mapped; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-297: Produce ordered test-first tasks for Run complete native Debug/Release/Qt-free build, CTest, package and offline no-network verification; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Raw logs and clean regression, all new evidence mapped. Map each task to requirements.
/speckit-analyze MG-297: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Raw logs and clean regression, all new evidence mapped. Resolve high-severity gaps before implementation.
/speckit-implement MG-297: Execute scoped tasks for Run complete native Debug/Release/Qt-free build, CTest, package and offline no-network verification. Prove Raw logs and clean regression, all new evidence mapped; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-297: If installed, review all Offline release regression requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Raw logs and clean regression, all new evidence mapped.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-298 — Cloud integration regression

**Dependency:** MG-297. **Spec slug:** mg-298-cloud-integration-regression. **Scope:** Test credentials, consent, TLS, redirects, tool injection, cancellation, rate limits and budget accounting. **Acceptance:** Mock and actual authorized provider smoke distinguished.

```text
/speckit-specify MG-298 Cloud integration regression: Test credentials, consent, TLS, redirects, tool injection, cancellation, rate limits and budget accounting. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Mock and actual authorized provider smoke distinguished. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-298: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Cloud integration regression; clarify how to demonstrate Mock and actual authorized provider smoke distinguished. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-298: Inspect relevant existing modules and research register; design Test credentials, consent, TLS, redirects, tool injection, cancellation, rate limits and budget accounting using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Mock and actual authorized provider smoke distinguished.
/speckit-checklist MG-298: Audit completeness and testability of Cloud integration regression, especially Mock and actual authorized provider smoke distinguished; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-298: Produce ordered test-first tasks for Test credentials, consent, TLS, redirects, tool injection, cancellation, rate limits and budget accounting; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Mock and actual authorized provider smoke distinguished. Map each task to requirements.
/speckit-analyze MG-298: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Mock and actual authorized provider smoke distinguished. Resolve high-severity gaps before implementation.
/speckit-implement MG-298: Execute scoped tasks for Test credentials, consent, TLS, redirects, tool injection, cancellation, rate limits and budget accounting. Prove Mock and actual authorized provider smoke distinguished; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-298: If installed, review all Cloud integration regression requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Mock and actual authorized provider smoke distinguished.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. **Separate real-validation:** real authorized Claude smoke. 

#### MG-299 — Packaging and licensing

**Dependency:** MG-298. **Spec slug:** mg-299-packaging-and-licensing. **Scope:** Revisit Qt LGPL source mechanism, VC++ redistribution, optional assets, API terms and SBOM. **Acceptance:** No unresolved distribution claims; clean Windows VM if available.

```text
/speckit-specify MG-299 Packaging and licensing: Revisit Qt LGPL source mechanism, VC++ redistribution, optional assets, API terms and SBOM. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No unresolved distribution claims; clean Windows VM if available. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-299: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Packaging and licensing; clarify how to demonstrate No unresolved distribution claims; clean Windows VM if available. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-299: Inspect relevant existing modules and research register; design Revisit Qt LGPL source mechanism, VC++ redistribution, optional assets, API terms and SBOM using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No unresolved distribution claims; clean Windows VM if available.
/speckit-checklist MG-299: Audit completeness and testability of Packaging and licensing, especially No unresolved distribution claims; clean Windows VM if available; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-299: Produce ordered test-first tasks for Revisit Qt LGPL source mechanism, VC++ redistribution, optional assets, API terms and SBOM; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No unresolved distribution claims; clean Windows VM if available. Map each task to requirements.
/speckit-analyze MG-299: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No unresolved distribution claims; clean Windows VM if available. Resolve high-severity gaps before implementation.
/speckit-implement MG-299: Execute scoped tasks for Revisit Qt LGPL source mechanism, VC++ redistribution, optional assets, API terms and SBOM. Prove No unresolved distribution claims; clean Windows VM if available; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-299: If installed, review all Packaging and licensing requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No unresolved distribution claims; clean Windows VM if available.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. **Separate real-validation:** clean Windows VM. 

#### MG-300 — Documentation and sample compositions

**Dependency:** MG-299. **Spec slug:** mg-300-documentation-and-sample-compositions. **Scope:** Refresh README, engines, tutorials, API/MCP setup, MGL reference, strategy and metric catalogs with verified examples. **Acceptance:** Docs reflect actual features and no obsolete active models.

```text
/speckit-specify MG-300 Documentation and sample compositions: Refresh README, engines, tutorials, API/MCP setup, MGL reference, strategy and metric catalogs with verified examples. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Docs reflect actual features and no obsolete active models. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-300: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Documentation and sample compositions; clarify how to demonstrate Docs reflect actual features and no obsolete active models. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-300: Inspect relevant existing modules and research register; design Refresh README, engines, tutorials, API/MCP setup, MGL reference, strategy and metric catalogs with verified examples using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate Docs reflect actual features and no obsolete active models.
/speckit-checklist MG-300: Audit completeness and testability of Documentation and sample compositions, especially Docs reflect actual features and no obsolete active models; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-300: Produce ordered test-first tasks for Refresh README, engines, tutorials, API/MCP setup, MGL reference, strategy and metric catalogs with verified examples; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for Docs reflect actual features and no obsolete active models. Map each task to requirements.
/speckit-analyze MG-300: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for Docs reflect actual features and no obsolete active models. Resolve high-severity gaps before implementation.
/speckit-implement MG-300: Execute scoped tasks for Refresh README, engines, tutorials, API/MCP setup, MGL reference, strategy and metric catalogs with verified examples. Prove Docs reflect actual features and no obsolete active models; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-300: If installed, review all Documentation and sample compositions requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains Docs reflect actual features and no obsolete active models.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

#### MG-301 — Final reconciliation

**Dependency:** MG-300. **Spec slug:** mg-301-final-reconciliation. **Scope:** Reconcile all original/new IDs, real validation, source and commit history; handoff exact next action. **Acceptance:** No missing IDs or fake evidence; release hold explicit and no publication without authorization.

```text
/speckit-specify MG-301 Final reconciliation: Reconcile all original/new IDs, real validation, source and commit history; handoff exact next action. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No missing IDs or fake evidence; release hold explicit and no publication without authorization. Use existing MidiGenesis code and preserve historical gates.
/speckit-clarify MG-301: Resolve exact semantics, required inputs/outputs, edge cases, resources, security and provenance for Final reconciliation; clarify how to demonstrate No missing IDs or fake evidence; release hold explicit and no publication without authorization. Record decisions and genuine blockers, never invent approval.
/speckit-plan MG-301: Inspect relevant existing modules and research register; design Reconcile all original/new IDs, real validation, source and commit history; handoff exact next action using native C++20/MSVC/CMake and Qt only at appropriate boundaries. Specify files/interfaces, migration, fixtures, oracles, negative tests, research citations and gate No missing IDs or fake evidence; release hold explicit and no publication without authorization.
/speckit-checklist MG-301: Audit completeness and testability of Final reconciliation, especially No missing IDs or fake evidence; release hold explicit and no publication without authorization; check lock invariants, offline default, authorized networking, dependency and license constraints, evidence and regression coverage.
/speckit-tasks MG-301: Produce ordered test-first tasks for Reconcile all original/new IDs, real validation, source and commit history; handoff exact next action; include independent fixture/oracle, implementation, integration, negative cases, native tests, docs and exact evidence for No missing IDs or fake evidence; release hold explicit and no publication without authorization. Map each task to requirements.
/speckit-analyze MG-301: Cross-check spec/plan/tasks/checklist for contradictions, duplication, unverifiable claims or missing evidence for No missing IDs or fake evidence; release hold explicit and no publication without authorization. Resolve high-severity gaps before implementation.
/speckit-implement MG-301: Execute scoped tasks for Reconcile all original/new IDs, real validation, source and commit history; handoff exact next action. Prove No missing IDs or fake evidence; release hold explicit and no publication without authorization; run native Debug/Release and relevant Qt-free regressions, record raw logs and source revision, preserve existing fixtures and evidence. If real external validation is unavailable mark it separately; never fake pass.
/speckit-converge MG-301: If installed, review all Final reconciliation requirements, rerun targeted and regression tests and repair gaps; otherwise perform equivalent documented review. Acceptance remains No missing IDs or fake evidence; release hold explicit and no publication without authorization.
```

**Gate:** Native evidence + specific acceptance above, independent review, update ledger, regenerate docs, scoped commit. 

## 7. Execution and release checklist

After each feature, run native tests and ledger validator, regenerate feature-evidence table, update current documentation honestly. Preserve original fixtures and existing reference-song reproduction. Test malformed input, impossible constraints, locked revisions, credential leakage, unsafe URLs, prompt injection, network denial, timeouts, cancel, resource exhaustion, crash recovery and package. Never assert real model, human listening, DAW, speaker or clean VM validation without actual observation. Release remains held for unresolved MusicXML, CI, clean machine, Qt LGPL source-offer/VC++ redistribution and applicable IP/asset/provider terms. No tag, release or distribution without owner authorization. 

## 8. Claude Code Desktop configuration

Open the existing Windows checkout in Claude Code Desktop, use a capable coding model and available reasoning effort, verify workspace, Git, native developer shell, installed SpecKit skills and web search/research integrations. Enable approved read-only research tools and GitHub access; never bypass permission prompts or assume unavailable connectors. Local filesystem research cache ignored by Git. Parallel subagents for independent literature and code worktrees; main agent serializes integration, builds and ledger. Keep `CLAUDE.md`, constitution, ledger and this plan aligned. On context reset, read current HEAD, checkpoint, active ID, spec and evidence, resume exact next action. 

## 9. One-shot Claude prompt — copy the entire block

```text
You are the lead engineering and music research agent for the existing MidiGenesis C++20/Qt6 native Windows MSVC repository. Read autocreator.md IN FULL, CLAUDE.md, .specify/memory/constitution.md, .autonomy/ledger.json, docs/research/round2-musical-intelligence.md, docs/archive/autocreator-round1.md as necessary, current README, code, tests, original final report, git status and latest commits. The baseline is 136 historical features (132 passed, 4 blocked at snapshot). Preserve those records, source, fixtures, tests and evidence; never reset or falsely retest them. The active round is MG-137 through MG-301 (165 new features, 301 cumulative). Your assignment is to implement, test and commit each new feature, not merely write specifications. Start from actual current HEAD and ledger. Review any changes since the snapshot before edits.

The product pivot is final: remove active MIDI-LLM, Text2midi, MIDI-GPT, Anticipatory, Magenta specialized neural model adapters/training/tokenizer expansion and related active candidate entries, not historical evidence. No model training/distillation or copyrighted data. Claude is the preferred optional musical reasoning/composition backend, local Qwen through LM Studio optional, and offline deterministic C++ composition remains fully functional. Permit explicitly consented secure network LLM connections in Qt support, not core. Implement the official Claude Messages API with secure credential storage, exact endpoint, TLS, consent, data minimization, no telemetry, bounded call/token/time/cost budgets, cancellation, structured outputs and validated tool use. No hidden cloud fallback, no unsupported consumer-account automation, no credentials or unauthorized charges. Actual provider use and cost require owner approval and available credentials. Preserve optional localhost provider. Build native MCP stdio tool server and documented Claude Desktop/Code client configuration; no arbitrary file, shell, credential or network tools. Use a versioned Music Genesis Language (MGL, MidiGenesis Language) JSON AST plus human-readable syntax, compiler and transactional patches on existing canonical Composition. Use 20 role profiles and bounded orchestration, independent critic, localized revisions and user approval. Expose existing engine and new strategies as typed tools; no untrusted generated code execution.

Preflight VS/MSVC x64, matching Qt6, Windows SDK, CMake, Git, existing Spec Kit 1.2.4 or actual installed version, native presets and available web research capabilities. Do not use WSL or MinGW, preserve MIT and Qt-free mg_core. Use actual installed Claude skills (hyphenated names in ledger); review/amend constitution only with scope-consistent changes. For each feature set ledger current, create canonical spec directory, invoke all eight per-feature prompts (converge only when installed), resolve reversible assumptions, analyze, implement test-first, run independent targeted and full native Debug/Release CTest, Qt-free where relevant, negative/security/lock tests and evidence validation. Record source revision, raw commands/log hashes, environment, failures, test counts, exact model/usage and real-versus-mock evidence. Do not mark pass without evidence. If a gate blocks, record reason and owner action, continue independent work with explicit divergence; don't let one external validation stall unrelated engineering. Lead serializes build/gate/ledger updates and commits, parallel agents only disjoint worktrees. Commit scoped tasks regularly, no coauthor/AI trailers, no force pushes or destruction, no releases/tags or unapproved downloads/spend. Keep checkpoint and README truthful. 

Perform deep web research iteratively with primary sources, official docs, classic music theory and music information retrieval: expand source register to 40+ reviewed sources; log exact claims, pages/sections, limitations, opposing findings, license provenance and independently derived design/test. Avoid copying code or copyrighted corpora. Read existing catalog and metric implementations first, preserve old deterministic fixtures. Implement the named research strategies across melody, harmony, counterpoint, rhythm, stochastic/math, orchestration, form, production and expression, >=250 total distinct strategies, >=50 genre profiles, >=100 arrangement templates, >=50 motif transforms, >=50 meaningful mutation operators. Add >=100 total unique evaluation metrics, localized diagnostics, calibrated genre targets, diversity/Pareto search, confidence/unknown semantics, self-similarity and tension proxies; never equate score with taste. Generate original fixtures, compare baseline and new engines with matched budgets, prompt adherence, same instrument rendering, human blind listening and preference feedback. No fake listening, audio device, DAW, model, CI, clean VM or release evidence. If actual human or paid API validation unavailable, explicitly mark pending/blocked and still complete feasible work. Use the existing resumable campaigns, CLI, Qt studio, MIDI/MusicXML/export, SQLite and visual metadata. No ads, required cloud or servers. Keep optional Claude network off by default.

Work through every new ID in order, with actual implementation and tests, not a new roadmap. If context/usage limits approach, persist checkpoint with exact next action and commit verified work, then resume from ledger. At end reconcile all 301 entries, preserve baseline states, note superseded historical scope, report real validations, measured musical quality limitations, release holds, test results, commits and exact owner actions. Do not claim better music or completion without evidence. Begin now with baseline audit and MG-137.
```
