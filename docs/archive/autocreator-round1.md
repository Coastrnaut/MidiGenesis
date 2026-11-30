# MidiGenesis — AutoCreator

> Autonomous engineering specification and execution ledger. Initial plan only: no application features are implemented or verified by this document. Repository: Coastrnaut/MidiGenesis. Windows-native C++ / Qt 6 / MSVC. 136 ordered SpecKit features.

## 1. Product mission

Create a local-first open-source creative music workstation and reusable composition engine, analogous to Mandelbulber2 for algorithmic music: unlimited original editable multitrack MIDI from musical intent, mathematical rules, optional neural models, evolutionary refinement and musician feedback. Users import MIDI into FL Studio, Ableton Live, Logic Pro, Cubase or REAPER and retain full creative control. No cloud service, subscription, advertising, mandatory AI, proprietary DAW dependency, or training on scraped commercial music. Local loopback model service is optional. The engine must work completely offline without a GPU or model. Windows x64 native is the first shipping platform; future macOS/Linux/mobile and integration with projectM/VisualCore are optional portability paths, not current release claims.

### Product scope
- Prompt to complete song, structure, chord map, motifs, independent tracks, phrase-level generation, recurring themes, emotional progression, editable arrangement and performance humanization.
- Rule-based theory, procedural mathematics, probability, symbolic transformer adapters, local general LLM planning/critic, hybrid router, evolutionary population search and optional user preference learning. Support independent engine selection per track and deterministic fallback.
- At least 100 individually defined, meaningful, executable composition strategies (not 100 aliases); generation ledger below is separate from algorithm catalog. Extend via versioned C++/Qt plugins or sandboxed external workers. AI-assisted algorithm research is a development activity, not unchecked self-modifying runtime code.
- Generate full multitrack MIDI Type 1, individual synchronized tracks, alternate melodies/bass/arrangements, MusicXML where representable, WAV preview, metadata, quality report, seeds and lineage. Local SQLite library, batch search and audition, resumable overnight jobs, prompt adherence and listening tests.
- Genres: progressive trance, techno, ambient, synthwave, classical/orchestral, cinematic, jazz, progressive rock, piano solo and experimental; no artist imitation. Controls: key/scale, tempo 40–200 or validated wider range, meter, duration 1–20 minutes initially, complexity, creativity, instruments, engine, seed, chord/section locks, groove, dynamics and adjustable quality weights.
- Track roles: drums, bass, piano, synth lead, pads, strings, arpeggio, guitar, winds, brass and configurable additional instruments. Separate conductor track; GM percussion on channel 10 (zero-index 9); handle channel exhaustion explicitly.
- Example acceptance song: five minutes, 128 BPM, D minor, 4/4, 160 bars; 16 intro + 32 build + 32 theme + 16 breakdown + 48 climax + 16 outro. Seven instrument roles, motif recurrence, evolving energy, no copied melody. At constant tempo duration = beats × 60/BPM; variable tempo use tempo map. This is a fixture specification, not a generated song.
- Editing: timeline, piano roll, chord editor, track locking, selected four-bar regeneration, mute/solo, velocity/gate, undo/redo, preview, variant selection, dashboard, cancellation, recovery and project library.
- Math engines: fractal recursion, Fibonacci, L-systems, cellular automata, strange attractors (Lorenz/Rössler), weighted random walks, Markov chains, Euclidean rhythms, polyrhythm, counterpoint, orchestration, arpeggios and generative ambience. Map math into musical structure, not arbitrary raw notes.
- Quality: at least 30 explicit metrics spanning harmony, voice leading, motif, contour, rhythm, groove, repetition, development, playable range, arrangement, dynamics, expression, transition, tension, resolution, originality screening, prompt adherence and long-form structure. Metric estimates are not aesthetic truth; allow genre-appropriate dissonance, repetition and irregularity. Use blind listening, user ranking and same-instrument audio previews. No claim of originality guarantee.
- Evolution: configurable initial population (default experiment 100), select e.g. 20 with diversity, mutate/crossover, rank, stop at budget/stagnation, preserve lineage and best candidates. Personal preferences stay local.
- AI engine development loop: propose classical algorithm, write independently reviewed C++ implementation, unit/property/fuzz tests, generate 100 sample candidates under budget, score, audition, revise, promote only after review. Sandbox untrusted experimental execution; no generated code loaded automatically.
- Long-term: optional audiovisual export and interchange with projectM/VisualCore, procedural fractal animation, future mobile version. No servers or external assets required by core.

## 2. Architecture and engineering choices

C++20, MSVC native x64 Windows 11, CMake (proposed minimum 3.25, raise only with rationale), Qt 6 Widgets for native UI, Qt Core, Gui, Network, Multimedia, Sql, Test and optional Qt plugin support. Use matching MSVC Qt distribution and dynamic linking when relying on LGPL terms; audit notices, relinking/replacement rights and packaging, or use appropriately licensed commercial Qt. Existing MIT license retained for original code, do not silently change it. CMake target-based build and version-pinned dependency manifest. Prefer standard C++ and Qt over unnecessary dependencies; core independent of Qt GUI, AI runtimes and audio devices. CTest + QtTest, native MSVC Debug/Release, no WSL, MinGW, Python app, Electron or cross-compile substitution. Python optional only for approved research/model worker or independent test oracle, never a requirement for algorithmic mode. Native engine owns MIDI IO and music theory; optional Python ecosystem (Mido, music21, MusPy, MidiTok, NumPy/SciPy, DEAP, PyTorch/Hugging Face) may be researched as oracles/sidecars, not ported blindly. SQLite via Qt Sql or audited SQLite. FluidSynth and SoundFonts optional and independently licensed; original synth fallback. GPU inference optional via approved native backend or isolated worker; RTX A6000 48 GB is target research hardware, not a minimum requirement.

Data flow: prompt/config -> validated song plan -> section/harmony/motif plan -> generator router -> canonical score -> hard validation -> quality metrics -> evolution/critic/targeted revision -> expression -> export/preview. UI observes immutable snapshots; job scheduler runs off UI thread, bounded concurrency and cooperative cancellation. Stable IDs, integer ticks, tempo/meter maps, seed/substreams, versioned JSON and reproducibility manifests. Keep neural uncertainty explicit; identical deterministic config/seed/version should yield canonical identical MIDI, neural output may vary. Track locks and immutable regions apply across all engines; fail closed if constraints impossible. Never overwrite original import. Use atomic save/export, bounded parser and worker inputs, no secrets in logs, no network by default except explicit user-selected localhost connection, no remote telemetry.

Proposed layout:
```text
CMakeLists.txt
CMakePresets.json
vcpkg.json
src/{core,midi,theory,generators,analysis,evolution,ai,audio,storage,cli,gui,extensions}
include/midigenesis/
tests/{unit,integration,property,fuzz,gui,fixtures}
examples/
plugins/
models/manifests/
docs/{architecture,decisions,licenses,quality,research,release}
specs/
scripts/
.autonomy/{ledger.json,evidence,logs,checkpoints}
CLAUDE.md
autocreator.md
README.md
```

## 3. AI model integration and IP gates

Candidates for evaluation, not approved bundled dependencies: [Text2midi](https://github.com/AMAAI-Lab/Text2midi), [MIDI-LLM](https://github.com/slSeanWU/MIDI-LLM), [MIDI-GPT](https://github.com/Metacreation-Lab/MIDI-GPT), [Anticipatory Music Transformer](https://github.com/jthickstun/anticipation), [Magenta RealTime](https://magenta.tensorflow.org/) for optional MIDI-conditioned audio only, and local Qwen through LM Studio or compatible local endpoint. Check each exact version, repo, model card, code license, weight license, dataset provenance, supported runtime and intended use before integration. MIDI-GPT code/weights may have different terms (including noncommercial weights); Anticipatory training-data questions warrant particular review. No automatic downloading or redistribution. No reliance on model availability for offline core. Record actual model name, revision, quantization, sampling, endpoint, inference mode, GPU/CPU and resource usage. A mock tests protocol, not musical quality or actual inference. If weights are unavailable or rights unclear, block real integration and keep optional adapter disabled.

Record source provenance and dependencies. Do not scrape MIDI libraries or distribute copyrighted recordings, scores, ROMs, SoundFonts or unapproved weights. Prefer original, public-domain with jurisdiction review, or properly licensed data; dataset and outputs require separate analysis. No artist cloning, recognizable song reproduction, copying proprietary code, or invented clearance claims. AI-assisted source review for provenance, license and security. Track SBOM, SPDX, attribution, Qt obligations, optional models/assets separately. Hold release of unresolved components. Human review and similarity checks do not guarantee copyright noninfringement. Existing MIT license stays in place.

## 4. Native Windows developer setup

Install Visual Studio with Desktop development with C++, MSVC x64 and Windows SDK; Qt 6 matching MSVC x64 (Qt Widgets, Multimedia, Network, Sql, Test), CMake, Git, optional vcpkg and Claude Code desktop with local checkout access. Set Qt path via user preset or CMAKE_PREFIX_PATH, never commit personal absolute paths or credentials. Use Developer PowerShell for VS or locate via vswhere. Verify `cl`, `cmake --version`, Git, Qt version and architecture. Do not use WSL or MinGW. If tools missing, record exact blocker and continue only independent work; no fabricated builds.

Install GitHub Spec Kit from an audited pinned release: https://github.com/github/spec-kit ; consult https://github.com/github/spec-kit/blob/main/docs/quickstart.md and https://github.com/github/spec-kit/blob/main/docs/reference/agentic-sdd.md. Inspect `specify --help` and installed integration options; initialize existing checkout with supported Claude integration (historically `specify init . --ai claude`; verify flags before use). Never overwrite user changes blindly. Check actual generated skills/commands and use their real syntax (dot forms below are canonical logical steps; skill-mode may use hyphens). Invoke installed workflows through Claude Code, not fictitious shell slash commands. If desktop cannot invoke directly, read actual installed workflow and execute its documented steps, recording mapping; if unavailable mark blocked rather than claiming invocation. Pin versions and capture setup. Use native shell only for build and automation, not as a substitute for SpecKit.

Expected commands once feature MG-004 creates presets:
```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug --output-on-failure
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release --output-on-failure
```
Names are contracts to implement, not commands verified on an empty repo. Package with CMake install and windeployqt; verify clean Windows machine. No publishing/tagging or unapproved installs/payments/model downloads.

## 5. SpecKit execution protocol

One feature at a time, dependency order below. First run constitution workflow with: "MidiGenesis is native Windows x64 C++20 MSVC CMake Qt6, local-first offline deterministic core, modular engines, verified MIDI correctness, privacy, provenance, test-first, measurable quality and no unsupported claims; preserve MIT, require evidence and safe optional integrations. No silent scope reduction. Every change maps to requirements, tests and evidence." Bootstrap only necessary tools before MG-005, then backfill actual SpecKit artifacts for MG-001..004; do not mark until reviewed. Keep one canonical spec directory per ID with spec.md, plan.md, tasks.md, research/contracts/checklists as needed. Bind active feature through installed SpecKit mechanism; confirm feature directory and branch on every command. Use stable feature slug, never overwrite another feature. Each feature has explicit prompts below. Clarify using documented defaults where reversible; genuinely blocking licensing or owner decisions remain pending. Checklist before tasks, analyze after tasks; fix critical findings and rerun. Implement test-first. Use converge if installed or repeat actual analysis/test/repair steps. Verify native build, CTest, specific gates, evidence and independent review. No fake passes, placeholders as completed implementations, skipped tests counted as pass, or speculative performance numbers.

Ledger: initialize .autonomy/ledger.json from all IDs with state pending, phase, predecessors, spec path, source tree revision, timestamps, attempt, checks, evidence files, blocker, next action. MG-001 has no predecessor; all subsequent depend on previous successful mandatory gate, with optional external real-validation subgates explicitly tracked separately (pending/blocked, not passed). If mandatory dependency blocked, continue only independent safe tasks without falsely advancing ledger; record divergence. States pending, in_progress, pass, blocked, failed; evidence includes exact command, exit code, raw log path/hash, environment, measured values, fixture hash and relevant source revision/tree hash. Record pass only after independent gate review; keep ledger/evidence commit linked to tested source revision without self-referential hash. Separate mocked, simulated, native Windows, real model, real audio device, DAW, human listening and clean VM evidence. Never claim physical or human testing if not done. Keep machine-generated reports truthful. Persist checkpoint after each gate; clean git status, commit scoped feature including artifacts; never force push, delete user work or change license. If branch protection exists use PR and report; otherwise local commit then push authorized changes, no destructive operations. After interruption read ledger, current HEAD, unfinished artifacts and logs; resume exact next action; avoid duplicate feature branches. Limit concurrent agents to disjoint worktrees and no concurrent ledger writes; lead integrates and reruns verification. Keep README concise and honest.

Gate convention: every feature includes given acceptance criteria plus regression of prior required behavior, Debug/Release build where relevant, CTest, negative cases, documentation/traceability and license/security checks. A failure yields bounded repair loop (three attempts then blocker) and truthful resume instructions. Research/optional features may pass documentation or mock contract only where explicitly scoped, with separate real capability status. Do not make a release claim when unavailable. Human listening and DAW imports are not simulated by AI.

## 6. Feature ledger (136 features)

The following table is an index; the expanded command prompts are authoritative. All initial states pending. Sequence is the default dependency chain; external optional adapters have separately tracked real-validation gates. 

| ID | Phase | Feature | Initial state |
|---|---|---|---|
| MG-001 | Foundation and governance | Repository bootstrap | pending |
| MG-002 | Foundation and governance | Native toolchain | pending |
| MG-003 | Foundation and governance | Dependency manifest | pending |
| MG-004 | Foundation and governance | CMake presets | pending |
| MG-005 | Foundation and governance | SpecKit bootstrap | pending |
| MG-006 | Foundation and governance | Evidence ledger | pending |
| MG-007 | Foundation and governance | Automation runner | pending |
| MG-008 | Foundation and governance | Continuous integration | pending |
| MG-009 | Foundation and governance | Architecture contracts | pending |
| MG-010 | Foundation and governance | Withdrawn feature | pending |
| MG-011 | Canonical music representation and MIDI | Time model | pending |
| MG-012 | Canonical music representation and MIDI | Note and track model | pending |
| MG-013 | Canonical music representation and MIDI | Composition schema | pending |
| MG-014 | Canonical music representation and MIDI | MIDI SMF reader | pending |
| MG-015 | Canonical music representation and MIDI | MIDI SMF writer | pending |
| MG-016 | Canonical music representation and MIDI | MIDI controllers | pending |
| MG-017 | Canonical music representation and MIDI | Import and normalization | pending |
| MG-018 | Canonical music representation and MIDI | MIDI validation | pending |
| MG-019 | Canonical music representation and MIDI | Deterministic random streams | pending |
| MG-020 | Canonical music representation and MIDI | Project persistence | pending |
| MG-021 | Music theory and harmony | Scales and modes | pending |
| MG-022 | Music theory and harmony | Chord vocabulary | pending |
| MG-023 | Music theory and harmony | Roman numeral harmony | pending |
| MG-024 | Music theory and harmony | Harmonic grammar | pending |
| MG-025 | Music theory and harmony | Voice leading | pending |
| MG-026 | Music theory and harmony | Chord substitutions | pending |
| MG-027 | Music theory and harmony | Modulation | pending |
| MG-028 | Music theory and harmony | Tension and resolution | pending |
| MG-029 | Music theory and harmony | Counterpoint | pending |
| MG-030 | Music theory and harmony | Instrument knowledge | pending |
| MG-031 | Melody, rhythm and arrangement generators | Melodic contour | pending |
| MG-032 | Melody, rhythm and arrangement generators | Motif construction | pending |
| MG-033 | Melody, rhythm and arrangement generators | Motif transformation | pending |
| MG-034 | Melody, rhythm and arrangement generators | Phrase development | pending |
| MG-035 | Melody, rhythm and arrangement generators | Melodic variation | pending |
| MG-036 | Melody, rhythm and arrangement generators | Constrained melody search | pending |
| MG-037 | Melody, rhythm and arrangement generators | Markov melody | pending |
| MG-038 | Melody, rhythm and arrangement generators | Euclidean rhythm | pending |
| MG-039 | Melody, rhythm and arrangement generators | Groove and swing | pending |
| MG-040 | Melody, rhythm and arrangement generators | Polyrhythm | pending |
| MG-041 | Melody, rhythm and arrangement generators | Drum engine | pending |
| MG-042 | Melody, rhythm and arrangement generators | Bass generator | pending |
| MG-043 | Melody, rhythm and arrangement generators | Arpeggiator | pending |
| MG-044 | Melody, rhythm and arrangement generators | Accompaniment | pending |
| MG-045 | Melody, rhythm and arrangement generators | Pad and texture | pending |
| MG-046 | Melody, rhythm and arrangement generators | Orchestration | pending |
| MG-047 | Melody, rhythm and arrangement generators | Section grammar | pending |
| MG-048 | Melody, rhythm and arrangement generators | Transitions | pending |
| MG-049 | Melody, rhythm and arrangement generators | Theme recurrence | pending |
| MG-050 | Melody, rhythm and arrangement generators | Humanization | pending |
| MG-051 | Mathematical composition | Generator registry | pending |
| MG-052 | Mathematical composition | Fractal phrases | pending |
| MG-053 | Mathematical composition | Fibonacci and integer sequences | pending |
| MG-054 | Mathematical composition | Cellular automata | pending |
| MG-055 | Mathematical composition | Chaotic attractors | pending |
| MG-056 | Mathematical composition | L-system composition | pending |
| MG-057 | Mathematical composition | Probability distributions | pending |
| MG-058 | Mathematical composition | Ambience engine | pending |
| MG-059 | Mathematical composition | Algorithm catalog | pending |
| MG-060 | Mathematical composition | Genre presets | pending |
| MG-061 | AI planning and optional music models | Planner interface | pending |
| MG-062 | AI planning and optional music models | Local LLM connection | pending |
| MG-063 | AI planning and optional music models | Qwen planning | pending |
| MG-064 | AI planning and optional music models | Prompt compiler | pending |
| MG-065 | AI planning and optional music models | Hierarchical composition planner | pending |
| MG-066 | AI planning and optional music models | Phrase generation with LLM | pending |
| MG-067 | AI planning and optional music models | AI critic | pending |
| MG-068 | AI planning and optional music models | Model plugin protocol | pending |
| MG-069 | AI planning and optional music models | Symbolic tokenization | pending |
| MG-070 | AI planning and optional music models | Text2midi adapter | pending |
| MG-071 | AI planning and optional music models | MIDI-LLM adapter | pending |
| MG-072 | AI planning and optional music models | MIDI-GPT adapter | pending |
| MG-073 | AI planning and optional music models | Anticipatory transformer adapter | pending |
| MG-074 | AI planning and optional music models | Magenta audio research | pending |
| MG-075 | AI planning and optional music models | Native inference strategy | pending |
| MG-076 | AI planning and optional music models | Hybrid generation router | pending |
| MG-077 | Evaluation, evolution and originality | Hard validation gate | pending |
| MG-078 | Evaluation, evolution and originality | Harmony metrics | pending |
| MG-079 | Evaluation, evolution and originality | Melody metrics | pending |
| MG-080 | Evaluation, evolution and originality | Rhythm metrics | pending |
| MG-081 | Evaluation, evolution and originality | Arrangement metrics | pending |
| MG-082 | Evaluation, evolution and originality | Long-form metrics | pending |
| MG-083 | Evaluation, evolution and originality | Expression metrics | pending |
| MG-084 | Evaluation, evolution and originality | Prompt adherence | pending |
| MG-085 | Evaluation, evolution and originality | Originality screening | pending |
| MG-086 | Evaluation, evolution and originality | Composite quality scores | pending |
| MG-087 | Evaluation, evolution and originality | Batch candidates | pending |
| MG-088 | Evaluation, evolution and originality | Evolutionary selection | pending |
| MG-089 | Evaluation, evolution and originality | Musical mutation | pending |
| MG-090 | Evaluation, evolution and originality | Musical crossover | pending |
| MG-091 | Evaluation, evolution and originality | Refinement orchestration | pending |
| MG-092 | Evaluation, evolution and originality | Audio evaluation | pending |
| MG-093 | Evaluation, evolution and originality | Blind listening evaluation | pending |
| MG-094 | Evaluation, evolution and originality | Personal preference learning | pending |
| MG-095 | Evaluation, evolution and originality | Algorithm discovery lab | pending |
| MG-096 | Evaluation, evolution and originality | Sandbox experimental generators | pending |
| MG-097 | Rendering, production and export | Synth preview abstraction | pending |
| MG-098 | Rendering, production and export | FluidSynth integration | pending |
| MG-099 | Rendering, production and export | Qt audio playback | pending |
| MG-100 | Rendering, production and export | Offline WAV render | pending |
| MG-101 | Rendering, production and export | MIDI export package | pending |
| MG-102 | Rendering, production and export | MusicXML export | pending |
| MG-103 | Rendering, production and export | Production bundle | pending |
| MG-104 | Rendering, production and export | DAW compatibility | pending |
| MG-105 | Rendering, production and export | Batch export and library | pending |
| MG-106 | Rendering, production and export | Reproducibility manifest | pending |
| MG-107 | Qt 6 native desktop studio | Application shell | pending |
| MG-108 | Qt 6 native desktop studio | Composition wizard | pending |
| MG-109 | Qt 6 native desktop studio | Arrangement timeline | pending |
| MG-110 | Qt 6 native desktop studio | Piano roll | pending |
| MG-111 | Qt 6 native desktop studio | Chord editor | pending |
| MG-112 | Qt 6 native desktop studio | Track controls | pending |
| MG-113 | Qt 6 native desktop studio | Selective regeneration | pending |
| MG-114 | Qt 6 native desktop studio | Variation browser | pending |
| MG-115 | Qt 6 native desktop studio | Quality dashboard | pending |
| MG-116 | Qt 6 native desktop studio | Job manager | pending |
| MG-117 | Qt 6 native desktop studio | Model manager | pending |
| MG-118 | Qt 6 native desktop studio | Project library | pending |
| MG-119 | Qt 6 native desktop studio | Accessibility and polish | pending |
| MG-120 | Qt 6 native desktop studio | Extension SDK | pending |
| MG-121 | Qt 6 native desktop studio | Command line | pending |
| MG-122 | Qt 6 native desktop studio | Session resilience | pending |
| MG-123 | Qt 6 native desktop studio | Windows deployment | pending |
| MG-124 | Qt 6 native desktop studio | Performance and memory | pending |
| MG-125 | Qt 6 native desktop studio | Security and privacy | pending |
| MG-126 | Qt 6 native desktop studio | User documentation | pending |
| MG-127 | Integration and release | End-to-end algorithmic composition | pending |
| MG-128 | Integration and release | End-to-end hybrid composition | pending |
| MG-129 | Integration and release | Overnight composition campaign | pending |
| MG-130 | Integration and release | VisualCore and projectM bridge | pending |
| MG-131 | Integration and release | Audiovisual production | pending |
| MG-132 | Integration and release | Cross-platform preparation | pending |
| MG-133 | Integration and release | License release audit | pending |
| MG-134 | Integration and release | Acceptance and regression | pending |
| MG-135 | Integration and release | Release candidate | pending |
| MG-136 | Integration and release | Final review and handoff | pending |

## 7. Expanded per-feature SpecKit prompts

### Phase — Foundation and governance

#### MG-001 — Repository bootstrap

**Dependency:** none. **Spec slug:** mg-001-repository-bootstrap. **Scope:** Create C++20 library, CLI, Qt Widgets executable and test targets with clear ownership. **Acceptance:** Clean x64 Debug and Release build with MSVC, CTest smoke and application startup.

```text
/speckit.specify MG-001 Repository bootstrap: Create C++20 library, CLI, Qt Widgets executable and test targets with clear ownership. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Clean x64 Debug and Release build with MSVC, CTest smoke and application startup. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-001: Resolve ambiguities in Repository bootstrap against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Clean x64 Debug and Release build with MSVC, CTest smoke and application startup. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-001: Design Create C++20 library, CLI, Qt Widgets executable and test targets with clear ownership using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Clean x64 Debug and Release build with MSVC, CTest smoke and application startup. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-001: Check completeness of requirements for Repository bootstrap, especially Clean x64 Debug and Release build with MSVC, CTest smoke and application startup; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-001: Produce ordered test-first tasks for Create C++20 library, CLI, Qt Widgets executable and test targets with clear ownership; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Clean x64 Debug and Release build with MSVC, CTest smoke and application startup. Map every task to requirement IDs.
/speckit.analyze MG-001: Cross-check spec, plan, checklist and tasks for Repository bootstrap; identify missing coverage, contract conflicts or untestable claims, specifically Clean x64 Debug and Release build with MSVC, CTest smoke and application startup. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-001: Execute all tasks for Create C++20 library, CLI, Qt Widgets executable and test targets with clear ownership. Run relevant tests and native builds, demonstrate Clean x64 Debug and Release build with MSVC, CTest smoke and application startup, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Repository bootstrap, rerun acceptance Clean x64 Debug and Release build with MSVC, CTest smoke and application startup, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-002 — Native toolchain

**Dependency:** MG-001. **Spec slug:** mg-002-native-toolchain. **Scope:** Pin supported Visual Studio MSVC, Windows SDK, CMake and matching Qt 6 MSVC x64 ABI; discover via vswhere and Qt paths. **Acceptance:** Clean Windows host configures without WSL, MinGW or hardcoded developer paths.

```text
/speckit.specify MG-002 Native toolchain: Pin supported Visual Studio MSVC, Windows SDK, CMake and matching Qt 6 MSVC x64 ABI; discover via vswhere and Qt paths. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Clean Windows host configures without WSL, MinGW or hardcoded developer paths. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-002: Resolve ambiguities in Native toolchain against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Clean Windows host configures without WSL, MinGW or hardcoded developer paths. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-002: Design Pin supported Visual Studio MSVC, Windows SDK, CMake and matching Qt 6 MSVC x64 ABI; discover via vswhere and Qt paths using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Clean Windows host configures without WSL, MinGW or hardcoded developer paths. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-002: Check completeness of requirements for Native toolchain, especially Clean Windows host configures without WSL, MinGW or hardcoded developer paths; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-002: Produce ordered test-first tasks for Pin supported Visual Studio MSVC, Windows SDK, CMake and matching Qt 6 MSVC x64 ABI; discover via vswhere and Qt paths; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Clean Windows host configures without WSL, MinGW or hardcoded developer paths. Map every task to requirement IDs.
/speckit.analyze MG-002: Cross-check spec, plan, checklist and tasks for Native toolchain; identify missing coverage, contract conflicts or untestable claims, specifically Clean Windows host configures without WSL, MinGW or hardcoded developer paths. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-002: Execute all tasks for Pin supported Visual Studio MSVC, Windows SDK, CMake and matching Qt 6 MSVC x64 ABI; discover via vswhere and Qt paths. Run relevant tests and native builds, demonstrate Clean Windows host configures without WSL, MinGW or hardcoded developer paths, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Native toolchain, rerun acceptance Clean Windows host configures without WSL, MinGW or hardcoded developer paths, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-003 — Dependency manifest

**Dependency:** MG-002. **Spec slug:** mg-003-dependency-manifest. **Scope:** Establish vcpkg manifest or audited CMake packages, version pins and license inventory. **Acceptance:** Offline rebuild after explicit dependency acquisition; mismatched ABI refused.

```text
/speckit.specify MG-003 Dependency manifest: Establish vcpkg manifest or audited CMake packages, version pins and license inventory. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Offline rebuild after explicit dependency acquisition; mismatched ABI refused. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-003: Resolve ambiguities in Dependency manifest against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Offline rebuild after explicit dependency acquisition; mismatched ABI refused. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-003: Design Establish vcpkg manifest or audited CMake packages, version pins and license inventory using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Offline rebuild after explicit dependency acquisition; mismatched ABI refused. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-003: Check completeness of requirements for Dependency manifest, especially Offline rebuild after explicit dependency acquisition; mismatched ABI refused; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-003: Produce ordered test-first tasks for Establish vcpkg manifest or audited CMake packages, version pins and license inventory; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Offline rebuild after explicit dependency acquisition; mismatched ABI refused. Map every task to requirement IDs.
/speckit.analyze MG-003: Cross-check spec, plan, checklist and tasks for Dependency manifest; identify missing coverage, contract conflicts or untestable claims, specifically Offline rebuild after explicit dependency acquisition; mismatched ABI refused. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-003: Execute all tasks for Establish vcpkg manifest or audited CMake packages, version pins and license inventory. Run relevant tests and native builds, demonstrate Offline rebuild after explicit dependency acquisition; mismatched ABI refused, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Dependency manifest, rerun acceptance Offline rebuild after explicit dependency acquisition; mismatched ABI refused, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-004 — CMake presets

**Dependency:** MG-003. **Spec slug:** mg-004-cmake-presets. **Scope:** Provide native configure/build/test/install presets and reproducible compiler flags. **Acceptance:** Debug/Release CTest and install succeed using documented preset commands.

```text
/speckit.specify MG-004 CMake presets: Provide native configure/build/test/install presets and reproducible compiler flags. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Debug/Release CTest and install succeed using documented preset commands. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-004: Resolve ambiguities in CMake presets against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Debug/Release CTest and install succeed using documented preset commands. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-004: Design Provide native configure/build/test/install presets and reproducible compiler flags using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Debug/Release CTest and install succeed using documented preset commands. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-004: Check completeness of requirements for CMake presets, especially Debug/Release CTest and install succeed using documented preset commands; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-004: Produce ordered test-first tasks for Provide native configure/build/test/install presets and reproducible compiler flags; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Debug/Release CTest and install succeed using documented preset commands. Map every task to requirement IDs.
/speckit.analyze MG-004: Cross-check spec, plan, checklist and tasks for CMake presets; identify missing coverage, contract conflicts or untestable claims, specifically Debug/Release CTest and install succeed using documented preset commands. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-004: Execute all tasks for Provide native configure/build/test/install presets and reproducible compiler flags. Run relevant tests and native builds, demonstrate Debug/Release CTest and install succeed using documented preset commands, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for CMake presets, rerun acceptance Debug/Release CTest and install succeed using documented preset commands, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-005 — SpecKit bootstrap

**Dependency:** MG-004. **Spec slug:** mg-005-speckit-bootstrap. **Scope:** Initialize actual Claude integration, pin SpecKit version and create constitution. **Acceptance:** Installed command map verified and feature smoke artifacts produced.

```text
/speckit.specify MG-005 SpecKit bootstrap: Initialize actual Claude integration, pin SpecKit version and create constitution. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Installed command map verified and feature smoke artifacts produced. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-005: Resolve ambiguities in SpecKit bootstrap against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Installed command map verified and feature smoke artifacts produced. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-005: Design Initialize actual Claude integration, pin SpecKit version and create constitution using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Installed command map verified and feature smoke artifacts produced. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-005: Check completeness of requirements for SpecKit bootstrap, especially Installed command map verified and feature smoke artifacts produced; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-005: Produce ordered test-first tasks for Initialize actual Claude integration, pin SpecKit version and create constitution; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Installed command map verified and feature smoke artifacts produced. Map every task to requirement IDs.
/speckit.analyze MG-005: Cross-check spec, plan, checklist and tasks for SpecKit bootstrap; identify missing coverage, contract conflicts or untestable claims, specifically Installed command map verified and feature smoke artifacts produced. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-005: Execute all tasks for Initialize actual Claude integration, pin SpecKit version and create constitution. Run relevant tests and native builds, demonstrate Installed command map verified and feature smoke artifacts produced, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for SpecKit bootstrap, rerun acceptance Installed command map verified and feature smoke artifacts produced, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-006 — Evidence ledger

**Dependency:** MG-005. **Spec slug:** mg-006-evidence-ledger. **Scope:** Create machine-readable sequential feature states, dependencies, hashes, attempts and evidence schema. **Acceptance:** Validator rejects skipped dependency, fake pass, stale source or missing evidence.

```text
/speckit.specify MG-006 Evidence ledger: Create machine-readable sequential feature states, dependencies, hashes, attempts and evidence schema. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Validator rejects skipped dependency, fake pass, stale source or missing evidence. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-006: Resolve ambiguities in Evidence ledger against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Validator rejects skipped dependency, fake pass, stale source or missing evidence. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-006: Design Create machine-readable sequential feature states, dependencies, hashes, attempts and evidence schema using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Validator rejects skipped dependency, fake pass, stale source or missing evidence. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-006: Check completeness of requirements for Evidence ledger, especially Validator rejects skipped dependency, fake pass, stale source or missing evidence; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-006: Produce ordered test-first tasks for Create machine-readable sequential feature states, dependencies, hashes, attempts and evidence schema; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Validator rejects skipped dependency, fake pass, stale source or missing evidence. Map every task to requirement IDs.
/speckit.analyze MG-006: Cross-check spec, plan, checklist and tasks for Evidence ledger; identify missing coverage, contract conflicts or untestable claims, specifically Validator rejects skipped dependency, fake pass, stale source or missing evidence. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-006: Execute all tasks for Create machine-readable sequential feature states, dependencies, hashes, attempts and evidence schema. Run relevant tests and native builds, demonstrate Validator rejects skipped dependency, fake pass, stale source or missing evidence, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Evidence ledger, rerun acceptance Validator rejects skipped dependency, fake pass, stale source or missing evidence, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-007 — Automation runner

**Dependency:** MG-006. **Spec slug:** mg-007-automation-runner. **Scope:** Implement Windows-native PowerShell or C++ runner for configure/build/test/log capture and resume. **Acceptance:** Interrupted run resumes without losing evidence or marking pending as passed.

```text
/speckit.specify MG-007 Automation runner: Implement Windows-native PowerShell or C++ runner for configure/build/test/log capture and resume. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Interrupted run resumes without losing evidence or marking pending as passed. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-007: Resolve ambiguities in Automation runner against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Interrupted run resumes without losing evidence or marking pending as passed. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-007: Design Implement Windows-native PowerShell or C++ runner for configure/build/test/log capture and resume using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Interrupted run resumes without losing evidence or marking pending as passed. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-007: Check completeness of requirements for Automation runner, especially Interrupted run resumes without losing evidence or marking pending as passed; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-007: Produce ordered test-first tasks for Implement Windows-native PowerShell or C++ runner for configure/build/test/log capture and resume; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Interrupted run resumes without losing evidence or marking pending as passed. Map every task to requirement IDs.
/speckit.analyze MG-007: Cross-check spec, plan, checklist and tasks for Automation runner; identify missing coverage, contract conflicts or untestable claims, specifically Interrupted run resumes without losing evidence or marking pending as passed. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-007: Execute all tasks for Implement Windows-native PowerShell or C++ runner for configure/build/test/log capture and resume. Run relevant tests and native builds, demonstrate Interrupted run resumes without losing evidence or marking pending as passed, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Automation runner, rerun acceptance Interrupted run resumes without losing evidence or marking pending as passed, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-008 — Continuous integration

**Dependency:** MG-007. **Spec slug:** mg-008-continuous-integration. **Scope:** Set up Windows CI with cached pinned dependencies and clean builds. **Acceptance:** CI executes headless tests and publishes logs; no secrets or fake badges.

```text
/speckit.specify MG-008 Continuous integration: Set up Windows CI with cached pinned dependencies and clean builds. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: CI executes headless tests and publishes logs; no secrets or fake badges. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-008: Resolve ambiguities in Continuous integration against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: CI executes headless tests and publishes logs; no secrets or fake badges. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-008: Design Set up Windows CI with cached pinned dependencies and clean builds using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of CI executes headless tests and publishes logs; no secrets or fake badges. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-008: Check completeness of requirements for Continuous integration, especially CI executes headless tests and publishes logs; no secrets or fake badges; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-008: Produce ordered test-first tasks for Set up Windows CI with cached pinned dependencies and clean builds; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for CI executes headless tests and publishes logs; no secrets or fake badges. Map every task to requirement IDs.
/speckit.analyze MG-008: Cross-check spec, plan, checklist and tasks for Continuous integration; identify missing coverage, contract conflicts or untestable claims, specifically CI executes headless tests and publishes logs; no secrets or fake badges. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-008: Execute all tasks for Set up Windows CI with cached pinned dependencies and clean builds. Run relevant tests and native builds, demonstrate CI executes headless tests and publishes logs; no secrets or fake badges, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Continuous integration, rerun acceptance CI executes headless tests and publishes logs; no secrets or fake badges, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-009 — Architecture contracts

**Dependency:** MG-008. **Spec slug:** mg-009-architecture-contracts. **Scope:** Define core, generators, analysis, AI, audio, persistence, GUI, extensions, CLI boundaries. **Acceptance:** Core links without GUI or model runtime and contract tests enforce dependency directions.

```text
/speckit.specify MG-009 Architecture contracts: Define core, generators, analysis, AI, audio, persistence, GUI, extensions, CLI boundaries. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Core links without GUI or model runtime and contract tests enforce dependency directions. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-009: Resolve ambiguities in Architecture contracts against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Core links without GUI or model runtime and contract tests enforce dependency directions. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-009: Design Define core, generators, analysis, AI, audio, persistence, GUI, extensions, CLI boundaries using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Core links without GUI or model runtime and contract tests enforce dependency directions. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-009: Check completeness of requirements for Architecture contracts, especially Core links without GUI or model runtime and contract tests enforce dependency directions; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-009: Produce ordered test-first tasks for Define core, generators, analysis, AI, audio, persistence, GUI, extensions, CLI boundaries; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Core links without GUI or model runtime and contract tests enforce dependency directions. Map every task to requirement IDs.
/speckit.analyze MG-009: Cross-check spec, plan, checklist and tasks for Architecture contracts; identify missing coverage, contract conflicts or untestable claims, specifically Core links without GUI or model runtime and contract tests enforce dependency directions. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-009: Execute all tasks for Define core, generators, analysis, AI, audio, persistence, GUI, extensions, CLI boundaries. Run relevant tests and native builds, demonstrate Core links without GUI or model runtime and contract tests enforce dependency directions, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Architecture contracts, rerun acceptance Core links without GUI or model runtime and contract tests enforce dependency directions, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-010 — Withdrawn feature

**Dependency:** MG-009. **Spec slug:** mg-010-withdrawn. **Scope:** Withdrawn by owner decision. **Acceptance:** Withdrawn by owner decision.

### Phase — Canonical music representation and MIDI

#### MG-011 — Time model

**Dependency:** MG-010. **Spec slug:** mg-011-time-model. **Scope:** Define integer tick timeline, rational beats, PPQ, tempo map and meter changes. **Acceptance:** Round trips preserve bar boundaries and tempo-derived durations for multiple meters.

```text
/speckit.specify MG-011 Time model: Define integer tick timeline, rational beats, PPQ, tempo map and meter changes. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Round trips preserve bar boundaries and tempo-derived durations for multiple meters. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-011: Resolve ambiguities in Time model against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Round trips preserve bar boundaries and tempo-derived durations for multiple meters. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-011: Design Define integer tick timeline, rational beats, PPQ, tempo map and meter changes using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Round trips preserve bar boundaries and tempo-derived durations for multiple meters. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-011: Check completeness of requirements for Time model, especially Round trips preserve bar boundaries and tempo-derived durations for multiple meters; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-011: Produce ordered test-first tasks for Define integer tick timeline, rational beats, PPQ, tempo map and meter changes; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Round trips preserve bar boundaries and tempo-derived durations for multiple meters. Map every task to requirement IDs.
/speckit.analyze MG-011: Cross-check spec, plan, checklist and tasks for Time model; identify missing coverage, contract conflicts or untestable claims, specifically Round trips preserve bar boundaries and tempo-derived durations for multiple meters. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-011: Execute all tasks for Define integer tick timeline, rational beats, PPQ, tempo map and meter changes. Run relevant tests and native builds, demonstrate Round trips preserve bar boundaries and tempo-derived durations for multiple meters, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Time model, rerun acceptance Round trips preserve bar boundaries and tempo-derived durations for multiple meters, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-012 — Note and track model

**Dependency:** MG-011. **Spec slug:** mg-012-note-and-track-model. **Scope:** Typed note, chord, track, clip, instrument, articulation, velocity, channel and stable IDs. **Acceptance:** Validate illegal pitch/velocity/duration, overlap policies and percussion channel mapping.

```text
/speckit.specify MG-012 Note and track model: Typed note, chord, track, clip, instrument, articulation, velocity, channel and stable IDs. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Validate illegal pitch/velocity/duration, overlap policies and percussion channel mapping. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-012: Resolve ambiguities in Note and track model against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Validate illegal pitch/velocity/duration, overlap policies and percussion channel mapping. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-012: Design Typed note, chord, track, clip, instrument, articulation, velocity, channel and stable IDs using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Validate illegal pitch/velocity/duration, overlap policies and percussion channel mapping. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-012: Check completeness of requirements for Note and track model, especially Validate illegal pitch/velocity/duration, overlap policies and percussion channel mapping; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-012: Produce ordered test-first tasks for Typed note, chord, track, clip, instrument, articulation, velocity, channel and stable IDs; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Validate illegal pitch/velocity/duration, overlap policies and percussion channel mapping. Map every task to requirement IDs.
/speckit.analyze MG-012: Cross-check spec, plan, checklist and tasks for Note and track model; identify missing coverage, contract conflicts or untestable claims, specifically Validate illegal pitch/velocity/duration, overlap policies and percussion channel mapping. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-012: Execute all tasks for Typed note, chord, track, clip, instrument, articulation, velocity, channel and stable IDs. Run relevant tests and native builds, demonstrate Validate illegal pitch/velocity/duration, overlap policies and percussion channel mapping, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Note and track model, rerun acceptance Validate illegal pitch/velocity/duration, overlap policies and percussion channel mapping, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-013 — Composition schema

**Dependency:** MG-012. **Spec slug:** mg-013-composition-schema. **Scope:** Versioned song, sections, motifs, chords, track roles, constraints, seed and metadata. **Acceptance:** JSON schema migration and unknown-version refusal with deterministic serialization.

```text
/speckit.specify MG-013 Composition schema: Versioned song, sections, motifs, chords, track roles, constraints, seed and metadata. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: JSON schema migration and unknown-version refusal with deterministic serialization. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-013: Resolve ambiguities in Composition schema against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: JSON schema migration and unknown-version refusal with deterministic serialization. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-013: Design Versioned song, sections, motifs, chords, track roles, constraints, seed and metadata using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of JSON schema migration and unknown-version refusal with deterministic serialization. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-013: Check completeness of requirements for Composition schema, especially JSON schema migration and unknown-version refusal with deterministic serialization; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-013: Produce ordered test-first tasks for Versioned song, sections, motifs, chords, track roles, constraints, seed and metadata; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for JSON schema migration and unknown-version refusal with deterministic serialization. Map every task to requirement IDs.
/speckit.analyze MG-013: Cross-check spec, plan, checklist and tasks for Composition schema; identify missing coverage, contract conflicts or untestable claims, specifically JSON schema migration and unknown-version refusal with deterministic serialization. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-013: Execute all tasks for Versioned song, sections, motifs, chords, track roles, constraints, seed and metadata. Run relevant tests and native builds, demonstrate JSON schema migration and unknown-version refusal with deterministic serialization, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Composition schema, rerun acceptance JSON schema migration and unknown-version refusal with deterministic serialization, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-014 — MIDI SMF reader

**Dependency:** MG-013. **Spec slug:** mg-014-midi-smf-reader. **Scope:** Parse format 0 and 1, variable-length quantities, running status, meta and SysEx safely. **Acceptance:** Fixtures cover malformed length, truncated events, note-off variants and bounded allocations.

```text
/speckit.specify MG-014 MIDI SMF reader: Parse format 0 and 1, variable-length quantities, running status, meta and SysEx safely. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Fixtures cover malformed length, truncated events, note-off variants and bounded allocations. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-014: Resolve ambiguities in MIDI SMF reader against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Fixtures cover malformed length, truncated events, note-off variants and bounded allocations. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-014: Design Parse format 0 and 1, variable-length quantities, running status, meta and SysEx safely using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Fixtures cover malformed length, truncated events, note-off variants and bounded allocations. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-014: Check completeness of requirements for MIDI SMF reader, especially Fixtures cover malformed length, truncated events, note-off variants and bounded allocations; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-014: Produce ordered test-first tasks for Parse format 0 and 1, variable-length quantities, running status, meta and SysEx safely; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Fixtures cover malformed length, truncated events, note-off variants and bounded allocations. Map every task to requirement IDs.
/speckit.analyze MG-014: Cross-check spec, plan, checklist and tasks for MIDI SMF reader; identify missing coverage, contract conflicts or untestable claims, specifically Fixtures cover malformed length, truncated events, note-off variants and bounded allocations. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-014: Execute all tasks for Parse format 0 and 1, variable-length quantities, running status, meta and SysEx safely. Run relevant tests and native builds, demonstrate Fixtures cover malformed length, truncated events, note-off variants and bounded allocations, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for MIDI SMF reader, rerun acceptance Fixtures cover malformed length, truncated events, note-off variants and bounded allocations, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-015 — MIDI SMF writer

**Dependency:** MG-014. **Spec slug:** mg-015-midi-smf-writer. **Scope:** Write type 1 conductor track and synchronized instrument tracks, note events and meta. **Acceptance:** Readback with independent parser verifies ticks, channels, tempo, meter and end of track.

```text
/speckit.specify MG-015 MIDI SMF writer: Write type 1 conductor track and synchronized instrument tracks, note events and meta. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Readback with independent parser verifies ticks, channels, tempo, meter and end of track. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-015: Resolve ambiguities in MIDI SMF writer against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Readback with independent parser verifies ticks, channels, tempo, meter and end of track. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-015: Design Write type 1 conductor track and synchronized instrument tracks, note events and meta using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Readback with independent parser verifies ticks, channels, tempo, meter and end of track. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-015: Check completeness of requirements for MIDI SMF writer, especially Readback with independent parser verifies ticks, channels, tempo, meter and end of track; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-015: Produce ordered test-first tasks for Write type 1 conductor track and synchronized instrument tracks, note events and meta; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Readback with independent parser verifies ticks, channels, tempo, meter and end of track. Map every task to requirement IDs.
/speckit.analyze MG-015: Cross-check spec, plan, checklist and tasks for MIDI SMF writer; identify missing coverage, contract conflicts or untestable claims, specifically Readback with independent parser verifies ticks, channels, tempo, meter and end of track. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-015: Execute all tasks for Write type 1 conductor track and synchronized instrument tracks, note events and meta. Run relevant tests and native builds, demonstrate Readback with independent parser verifies ticks, channels, tempo, meter and end of track, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for MIDI SMF writer, rerun acceptance Readback with independent parser verifies ticks, channels, tempo, meter and end of track, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-016 — MIDI controllers

**Dependency:** MG-015. **Spec slug:** mg-016-midi-controllers. **Scope:** Support program change, CC, sustain, pitch bend, aftertouch and deterministic same-tick ordering. **Acceptance:** Roundtrip representative controllers and reject out-of-range data.

```text
/speckit.specify MG-016 MIDI controllers: Support program change, CC, sustain, pitch bend, aftertouch and deterministic same-tick ordering. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Roundtrip representative controllers and reject out-of-range data. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-016: Resolve ambiguities in MIDI controllers against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Roundtrip representative controllers and reject out-of-range data. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-016: Design Support program change, CC, sustain, pitch bend, aftertouch and deterministic same-tick ordering using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Roundtrip representative controllers and reject out-of-range data. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-016: Check completeness of requirements for MIDI controllers, especially Roundtrip representative controllers and reject out-of-range data; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-016: Produce ordered test-first tasks for Support program change, CC, sustain, pitch bend, aftertouch and deterministic same-tick ordering; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Roundtrip representative controllers and reject out-of-range data. Map every task to requirement IDs.
/speckit.analyze MG-016: Cross-check spec, plan, checklist and tasks for MIDI controllers; identify missing coverage, contract conflicts or untestable claims, specifically Roundtrip representative controllers and reject out-of-range data. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-016: Execute all tasks for Support program change, CC, sustain, pitch bend, aftertouch and deterministic same-tick ordering. Run relevant tests and native builds, demonstrate Roundtrip representative controllers and reject out-of-range data, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for MIDI controllers, rerun acceptance Roundtrip representative controllers and reject out-of-range data, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-017 — Import and normalization

**Dependency:** MG-016. **Spec slug:** mg-017-import-and-normalization. **Scope:** Convert imported MIDI into clips, resolve note pairs and preserve supported metadata. **Acceptance:** Roundtrip tests plus explicit warnings for unsupported events and no silent data loss.

```text
/speckit.specify MG-017 Import and normalization: Convert imported MIDI into clips, resolve note pairs and preserve supported metadata. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Roundtrip tests plus explicit warnings for unsupported events and no silent data loss. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-017: Resolve ambiguities in Import and normalization against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Roundtrip tests plus explicit warnings for unsupported events and no silent data loss. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-017: Design Convert imported MIDI into clips, resolve note pairs and preserve supported metadata using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Roundtrip tests plus explicit warnings for unsupported events and no silent data loss. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-017: Check completeness of requirements for Import and normalization, especially Roundtrip tests plus explicit warnings for unsupported events and no silent data loss; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-017: Produce ordered test-first tasks for Convert imported MIDI into clips, resolve note pairs and preserve supported metadata; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Roundtrip tests plus explicit warnings for unsupported events and no silent data loss. Map every task to requirement IDs.
/speckit.analyze MG-017: Cross-check spec, plan, checklist and tasks for Import and normalization; identify missing coverage, contract conflicts or untestable claims, specifically Roundtrip tests plus explicit warnings for unsupported events and no silent data loss. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-017: Execute all tasks for Convert imported MIDI into clips, resolve note pairs and preserve supported metadata. Run relevant tests and native builds, demonstrate Roundtrip tests plus explicit warnings for unsupported events and no silent data loss, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Import and normalization, rerun acceptance Roundtrip tests plus explicit warnings for unsupported events and no silent data loss, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-018 — MIDI validation

**Dependency:** MG-017. **Spec slug:** mg-018-midi-validation. **Scope:** Detect hanging notes, invalid channel, negative times, extreme event counts and collisions. **Acceptance:** Fuzz parser and validator with seeded malformed fixtures; graceful diagnostic.

```text
/speckit.specify MG-018 MIDI validation: Detect hanging notes, invalid channel, negative times, extreme event counts and collisions. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Fuzz parser and validator with seeded malformed fixtures; graceful diagnostic. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-018: Resolve ambiguities in MIDI validation against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Fuzz parser and validator with seeded malformed fixtures; graceful diagnostic. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-018: Design Detect hanging notes, invalid channel, negative times, extreme event counts and collisions using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Fuzz parser and validator with seeded malformed fixtures; graceful diagnostic. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-018: Check completeness of requirements for MIDI validation, especially Fuzz parser and validator with seeded malformed fixtures; graceful diagnostic; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-018: Produce ordered test-first tasks for Detect hanging notes, invalid channel, negative times, extreme event counts and collisions; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Fuzz parser and validator with seeded malformed fixtures; graceful diagnostic. Map every task to requirement IDs.
/speckit.analyze MG-018: Cross-check spec, plan, checklist and tasks for MIDI validation; identify missing coverage, contract conflicts or untestable claims, specifically Fuzz parser and validator with seeded malformed fixtures; graceful diagnostic. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-018: Execute all tasks for Detect hanging notes, invalid channel, negative times, extreme event counts and collisions. Run relevant tests and native builds, demonstrate Fuzz parser and validator with seeded malformed fixtures; graceful diagnostic, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for MIDI validation, rerun acceptance Fuzz parser and validator with seeded malformed fixtures; graceful diagnostic, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-019 — Deterministic random streams

**Dependency:** MG-018. **Spec slug:** mg-019-deterministic-random-streams. **Scope:** Specify seeded RNG, per-engine substreams and stable iteration/tie-break rules. **Acceptance:** Identical deterministic seed/config/version yields identical canonical MIDI across repeat runs.

```text
/speckit.specify MG-019 Deterministic random streams: Specify seeded RNG, per-engine substreams and stable iteration/tie-break rules. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Identical deterministic seed/config/version yields identical canonical MIDI across repeat runs. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-019: Resolve ambiguities in Deterministic random streams against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Identical deterministic seed/config/version yields identical canonical MIDI across repeat runs. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-019: Design Specify seeded RNG, per-engine substreams and stable iteration/tie-break rules using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Identical deterministic seed/config/version yields identical canonical MIDI across repeat runs. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-019: Check completeness of requirements for Deterministic random streams, especially Identical deterministic seed/config/version yields identical canonical MIDI across repeat runs; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-019: Produce ordered test-first tasks for Specify seeded RNG, per-engine substreams and stable iteration/tie-break rules; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Identical deterministic seed/config/version yields identical canonical MIDI across repeat runs. Map every task to requirement IDs.
/speckit.analyze MG-019: Cross-check spec, plan, checklist and tasks for Deterministic random streams; identify missing coverage, contract conflicts or untestable claims, specifically Identical deterministic seed/config/version yields identical canonical MIDI across repeat runs. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-019: Execute all tasks for Specify seeded RNG, per-engine substreams and stable iteration/tie-break rules. Run relevant tests and native builds, demonstrate Identical deterministic seed/config/version yields identical canonical MIDI across repeat runs, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Deterministic random streams, rerun acceptance Identical deterministic seed/config/version yields identical canonical MIDI across repeat runs, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-020 — Project persistence

**Dependency:** MG-019. **Spec slug:** mg-020-project-persistence. **Scope:** Save atomic versioned project bundles, undo snapshots and recovery journal. **Acceptance:** Simulated interruption preserves last valid file; no destructive overwrite.

```text
/speckit.specify MG-020 Project persistence: Save atomic versioned project bundles, undo snapshots and recovery journal. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Simulated interruption preserves last valid file; no destructive overwrite. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-020: Resolve ambiguities in Project persistence against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Simulated interruption preserves last valid file; no destructive overwrite. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-020: Design Save atomic versioned project bundles, undo snapshots and recovery journal using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Simulated interruption preserves last valid file; no destructive overwrite. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-020: Check completeness of requirements for Project persistence, especially Simulated interruption preserves last valid file; no destructive overwrite; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-020: Produce ordered test-first tasks for Save atomic versioned project bundles, undo snapshots and recovery journal; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Simulated interruption preserves last valid file; no destructive overwrite. Map every task to requirement IDs.
/speckit.analyze MG-020: Cross-check spec, plan, checklist and tasks for Project persistence; identify missing coverage, contract conflicts or untestable claims, specifically Simulated interruption preserves last valid file; no destructive overwrite. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-020: Execute all tasks for Save atomic versioned project bundles, undo snapshots and recovery journal. Run relevant tests and native builds, demonstrate Simulated interruption preserves last valid file; no destructive overwrite, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Project persistence, rerun acceptance Simulated interruption preserves last valid file; no destructive overwrite, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

### Phase — Music theory and harmony

#### MG-021 — Scales and modes

**Dependency:** MG-020. **Spec slug:** mg-021-scales-and-modes. **Scope:** Implement chromatic, major/minor, modal, pentatonic and user scales with spelling. **Acceptance:** Reference fixtures across all pitch classes and transpositions.

```text
/speckit.specify MG-021 Scales and modes: Implement chromatic, major/minor, modal, pentatonic and user scales with spelling. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Reference fixtures across all pitch classes and transpositions. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-021: Resolve ambiguities in Scales and modes against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Reference fixtures across all pitch classes and transpositions. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-021: Design Implement chromatic, major/minor, modal, pentatonic and user scales with spelling using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Reference fixtures across all pitch classes and transpositions. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-021: Check completeness of requirements for Scales and modes, especially Reference fixtures across all pitch classes and transpositions; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-021: Produce ordered test-first tasks for Implement chromatic, major/minor, modal, pentatonic and user scales with spelling; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Reference fixtures across all pitch classes and transpositions. Map every task to requirement IDs.
/speckit.analyze MG-021: Cross-check spec, plan, checklist and tasks for Scales and modes; identify missing coverage, contract conflicts or untestable claims, specifically Reference fixtures across all pitch classes and transpositions. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-021: Execute all tasks for Implement chromatic, major/minor, modal, pentatonic and user scales with spelling. Run relevant tests and native builds, demonstrate Reference fixtures across all pitch classes and transpositions, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Scales and modes, rerun acceptance Reference fixtures across all pitch classes and transpositions, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-022 — Chord vocabulary

**Dependency:** MG-021. **Spec slug:** mg-022-chord-vocabulary. **Scope:** Triads, sevenths, extensions, inversions, suspensions and chord symbols. **Acceptance:** Parse and realize expected pitch classes; reject ambiguous symbols with diagnostics.

```text
/speckit.specify MG-022 Chord vocabulary: Triads, sevenths, extensions, inversions, suspensions and chord symbols. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Parse and realize expected pitch classes; reject ambiguous symbols with diagnostics. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-022: Resolve ambiguities in Chord vocabulary against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Parse and realize expected pitch classes; reject ambiguous symbols with diagnostics. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-022: Design Triads, sevenths, extensions, inversions, suspensions and chord symbols using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Parse and realize expected pitch classes; reject ambiguous symbols with diagnostics. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-022: Check completeness of requirements for Chord vocabulary, especially Parse and realize expected pitch classes; reject ambiguous symbols with diagnostics; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-022: Produce ordered test-first tasks for Triads, sevenths, extensions, inversions, suspensions and chord symbols; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Parse and realize expected pitch classes; reject ambiguous symbols with diagnostics. Map every task to requirement IDs.
/speckit.analyze MG-022: Cross-check spec, plan, checklist and tasks for Chord vocabulary; identify missing coverage, contract conflicts or untestable claims, specifically Parse and realize expected pitch classes; reject ambiguous symbols with diagnostics. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-022: Execute all tasks for Triads, sevenths, extensions, inversions, suspensions and chord symbols. Run relevant tests and native builds, demonstrate Parse and realize expected pitch classes; reject ambiguous symbols with diagnostics, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Chord vocabulary, rerun acceptance Parse and realize expected pitch classes; reject ambiguous symbols with diagnostics, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-023 — Roman numeral harmony

**Dependency:** MG-022. **Spec slug:** mg-023-roman-numeral-harmony. **Scope:** Functional chord labels, key-relative realization and secondary dominants. **Acceptance:** Known progressions transpose consistently and cadence examples verified.

```text
/speckit.specify MG-023 Roman numeral harmony: Functional chord labels, key-relative realization and secondary dominants. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Known progressions transpose consistently and cadence examples verified. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-023: Resolve ambiguities in Roman numeral harmony against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Known progressions transpose consistently and cadence examples verified. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-023: Design Functional chord labels, key-relative realization and secondary dominants using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Known progressions transpose consistently and cadence examples verified. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-023: Check completeness of requirements for Roman numeral harmony, especially Known progressions transpose consistently and cadence examples verified; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-023: Produce ordered test-first tasks for Functional chord labels, key-relative realization and secondary dominants; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Known progressions transpose consistently and cadence examples verified. Map every task to requirement IDs.
/speckit.analyze MG-023: Cross-check spec, plan, checklist and tasks for Roman numeral harmony; identify missing coverage, contract conflicts or untestable claims, specifically Known progressions transpose consistently and cadence examples verified. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-023: Execute all tasks for Functional chord labels, key-relative realization and secondary dominants. Run relevant tests and native builds, demonstrate Known progressions transpose consistently and cadence examples verified, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Roman numeral harmony, rerun acceptance Known progressions transpose consistently and cadence examples verified, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-024 — Harmonic grammar

**Dependency:** MG-023. **Spec slug:** mg-024-harmonic-grammar. **Scope:** Generate weighted functional progressions and cadences with genre controls. **Acceptance:** Seeded samples obey chosen grammar and duration; intentional exceptions labeled.

```text
/speckit.specify MG-024 Harmonic grammar: Generate weighted functional progressions and cadences with genre controls. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Seeded samples obey chosen grammar and duration; intentional exceptions labeled. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-024: Resolve ambiguities in Harmonic grammar against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Seeded samples obey chosen grammar and duration; intentional exceptions labeled. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-024: Design Generate weighted functional progressions and cadences with genre controls using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Seeded samples obey chosen grammar and duration; intentional exceptions labeled. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-024: Check completeness of requirements for Harmonic grammar, especially Seeded samples obey chosen grammar and duration; intentional exceptions labeled; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-024: Produce ordered test-first tasks for Generate weighted functional progressions and cadences with genre controls; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Seeded samples obey chosen grammar and duration; intentional exceptions labeled. Map every task to requirement IDs.
/speckit.analyze MG-024: Cross-check spec, plan, checklist and tasks for Harmonic grammar; identify missing coverage, contract conflicts or untestable claims, specifically Seeded samples obey chosen grammar and duration; intentional exceptions labeled. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-024: Execute all tasks for Generate weighted functional progressions and cadences with genre controls. Run relevant tests and native builds, demonstrate Seeded samples obey chosen grammar and duration; intentional exceptions labeled, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Harmonic grammar, rerun acceptance Seeded samples obey chosen grammar and duration; intentional exceptions labeled, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-025 — Voice leading

**Dependency:** MG-024. **Spec slug:** mg-025-voice-leading. **Scope:** Choose voicings minimizing movement subject to range and spacing. **Acceptance:** Compare against brute-force small cases; no illegal voice crossings when forbidden.

```text
/speckit.specify MG-025 Voice leading: Choose voicings minimizing movement subject to range and spacing. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Compare against brute-force small cases; no illegal voice crossings when forbidden. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-025: Resolve ambiguities in Voice leading against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Compare against brute-force small cases; no illegal voice crossings when forbidden. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-025: Design Choose voicings minimizing movement subject to range and spacing using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Compare against brute-force small cases; no illegal voice crossings when forbidden. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-025: Check completeness of requirements for Voice leading, especially Compare against brute-force small cases; no illegal voice crossings when forbidden; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-025: Produce ordered test-first tasks for Choose voicings minimizing movement subject to range and spacing; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Compare against brute-force small cases; no illegal voice crossings when forbidden. Map every task to requirement IDs.
/speckit.analyze MG-025: Cross-check spec, plan, checklist and tasks for Voice leading; identify missing coverage, contract conflicts or untestable claims, specifically Compare against brute-force small cases; no illegal voice crossings when forbidden. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-025: Execute all tasks for Choose voicings minimizing movement subject to range and spacing. Run relevant tests and native builds, demonstrate Compare against brute-force small cases; no illegal voice crossings when forbidden, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Voice leading, rerun acceptance Compare against brute-force small cases; no illegal voice crossings when forbidden, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-026 — Chord substitutions

**Dependency:** MG-025. **Spec slug:** mg-026-chord-substitutions. **Scope:** Implement diatonic substitutions, borrowed chords, tritone substitution as optional jazz rule. **Acceptance:** Preserve locked harmony and report substitutions and constraints.

```text
/speckit.specify MG-026 Chord substitutions: Implement diatonic substitutions, borrowed chords, tritone substitution as optional jazz rule. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Preserve locked harmony and report substitutions and constraints. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-026: Resolve ambiguities in Chord substitutions against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Preserve locked harmony and report substitutions and constraints. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-026: Design Implement diatonic substitutions, borrowed chords, tritone substitution as optional jazz rule using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Preserve locked harmony and report substitutions and constraints. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-026: Check completeness of requirements for Chord substitutions, especially Preserve locked harmony and report substitutions and constraints; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-026: Produce ordered test-first tasks for Implement diatonic substitutions, borrowed chords, tritone substitution as optional jazz rule; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Preserve locked harmony and report substitutions and constraints. Map every task to requirement IDs.
/speckit.analyze MG-026: Cross-check spec, plan, checklist and tasks for Chord substitutions; identify missing coverage, contract conflicts or untestable claims, specifically Preserve locked harmony and report substitutions and constraints. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-026: Execute all tasks for Implement diatonic substitutions, borrowed chords, tritone substitution as optional jazz rule. Run relevant tests and native builds, demonstrate Preserve locked harmony and report substitutions and constraints, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Chord substitutions, rerun acceptance Preserve locked harmony and report substitutions and constraints, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-027 — Modulation

**Dependency:** MG-026. **Spec slug:** mg-027-modulation. **Scope:** Plan key changes via pivots or explicit transition events. **Acceptance:** New key and cadence appear at requested boundaries; no unintended changes.

```text
/speckit.specify MG-027 Modulation: Plan key changes via pivots or explicit transition events. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: New key and cadence appear at requested boundaries; no unintended changes. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-027: Resolve ambiguities in Modulation against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: New key and cadence appear at requested boundaries; no unintended changes. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-027: Design Plan key changes via pivots or explicit transition events using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of New key and cadence appear at requested boundaries; no unintended changes. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-027: Check completeness of requirements for Modulation, especially New key and cadence appear at requested boundaries; no unintended changes; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-027: Produce ordered test-first tasks for Plan key changes via pivots or explicit transition events; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for New key and cadence appear at requested boundaries; no unintended changes. Map every task to requirement IDs.
/speckit.analyze MG-027: Cross-check spec, plan, checklist and tasks for Modulation; identify missing coverage, contract conflicts or untestable claims, specifically New key and cadence appear at requested boundaries; no unintended changes. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-027: Execute all tasks for Plan key changes via pivots or explicit transition events. Run relevant tests and native builds, demonstrate New key and cadence appear at requested boundaries; no unintended changes, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Modulation, rerun acceptance New key and cadence appear at requested boundaries; no unintended changes, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-028 — Tension and resolution

**Dependency:** MG-027. **Spec slug:** mg-028-tension-and-resolution. **Scope:** Represent harmonic tension targets and cadential resolution per section. **Acceptance:** Controlled examples distinguish tonic, dominant and unresolved intentional tension.

```text
/speckit.specify MG-028 Tension and resolution: Represent harmonic tension targets and cadential resolution per section. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Controlled examples distinguish tonic, dominant and unresolved intentional tension. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-028: Resolve ambiguities in Tension and resolution against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Controlled examples distinguish tonic, dominant and unresolved intentional tension. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-028: Design Represent harmonic tension targets and cadential resolution per section using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Controlled examples distinguish tonic, dominant and unresolved intentional tension. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-028: Check completeness of requirements for Tension and resolution, especially Controlled examples distinguish tonic, dominant and unresolved intentional tension; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-028: Produce ordered test-first tasks for Represent harmonic tension targets and cadential resolution per section; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Controlled examples distinguish tonic, dominant and unresolved intentional tension. Map every task to requirement IDs.
/speckit.analyze MG-028: Cross-check spec, plan, checklist and tasks for Tension and resolution; identify missing coverage, contract conflicts or untestable claims, specifically Controlled examples distinguish tonic, dominant and unresolved intentional tension. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-028: Execute all tasks for Represent harmonic tension targets and cadential resolution per section. Run relevant tests and native builds, demonstrate Controlled examples distinguish tonic, dominant and unresolved intentional tension, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Tension and resolution, rerun acceptance Controlled examples distinguish tonic, dominant and unresolved intentional tension, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-029 — Counterpoint

**Dependency:** MG-028. **Spec slug:** mg-029-counterpoint. **Scope:** Implement species-inspired voice independence and configurable consonance rules. **Acceptance:** Test contrary motion and prohibited parallels only in strict mode.

```text
/speckit.specify MG-029 Counterpoint: Implement species-inspired voice independence and configurable consonance rules. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Test contrary motion and prohibited parallels only in strict mode. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-029: Resolve ambiguities in Counterpoint against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Test contrary motion and prohibited parallels only in strict mode. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-029: Design Implement species-inspired voice independence and configurable consonance rules using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Test contrary motion and prohibited parallels only in strict mode. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-029: Check completeness of requirements for Counterpoint, especially Test contrary motion and prohibited parallels only in strict mode; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-029: Produce ordered test-first tasks for Implement species-inspired voice independence and configurable consonance rules; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Test contrary motion and prohibited parallels only in strict mode. Map every task to requirement IDs.
/speckit.analyze MG-029: Cross-check spec, plan, checklist and tasks for Counterpoint; identify missing coverage, contract conflicts or untestable claims, specifically Test contrary motion and prohibited parallels only in strict mode. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-029: Execute all tasks for Implement species-inspired voice independence and configurable consonance rules. Run relevant tests and native builds, demonstrate Test contrary motion and prohibited parallels only in strict mode, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Counterpoint, rerun acceptance Test contrary motion and prohibited parallels only in strict mode, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-030 — Instrument knowledge

**Dependency:** MG-029. **Spec slug:** mg-030-instrument-knowledge. **Scope:** Define playable ranges, transposition, polyphony, articulation and roles. **Acceptance:** Fixtures enforce instrument constraints without claiming all real-world playability.

```text
/speckit.specify MG-030 Instrument knowledge: Define playable ranges, transposition, polyphony, articulation and roles. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Fixtures enforce instrument constraints without claiming all real-world playability. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-030: Resolve ambiguities in Instrument knowledge against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Fixtures enforce instrument constraints without claiming all real-world playability. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-030: Design Define playable ranges, transposition, polyphony, articulation and roles using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Fixtures enforce instrument constraints without claiming all real-world playability. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-030: Check completeness of requirements for Instrument knowledge, especially Fixtures enforce instrument constraints without claiming all real-world playability; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-030: Produce ordered test-first tasks for Define playable ranges, transposition, polyphony, articulation and roles; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Fixtures enforce instrument constraints without claiming all real-world playability. Map every task to requirement IDs.
/speckit.analyze MG-030: Cross-check spec, plan, checklist and tasks for Instrument knowledge; identify missing coverage, contract conflicts or untestable claims, specifically Fixtures enforce instrument constraints without claiming all real-world playability. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-030: Execute all tasks for Define playable ranges, transposition, polyphony, articulation and roles. Run relevant tests and native builds, demonstrate Fixtures enforce instrument constraints without claiming all real-world playability, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Instrument knowledge, rerun acceptance Fixtures enforce instrument constraints without claiming all real-world playability, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

### Phase — Melody, rhythm and arrangement generators

#### MG-031 — Melodic contour

**Dependency:** MG-030. **Spec slug:** mg-031-melodic-contour. **Scope:** Generate bounded phrases with contour targets, rests and climax notes. **Acceptance:** Ascending, arch and descending contours tested; no out-of-range notes.

```text
/speckit.specify MG-031 Melodic contour: Generate bounded phrases with contour targets, rests and climax notes. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Ascending, arch and descending contours tested; no out-of-range notes. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-031: Resolve ambiguities in Melodic contour against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Ascending, arch and descending contours tested; no out-of-range notes. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-031: Design Generate bounded phrases with contour targets, rests and climax notes using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Ascending, arch and descending contours tested; no out-of-range notes. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-031: Check completeness of requirements for Melodic contour, especially Ascending, arch and descending contours tested; no out-of-range notes; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-031: Produce ordered test-first tasks for Generate bounded phrases with contour targets, rests and climax notes; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Ascending, arch and descending contours tested; no out-of-range notes. Map every task to requirement IDs.
/speckit.analyze MG-031: Cross-check spec, plan, checklist and tasks for Melodic contour; identify missing coverage, contract conflicts or untestable claims, specifically Ascending, arch and descending contours tested; no out-of-range notes. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-031: Execute all tasks for Generate bounded phrases with contour targets, rests and climax notes. Run relevant tests and native builds, demonstrate Ascending, arch and descending contours tested; no out-of-range notes, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Melodic contour, rerun acceptance Ascending, arch and descending contours tested; no out-of-range notes, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-032 — Motif construction

**Dependency:** MG-031. **Spec slug:** mg-032-motif-construction. **Scope:** Create short rhythmic/pitch motifs with recognizable identifiers. **Acceptance:** Repeated seed gives identical motif and motif appears in designated sections.

```text
/speckit.specify MG-032 Motif construction: Create short rhythmic/pitch motifs with recognizable identifiers. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Repeated seed gives identical motif and motif appears in designated sections. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-032: Resolve ambiguities in Motif construction against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Repeated seed gives identical motif and motif appears in designated sections. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-032: Design Create short rhythmic/pitch motifs with recognizable identifiers using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Repeated seed gives identical motif and motif appears in designated sections. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-032: Check completeness of requirements for Motif construction, especially Repeated seed gives identical motif and motif appears in designated sections; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-032: Produce ordered test-first tasks for Create short rhythmic/pitch motifs with recognizable identifiers; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Repeated seed gives identical motif and motif appears in designated sections. Map every task to requirement IDs.
/speckit.analyze MG-032: Cross-check spec, plan, checklist and tasks for Motif construction; identify missing coverage, contract conflicts or untestable claims, specifically Repeated seed gives identical motif and motif appears in designated sections. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-032: Execute all tasks for Create short rhythmic/pitch motifs with recognizable identifiers. Run relevant tests and native builds, demonstrate Repeated seed gives identical motif and motif appears in designated sections, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Motif construction, rerun acceptance Repeated seed gives identical motif and motif appears in designated sections, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-033 — Motif transformation

**Dependency:** MG-032. **Spec slug:** mg-033-motif-transformation. **Scope:** Implement inversion, retrograde, augmentation, diminution, transposition and sequence. **Acceptance:** Transform fixtures preserve defined interval/rhythm relationships.

```text
/speckit.specify MG-033 Motif transformation: Implement inversion, retrograde, augmentation, diminution, transposition and sequence. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Transform fixtures preserve defined interval/rhythm relationships. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-033: Resolve ambiguities in Motif transformation against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Transform fixtures preserve defined interval/rhythm relationships. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-033: Design Implement inversion, retrograde, augmentation, diminution, transposition and sequence using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Transform fixtures preserve defined interval/rhythm relationships. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-033: Check completeness of requirements for Motif transformation, especially Transform fixtures preserve defined interval/rhythm relationships; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-033: Produce ordered test-first tasks for Implement inversion, retrograde, augmentation, diminution, transposition and sequence; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Transform fixtures preserve defined interval/rhythm relationships. Map every task to requirement IDs.
/speckit.analyze MG-033: Cross-check spec, plan, checklist and tasks for Motif transformation; identify missing coverage, contract conflicts or untestable claims, specifically Transform fixtures preserve defined interval/rhythm relationships. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-033: Execute all tasks for Implement inversion, retrograde, augmentation, diminution, transposition and sequence. Run relevant tests and native builds, demonstrate Transform fixtures preserve defined interval/rhythm relationships, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Motif transformation, rerun acceptance Transform fixtures preserve defined interval/rhythm relationships, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-034 — Phrase development

**Dependency:** MG-033. **Spec slug:** mg-034-phrase-development. **Scope:** Generate call-response, antecedent/consequent and question-answer phrases. **Acceptance:** Paired phrase structure and cadence targets verified.

```text
/speckit.specify MG-034 Phrase development: Generate call-response, antecedent/consequent and question-answer phrases. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Paired phrase structure and cadence targets verified. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-034: Resolve ambiguities in Phrase development against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Paired phrase structure and cadence targets verified. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-034: Design Generate call-response, antecedent/consequent and question-answer phrases using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Paired phrase structure and cadence targets verified. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-034: Check completeness of requirements for Phrase development, especially Paired phrase structure and cadence targets verified; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-034: Produce ordered test-first tasks for Generate call-response, antecedent/consequent and question-answer phrases; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Paired phrase structure and cadence targets verified. Map every task to requirement IDs.
/speckit.analyze MG-034: Cross-check spec, plan, checklist and tasks for Phrase development; identify missing coverage, contract conflicts or untestable claims, specifically Paired phrase structure and cadence targets verified. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-034: Execute all tasks for Generate call-response, antecedent/consequent and question-answer phrases. Run relevant tests and native builds, demonstrate Paired phrase structure and cadence targets verified, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Phrase development, rerun acceptance Paired phrase structure and cadence targets verified, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-035 — Melodic variation

**Dependency:** MG-034. **Spec slug:** mg-035-melodic-variation. **Scope:** Apply ornament, passing notes, neighbors, syncopation and octave variation. **Acceptance:** Preserve locked notes and rhythmic span; changes remain within chosen style rules.

```text
/speckit.specify MG-035 Melodic variation: Apply ornament, passing notes, neighbors, syncopation and octave variation. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Preserve locked notes and rhythmic span; changes remain within chosen style rules. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-035: Resolve ambiguities in Melodic variation against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Preserve locked notes and rhythmic span; changes remain within chosen style rules. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-035: Design Apply ornament, passing notes, neighbors, syncopation and octave variation using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Preserve locked notes and rhythmic span; changes remain within chosen style rules. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-035: Check completeness of requirements for Melodic variation, especially Preserve locked notes and rhythmic span; changes remain within chosen style rules; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-035: Produce ordered test-first tasks for Apply ornament, passing notes, neighbors, syncopation and octave variation; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Preserve locked notes and rhythmic span; changes remain within chosen style rules. Map every task to requirement IDs.
/speckit.analyze MG-035: Cross-check spec, plan, checklist and tasks for Melodic variation; identify missing coverage, contract conflicts or untestable claims, specifically Preserve locked notes and rhythmic span; changes remain within chosen style rules. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-035: Execute all tasks for Apply ornament, passing notes, neighbors, syncopation and octave variation. Run relevant tests and native builds, demonstrate Preserve locked notes and rhythmic span; changes remain within chosen style rules, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Melodic variation, rerun acceptance Preserve locked notes and rhythmic span; changes remain within chosen style rules, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-036 — Constrained melody search

**Dependency:** MG-035. **Spec slug:** mg-036-constrained-melody-search. **Scope:** Use beam/backtracking or bounded weighted search over notes and harmony. **Acceptance:** Find valid solution for feasible fixtures and return typed failure for impossible inputs.

```text
/speckit.specify MG-036 Constrained melody search: Use beam/backtracking or bounded weighted search over notes and harmony. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Find valid solution for feasible fixtures and return typed failure for impossible inputs. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-036: Resolve ambiguities in Constrained melody search against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Find valid solution for feasible fixtures and return typed failure for impossible inputs. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-036: Design Use beam/backtracking or bounded weighted search over notes and harmony using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Find valid solution for feasible fixtures and return typed failure for impossible inputs. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-036: Check completeness of requirements for Constrained melody search, especially Find valid solution for feasible fixtures and return typed failure for impossible inputs; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-036: Produce ordered test-first tasks for Use beam/backtracking or bounded weighted search over notes and harmony; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Find valid solution for feasible fixtures and return typed failure for impossible inputs. Map every task to requirement IDs.
/speckit.analyze MG-036: Cross-check spec, plan, checklist and tasks for Constrained melody search; identify missing coverage, contract conflicts or untestable claims, specifically Find valid solution for feasible fixtures and return typed failure for impossible inputs. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-036: Execute all tasks for Use beam/backtracking or bounded weighted search over notes and harmony. Run relevant tests and native builds, demonstrate Find valid solution for feasible fixtures and return typed failure for impossible inputs, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Constrained melody search, rerun acceptance Find valid solution for feasible fixtures and return typed failure for impossible inputs, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-037 — Markov melody

**Dependency:** MG-036. **Spec slug:** mg-037-markov-melody. **Scope:** Train small local transition tables from original or approved examples; provide order controls. **Acceptance:** Known transition counts, reproducible sampling, no unapproved corpus.

```text
/speckit.specify MG-037 Markov melody: Train small local transition tables from original or approved examples; provide order controls. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Known transition counts, reproducible sampling, no unapproved corpus. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-037: Resolve ambiguities in Markov melody against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Known transition counts, reproducible sampling, no unapproved corpus. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-037: Design Train small local transition tables from original or approved examples; provide order controls using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Known transition counts, reproducible sampling, no unapproved corpus. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-037: Check completeness of requirements for Markov melody, especially Known transition counts, reproducible sampling, no unapproved corpus; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-037: Produce ordered test-first tasks for Train small local transition tables from original or approved examples; provide order controls; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Known transition counts, reproducible sampling, no unapproved corpus. Map every task to requirement IDs.
/speckit.analyze MG-037: Cross-check spec, plan, checklist and tasks for Markov melody; identify missing coverage, contract conflicts or untestable claims, specifically Known transition counts, reproducible sampling, no unapproved corpus. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-037: Execute all tasks for Train small local transition tables from original or approved examples; provide order controls. Run relevant tests and native builds, demonstrate Known transition counts, reproducible sampling, no unapproved corpus, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Markov melody, rerun acceptance Known transition counts, reproducible sampling, no unapproved corpus, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-038 — Euclidean rhythm

**Dependency:** MG-037. **Spec slug:** mg-038-euclidean-rhythm. **Scope:** Generate evenly distributed pulses with rotation and accent. **Acceptance:** Validate pulse count, cyclic rotation and canonical small examples.

```text
/speckit.specify MG-038 Euclidean rhythm: Generate evenly distributed pulses with rotation and accent. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Validate pulse count, cyclic rotation and canonical small examples. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-038: Resolve ambiguities in Euclidean rhythm against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Validate pulse count, cyclic rotation and canonical small examples. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-038: Design Generate evenly distributed pulses with rotation and accent using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Validate pulse count, cyclic rotation and canonical small examples. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-038: Check completeness of requirements for Euclidean rhythm, especially Validate pulse count, cyclic rotation and canonical small examples; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-038: Produce ordered test-first tasks for Generate evenly distributed pulses with rotation and accent; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Validate pulse count, cyclic rotation and canonical small examples. Map every task to requirement IDs.
/speckit.analyze MG-038: Cross-check spec, plan, checklist and tasks for Euclidean rhythm; identify missing coverage, contract conflicts or untestable claims, specifically Validate pulse count, cyclic rotation and canonical small examples. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-038: Execute all tasks for Generate evenly distributed pulses with rotation and accent. Run relevant tests and native builds, demonstrate Validate pulse count, cyclic rotation and canonical small examples, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Euclidean rhythm, rerun acceptance Validate pulse count, cyclic rotation and canonical small examples, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-039 — Groove and swing

**Dependency:** MG-038. **Spec slug:** mg-039-groove-and-swing. **Scope:** Implement groove templates, swing subdivisions and accents. **Acceptance:** Measure timing offsets, preserve boundaries and allow straight timing.

```text
/speckit.specify MG-039 Groove and swing: Implement groove templates, swing subdivisions and accents. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Measure timing offsets, preserve boundaries and allow straight timing. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-039: Resolve ambiguities in Groove and swing against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Measure timing offsets, preserve boundaries and allow straight timing. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-039: Design Implement groove templates, swing subdivisions and accents using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Measure timing offsets, preserve boundaries and allow straight timing. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-039: Check completeness of requirements for Groove and swing, especially Measure timing offsets, preserve boundaries and allow straight timing; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-039: Produce ordered test-first tasks for Implement groove templates, swing subdivisions and accents; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Measure timing offsets, preserve boundaries and allow straight timing. Map every task to requirement IDs.
/speckit.analyze MG-039: Cross-check spec, plan, checklist and tasks for Groove and swing; identify missing coverage, contract conflicts or untestable claims, specifically Measure timing offsets, preserve boundaries and allow straight timing. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-039: Execute all tasks for Implement groove templates, swing subdivisions and accents. Run relevant tests and native builds, demonstrate Measure timing offsets, preserve boundaries and allow straight timing, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Groove and swing, rerun acceptance Measure timing offsets, preserve boundaries and allow straight timing, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-040 — Polyrhythm

**Dependency:** MG-039. **Spec slug:** mg-040-polyrhythm. **Scope:** Generate independent metric subdivisions and additive meters. **Acceptance:** Cycle alignment and exact rational timing verified.

```text
/speckit.specify MG-040 Polyrhythm: Generate independent metric subdivisions and additive meters. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Cycle alignment and exact rational timing verified. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-040: Resolve ambiguities in Polyrhythm against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Cycle alignment and exact rational timing verified. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-040: Design Generate independent metric subdivisions and additive meters using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Cycle alignment and exact rational timing verified. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-040: Check completeness of requirements for Polyrhythm, especially Cycle alignment and exact rational timing verified; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-040: Produce ordered test-first tasks for Generate independent metric subdivisions and additive meters; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Cycle alignment and exact rational timing verified. Map every task to requirement IDs.
/speckit.analyze MG-040: Cross-check spec, plan, checklist and tasks for Polyrhythm; identify missing coverage, contract conflicts or untestable claims, specifically Cycle alignment and exact rational timing verified. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-040: Execute all tasks for Generate independent metric subdivisions and additive meters. Run relevant tests and native builds, demonstrate Cycle alignment and exact rational timing verified, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Polyrhythm, rerun acceptance Cycle alignment and exact rational timing verified, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-041 — Drum engine

**Dependency:** MG-040. **Spec slug:** mg-041-drum-engine. **Scope:** Generate kick/snare/hat patterns, fills, ghost notes and velocity accents. **Acceptance:** GM drum mapping, transition fills and no stuck notes.

```text
/speckit.specify MG-041 Drum engine: Generate kick/snare/hat patterns, fills, ghost notes and velocity accents. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: GM drum mapping, transition fills and no stuck notes. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-041: Resolve ambiguities in Drum engine against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: GM drum mapping, transition fills and no stuck notes. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-041: Design Generate kick/snare/hat patterns, fills, ghost notes and velocity accents using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of GM drum mapping, transition fills and no stuck notes. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-041: Check completeness of requirements for Drum engine, especially GM drum mapping, transition fills and no stuck notes; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-041: Produce ordered test-first tasks for Generate kick/snare/hat patterns, fills, ghost notes and velocity accents; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for GM drum mapping, transition fills and no stuck notes. Map every task to requirement IDs.
/speckit.analyze MG-041: Cross-check spec, plan, checklist and tasks for Drum engine; identify missing coverage, contract conflicts or untestable claims, specifically GM drum mapping, transition fills and no stuck notes. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-041: Execute all tasks for Generate kick/snare/hat patterns, fills, ghost notes and velocity accents. Run relevant tests and native builds, demonstrate GM drum mapping, transition fills and no stuck notes, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Drum engine, rerun acceptance GM drum mapping, transition fills and no stuck notes, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-042 — Bass generator

**Dependency:** MG-041. **Spec slug:** mg-042-bass-generator. **Scope:** Walking, root/fifth, pedal, syncopated and arpeggiated bass roles. **Acceptance:** Bass aligns with harmony and chosen groove with bounded leaps.

```text
/speckit.specify MG-042 Bass generator: Walking, root/fifth, pedal, syncopated and arpeggiated bass roles. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Bass aligns with harmony and chosen groove with bounded leaps. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-042: Resolve ambiguities in Bass generator against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Bass aligns with harmony and chosen groove with bounded leaps. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-042: Design Walking, root/fifth, pedal, syncopated and arpeggiated bass roles using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Bass aligns with harmony and chosen groove with bounded leaps. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-042: Check completeness of requirements for Bass generator, especially Bass aligns with harmony and chosen groove with bounded leaps; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-042: Produce ordered test-first tasks for Walking, root/fifth, pedal, syncopated and arpeggiated bass roles; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Bass aligns with harmony and chosen groove with bounded leaps. Map every task to requirement IDs.
/speckit.analyze MG-042: Cross-check spec, plan, checklist and tasks for Bass generator; identify missing coverage, contract conflicts or untestable claims, specifically Bass aligns with harmony and chosen groove with bounded leaps. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-042: Execute all tasks for Walking, root/fifth, pedal, syncopated and arpeggiated bass roles. Run relevant tests and native builds, demonstrate Bass aligns with harmony and chosen groove with bounded leaps, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Bass generator, rerun acceptance Bass aligns with harmony and chosen groove with bounded leaps, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-043 — Arpeggiator

**Dependency:** MG-042. **Spec slug:** mg-043-arpeggiator. **Scope:** Ascending/descending/up-down/random and evolving chord-tone patterns. **Acceptance:** Exact event order, gate and cycle duration fixtures.

```text
/speckit.specify MG-043 Arpeggiator: Ascending/descending/up-down/random and evolving chord-tone patterns. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Exact event order, gate and cycle duration fixtures. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-043: Resolve ambiguities in Arpeggiator against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Exact event order, gate and cycle duration fixtures. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-043: Design Ascending/descending/up-down/random and evolving chord-tone patterns using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Exact event order, gate and cycle duration fixtures. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-043: Check completeness of requirements for Arpeggiator, especially Exact event order, gate and cycle duration fixtures; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-043: Produce ordered test-first tasks for Ascending/descending/up-down/random and evolving chord-tone patterns; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Exact event order, gate and cycle duration fixtures. Map every task to requirement IDs.
/speckit.analyze MG-043: Cross-check spec, plan, checklist and tasks for Arpeggiator; identify missing coverage, contract conflicts or untestable claims, specifically Exact event order, gate and cycle duration fixtures. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-043: Execute all tasks for Ascending/descending/up-down/random and evolving chord-tone patterns. Run relevant tests and native builds, demonstrate Exact event order, gate and cycle duration fixtures, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Arpeggiator, rerun acceptance Exact event order, gate and cycle duration fixtures, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-044 — Accompaniment

**Dependency:** MG-043. **Spec slug:** mg-044-accompaniment. **Scope:** Generate block chords, broken chords, ostinatos and comping. **Acceptance:** Track fits meter, chord durations and instrument range.

```text
/speckit.specify MG-044 Accompaniment: Generate block chords, broken chords, ostinatos and comping. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Track fits meter, chord durations and instrument range. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-044: Resolve ambiguities in Accompaniment against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Track fits meter, chord durations and instrument range. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-044: Design Generate block chords, broken chords, ostinatos and comping using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Track fits meter, chord durations and instrument range. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-044: Check completeness of requirements for Accompaniment, especially Track fits meter, chord durations and instrument range; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-044: Produce ordered test-first tasks for Generate block chords, broken chords, ostinatos and comping; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Track fits meter, chord durations and instrument range. Map every task to requirement IDs.
/speckit.analyze MG-044: Cross-check spec, plan, checklist and tasks for Accompaniment; identify missing coverage, contract conflicts or untestable claims, specifically Track fits meter, chord durations and instrument range. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-044: Execute all tasks for Generate block chords, broken chords, ostinatos and comping. Run relevant tests and native builds, demonstrate Track fits meter, chord durations and instrument range, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Accompaniment, rerun acceptance Track fits meter, chord durations and instrument range, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-045 — Pad and texture

**Dependency:** MG-044. **Spec slug:** mg-045-pad-and-texture. **Scope:** Generate sustained voicings, evolving registers and sparse atmospheric layers. **Acceptance:** No unintended note gaps or density violations; expressive changes bounded.

```text
/speckit.specify MG-045 Pad and texture: Generate sustained voicings, evolving registers and sparse atmospheric layers. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: No unintended note gaps or density violations; expressive changes bounded. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-045: Resolve ambiguities in Pad and texture against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: No unintended note gaps or density violations; expressive changes bounded. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-045: Design Generate sustained voicings, evolving registers and sparse atmospheric layers using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of No unintended note gaps or density violations; expressive changes bounded. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-045: Check completeness of requirements for Pad and texture, especially No unintended note gaps or density violations; expressive changes bounded; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-045: Produce ordered test-first tasks for Generate sustained voicings, evolving registers and sparse atmospheric layers; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for No unintended note gaps or density violations; expressive changes bounded. Map every task to requirement IDs.
/speckit.analyze MG-045: Cross-check spec, plan, checklist and tasks for Pad and texture; identify missing coverage, contract conflicts or untestable claims, specifically No unintended note gaps or density violations; expressive changes bounded. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-045: Execute all tasks for Generate sustained voicings, evolving registers and sparse atmospheric layers. Run relevant tests and native builds, demonstrate No unintended note gaps or density violations; expressive changes bounded, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Pad and texture, rerun acceptance No unintended note gaps or density violations; expressive changes bounded, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-046 — Orchestration

**Dependency:** MG-045. **Spec slug:** mg-046-orchestration. **Scope:** Assign roles to instruments, doubling, registers and density budgets. **Acceptance:** Multitrack fixtures avoid clashes under enabled rules and preserve roles.

```text
/speckit.specify MG-046 Orchestration: Assign roles to instruments, doubling, registers and density budgets. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Multitrack fixtures avoid clashes under enabled rules and preserve roles. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-046: Resolve ambiguities in Orchestration against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Multitrack fixtures avoid clashes under enabled rules and preserve roles. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-046: Design Assign roles to instruments, doubling, registers and density budgets using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Multitrack fixtures avoid clashes under enabled rules and preserve roles. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-046: Check completeness of requirements for Orchestration, especially Multitrack fixtures avoid clashes under enabled rules and preserve roles; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-046: Produce ordered test-first tasks for Assign roles to instruments, doubling, registers and density budgets; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Multitrack fixtures avoid clashes under enabled rules and preserve roles. Map every task to requirement IDs.
/speckit.analyze MG-046: Cross-check spec, plan, checklist and tasks for Orchestration; identify missing coverage, contract conflicts or untestable claims, specifically Multitrack fixtures avoid clashes under enabled rules and preserve roles. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-046: Execute all tasks for Assign roles to instruments, doubling, registers and density budgets. Run relevant tests and native builds, demonstrate Multitrack fixtures avoid clashes under enabled rules and preserve roles, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Orchestration, rerun acceptance Multitrack fixtures avoid clashes under enabled rules and preserve roles, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-047 — Section grammar

**Dependency:** MG-046. **Spec slug:** mg-047-section-grammar. **Scope:** Plan intro, verse, chorus, bridge, build, breakdown, climax, outro and custom forms. **Acceptance:** Exact section lengths, labels and user locks respected.

```text
/speckit.specify MG-047 Section grammar: Plan intro, verse, chorus, bridge, build, breakdown, climax, outro and custom forms. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Exact section lengths, labels and user locks respected. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-047: Resolve ambiguities in Section grammar against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Exact section lengths, labels and user locks respected. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-047: Design Plan intro, verse, chorus, bridge, build, breakdown, climax, outro and custom forms using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Exact section lengths, labels and user locks respected. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-047: Check completeness of requirements for Section grammar, especially Exact section lengths, labels and user locks respected; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-047: Produce ordered test-first tasks for Plan intro, verse, chorus, bridge, build, breakdown, climax, outro and custom forms; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Exact section lengths, labels and user locks respected. Map every task to requirement IDs.
/speckit.analyze MG-047: Cross-check spec, plan, checklist and tasks for Section grammar; identify missing coverage, contract conflicts or untestable claims, specifically Exact section lengths, labels and user locks respected. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-047: Execute all tasks for Plan intro, verse, chorus, bridge, build, breakdown, climax, outro and custom forms. Run relevant tests and native builds, demonstrate Exact section lengths, labels and user locks respected, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Section grammar, rerun acceptance Exact section lengths, labels and user locks respected, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-048 — Transitions

**Dependency:** MG-047. **Spec slug:** mg-048-transitions. **Scope:** Generate fills, pickups, risers as symbolic notes, harmonic bridges and texture changes. **Acceptance:** Boundary tests check duration and no events outside allowed window.

```text
/speckit.specify MG-048 Transitions: Generate fills, pickups, risers as symbolic notes, harmonic bridges and texture changes. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Boundary tests check duration and no events outside allowed window. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-048: Resolve ambiguities in Transitions against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Boundary tests check duration and no events outside allowed window. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-048: Design Generate fills, pickups, risers as symbolic notes, harmonic bridges and texture changes using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Boundary tests check duration and no events outside allowed window. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-048: Check completeness of requirements for Transitions, especially Boundary tests check duration and no events outside allowed window; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-048: Produce ordered test-first tasks for Generate fills, pickups, risers as symbolic notes, harmonic bridges and texture changes; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Boundary tests check duration and no events outside allowed window. Map every task to requirement IDs.
/speckit.analyze MG-048: Cross-check spec, plan, checklist and tasks for Transitions; identify missing coverage, contract conflicts or untestable claims, specifically Boundary tests check duration and no events outside allowed window. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-048: Execute all tasks for Generate fills, pickups, risers as symbolic notes, harmonic bridges and texture changes. Run relevant tests and native builds, demonstrate Boundary tests check duration and no events outside allowed window, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Transitions, rerun acceptance Boundary tests check duration and no events outside allowed window, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-049 — Theme recurrence

**Dependency:** MG-048. **Spec slug:** mg-049-theme-recurrence. **Scope:** Reintroduce motifs with variation and orchestration across distant sections. **Acceptance:** Motif IDs and similarity reports demonstrate planned recurrence.

```text
/speckit.specify MG-049 Theme recurrence: Reintroduce motifs with variation and orchestration across distant sections. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Motif IDs and similarity reports demonstrate planned recurrence. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-049: Resolve ambiguities in Theme recurrence against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Motif IDs and similarity reports demonstrate planned recurrence. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-049: Design Reintroduce motifs with variation and orchestration across distant sections using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Motif IDs and similarity reports demonstrate planned recurrence. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-049: Check completeness of requirements for Theme recurrence, especially Motif IDs and similarity reports demonstrate planned recurrence; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-049: Produce ordered test-first tasks for Reintroduce motifs with variation and orchestration across distant sections; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Motif IDs and similarity reports demonstrate planned recurrence. Map every task to requirement IDs.
/speckit.analyze MG-049: Cross-check spec, plan, checklist and tasks for Theme recurrence; identify missing coverage, contract conflicts or untestable claims, specifically Motif IDs and similarity reports demonstrate planned recurrence. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-049: Execute all tasks for Reintroduce motifs with variation and orchestration across distant sections. Run relevant tests and native builds, demonstrate Motif IDs and similarity reports demonstrate planned recurrence, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Theme recurrence, rerun acceptance Motif IDs and similarity reports demonstrate planned recurrence, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-050 — Humanization

**Dependency:** MG-049. **Spec slug:** mg-050-humanization. **Scope:** Apply correlated microtiming, velocity, gate and phrase-level dynamics, not arbitrary jitter. **Acceptance:** Bounded offsets preserve ordering and repeatability; zero setting is identity.

```text
/speckit.specify MG-050 Humanization: Apply correlated microtiming, velocity, gate and phrase-level dynamics, not arbitrary jitter. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Bounded offsets preserve ordering and repeatability; zero setting is identity. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-050: Resolve ambiguities in Humanization against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Bounded offsets preserve ordering and repeatability; zero setting is identity. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-050: Design Apply correlated microtiming, velocity, gate and phrase-level dynamics, not arbitrary jitter using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Bounded offsets preserve ordering and repeatability; zero setting is identity. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-050: Check completeness of requirements for Humanization, especially Bounded offsets preserve ordering and repeatability; zero setting is identity; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-050: Produce ordered test-first tasks for Apply correlated microtiming, velocity, gate and phrase-level dynamics, not arbitrary jitter; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Bounded offsets preserve ordering and repeatability; zero setting is identity. Map every task to requirement IDs.
/speckit.analyze MG-050: Cross-check spec, plan, checklist and tasks for Humanization; identify missing coverage, contract conflicts or untestable claims, specifically Bounded offsets preserve ordering and repeatability; zero setting is identity. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-050: Execute all tasks for Apply correlated microtiming, velocity, gate and phrase-level dynamics, not arbitrary jitter. Run relevant tests and native builds, demonstrate Bounded offsets preserve ordering and repeatability; zero setting is identity, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Humanization, rerun acceptance Bounded offsets preserve ordering and repeatability; zero setting is identity, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

### Phase — Mathematical composition

#### MG-051 — Generator registry

**Dependency:** MG-050. **Spec slug:** mg-051-generator-registry. **Scope:** Define pure typed generator contracts, capability manifests, schemas and seed control. **Acceptance:** Register/version/disable generators; invalid settings rejected.

```text
/speckit.specify MG-051 Generator registry: Define pure typed generator contracts, capability manifests, schemas and seed control. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Register/version/disable generators; invalid settings rejected. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-051: Resolve ambiguities in Generator registry against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Register/version/disable generators; invalid settings rejected. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-051: Design Define pure typed generator contracts, capability manifests, schemas and seed control using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Register/version/disable generators; invalid settings rejected. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-051: Check completeness of requirements for Generator registry, especially Register/version/disable generators; invalid settings rejected; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-051: Produce ordered test-first tasks for Define pure typed generator contracts, capability manifests, schemas and seed control; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Register/version/disable generators; invalid settings rejected. Map every task to requirement IDs.
/speckit.analyze MG-051: Cross-check spec, plan, checklist and tasks for Generator registry; identify missing coverage, contract conflicts or untestable claims, specifically Register/version/disable generators; invalid settings rejected. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-051: Execute all tasks for Define pure typed generator contracts, capability manifests, schemas and seed control. Run relevant tests and native builds, demonstrate Register/version/disable generators; invalid settings rejected, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Generator registry, rerun acceptance Register/version/disable generators; invalid settings rejected, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-052 — Fractal phrases

**Dependency:** MG-051. **Spec slug:** mg-052-fractal-phrases. **Scope:** Generate recursive motif subdivisions and hierarchical form under event budgets. **Acceptance:** Known recursion fixtures terminate and preserve measure totals.

```text
/speckit.specify MG-052 Fractal phrases: Generate recursive motif subdivisions and hierarchical form under event budgets. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Known recursion fixtures terminate and preserve measure totals. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-052: Resolve ambiguities in Fractal phrases against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Known recursion fixtures terminate and preserve measure totals. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-052: Design Generate recursive motif subdivisions and hierarchical form under event budgets using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Known recursion fixtures terminate and preserve measure totals. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-052: Check completeness of requirements for Fractal phrases, especially Known recursion fixtures terminate and preserve measure totals; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-052: Produce ordered test-first tasks for Generate recursive motif subdivisions and hierarchical form under event budgets; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Known recursion fixtures terminate and preserve measure totals. Map every task to requirement IDs.
/speckit.analyze MG-052: Cross-check spec, plan, checklist and tasks for Fractal phrases; identify missing coverage, contract conflicts or untestable claims, specifically Known recursion fixtures terminate and preserve measure totals. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-052: Execute all tasks for Generate recursive motif subdivisions and hierarchical form under event budgets. Run relevant tests and native builds, demonstrate Known recursion fixtures terminate and preserve measure totals, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Fractal phrases, rerun acceptance Known recursion fixtures terminate and preserve measure totals, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-053 — Fibonacci and integer sequences

**Dependency:** MG-052. **Spec slug:** mg-053-fibonacci-and-integer-sequences. **Scope:** Map sequence values to durations, accents and scale degrees with musical constraints. **Acceptance:** Known sequence output and normalization tests.

```text
/speckit.specify MG-053 Fibonacci and integer sequences: Map sequence values to durations, accents and scale degrees with musical constraints. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Known sequence output and normalization tests. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-053: Resolve ambiguities in Fibonacci and integer sequences against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Known sequence output and normalization tests. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-053: Design Map sequence values to durations, accents and scale degrees with musical constraints using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Known sequence output and normalization tests. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-053: Check completeness of requirements for Fibonacci and integer sequences, especially Known sequence output and normalization tests; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-053: Produce ordered test-first tasks for Map sequence values to durations, accents and scale degrees with musical constraints; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Known sequence output and normalization tests. Map every task to requirement IDs.
/speckit.analyze MG-053: Cross-check spec, plan, checklist and tasks for Fibonacci and integer sequences; identify missing coverage, contract conflicts or untestable claims, specifically Known sequence output and normalization tests. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-053: Execute all tasks for Map sequence values to durations, accents and scale degrees with musical constraints. Run relevant tests and native builds, demonstrate Known sequence output and normalization tests, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Fibonacci and integer sequences, rerun acceptance Known sequence output and normalization tests, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-054 — Cellular automata

**Dependency:** MG-053. **Spec slug:** mg-054-cellular-automata. **Scope:** Implement elementary automata and Life mappings for rhythm and harmony. **Acceptance:** Known rules reproduce reference generations; bounded grid and mapping.

```text
/speckit.specify MG-054 Cellular automata: Implement elementary automata and Life mappings for rhythm and harmony. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Known rules reproduce reference generations; bounded grid and mapping. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-054: Resolve ambiguities in Cellular automata against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Known rules reproduce reference generations; bounded grid and mapping. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-054: Design Implement elementary automata and Life mappings for rhythm and harmony using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Known rules reproduce reference generations; bounded grid and mapping. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-054: Check completeness of requirements for Cellular automata, especially Known rules reproduce reference generations; bounded grid and mapping; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-054: Produce ordered test-first tasks for Implement elementary automata and Life mappings for rhythm and harmony; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Known rules reproduce reference generations; bounded grid and mapping. Map every task to requirement IDs.
/speckit.analyze MG-054: Cross-check spec, plan, checklist and tasks for Cellular automata; identify missing coverage, contract conflicts or untestable claims, specifically Known rules reproduce reference generations; bounded grid and mapping. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-054: Execute all tasks for Implement elementary automata and Life mappings for rhythm and harmony. Run relevant tests and native builds, demonstrate Known rules reproduce reference generations; bounded grid and mapping, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Cellular automata, rerun acceptance Known rules reproduce reference generations; bounded grid and mapping, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-055 — Chaotic attractors

**Dependency:** MG-054. **Spec slug:** mg-055-chaotic-attractors. **Scope:** Integrate Lorenz/Rossler and discrete maps with bounded numerical parameters. **Acceptance:** Finite trajectories, reproducible reference tolerances and safe note mapping.

```text
/speckit.specify MG-055 Chaotic attractors: Integrate Lorenz/Rossler and discrete maps with bounded numerical parameters. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Finite trajectories, reproducible reference tolerances and safe note mapping. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-055: Resolve ambiguities in Chaotic attractors against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Finite trajectories, reproducible reference tolerances and safe note mapping. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-055: Design Integrate Lorenz/Rossler and discrete maps with bounded numerical parameters using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Finite trajectories, reproducible reference tolerances and safe note mapping. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-055: Check completeness of requirements for Chaotic attractors, especially Finite trajectories, reproducible reference tolerances and safe note mapping; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-055: Produce ordered test-first tasks for Integrate Lorenz/Rossler and discrete maps with bounded numerical parameters; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Finite trajectories, reproducible reference tolerances and safe note mapping. Map every task to requirement IDs.
/speckit.analyze MG-055: Cross-check spec, plan, checklist and tasks for Chaotic attractors; identify missing coverage, contract conflicts or untestable claims, specifically Finite trajectories, reproducible reference tolerances and safe note mapping. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-055: Execute all tasks for Integrate Lorenz/Rossler and discrete maps with bounded numerical parameters. Run relevant tests and native builds, demonstrate Finite trajectories, reproducible reference tolerances and safe note mapping, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Chaotic attractors, rerun acceptance Finite trajectories, reproducible reference tolerances and safe note mapping, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-056 — L-system composition

**Dependency:** MG-055. **Spec slug:** mg-056-l-system-composition. **Scope:** Expand grammar into phrases and hierarchical sections under depth/event caps. **Acceptance:** Known grammar expansion and cap rejection.

```text
/speckit.specify MG-056 L-system composition: Expand grammar into phrases and hierarchical sections under depth/event caps. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Known grammar expansion and cap rejection. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-056: Resolve ambiguities in L-system composition against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Known grammar expansion and cap rejection. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-056: Design Expand grammar into phrases and hierarchical sections under depth/event caps using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Known grammar expansion and cap rejection. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-056: Check completeness of requirements for L-system composition, especially Known grammar expansion and cap rejection; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-056: Produce ordered test-first tasks for Expand grammar into phrases and hierarchical sections under depth/event caps; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Known grammar expansion and cap rejection. Map every task to requirement IDs.
/speckit.analyze MG-056: Cross-check spec, plan, checklist and tasks for L-system composition; identify missing coverage, contract conflicts or untestable claims, specifically Known grammar expansion and cap rejection. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-056: Execute all tasks for Expand grammar into phrases and hierarchical sections under depth/event caps. Run relevant tests and native builds, demonstrate Known grammar expansion and cap rejection, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for L-system composition, rerun acceptance Known grammar expansion and cap rejection, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-057 — Probability distributions

**Dependency:** MG-056. **Spec slug:** mg-057-probability-distributions. **Scope:** Weighted choices, distributions, repetition controls and constrained random walks. **Acceptance:** Statistical seeded tests and impossible-weight handling.

```text
/speckit.specify MG-057 Probability distributions: Weighted choices, distributions, repetition controls and constrained random walks. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Statistical seeded tests and impossible-weight handling. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-057: Resolve ambiguities in Probability distributions against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Statistical seeded tests and impossible-weight handling. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-057: Design Weighted choices, distributions, repetition controls and constrained random walks using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Statistical seeded tests and impossible-weight handling. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-057: Check completeness of requirements for Probability distributions, especially Statistical seeded tests and impossible-weight handling; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-057: Produce ordered test-first tasks for Weighted choices, distributions, repetition controls and constrained random walks; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Statistical seeded tests and impossible-weight handling. Map every task to requirement IDs.
/speckit.analyze MG-057: Cross-check spec, plan, checklist and tasks for Probability distributions; identify missing coverage, contract conflicts or untestable claims, specifically Statistical seeded tests and impossible-weight handling. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-057: Execute all tasks for Weighted choices, distributions, repetition controls and constrained random walks. Run relevant tests and native builds, demonstrate Statistical seeded tests and impossible-weight handling, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Probability distributions, rerun acceptance Statistical seeded tests and impossible-weight handling, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-058 — Ambience engine

**Dependency:** MG-057. **Spec slug:** mg-058-ambience-engine. **Scope:** Combine slow stochastic changes, drones, tonal textures and evolving patterns. **Acceptance:** Long composition has defined duration, no unbounded note density.

```text
/speckit.specify MG-058 Ambience engine: Combine slow stochastic changes, drones, tonal textures and evolving patterns. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Long composition has defined duration, no unbounded note density. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-058: Resolve ambiguities in Ambience engine against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Long composition has defined duration, no unbounded note density. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-058: Design Combine slow stochastic changes, drones, tonal textures and evolving patterns using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Long composition has defined duration, no unbounded note density. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-058: Check completeness of requirements for Ambience engine, especially Long composition has defined duration, no unbounded note density; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-058: Produce ordered test-first tasks for Combine slow stochastic changes, drones, tonal textures and evolving patterns; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Long composition has defined duration, no unbounded note density. Map every task to requirement IDs.
/speckit.analyze MG-058: Cross-check spec, plan, checklist and tasks for Ambience engine; identify missing coverage, contract conflicts or untestable claims, specifically Long composition has defined duration, no unbounded note density. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-058: Execute all tasks for Combine slow stochastic changes, drones, tonal textures and evolving patterns. Run relevant tests and native builds, demonstrate Long composition has defined duration, no unbounded note density, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Ambience engine, rerun acceptance Long composition has defined duration, no unbounded note density, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-059 — Algorithm catalog

**Dependency:** MG-058. **Spec slug:** mg-059-algorithm-catalog. **Scope:** Document at least 100 individually named and versioned generation strategies or meaningful variants with parameter contracts. **Acceptance:** Catalog validator proves 100 distinct runnable entries, each with fixture and provenance; no aliases counted.

```text
/speckit.specify MG-059 Algorithm catalog: Document at least 100 individually named and versioned generation strategies or meaningful variants with parameter contracts. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Catalog validator proves 100 distinct runnable entries, each with fixture and provenance; no aliases counted. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-059: Resolve ambiguities in Algorithm catalog against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Catalog validator proves 100 distinct runnable entries, each with fixture and provenance; no aliases counted. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-059: Design Document at least 100 individually named and versioned generation strategies or meaningful variants with parameter contracts using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Catalog validator proves 100 distinct runnable entries, each with fixture and provenance; no aliases counted. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-059: Check completeness of requirements for Algorithm catalog, especially Catalog validator proves 100 distinct runnable entries, each with fixture and provenance; no aliases counted; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-059: Produce ordered test-first tasks for Document at least 100 individually named and versioned generation strategies or meaningful variants with parameter contracts; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Catalog validator proves 100 distinct runnable entries, each with fixture and provenance; no aliases counted. Map every task to requirement IDs.
/speckit.analyze MG-059: Cross-check spec, plan, checklist and tasks for Algorithm catalog; identify missing coverage, contract conflicts or untestable claims, specifically Catalog validator proves 100 distinct runnable entries, each with fixture and provenance; no aliases counted. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-059: Execute all tasks for Document at least 100 individually named and versioned generation strategies or meaningful variants with parameter contracts. Run relevant tests and native builds, demonstrate Catalog validator proves 100 distinct runnable entries, each with fixture and provenance; no aliases counted, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Algorithm catalog, rerun acceptance Catalog validator proves 100 distinct runnable entries, each with fixture and provenance; no aliases counted, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-060 — Genre presets

**Dependency:** MG-059. **Spec slug:** mg-060-genre-presets. **Scope:** Provide original presets for trance, techno, ambient, synthwave, classical, cinematic, jazz, progressive rock, piano and experimental. **Acceptance:** All presets generate valid MIDI with documented style targets and no copied songs.

```text
/speckit.specify MG-060 Genre presets: Provide original presets for trance, techno, ambient, synthwave, classical, cinematic, jazz, progressive rock, piano and experimental. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: All presets generate valid MIDI with documented style targets and no copied songs. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-060: Resolve ambiguities in Genre presets against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: All presets generate valid MIDI with documented style targets and no copied songs. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-060: Design Provide original presets for trance, techno, ambient, synthwave, classical, cinematic, jazz, progressive rock, piano and experimental using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of All presets generate valid MIDI with documented style targets and no copied songs. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-060: Check completeness of requirements for Genre presets, especially All presets generate valid MIDI with documented style targets and no copied songs; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-060: Produce ordered test-first tasks for Provide original presets for trance, techno, ambient, synthwave, classical, cinematic, jazz, progressive rock, piano and experimental; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for All presets generate valid MIDI with documented style targets and no copied songs. Map every task to requirement IDs.
/speckit.analyze MG-060: Cross-check spec, plan, checklist and tasks for Genre presets; identify missing coverage, contract conflicts or untestable claims, specifically All presets generate valid MIDI with documented style targets and no copied songs. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-060: Execute all tasks for Provide original presets for trance, techno, ambient, synthwave, classical, cinematic, jazz, progressive rock, piano and experimental. Run relevant tests and native builds, demonstrate All presets generate valid MIDI with documented style targets and no copied songs, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Genre presets, rerun acceptance All presets generate valid MIDI with documented style targets and no copied songs, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

### Phase — AI planning and optional music models

#### MG-061 — Planner interface

**Dependency:** MG-060. **Spec slug:** mg-061-planner-interface. **Scope:** Define typed prompt-to-plan provider and validated structured JSON contract. **Acceptance:** Mock provider yields plan; malformed responses refused and bounded retries.

```text
/speckit.specify MG-061 Planner interface: Define typed prompt-to-plan provider and validated structured JSON contract. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Mock provider yields plan; malformed responses refused and bounded retries. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-061: Resolve ambiguities in Planner interface against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Mock provider yields plan; malformed responses refused and bounded retries. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-061: Design Define typed prompt-to-plan provider and validated structured JSON contract using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Mock provider yields plan; malformed responses refused and bounded retries. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-061: Check completeness of requirements for Planner interface, especially Mock provider yields plan; malformed responses refused and bounded retries; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-061: Produce ordered test-first tasks for Define typed prompt-to-plan provider and validated structured JSON contract; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Mock provider yields plan; malformed responses refused and bounded retries. Map every task to requirement IDs.
/speckit.analyze MG-061: Cross-check spec, plan, checklist and tasks for Planner interface; identify missing coverage, contract conflicts or untestable claims, specifically Mock provider yields plan; malformed responses refused and bounded retries. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-061: Execute all tasks for Define typed prompt-to-plan provider and validated structured JSON contract. Run relevant tests and native builds, demonstrate Mock provider yields plan; malformed responses refused and bounded retries, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Planner interface, rerun acceptance Mock provider yields plan; malformed responses refused and bounded retries, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-062 — Local LLM connection

**Dependency:** MG-061. **Spec slug:** mg-062-local-llm-connection. **Scope:** Implement optional Qt Network client to LM Studio OpenAI-compatible loopback endpoint with explicit user configuration. **Acceptance:** Mock server tests timeout, cancellation, schema failure and offline fallback.

```text
/speckit.specify MG-062 Local LLM connection: Implement optional Qt Network client to LM Studio OpenAI-compatible loopback endpoint with explicit user configuration. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Mock server tests timeout, cancellation, schema failure and offline fallback. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-062: Resolve ambiguities in Local LLM connection against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Mock server tests timeout, cancellation, schema failure and offline fallback. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-062: Design Implement optional Qt Network client to LM Studio OpenAI-compatible loopback endpoint with explicit user configuration using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Mock server tests timeout, cancellation, schema failure and offline fallback. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-062: Check completeness of requirements for Local LLM connection, especially Mock server tests timeout, cancellation, schema failure and offline fallback; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-062: Produce ordered test-first tasks for Implement optional Qt Network client to LM Studio OpenAI-compatible loopback endpoint with explicit user configuration; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Mock server tests timeout, cancellation, schema failure and offline fallback. Map every task to requirement IDs.
/speckit.analyze MG-062: Cross-check spec, plan, checklist and tasks for Local LLM connection; identify missing coverage, contract conflicts or untestable claims, specifically Mock server tests timeout, cancellation, schema failure and offline fallback. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-062: Execute all tasks for Implement optional Qt Network client to LM Studio OpenAI-compatible loopback endpoint with explicit user configuration. Run relevant tests and native builds, demonstrate Mock server tests timeout, cancellation, schema failure and offline fallback, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Local LLM connection, rerun acceptance Mock server tests timeout, cancellation, schema failure and offline fallback, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-063 — Qwen planning

**Dependency:** MG-062. **Spec slug:** mg-063-qwen-planning. **Scope:** Provide configurable Qwen-family local model profiles, context and model metadata; no hardwired version claims. **Acceptance:** Plan prompts validated against mock plus optional recorded real run.

```text
/speckit.specify MG-063 Qwen planning: Provide configurable Qwen-family local model profiles, context and model metadata; no hardwired version claims. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Plan prompts validated against mock plus optional recorded real run. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-063: Resolve ambiguities in Qwen planning against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Plan prompts validated against mock plus optional recorded real run. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-063: Design Provide configurable Qwen-family local model profiles, context and model metadata; no hardwired version claims using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Plan prompts validated against mock plus optional recorded real run. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-063: Check completeness of requirements for Qwen planning, especially Plan prompts validated against mock plus optional recorded real run; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-063: Produce ordered test-first tasks for Provide configurable Qwen-family local model profiles, context and model metadata; no hardwired version claims; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Plan prompts validated against mock plus optional recorded real run. Map every task to requirement IDs.
/speckit.analyze MG-063: Cross-check spec, plan, checklist and tasks for Qwen planning; identify missing coverage, contract conflicts or untestable claims, specifically Plan prompts validated against mock plus optional recorded real run. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-063: Execute all tasks for Provide configurable Qwen-family local model profiles, context and model metadata; no hardwired version claims. Run relevant tests and native builds, demonstrate Plan prompts validated against mock plus optional recorded real run, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Qwen planning, rerun acceptance Plan prompts validated against mock plus optional recorded real run, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-064 — Prompt compiler

**Dependency:** MG-063. **Spec slug:** mg-064-prompt-compiler. **Scope:** Translate genre, emotion, tempo, duration, instrumentation and creativity into structured constraints. **Acceptance:** Prompt fixtures preserve explicit choices and flag conflicting requests.

```text
/speckit.specify MG-064 Prompt compiler: Translate genre, emotion, tempo, duration, instrumentation and creativity into structured constraints. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Prompt fixtures preserve explicit choices and flag conflicting requests. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-064: Resolve ambiguities in Prompt compiler against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Prompt fixtures preserve explicit choices and flag conflicting requests. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-064: Design Translate genre, emotion, tempo, duration, instrumentation and creativity into structured constraints using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Prompt fixtures preserve explicit choices and flag conflicting requests. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-064: Check completeness of requirements for Prompt compiler, especially Prompt fixtures preserve explicit choices and flag conflicting requests; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-064: Produce ordered test-first tasks for Translate genre, emotion, tempo, duration, instrumentation and creativity into structured constraints; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Prompt fixtures preserve explicit choices and flag conflicting requests. Map every task to requirement IDs.
/speckit.analyze MG-064: Cross-check spec, plan, checklist and tasks for Prompt compiler; identify missing coverage, contract conflicts or untestable claims, specifically Prompt fixtures preserve explicit choices and flag conflicting requests. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-064: Execute all tasks for Translate genre, emotion, tempo, duration, instrumentation and creativity into structured constraints. Run relevant tests and native builds, demonstrate Prompt fixtures preserve explicit choices and flag conflicting requests, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Prompt compiler, rerun acceptance Prompt fixtures preserve explicit choices and flag conflicting requests, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-065 — Hierarchical composition planner

**Dependency:** MG-064. **Spec slug:** mg-065-hierarchical-composition-planner. **Scope:** Generate form, harmonic map, themes, section energy and track plans then phrase requests. **Acceptance:** Five-minute plan has exact duration within one measure and recurring motif references.

```text
/speckit.specify MG-065 Hierarchical composition planner: Generate form, harmonic map, themes, section energy and track plans then phrase requests. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Five-minute plan has exact duration within one measure and recurring motif references. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-065: Resolve ambiguities in Hierarchical composition planner against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Five-minute plan has exact duration within one measure and recurring motif references. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-065: Design Generate form, harmonic map, themes, section energy and track plans then phrase requests using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Five-minute plan has exact duration within one measure and recurring motif references. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-065: Check completeness of requirements for Hierarchical composition planner, especially Five-minute plan has exact duration within one measure and recurring motif references; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-065: Produce ordered test-first tasks for Generate form, harmonic map, themes, section energy and track plans then phrase requests; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Five-minute plan has exact duration within one measure and recurring motif references. Map every task to requirement IDs.
/speckit.analyze MG-065: Cross-check spec, plan, checklist and tasks for Hierarchical composition planner; identify missing coverage, contract conflicts or untestable claims, specifically Five-minute plan has exact duration within one measure and recurring motif references. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-065: Execute all tasks for Generate form, harmonic map, themes, section energy and track plans then phrase requests. Run relevant tests and native builds, demonstrate Five-minute plan has exact duration within one measure and recurring motif references, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Hierarchical composition planner, rerun acceptance Five-minute plan has exact duration within one measure and recurring motif references, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-066 — Phrase generation with LLM

**Dependency:** MG-065. **Spec slug:** mg-066-phrase-generation-with-llm. **Scope:** Request bounded structured notes or transformations rather than unchecked code. **Acceptance:** Validate pitches/ticks/roles and recover from invalid JSON without overwriting locked tracks.

```text
/speckit.specify MG-066 Phrase generation with LLM: Request bounded structured notes or transformations rather than unchecked code. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Validate pitches/ticks/roles and recover from invalid JSON without overwriting locked tracks. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-066: Resolve ambiguities in Phrase generation with LLM against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Validate pitches/ticks/roles and recover from invalid JSON without overwriting locked tracks. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-066: Design Request bounded structured notes or transformations rather than unchecked code using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Validate pitches/ticks/roles and recover from invalid JSON without overwriting locked tracks. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-066: Check completeness of requirements for Phrase generation with LLM, especially Validate pitches/ticks/roles and recover from invalid JSON without overwriting locked tracks; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-066: Produce ordered test-first tasks for Request bounded structured notes or transformations rather than unchecked code; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Validate pitches/ticks/roles and recover from invalid JSON without overwriting locked tracks. Map every task to requirement IDs.
/speckit.analyze MG-066: Cross-check spec, plan, checklist and tasks for Phrase generation with LLM; identify missing coverage, contract conflicts or untestable claims, specifically Validate pitches/ticks/roles and recover from invalid JSON without overwriting locked tracks. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-066: Execute all tasks for Request bounded structured notes or transformations rather than unchecked code. Run relevant tests and native builds, demonstrate Validate pitches/ticks/roles and recover from invalid JSON without overwriting locked tracks, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Phrase generation with LLM, rerun acceptance Validate pitches/ticks/roles and recover from invalid JSON without overwriting locked tracks, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-067 — AI critic

**Dependency:** MG-066. **Spec slug:** mg-067-ai-critic. **Scope:** Request explainable musical feedback and localized revision proposals. **Acceptance:** Critic output validated, score provenance retained and no critic opinion treated as fact.

```text
/speckit.specify MG-067 AI critic: Request explainable musical feedback and localized revision proposals. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Critic output validated, score provenance retained and no critic opinion treated as fact. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-067: Resolve ambiguities in AI critic against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Critic output validated, score provenance retained and no critic opinion treated as fact. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-067: Design Request explainable musical feedback and localized revision proposals using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Critic output validated, score provenance retained and no critic opinion treated as fact. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-067: Check completeness of requirements for AI critic, especially Critic output validated, score provenance retained and no critic opinion treated as fact; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-067: Produce ordered test-first tasks for Request explainable musical feedback and localized revision proposals; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Critic output validated, score provenance retained and no critic opinion treated as fact. Map every task to requirement IDs.
/speckit.analyze MG-067: Cross-check spec, plan, checklist and tasks for AI critic; identify missing coverage, contract conflicts or untestable claims, specifically Critic output validated, score provenance retained and no critic opinion treated as fact. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-067: Execute all tasks for Request explainable musical feedback and localized revision proposals. Run relevant tests and native builds, demonstrate Critic output validated, score provenance retained and no critic opinion treated as fact, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for AI critic, rerun acceptance Critic output validated, score provenance retained and no critic opinion treated as fact, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-068 — Model plugin protocol

**Dependency:** MG-067. **Spec slug:** mg-068-model-plugin-protocol. **Scope:** Define isolated optional worker protocol and capability/license manifest, version and resource negotiation. **Acceptance:** Mock worker handles crash, timeout and cancellation; no model required for core.

```text
/speckit.specify MG-068 Model plugin protocol: Define isolated optional worker protocol and capability/license manifest, version and resource negotiation. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Mock worker handles crash, timeout and cancellation; no model required for core. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-068: Resolve ambiguities in Model plugin protocol against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Mock worker handles crash, timeout and cancellation; no model required for core. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-068: Design Define isolated optional worker protocol and capability/license manifest, version and resource negotiation using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Mock worker handles crash, timeout and cancellation; no model required for core. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-068: Check completeness of requirements for Model plugin protocol, especially Mock worker handles crash, timeout and cancellation; no model required for core; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-068: Produce ordered test-first tasks for Define isolated optional worker protocol and capability/license manifest, version and resource negotiation; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Mock worker handles crash, timeout and cancellation; no model required for core. Map every task to requirement IDs.
/speckit.analyze MG-068: Cross-check spec, plan, checklist and tasks for Model plugin protocol; identify missing coverage, contract conflicts or untestable claims, specifically Mock worker handles crash, timeout and cancellation; no model required for core. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-068: Execute all tasks for Define isolated optional worker protocol and capability/license manifest, version and resource negotiation. Run relevant tests and native builds, demonstrate Mock worker handles crash, timeout and cancellation; no model required for core, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Model plugin protocol, rerun acceptance Mock worker handles crash, timeout and cancellation; no model required for core, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-069 — Symbolic tokenization

**Dependency:** MG-068. **Spec slug:** mg-069-symbolic-tokenization. **Scope:** Implement note/time/velocity/program token codecs and optional MidiTok interoperability bridge. **Acceptance:** Roundtrip fixtures and explicit lossy quantization report.

```text
/speckit.specify MG-069 Symbolic tokenization: Implement note/time/velocity/program token codecs and optional MidiTok interoperability bridge. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Roundtrip fixtures and explicit lossy quantization report. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-069: Resolve ambiguities in Symbolic tokenization against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Roundtrip fixtures and explicit lossy quantization report. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-069: Design Implement note/time/velocity/program token codecs and optional MidiTok interoperability bridge using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Roundtrip fixtures and explicit lossy quantization report. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-069: Check completeness of requirements for Symbolic tokenization, especially Roundtrip fixtures and explicit lossy quantization report; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-069: Produce ordered test-first tasks for Implement note/time/velocity/program token codecs and optional MidiTok interoperability bridge; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Roundtrip fixtures and explicit lossy quantization report. Map every task to requirement IDs.
/speckit.analyze MG-069: Cross-check spec, plan, checklist and tasks for Symbolic tokenization; identify missing coverage, contract conflicts or untestable claims, specifically Roundtrip fixtures and explicit lossy quantization report. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-069: Execute all tasks for Implement note/time/velocity/program token codecs and optional MidiTok interoperability bridge. Run relevant tests and native builds, demonstrate Roundtrip fixtures and explicit lossy quantization report, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Symbolic tokenization, rerun acceptance Roundtrip fixtures and explicit lossy quantization report, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-070 — Text2midi adapter

**Dependency:** MG-069. **Spec slug:** mg-070-text2midi-adapter. **Scope:** Research actual model API, license, training data terms and native inference feasibility; integrate only if approved. **Acceptance:** Mock contract passes; real model test recorded separately or explicit legal/tool blocker.

```text
/speckit.specify MG-070 Text2midi adapter: Research actual model API, license, training data terms and native inference feasibility; integrate only if approved. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Mock contract passes; real model test recorded separately or explicit legal/tool blocker. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-070: Resolve ambiguities in Text2midi adapter against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Mock contract passes; real model test recorded separately or explicit legal/tool blocker. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-070: Design Research actual model API, license, training data terms and native inference feasibility; integrate only if approved using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Mock contract passes; real model test recorded separately or explicit legal/tool blocker. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-070: Check completeness of requirements for Text2midi adapter, especially Mock contract passes; real model test recorded separately or explicit legal/tool blocker; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-070: Produce ordered test-first tasks for Research actual model API, license, training data terms and native inference feasibility; integrate only if approved; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Mock contract passes; real model test recorded separately or explicit legal/tool blocker. Map every task to requirement IDs.
/speckit.analyze MG-070: Cross-check spec, plan, checklist and tasks for Text2midi adapter; identify missing coverage, contract conflicts or untestable claims, specifically Mock contract passes; real model test recorded separately or explicit legal/tool blocker. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-070: Execute all tasks for Research actual model API, license, training data terms and native inference feasibility; integrate only if approved. Run relevant tests and native builds, demonstrate Mock contract passes; real model test recorded separately or explicit legal/tool blocker, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Text2midi adapter, rerun acceptance Mock contract passes; real model test recorded separately or explicit legal/tool blocker, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-071 — MIDI-LLM adapter

**Dependency:** MG-070. **Spec slug:** mg-071-midi-llm-adapter. **Scope:** Research text-to-MIDI Llama-derived model and tokenizer; integrate approved weights via optional backend. **Acceptance:** Mock and schema tests; real inference evidence or explicit blocker.

```text
/speckit.specify MG-071 MIDI-LLM adapter: Research text-to-MIDI Llama-derived model and tokenizer; integrate approved weights via optional backend. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Mock and schema tests; real inference evidence or explicit blocker. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-071: Resolve ambiguities in MIDI-LLM adapter against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Mock and schema tests; real inference evidence or explicit blocker. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-071: Design Research text-to-MIDI Llama-derived model and tokenizer; integrate approved weights via optional backend using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Mock and schema tests; real inference evidence or explicit blocker. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-071: Check completeness of requirements for MIDI-LLM adapter, especially Mock and schema tests; real inference evidence or explicit blocker; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-071: Produce ordered test-first tasks for Research text-to-MIDI Llama-derived model and tokenizer; integrate approved weights via optional backend; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Mock and schema tests; real inference evidence or explicit blocker. Map every task to requirement IDs.
/speckit.analyze MG-071: Cross-check spec, plan, checklist and tasks for MIDI-LLM adapter; identify missing coverage, contract conflicts or untestable claims, specifically Mock and schema tests; real inference evidence or explicit blocker. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-071: Execute all tasks for Research text-to-MIDI Llama-derived model and tokenizer; integrate approved weights via optional backend. Run relevant tests and native builds, demonstrate Mock and schema tests; real inference evidence or explicit blocker, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for MIDI-LLM adapter, rerun acceptance Mock and schema tests; real inference evidence or explicit blocker, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-072 — MIDI-GPT adapter

**Dependency:** MG-071. **Spec slug:** mg-072-midi-gpt-adapter. **Scope:** Support controllable track infilling only if applicable code and weights terms permit; noncommercial weights not default. **Acceptance:** Masked track stays locked elsewhere; restricted weights cannot be bundled.

```text
/speckit.specify MG-072 MIDI-GPT adapter: Support controllable track infilling only if applicable code and weights terms permit; noncommercial weights not default. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Masked track stays locked elsewhere; restricted weights cannot be bundled. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-072: Resolve ambiguities in MIDI-GPT adapter against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Masked track stays locked elsewhere; restricted weights cannot be bundled. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-072: Design Support controllable track infilling only if applicable code and weights terms permit; noncommercial weights not default using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Masked track stays locked elsewhere; restricted weights cannot be bundled. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-072: Check completeness of requirements for MIDI-GPT adapter, especially Masked track stays locked elsewhere; restricted weights cannot be bundled; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-072: Produce ordered test-first tasks for Support controllable track infilling only if applicable code and weights terms permit; noncommercial weights not default; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Masked track stays locked elsewhere; restricted weights cannot be bundled. Map every task to requirement IDs.
/speckit.analyze MG-072: Cross-check spec, plan, checklist and tasks for MIDI-GPT adapter; identify missing coverage, contract conflicts or untestable claims, specifically Masked track stays locked elsewhere; restricted weights cannot be bundled. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-072: Execute all tasks for Support controllable track infilling only if applicable code and weights terms permit; noncommercial weights not default. Run relevant tests and native builds, demonstrate Masked track stays locked elsewhere; restricted weights cannot be bundled, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for MIDI-GPT adapter, rerun acceptance Masked track stays locked elsewhere; restricted weights cannot be bundled, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-073 — Anticipatory transformer adapter

**Dependency:** MG-072. **Spec slug:** mg-073-anticipatory-transformer-adapter. **Scope:** Evaluate continuation/accompaniment model and training provenance; opt-in only if approved. **Acceptance:** Mock continuation respects time and conditioning; real evidence separate.

```text
/speckit.specify MG-073 Anticipatory transformer adapter: Evaluate continuation/accompaniment model and training provenance; opt-in only if approved. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Mock continuation respects time and conditioning; real evidence separate. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-073: Resolve ambiguities in Anticipatory transformer adapter against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Mock continuation respects time and conditioning; real evidence separate. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-073: Design Evaluate continuation/accompaniment model and training provenance; opt-in only if approved using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Mock continuation respects time and conditioning; real evidence separate. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-073: Check completeness of requirements for Anticipatory transformer adapter, especially Mock continuation respects time and conditioning; real evidence separate; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-073: Produce ordered test-first tasks for Evaluate continuation/accompaniment model and training provenance; opt-in only if approved; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Mock continuation respects time and conditioning; real evidence separate. Map every task to requirement IDs.
/speckit.analyze MG-073: Cross-check spec, plan, checklist and tasks for Anticipatory transformer adapter; identify missing coverage, contract conflicts or untestable claims, specifically Mock continuation respects time and conditioning; real evidence separate. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-073: Execute all tasks for Evaluate continuation/accompaniment model and training provenance; opt-in only if approved. Run relevant tests and native builds, demonstrate Mock continuation respects time and conditioning; real evidence separate, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Anticipatory transformer adapter, rerun acceptance Mock continuation respects time and conditioning; real evidence separate, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-074 — Magenta audio research

**Dependency:** MG-073. **Spec slug:** mg-074-magenta-audio-research. **Scope:** Evaluate optional MIDI-conditioned audio generation as non-core experimental integration, not a MIDI generator. **Acceptance:** Capability report and mock or approved real preview; no dependency on unapproved models.

```text
/speckit.specify MG-074 Magenta audio research: Evaluate optional MIDI-conditioned audio generation as non-core experimental integration, not a MIDI generator. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Capability report and mock or approved real preview; no dependency on unapproved models. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-074: Resolve ambiguities in Magenta audio research against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Capability report and mock or approved real preview; no dependency on unapproved models. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-074: Design Evaluate optional MIDI-conditioned audio generation as non-core experimental integration, not a MIDI generator using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Capability report and mock or approved real preview; no dependency on unapproved models. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-074: Check completeness of requirements for Magenta audio research, especially Capability report and mock or approved real preview; no dependency on unapproved models; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-074: Produce ordered test-first tasks for Evaluate optional MIDI-conditioned audio generation as non-core experimental integration, not a MIDI generator; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Capability report and mock or approved real preview; no dependency on unapproved models. Map every task to requirement IDs.
/speckit.analyze MG-074: Cross-check spec, plan, checklist and tasks for Magenta audio research; identify missing coverage, contract conflicts or untestable claims, specifically Capability report and mock or approved real preview; no dependency on unapproved models. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-074: Execute all tasks for Evaluate optional MIDI-conditioned audio generation as non-core experimental integration, not a MIDI generator. Run relevant tests and native builds, demonstrate Capability report and mock or approved real preview; no dependency on unapproved models, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Magenta audio research, rerun acceptance Capability report and mock or approved real preview; no dependency on unapproved models, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-075 — Native inference strategy

**Dependency:** MG-074. **Spec slug:** mg-075-native-inference-strategy. **Scope:** Evaluate ONNX Runtime or other approved native C++ backend against optional external Python sidecars; record RTX A6000 CUDA/CPU capabilities. **Acceptance:** Benchmarks distinguish installed backend from mock and CPU fallback; GUI/core remain native MSVC.

```text
/speckit.specify MG-075 Native inference strategy: Evaluate ONNX Runtime or other approved native C++ backend against optional external Python sidecars; record RTX A6000 CUDA/CPU capabilities. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Benchmarks distinguish installed backend from mock and CPU fallback; GUI/core remain native MSVC. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-075: Resolve ambiguities in Native inference strategy against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Benchmarks distinguish installed backend from mock and CPU fallback; GUI/core remain native MSVC. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-075: Design Evaluate ONNX Runtime or other approved native C++ backend against optional external Python sidecars; record RTX A6000 CUDA/CPU capabilities using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Benchmarks distinguish installed backend from mock and CPU fallback; GUI/core remain native MSVC. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-075: Check completeness of requirements for Native inference strategy, especially Benchmarks distinguish installed backend from mock and CPU fallback; GUI/core remain native MSVC; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-075: Produce ordered test-first tasks for Evaluate ONNX Runtime or other approved native C++ backend against optional external Python sidecars; record RTX A6000 CUDA/CPU capabilities; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Benchmarks distinguish installed backend from mock and CPU fallback; GUI/core remain native MSVC. Map every task to requirement IDs.
/speckit.analyze MG-075: Cross-check spec, plan, checklist and tasks for Native inference strategy; identify missing coverage, contract conflicts or untestable claims, specifically Benchmarks distinguish installed backend from mock and CPU fallback; GUI/core remain native MSVC. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-075: Execute all tasks for Evaluate ONNX Runtime or other approved native C++ backend against optional external Python sidecars; record RTX A6000 CUDA/CPU capabilities. Run relevant tests and native builds, demonstrate Benchmarks distinguish installed backend from mock and CPU fallback; GUI/core remain native MSVC, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Native inference strategy, rerun acceptance Benchmarks distinguish installed backend from mock and CPU fallback; GUI/core remain native MSVC, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-076 — Hybrid generation router

**Dependency:** MG-075. **Spec slug:** mg-076-hybrid-generation-router. **Scope:** Select and combine rule, procedural, neural and LLM generators per track with deterministic fallback. **Acceptance:** Offline generation succeeds without model; routing metadata records actual engine.

```text
/speckit.specify MG-076 Hybrid generation router: Select and combine rule, procedural, neural and LLM generators per track with deterministic fallback. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Offline generation succeeds without model; routing metadata records actual engine. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-076: Resolve ambiguities in Hybrid generation router against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Offline generation succeeds without model; routing metadata records actual engine. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-076: Design Select and combine rule, procedural, neural and LLM generators per track with deterministic fallback using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Offline generation succeeds without model; routing metadata records actual engine. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-076: Check completeness of requirements for Hybrid generation router, especially Offline generation succeeds without model; routing metadata records actual engine; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-076: Produce ordered test-first tasks for Select and combine rule, procedural, neural and LLM generators per track with deterministic fallback; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Offline generation succeeds without model; routing metadata records actual engine. Map every task to requirement IDs.
/speckit.analyze MG-076: Cross-check spec, plan, checklist and tasks for Hybrid generation router; identify missing coverage, contract conflicts or untestable claims, specifically Offline generation succeeds without model; routing metadata records actual engine. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-076: Execute all tasks for Select and combine rule, procedural, neural and LLM generators per track with deterministic fallback. Run relevant tests and native builds, demonstrate Offline generation succeeds without model; routing metadata records actual engine, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Hybrid generation router, rerun acceptance Offline generation succeeds without model; routing metadata records actual engine, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

### Phase — Evaluation, evolution and originality

#### MG-077 — Hard validation gate

**Dependency:** MG-076. **Spec slug:** mg-077-hard-validation-gate. **Scope:** Validate notes, duration, channels, playable ranges, required tracks and locks before scoring. **Acceptance:** Invalid candidates excluded with diagnostics; artistic exceptions configurable.

```text
/speckit.specify MG-077 Hard validation gate: Validate notes, duration, channels, playable ranges, required tracks and locks before scoring. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Invalid candidates excluded with diagnostics; artistic exceptions configurable. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-077: Resolve ambiguities in Hard validation gate against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Invalid candidates excluded with diagnostics; artistic exceptions configurable. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-077: Design Validate notes, duration, channels, playable ranges, required tracks and locks before scoring using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Invalid candidates excluded with diagnostics; artistic exceptions configurable. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-077: Check completeness of requirements for Hard validation gate, especially Invalid candidates excluded with diagnostics; artistic exceptions configurable; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-077: Produce ordered test-first tasks for Validate notes, duration, channels, playable ranges, required tracks and locks before scoring; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Invalid candidates excluded with diagnostics; artistic exceptions configurable. Map every task to requirement IDs.
/speckit.analyze MG-077: Cross-check spec, plan, checklist and tasks for Hard validation gate; identify missing coverage, contract conflicts or untestable claims, specifically Invalid candidates excluded with diagnostics; artistic exceptions configurable. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-077: Execute all tasks for Validate notes, duration, channels, playable ranges, required tracks and locks before scoring. Run relevant tests and native builds, demonstrate Invalid candidates excluded with diagnostics; artistic exceptions configurable, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Hard validation gate, rerun acceptance Invalid candidates excluded with diagnostics; artistic exceptions configurable, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-078 — Harmony metrics

**Dependency:** MG-077. **Spec slug:** mg-078-harmony-metrics. **Scope:** Measure scale/chord alignment, dissonance and cadence according to genre and intent. **Acceptance:** Synthetic consonant and intentionally dissonant fixtures yield interpretable results.

```text
/speckit.specify MG-078 Harmony metrics: Measure scale/chord alignment, dissonance and cadence according to genre and intent. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Synthetic consonant and intentionally dissonant fixtures yield interpretable results. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-078: Resolve ambiguities in Harmony metrics against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Synthetic consonant and intentionally dissonant fixtures yield interpretable results. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-078: Design Measure scale/chord alignment, dissonance and cadence according to genre and intent using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Synthetic consonant and intentionally dissonant fixtures yield interpretable results. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-078: Check completeness of requirements for Harmony metrics, especially Synthetic consonant and intentionally dissonant fixtures yield interpretable results; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-078: Produce ordered test-first tasks for Measure scale/chord alignment, dissonance and cadence according to genre and intent; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Synthetic consonant and intentionally dissonant fixtures yield interpretable results. Map every task to requirement IDs.
/speckit.analyze MG-078: Cross-check spec, plan, checklist and tasks for Harmony metrics; identify missing coverage, contract conflicts or untestable claims, specifically Synthetic consonant and intentionally dissonant fixtures yield interpretable results. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-078: Execute all tasks for Measure scale/chord alignment, dissonance and cadence according to genre and intent. Run relevant tests and native builds, demonstrate Synthetic consonant and intentionally dissonant fixtures yield interpretable results, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Harmony metrics, rerun acceptance Synthetic consonant and intentionally dissonant fixtures yield interpretable results, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-079 — Melody metrics

**Dependency:** MG-078. **Spec slug:** mg-079-melody-metrics. **Scope:** Score contour, motif recurrence, interval distribution and phrase development. **Acceptance:** Compare purposeful motif variants to random-note fixtures without claiming taste certainty.

```text
/speckit.specify MG-079 Melody metrics: Score contour, motif recurrence, interval distribution and phrase development. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Compare purposeful motif variants to random-note fixtures without claiming taste certainty. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-079: Resolve ambiguities in Melody metrics against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Compare purposeful motif variants to random-note fixtures without claiming taste certainty. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-079: Design Score contour, motif recurrence, interval distribution and phrase development using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Compare purposeful motif variants to random-note fixtures without claiming taste certainty. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-079: Check completeness of requirements for Melody metrics, especially Compare purposeful motif variants to random-note fixtures without claiming taste certainty; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-079: Produce ordered test-first tasks for Score contour, motif recurrence, interval distribution and phrase development; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Compare purposeful motif variants to random-note fixtures without claiming taste certainty. Map every task to requirement IDs.
/speckit.analyze MG-079: Cross-check spec, plan, checklist and tasks for Melody metrics; identify missing coverage, contract conflicts or untestable claims, specifically Compare purposeful motif variants to random-note fixtures without claiming taste certainty. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-079: Execute all tasks for Score contour, motif recurrence, interval distribution and phrase development. Run relevant tests and native builds, demonstrate Compare purposeful motif variants to random-note fixtures without claiming taste certainty, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Melody metrics, rerun acceptance Compare purposeful motif variants to random-note fixtures without claiming taste certainty, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-080 — Rhythm metrics

**Dependency:** MG-079. **Spec slug:** mg-080-rhythm-metrics. **Scope:** Measure syncopation, groove, rhythmic diversity, accents and meter coherence. **Acceptance:** Known rhythm examples and stable normalized scores.

```text
/speckit.specify MG-080 Rhythm metrics: Measure syncopation, groove, rhythmic diversity, accents and meter coherence. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Known rhythm examples and stable normalized scores. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-080: Resolve ambiguities in Rhythm metrics against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Known rhythm examples and stable normalized scores. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-080: Design Measure syncopation, groove, rhythmic diversity, accents and meter coherence using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Known rhythm examples and stable normalized scores. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-080: Check completeness of requirements for Rhythm metrics, especially Known rhythm examples and stable normalized scores; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-080: Produce ordered test-first tasks for Measure syncopation, groove, rhythmic diversity, accents and meter coherence; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Known rhythm examples and stable normalized scores. Map every task to requirement IDs.
/speckit.analyze MG-080: Cross-check spec, plan, checklist and tasks for Rhythm metrics; identify missing coverage, contract conflicts or untestable claims, specifically Known rhythm examples and stable normalized scores. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-080: Execute all tasks for Measure syncopation, groove, rhythmic diversity, accents and meter coherence. Run relevant tests and native builds, demonstrate Known rhythm examples and stable normalized scores, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Rhythm metrics, rerun acceptance Known rhythm examples and stable normalized scores, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-081 — Arrangement metrics

**Dependency:** MG-080. **Spec slug:** mg-081-arrangement-metrics. **Scope:** Measure density, register collisions, instrumentation, balance and section contrast. **Acceptance:** Overcrowded fixture penalized with explanations; deliberate dense music allowed.

```text
/speckit.specify MG-081 Arrangement metrics: Measure density, register collisions, instrumentation, balance and section contrast. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Overcrowded fixture penalized with explanations; deliberate dense music allowed. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-081: Resolve ambiguities in Arrangement metrics against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Overcrowded fixture penalized with explanations; deliberate dense music allowed. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-081: Design Measure density, register collisions, instrumentation, balance and section contrast using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Overcrowded fixture penalized with explanations; deliberate dense music allowed. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-081: Check completeness of requirements for Arrangement metrics, especially Overcrowded fixture penalized with explanations; deliberate dense music allowed; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-081: Produce ordered test-first tasks for Measure density, register collisions, instrumentation, balance and section contrast; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Overcrowded fixture penalized with explanations; deliberate dense music allowed. Map every task to requirement IDs.
/speckit.analyze MG-081: Cross-check spec, plan, checklist and tasks for Arrangement metrics; identify missing coverage, contract conflicts or untestable claims, specifically Overcrowded fixture penalized with explanations; deliberate dense music allowed. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-081: Execute all tasks for Measure density, register collisions, instrumentation, balance and section contrast. Run relevant tests and native builds, demonstrate Overcrowded fixture penalized with explanations; deliberate dense music allowed, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Arrangement metrics, rerun acceptance Overcrowded fixture penalized with explanations; deliberate dense music allowed, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-082 — Long-form metrics

**Dependency:** MG-081. **Spec slug:** mg-082-long-form-metrics. **Scope:** Measure repetition/variation, section transitions, tension, resolution and theme recurrence. **Acceptance:** Compare shuffled sections against coherent reference plans.

```text
/speckit.specify MG-082 Long-form metrics: Measure repetition/variation, section transitions, tension, resolution and theme recurrence. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Compare shuffled sections against coherent reference plans. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-082: Resolve ambiguities in Long-form metrics against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Compare shuffled sections against coherent reference plans. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-082: Design Measure repetition/variation, section transitions, tension, resolution and theme recurrence using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Compare shuffled sections against coherent reference plans. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-082: Check completeness of requirements for Long-form metrics, especially Compare shuffled sections against coherent reference plans; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-082: Produce ordered test-first tasks for Measure repetition/variation, section transitions, tension, resolution and theme recurrence; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Compare shuffled sections against coherent reference plans. Map every task to requirement IDs.
/speckit.analyze MG-082: Cross-check spec, plan, checklist and tasks for Long-form metrics; identify missing coverage, contract conflicts or untestable claims, specifically Compare shuffled sections against coherent reference plans. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-082: Execute all tasks for Measure repetition/variation, section transitions, tension, resolution and theme recurrence. Run relevant tests and native builds, demonstrate Compare shuffled sections against coherent reference plans, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Long-form metrics, rerun acceptance Compare shuffled sections against coherent reference plans, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-083 — Expression metrics

**Dependency:** MG-082. **Spec slug:** mg-083-expression-metrics. **Scope:** Analyze articulation, velocity, timing and dynamic arc. **Acceptance:** Flat and expressive fixtures distinguished; genre weights configurable.

```text
/speckit.specify MG-083 Expression metrics: Analyze articulation, velocity, timing and dynamic arc. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Flat and expressive fixtures distinguished; genre weights configurable. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-083: Resolve ambiguities in Expression metrics against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Flat and expressive fixtures distinguished; genre weights configurable. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-083: Design Analyze articulation, velocity, timing and dynamic arc using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Flat and expressive fixtures distinguished; genre weights configurable. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-083: Check completeness of requirements for Expression metrics, especially Flat and expressive fixtures distinguished; genre weights configurable; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-083: Produce ordered test-first tasks for Analyze articulation, velocity, timing and dynamic arc; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Flat and expressive fixtures distinguished; genre weights configurable. Map every task to requirement IDs.
/speckit.analyze MG-083: Cross-check spec, plan, checklist and tasks for Expression metrics; identify missing coverage, contract conflicts or untestable claims, specifically Flat and expressive fixtures distinguished; genre weights configurable. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-083: Execute all tasks for Analyze articulation, velocity, timing and dynamic arc. Run relevant tests and native builds, demonstrate Flat and expressive fixtures distinguished; genre weights configurable, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Expression metrics, rerun acceptance Flat and expressive fixtures distinguished; genre weights configurable, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-084 — Prompt adherence

**Dependency:** MG-083. **Spec slug:** mg-084-prompt-adherence. **Scope:** Compare requested key, tempo, genre, structure and instruments to actual result. **Acceptance:** Explicit constraint mismatch reported and hard requirements not hidden by score.

```text
/speckit.specify MG-084 Prompt adherence: Compare requested key, tempo, genre, structure and instruments to actual result. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Explicit constraint mismatch reported and hard requirements not hidden by score. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-084: Resolve ambiguities in Prompt adherence against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Explicit constraint mismatch reported and hard requirements not hidden by score. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-084: Design Compare requested key, tempo, genre, structure and instruments to actual result using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Explicit constraint mismatch reported and hard requirements not hidden by score. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-084: Check completeness of requirements for Prompt adherence, especially Explicit constraint mismatch reported and hard requirements not hidden by score; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-084: Produce ordered test-first tasks for Compare requested key, tempo, genre, structure and instruments to actual result; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Explicit constraint mismatch reported and hard requirements not hidden by score. Map every task to requirement IDs.
/speckit.analyze MG-084: Cross-check spec, plan, checklist and tasks for Prompt adherence; identify missing coverage, contract conflicts or untestable claims, specifically Explicit constraint mismatch reported and hard requirements not hidden by score. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-084: Execute all tasks for Compare requested key, tempo, genre, structure and instruments to actual result. Run relevant tests and native builds, demonstrate Explicit constraint mismatch reported and hard requirements not hidden by score, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Prompt adherence, rerun acceptance Explicit constraint mismatch reported and hard requirements not hidden by score, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-085 — Originality screening

**Dependency:** MG-084. **Spec slug:** mg-085-originality-screening. **Scope:** Compare interval/rhythm n-grams and transposition-tolerant fingerprints against approved reference corpus only. **Acceptance:** Synthetic copied motifs flagged; limitations and false positives documented; no legal guarantee.

```text
/speckit.specify MG-085 Originality screening: Compare interval/rhythm n-grams and transposition-tolerant fingerprints against approved reference corpus only. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Synthetic copied motifs flagged; limitations and false positives documented; no legal guarantee. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-085: Resolve ambiguities in Originality screening against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Synthetic copied motifs flagged; limitations and false positives documented; no legal guarantee. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-085: Design Compare interval/rhythm n-grams and transposition-tolerant fingerprints against approved reference corpus only using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Synthetic copied motifs flagged; limitations and false positives documented; no legal guarantee. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-085: Check completeness of requirements for Originality screening, especially Synthetic copied motifs flagged; limitations and false positives documented; no legal guarantee; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-085: Produce ordered test-first tasks for Compare interval/rhythm n-grams and transposition-tolerant fingerprints against approved reference corpus only; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Synthetic copied motifs flagged; limitations and false positives documented; no legal guarantee. Map every task to requirement IDs.
/speckit.analyze MG-085: Cross-check spec, plan, checklist and tasks for Originality screening; identify missing coverage, contract conflicts or untestable claims, specifically Synthetic copied motifs flagged; limitations and false positives documented; no legal guarantee. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-085: Execute all tasks for Compare interval/rhythm n-grams and transposition-tolerant fingerprints against approved reference corpus only. Run relevant tests and native builds, demonstrate Synthetic copied motifs flagged; limitations and false positives documented; no legal guarantee, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Originality screening, rerun acceptance Synthetic copied motifs flagged; limitations and false positives documented; no legal guarantee, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-086 — Composite quality scores

**Dependency:** MG-085. **Spec slug:** mg-086-composite-quality-scores. **Scope:** Implement at least 30 named metrics, per-genre weights, explanations and confidence/unknown states. **Acceptance:** Weights normalize, zero weights handled, missing metrics not silently scored zero.

```text
/speckit.specify MG-086 Composite quality scores: Implement at least 30 named metrics, per-genre weights, explanations and confidence/unknown states. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Weights normalize, zero weights handled, missing metrics not silently scored zero. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-086: Resolve ambiguities in Composite quality scores against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Weights normalize, zero weights handled, missing metrics not silently scored zero. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-086: Design Implement at least 30 named metrics, per-genre weights, explanations and confidence/unknown states using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Weights normalize, zero weights handled, missing metrics not silently scored zero. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-086: Check completeness of requirements for Composite quality scores, especially Weights normalize, zero weights handled, missing metrics not silently scored zero; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-086: Produce ordered test-first tasks for Implement at least 30 named metrics, per-genre weights, explanations and confidence/unknown states; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Weights normalize, zero weights handled, missing metrics not silently scored zero. Map every task to requirement IDs.
/speckit.analyze MG-086: Cross-check spec, plan, checklist and tasks for Composite quality scores; identify missing coverage, contract conflicts or untestable claims, specifically Weights normalize, zero weights handled, missing metrics not silently scored zero. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-086: Execute all tasks for Implement at least 30 named metrics, per-genre weights, explanations and confidence/unknown states. Run relevant tests and native builds, demonstrate Weights normalize, zero weights handled, missing metrics not silently scored zero, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Composite quality scores, rerun acceptance Weights normalize, zero weights handled, missing metrics not silently scored zero, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-087 — Batch candidates

**Dependency:** MG-086. **Spec slug:** mg-087-batch-candidates. **Scope:** Generate configurable populations including 100 candidates with seeds and bounded compute. **Acceptance:** Cancellation leaves valid partial outputs; repeat deterministic run matches.

```text
/speckit.specify MG-087 Batch candidates: Generate configurable populations including 100 candidates with seeds and bounded compute. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Cancellation leaves valid partial outputs; repeat deterministic run matches. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-087: Resolve ambiguities in Batch candidates against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Cancellation leaves valid partial outputs; repeat deterministic run matches. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-087: Design Generate configurable populations including 100 candidates with seeds and bounded compute using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Cancellation leaves valid partial outputs; repeat deterministic run matches. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-087: Check completeness of requirements for Batch candidates, especially Cancellation leaves valid partial outputs; repeat deterministic run matches; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-087: Produce ordered test-first tasks for Generate configurable populations including 100 candidates with seeds and bounded compute; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Cancellation leaves valid partial outputs; repeat deterministic run matches. Map every task to requirement IDs.
/speckit.analyze MG-087: Cross-check spec, plan, checklist and tasks for Batch candidates; identify missing coverage, contract conflicts or untestable claims, specifically Cancellation leaves valid partial outputs; repeat deterministic run matches. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-087: Execute all tasks for Generate configurable populations including 100 candidates with seeds and bounded compute. Run relevant tests and native builds, demonstrate Cancellation leaves valid partial outputs; repeat deterministic run matches, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Batch candidates, rerun acceptance Cancellation leaves valid partial outputs; repeat deterministic run matches, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-088 — Evolutionary selection

**Dependency:** MG-087. **Spec slug:** mg-088-evolutionary-selection. **Scope:** Implement rank/elitism/diversity selection with configurable population, generation and seed. **Acceptance:** Preserve elites and diversity on deterministic test landscape.

```text
/speckit.specify MG-088 Evolutionary selection: Implement rank/elitism/diversity selection with configurable population, generation and seed. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Preserve elites and diversity on deterministic test landscape. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-088: Resolve ambiguities in Evolutionary selection against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Preserve elites and diversity on deterministic test landscape. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-088: Design Implement rank/elitism/diversity selection with configurable population, generation and seed using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Preserve elites and diversity on deterministic test landscape. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-088: Check completeness of requirements for Evolutionary selection, especially Preserve elites and diversity on deterministic test landscape; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-088: Produce ordered test-first tasks for Implement rank/elitism/diversity selection with configurable population, generation and seed; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Preserve elites and diversity on deterministic test landscape. Map every task to requirement IDs.
/speckit.analyze MG-088: Cross-check spec, plan, checklist and tasks for Evolutionary selection; identify missing coverage, contract conflicts or untestable claims, specifically Preserve elites and diversity on deterministic test landscape. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-088: Execute all tasks for Implement rank/elitism/diversity selection with configurable population, generation and seed. Run relevant tests and native builds, demonstrate Preserve elites and diversity on deterministic test landscape, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Evolutionary selection, rerun acceptance Preserve elites and diversity on deterministic test landscape, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-089 — Musical mutation

**Dependency:** MG-088. **Spec slug:** mg-089-musical-mutation. **Scope:** Implement phrase, rhythm, chord, octave, arrangement and instrumentation mutation operators. **Acceptance:** Each mutation respects locks and constraints or rejects candidate.

```text
/speckit.specify MG-089 Musical mutation: Implement phrase, rhythm, chord, octave, arrangement and instrumentation mutation operators. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Each mutation respects locks and constraints or rejects candidate. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-089: Resolve ambiguities in Musical mutation against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Each mutation respects locks and constraints or rejects candidate. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-089: Design Implement phrase, rhythm, chord, octave, arrangement and instrumentation mutation operators using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Each mutation respects locks and constraints or rejects candidate. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-089: Check completeness of requirements for Musical mutation, especially Each mutation respects locks and constraints or rejects candidate; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-089: Produce ordered test-first tasks for Implement phrase, rhythm, chord, octave, arrangement and instrumentation mutation operators; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Each mutation respects locks and constraints or rejects candidate. Map every task to requirement IDs.
/speckit.analyze MG-089: Cross-check spec, plan, checklist and tasks for Musical mutation; identify missing coverage, contract conflicts or untestable claims, specifically Each mutation respects locks and constraints or rejects candidate. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-089: Execute all tasks for Implement phrase, rhythm, chord, octave, arrangement and instrumentation mutation operators. Run relevant tests and native builds, demonstrate Each mutation respects locks and constraints or rejects candidate, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Musical mutation, rerun acceptance Each mutation respects locks and constraints or rejects candidate, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-090 — Musical crossover

**Dependency:** MG-089. **Spec slug:** mg-090-musical-crossover. **Scope:** Combine compatible motifs/sections/tracks using explicit alignment and repair. **Acceptance:** No boundary corruption; crossover lineage and changes logged.

```text
/speckit.specify MG-090 Musical crossover: Combine compatible motifs/sections/tracks using explicit alignment and repair. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: No boundary corruption; crossover lineage and changes logged. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-090: Resolve ambiguities in Musical crossover against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: No boundary corruption; crossover lineage and changes logged. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-090: Design Combine compatible motifs/sections/tracks using explicit alignment and repair using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of No boundary corruption; crossover lineage and changes logged. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-090: Check completeness of requirements for Musical crossover, especially No boundary corruption; crossover lineage and changes logged; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-090: Produce ordered test-first tasks for Combine compatible motifs/sections/tracks using explicit alignment and repair; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for No boundary corruption; crossover lineage and changes logged. Map every task to requirement IDs.
/speckit.analyze MG-090: Cross-check spec, plan, checklist and tasks for Musical crossover; identify missing coverage, contract conflicts or untestable claims, specifically No boundary corruption; crossover lineage and changes logged. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-090: Execute all tasks for Combine compatible motifs/sections/tracks using explicit alignment and repair. Run relevant tests and native builds, demonstrate No boundary corruption; crossover lineage and changes logged, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Musical crossover, rerun acceptance No boundary corruption; crossover lineage and changes logged, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-091 — Refinement orchestration

**Dependency:** MG-090. **Spec slug:** mg-091-refinement-orchestration. **Scope:** Iteratively rank, mutate, regenerate and stop by budget or stagnation. **Acceptance:** Small run converges on known objective and reports no-improvement case.

```text
/speckit.specify MG-091 Refinement orchestration: Iteratively rank, mutate, regenerate and stop by budget or stagnation. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Small run converges on known objective and reports no-improvement case. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-091: Resolve ambiguities in Refinement orchestration against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Small run converges on known objective and reports no-improvement case. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-091: Design Iteratively rank, mutate, regenerate and stop by budget or stagnation using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Small run converges on known objective and reports no-improvement case. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-091: Check completeness of requirements for Refinement orchestration, especially Small run converges on known objective and reports no-improvement case; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-091: Produce ordered test-first tasks for Iteratively rank, mutate, regenerate and stop by budget or stagnation; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Small run converges on known objective and reports no-improvement case. Map every task to requirement IDs.
/speckit.analyze MG-091: Cross-check spec, plan, checklist and tasks for Refinement orchestration; identify missing coverage, contract conflicts or untestable claims, specifically Small run converges on known objective and reports no-improvement case. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-091: Execute all tasks for Iteratively rank, mutate, regenerate and stop by budget or stagnation. Run relevant tests and native builds, demonstrate Small run converges on known objective and reports no-improvement case, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Refinement orchestration, rerun acceptance Small run converges on known objective and reports no-improvement case, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-092 — Audio evaluation

**Dependency:** MG-091. **Spec slug:** mg-092-audio-evaluation. **Scope:** Render candidates with same approved instrument set; extract basic onset, loudness and clipping descriptors. **Acceptance:** Repeatable renderer tests and comparison metadata; no audio quality claim from metrics alone.

```text
/speckit.specify MG-092 Audio evaluation: Render candidates with same approved instrument set; extract basic onset, loudness and clipping descriptors. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Repeatable renderer tests and comparison metadata; no audio quality claim from metrics alone. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-092: Resolve ambiguities in Audio evaluation against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Repeatable renderer tests and comparison metadata; no audio quality claim from metrics alone. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-092: Design Render candidates with same approved instrument set; extract basic onset, loudness and clipping descriptors using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Repeatable renderer tests and comparison metadata; no audio quality claim from metrics alone. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-092: Check completeness of requirements for Audio evaluation, especially Repeatable renderer tests and comparison metadata; no audio quality claim from metrics alone; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-092: Produce ordered test-first tasks for Render candidates with same approved instrument set; extract basic onset, loudness and clipping descriptors; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Repeatable renderer tests and comparison metadata; no audio quality claim from metrics alone. Map every task to requirement IDs.
/speckit.analyze MG-092: Cross-check spec, plan, checklist and tasks for Audio evaluation; identify missing coverage, contract conflicts or untestable claims, specifically Repeatable renderer tests and comparison metadata; no audio quality claim from metrics alone. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-092: Execute all tasks for Render candidates with same approved instrument set; extract basic onset, loudness and clipping descriptors. Run relevant tests and native builds, demonstrate Repeatable renderer tests and comparison metadata; no audio quality claim from metrics alone, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Audio evaluation, rerun acceptance Repeatable renderer tests and comparison metadata; no audio quality claim from metrics alone, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-093 — Blind listening evaluation

**Dependency:** MG-092. **Spec slug:** mg-093-blind-listening-evaluation. **Scope:** Provide randomized A/B and preference capture with original fixtures and rubric. **Acceptance:** Hide engine identity, persist choices and export anonymized local results.

```text
/speckit.specify MG-093 Blind listening evaluation: Provide randomized A/B and preference capture with original fixtures and rubric. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Hide engine identity, persist choices and export anonymized local results. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-093: Resolve ambiguities in Blind listening evaluation against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Hide engine identity, persist choices and export anonymized local results. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-093: Design Provide randomized A/B and preference capture with original fixtures and rubric using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Hide engine identity, persist choices and export anonymized local results. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-093: Check completeness of requirements for Blind listening evaluation, especially Hide engine identity, persist choices and export anonymized local results; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-093: Produce ordered test-first tasks for Provide randomized A/B and preference capture with original fixtures and rubric; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Hide engine identity, persist choices and export anonymized local results. Map every task to requirement IDs.
/speckit.analyze MG-093: Cross-check spec, plan, checklist and tasks for Blind listening evaluation; identify missing coverage, contract conflicts or untestable claims, specifically Hide engine identity, persist choices and export anonymized local results. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-093: Execute all tasks for Provide randomized A/B and preference capture with original fixtures and rubric. Run relevant tests and native builds, demonstrate Hide engine identity, persist choices and export anonymized local results, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Blind listening evaluation, rerun acceptance Hide engine identity, persist choices and export anonymized local results, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-094 — Personal preference learning

**Dependency:** MG-093. **Spec slug:** mg-094-personal-preference-learning. **Scope:** Learn local ranking weights from user choices with reset/export and no external upload. **Acceptance:** Synthetic preferences alter ranking; reset restores baseline.

```text
/speckit.specify MG-094 Personal preference learning: Learn local ranking weights from user choices with reset/export and no external upload. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Synthetic preferences alter ranking; reset restores baseline. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-094: Resolve ambiguities in Personal preference learning against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Synthetic preferences alter ranking; reset restores baseline. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-094: Design Learn local ranking weights from user choices with reset/export and no external upload using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Synthetic preferences alter ranking; reset restores baseline. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-094: Check completeness of requirements for Personal preference learning, especially Synthetic preferences alter ranking; reset restores baseline; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-094: Produce ordered test-first tasks for Learn local ranking weights from user choices with reset/export and no external upload; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Synthetic preferences alter ranking; reset restores baseline. Map every task to requirement IDs.
/speckit.analyze MG-094: Cross-check spec, plan, checklist and tasks for Personal preference learning; identify missing coverage, contract conflicts or untestable claims, specifically Synthetic preferences alter ranking; reset restores baseline. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-094: Execute all tasks for Learn local ranking weights from user choices with reset/export and no external upload. Run relevant tests and native builds, demonstrate Synthetic preferences alter ranking; reset restores baseline, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Personal preference learning, rerun acceptance Synthetic preferences alter ranking; reset restores baseline, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-095 — Algorithm discovery lab

**Dependency:** MG-094. **Spec slug:** mg-095-algorithm-discovery-lab. **Scope:** Define AI-assisted proposal, implementation, fixture generation, batch audition, revision and promotion workflow. **Acceptance:** Example reviewed algorithm progresses through all gates; no runtime unchecked code execution.

```text
/speckit.specify MG-095 Algorithm discovery lab: Define AI-assisted proposal, implementation, fixture generation, batch audition, revision and promotion workflow. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Example reviewed algorithm progresses through all gates; no runtime unchecked code execution. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-095: Resolve ambiguities in Algorithm discovery lab against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Example reviewed algorithm progresses through all gates; no runtime unchecked code execution. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-095: Design Define AI-assisted proposal, implementation, fixture generation, batch audition, revision and promotion workflow using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Example reviewed algorithm progresses through all gates; no runtime unchecked code execution. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-095: Check completeness of requirements for Algorithm discovery lab, especially Example reviewed algorithm progresses through all gates; no runtime unchecked code execution; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-095: Produce ordered test-first tasks for Define AI-assisted proposal, implementation, fixture generation, batch audition, revision and promotion workflow; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Example reviewed algorithm progresses through all gates; no runtime unchecked code execution. Map every task to requirement IDs.
/speckit.analyze MG-095: Cross-check spec, plan, checklist and tasks for Algorithm discovery lab; identify missing coverage, contract conflicts or untestable claims, specifically Example reviewed algorithm progresses through all gates; no runtime unchecked code execution. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-095: Execute all tasks for Define AI-assisted proposal, implementation, fixture generation, batch audition, revision and promotion workflow. Run relevant tests and native builds, demonstrate Example reviewed algorithm progresses through all gates; no runtime unchecked code execution, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Algorithm discovery lab, rerun acceptance Example reviewed algorithm progresses through all gates; no runtime unchecked code execution, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-096 — Sandbox experimental generators

**Dependency:** MG-095. **Spec slug:** mg-096-sandbox-experimental-generators. **Scope:** Run untrusted experimental workers in isolated OS environment with no network, restricted files, time/memory caps. **Acceptance:** Adversarial fixtures denied access or process terminated; if isolation unavailable refuse execution.

```text
/speckit.specify MG-096 Sandbox experimental generators: Run untrusted experimental workers in isolated OS environment with no network, restricted files, time/memory caps. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Adversarial fixtures denied access or process terminated; if isolation unavailable refuse execution. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-096: Resolve ambiguities in Sandbox experimental generators against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Adversarial fixtures denied access or process terminated; if isolation unavailable refuse execution. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-096: Design Run untrusted experimental workers in isolated OS environment with no network, restricted files, time/memory caps using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Adversarial fixtures denied access or process terminated; if isolation unavailable refuse execution. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-096: Check completeness of requirements for Sandbox experimental generators, especially Adversarial fixtures denied access or process terminated; if isolation unavailable refuse execution; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-096: Produce ordered test-first tasks for Run untrusted experimental workers in isolated OS environment with no network, restricted files, time/memory caps; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Adversarial fixtures denied access or process terminated; if isolation unavailable refuse execution. Map every task to requirement IDs.
/speckit.analyze MG-096: Cross-check spec, plan, checklist and tasks for Sandbox experimental generators; identify missing coverage, contract conflicts or untestable claims, specifically Adversarial fixtures denied access or process terminated; if isolation unavailable refuse execution. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-096: Execute all tasks for Run untrusted experimental workers in isolated OS environment with no network, restricted files, time/memory caps. Run relevant tests and native builds, demonstrate Adversarial fixtures denied access or process terminated; if isolation unavailable refuse execution, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Sandbox experimental generators, rerun acceptance Adversarial fixtures denied access or process terminated; if isolation unavailable refuse execution, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

### Phase — Rendering, production and export

#### MG-097 — Synth preview abstraction

**Dependency:** MG-096. **Spec slug:** mg-097-synth-preview-abstraction. **Scope:** Define MIDI scheduling and sample renderer interface with original fallback oscillator. **Acceptance:** Offline preview plays or renders generated notes with deterministic sample timing.

```text
/speckit.specify MG-097 Synth preview abstraction: Define MIDI scheduling and sample renderer interface with original fallback oscillator. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Offline preview plays or renders generated notes with deterministic sample timing. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-097: Resolve ambiguities in Synth preview abstraction against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Offline preview plays or renders generated notes with deterministic sample timing. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-097: Design Define MIDI scheduling and sample renderer interface with original fallback oscillator using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Offline preview plays or renders generated notes with deterministic sample timing. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-097: Check completeness of requirements for Synth preview abstraction, especially Offline preview plays or renders generated notes with deterministic sample timing; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-097: Produce ordered test-first tasks for Define MIDI scheduling and sample renderer interface with original fallback oscillator; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Offline preview plays or renders generated notes with deterministic sample timing. Map every task to requirement IDs.
/speckit.analyze MG-097: Cross-check spec, plan, checklist and tasks for Synth preview abstraction; identify missing coverage, contract conflicts or untestable claims, specifically Offline preview plays or renders generated notes with deterministic sample timing. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-097: Execute all tasks for Define MIDI scheduling and sample renderer interface with original fallback oscillator. Run relevant tests and native builds, demonstrate Offline preview plays or renders generated notes with deterministic sample timing, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Synth preview abstraction, rerun acceptance Offline preview plays or renders generated notes with deterministic sample timing, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-098 — FluidSynth integration

**Dependency:** MG-097. **Spec slug:** mg-098-fluidsynth-integration. **Scope:** Evaluate license-compatible optional FluidSynth backend and separately licensed SoundFonts. **Acceptance:** Approved soundfont manifest, missing asset fallback and clean deploy audit.

```text
/speckit.specify MG-098 FluidSynth integration: Evaluate license-compatible optional FluidSynth backend and separately licensed SoundFonts. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Approved soundfont manifest, missing asset fallback and clean deploy audit. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-098: Resolve ambiguities in FluidSynth integration against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Approved soundfont manifest, missing asset fallback and clean deploy audit. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-098: Design Evaluate license-compatible optional FluidSynth backend and separately licensed SoundFonts using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Approved soundfont manifest, missing asset fallback and clean deploy audit. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-098: Check completeness of requirements for FluidSynth integration, especially Approved soundfont manifest, missing asset fallback and clean deploy audit; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-098: Produce ordered test-first tasks for Evaluate license-compatible optional FluidSynth backend and separately licensed SoundFonts; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Approved soundfont manifest, missing asset fallback and clean deploy audit. Map every task to requirement IDs.
/speckit.analyze MG-098: Cross-check spec, plan, checklist and tasks for FluidSynth integration; identify missing coverage, contract conflicts or untestable claims, specifically Approved soundfont manifest, missing asset fallback and clean deploy audit. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-098: Execute all tasks for Evaluate license-compatible optional FluidSynth backend and separately licensed SoundFonts. Run relevant tests and native builds, demonstrate Approved soundfont manifest, missing asset fallback and clean deploy audit, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for FluidSynth integration, rerun acceptance Approved soundfont manifest, missing asset fallback and clean deploy audit, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-099 — Qt audio playback

**Dependency:** MG-098. **Spec slug:** mg-099-qt-audio-playback. **Scope:** Implement Qt Multimedia or approved native backend for preview, seek, stop and loop. **Acceptance:** Transport tests and real device smoke separate; no stuck notes on stop.

```text
/speckit.specify MG-099 Qt audio playback: Implement Qt Multimedia or approved native backend for preview, seek, stop and loop. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Transport tests and real device smoke separate; no stuck notes on stop. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-099: Resolve ambiguities in Qt audio playback against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Transport tests and real device smoke separate; no stuck notes on stop. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-099: Design Implement Qt Multimedia or approved native backend for preview, seek, stop and loop using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Transport tests and real device smoke separate; no stuck notes on stop. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-099: Check completeness of requirements for Qt audio playback, especially Transport tests and real device smoke separate; no stuck notes on stop; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-099: Produce ordered test-first tasks for Implement Qt Multimedia or approved native backend for preview, seek, stop and loop; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Transport tests and real device smoke separate; no stuck notes on stop. Map every task to requirement IDs.
/speckit.analyze MG-099: Cross-check spec, plan, checklist and tasks for Qt audio playback; identify missing coverage, contract conflicts or untestable claims, specifically Transport tests and real device smoke separate; no stuck notes on stop. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-099: Execute all tasks for Implement Qt Multimedia or approved native backend for preview, seek, stop and loop. Run relevant tests and native builds, demonstrate Transport tests and real device smoke separate; no stuck notes on stop, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Qt audio playback, rerun acceptance Transport tests and real device smoke separate; no stuck notes on stop, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-100 — Offline WAV render

**Dependency:** MG-099. **Spec slug:** mg-100-offline-wav-render. **Scope:** Write bounded PCM WAV previews from MIDI with sample rate, tails and clipping checks. **Acceptance:** Independent WAV parse verifies duration and format.

```text
/speckit.specify MG-100 Offline WAV render: Write bounded PCM WAV previews from MIDI with sample rate, tails and clipping checks. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Independent WAV parse verifies duration and format. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-100: Resolve ambiguities in Offline WAV render against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Independent WAV parse verifies duration and format. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-100: Design Write bounded PCM WAV previews from MIDI with sample rate, tails and clipping checks using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Independent WAV parse verifies duration and format. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-100: Check completeness of requirements for Offline WAV render, especially Independent WAV parse verifies duration and format; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-100: Produce ordered test-first tasks for Write bounded PCM WAV previews from MIDI with sample rate, tails and clipping checks; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Independent WAV parse verifies duration and format. Map every task to requirement IDs.
/speckit.analyze MG-100: Cross-check spec, plan, checklist and tasks for Offline WAV render; identify missing coverage, contract conflicts or untestable claims, specifically Independent WAV parse verifies duration and format. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-100: Execute all tasks for Write bounded PCM WAV previews from MIDI with sample rate, tails and clipping checks. Run relevant tests and native builds, demonstrate Independent WAV parse verifies duration and format, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Offline WAV render, rerun acceptance Independent WAV parse verifies duration and format, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-101 — MIDI export package

**Dependency:** MG-100. **Spec slug:** mg-101-midi-export-package. **Scope:** Export type 1 full song, per-track MIDI and alternate variations plus JSON metadata. **Acceptance:** Independent import verifies synchronized tempo and timeline.

```text
/speckit.specify MG-101 MIDI export package: Export type 1 full song, per-track MIDI and alternate variations plus JSON metadata. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Independent import verifies synchronized tempo and timeline. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-101: Resolve ambiguities in MIDI export package against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Independent import verifies synchronized tempo and timeline. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-101: Design Export type 1 full song, per-track MIDI and alternate variations plus JSON metadata using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Independent import verifies synchronized tempo and timeline. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-101: Check completeness of requirements for MIDI export package, especially Independent import verifies synchronized tempo and timeline; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-101: Produce ordered test-first tasks for Export type 1 full song, per-track MIDI and alternate variations plus JSON metadata; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Independent import verifies synchronized tempo and timeline. Map every task to requirement IDs.
/speckit.analyze MG-101: Cross-check spec, plan, checklist and tasks for MIDI export package; identify missing coverage, contract conflicts or untestable claims, specifically Independent import verifies synchronized tempo and timeline. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-101: Execute all tasks for Export type 1 full song, per-track MIDI and alternate variations plus JSON metadata. Run relevant tests and native builds, demonstrate Independent import verifies synchronized tempo and timeline, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for MIDI export package, rerun acceptance Independent import verifies synchronized tempo and timeline, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-102 — MusicXML export

**Dependency:** MG-101. **Spec slug:** mg-102-musicxml-export. **Scope:** Implement notation-oriented MusicXML for supported notes, meter, key and parts; report unsupported expression. **Acceptance:** Validate XML schema and known score fixtures.

```text
/speckit.specify MG-102 MusicXML export: Implement notation-oriented MusicXML for supported notes, meter, key and parts; report unsupported expression. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Validate XML schema and known score fixtures. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-102: Resolve ambiguities in MusicXML export against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Validate XML schema and known score fixtures. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-102: Design Implement notation-oriented MusicXML for supported notes, meter, key and parts; report unsupported expression using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Validate XML schema and known score fixtures. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-102: Check completeness of requirements for MusicXML export, especially Validate XML schema and known score fixtures; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-102: Produce ordered test-first tasks for Implement notation-oriented MusicXML for supported notes, meter, key and parts; report unsupported expression; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Validate XML schema and known score fixtures. Map every task to requirement IDs.
/speckit.analyze MG-102: Cross-check spec, plan, checklist and tasks for MusicXML export; identify missing coverage, contract conflicts or untestable claims, specifically Validate XML schema and known score fixtures. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-102: Execute all tasks for Implement notation-oriented MusicXML for supported notes, meter, key and parts; report unsupported expression. Run relevant tests and native builds, demonstrate Validate XML schema and known score fixtures, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for MusicXML export, rerun acceptance Validate XML schema and known score fixtures, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-103 — Production bundle

**Dependency:** MG-102. **Spec slug:** mg-103-production-bundle. **Scope:** Export full_composition.mid, preview.wav, composition/chord/structure/settings/quality JSON, tracks, variations, score.musicxml. **Acceptance:** Manifest hashes and atomic export; partial failure does not overwrite project.

```text
/speckit.specify MG-103 Production bundle: Export full_composition.mid, preview.wav, composition/chord/structure/settings/quality JSON, tracks, variations, score.musicxml. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Manifest hashes and atomic export; partial failure does not overwrite project. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-103: Resolve ambiguities in Production bundle against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Manifest hashes and atomic export; partial failure does not overwrite project. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-103: Design Export full_composition.mid, preview.wav, composition/chord/structure/settings/quality JSON, tracks, variations, score.musicxml using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Manifest hashes and atomic export; partial failure does not overwrite project. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-103: Check completeness of requirements for Production bundle, especially Manifest hashes and atomic export; partial failure does not overwrite project; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-103: Produce ordered test-first tasks for Export full_composition.mid, preview.wav, composition/chord/structure/settings/quality JSON, tracks, variations, score.musicxml; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Manifest hashes and atomic export; partial failure does not overwrite project. Map every task to requirement IDs.
/speckit.analyze MG-103: Cross-check spec, plan, checklist and tasks for Production bundle; identify missing coverage, contract conflicts or untestable claims, specifically Manifest hashes and atomic export; partial failure does not overwrite project. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-103: Execute all tasks for Export full_composition.mid, preview.wav, composition/chord/structure/settings/quality JSON, tracks, variations, score.musicxml. Run relevant tests and native builds, demonstrate Manifest hashes and atomic export; partial failure does not overwrite project, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Production bundle, rerun acceptance Manifest hashes and atomic export; partial failure does not overwrite project, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-104 — DAW compatibility

**Dependency:** MG-103. **Spec slug:** mg-104-daw-compatibility. **Scope:** Test FL Studio, Ableton Live, Logic Pro, Cubase and REAPER import where installed; document manual platform checks. **Acceptance:** Automated independent parser plus actual DAW results only when observed; unavailable apps pending.

```text
/speckit.specify MG-104 DAW compatibility: Test FL Studio, Ableton Live, Logic Pro, Cubase and REAPER import where installed; document manual platform checks. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Automated independent parser plus actual DAW results only when observed; unavailable apps pending. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-104: Resolve ambiguities in DAW compatibility against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Automated independent parser plus actual DAW results only when observed; unavailable apps pending. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-104: Design Test FL Studio, Ableton Live, Logic Pro, Cubase and REAPER import where installed; document manual platform checks using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Automated independent parser plus actual DAW results only when observed; unavailable apps pending. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-104: Check completeness of requirements for DAW compatibility, especially Automated independent parser plus actual DAW results only when observed; unavailable apps pending; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-104: Produce ordered test-first tasks for Test FL Studio, Ableton Live, Logic Pro, Cubase and REAPER import where installed; document manual platform checks; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Automated independent parser plus actual DAW results only when observed; unavailable apps pending. Map every task to requirement IDs.
/speckit.analyze MG-104: Cross-check spec, plan, checklist and tasks for DAW compatibility; identify missing coverage, contract conflicts or untestable claims, specifically Automated independent parser plus actual DAW results only when observed; unavailable apps pending. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-104: Execute all tasks for Test FL Studio, Ableton Live, Logic Pro, Cubase and REAPER import where installed; document manual platform checks. Run relevant tests and native builds, demonstrate Automated independent parser plus actual DAW results only when observed; unavailable apps pending, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for DAW compatibility, rerun acceptance Automated independent parser plus actual DAW results only when observed; unavailable apps pending, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-105 — Batch export and library

**Dependency:** MG-104. **Spec slug:** mg-105-batch-export-and-library. **Scope:** Queue multiple candidates, name safely, index SQLite metadata, filter and audition. **Acceptance:** Concurrent jobs cancel/recover; no path traversal and duplicate IDs resolved.

```text
/speckit.specify MG-105 Batch export and library: Queue multiple candidates, name safely, index SQLite metadata, filter and audition. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Concurrent jobs cancel/recover; no path traversal and duplicate IDs resolved. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-105: Resolve ambiguities in Batch export and library against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Concurrent jobs cancel/recover; no path traversal and duplicate IDs resolved. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-105: Design Queue multiple candidates, name safely, index SQLite metadata, filter and audition using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Concurrent jobs cancel/recover; no path traversal and duplicate IDs resolved. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-105: Check completeness of requirements for Batch export and library, especially Concurrent jobs cancel/recover; no path traversal and duplicate IDs resolved; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-105: Produce ordered test-first tasks for Queue multiple candidates, name safely, index SQLite metadata, filter and audition; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Concurrent jobs cancel/recover; no path traversal and duplicate IDs resolved. Map every task to requirement IDs.
/speckit.analyze MG-105: Cross-check spec, plan, checklist and tasks for Batch export and library; identify missing coverage, contract conflicts or untestable claims, specifically Concurrent jobs cancel/recover; no path traversal and duplicate IDs resolved. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-105: Execute all tasks for Queue multiple candidates, name safely, index SQLite metadata, filter and audition. Run relevant tests and native builds, demonstrate Concurrent jobs cancel/recover; no path traversal and duplicate IDs resolved, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Batch export and library, rerun acceptance Concurrent jobs cancel/recover; no path traversal and duplicate IDs resolved, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-106 — Reproducibility manifest

**Dependency:** MG-105. **Spec slug:** mg-106-reproducibility-manifest. **Scope:** Record exact engine/model/version/seed/config, dependencies, score weights and lineage. **Acceptance:** Reproduce deterministic outputs; label neural nondeterminism and missing assets.

```text
/speckit.specify MG-106 Reproducibility manifest: Record exact engine/model/version/seed/config, dependencies, score weights and lineage. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Reproduce deterministic outputs; label neural nondeterminism and missing assets. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-106: Resolve ambiguities in Reproducibility manifest against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Reproduce deterministic outputs; label neural nondeterminism and missing assets. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-106: Design Record exact engine/model/version/seed/config, dependencies, score weights and lineage using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Reproduce deterministic outputs; label neural nondeterminism and missing assets. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-106: Check completeness of requirements for Reproducibility manifest, especially Reproduce deterministic outputs; label neural nondeterminism and missing assets; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-106: Produce ordered test-first tasks for Record exact engine/model/version/seed/config, dependencies, score weights and lineage; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Reproduce deterministic outputs; label neural nondeterminism and missing assets. Map every task to requirement IDs.
/speckit.analyze MG-106: Cross-check spec, plan, checklist and tasks for Reproducibility manifest; identify missing coverage, contract conflicts or untestable claims, specifically Reproduce deterministic outputs; label neural nondeterminism and missing assets. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-106: Execute all tasks for Record exact engine/model/version/seed/config, dependencies, score weights and lineage. Run relevant tests and native builds, demonstrate Reproduce deterministic outputs; label neural nondeterminism and missing assets, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Reproducibility manifest, rerun acceptance Reproduce deterministic outputs; label neural nondeterminism and missing assets, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

### Phase — Qt 6 native desktop studio

#### MG-107 — Application shell

**Dependency:** MG-106. **Spec slug:** mg-107-application-shell. **Scope:** Build Qt Widgets MainWindow with docks, menus, settings, theme and accessible controls. **Acceptance:** QtTest verifies launch, action routing and save/restore layout.

```text
/speckit.specify MG-107 Application shell: Build Qt Widgets MainWindow with docks, menus, settings, theme and accessible controls. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: QtTest verifies launch, action routing and save/restore layout. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-107: Resolve ambiguities in Application shell against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: QtTest verifies launch, action routing and save/restore layout. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-107: Design Build Qt Widgets MainWindow with docks, menus, settings, theme and accessible controls using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of QtTest verifies launch, action routing and save/restore layout. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-107: Check completeness of requirements for Application shell, especially QtTest verifies launch, action routing and save/restore layout; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-107: Produce ordered test-first tasks for Build Qt Widgets MainWindow with docks, menus, settings, theme and accessible controls; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for QtTest verifies launch, action routing and save/restore layout. Map every task to requirement IDs.
/speckit.analyze MG-107: Cross-check spec, plan, checklist and tasks for Application shell; identify missing coverage, contract conflicts or untestable claims, specifically QtTest verifies launch, action routing and save/restore layout. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-107: Execute all tasks for Build Qt Widgets MainWindow with docks, menus, settings, theme and accessible controls. Run relevant tests and native builds, demonstrate QtTest verifies launch, action routing and save/restore layout, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Application shell, rerun acceptance QtTest verifies launch, action routing and save/restore layout, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-108 — Composition wizard

**Dependency:** MG-107. **Spec slug:** mg-108-composition-wizard. **Scope:** Expose natural language prompt and editable genre/key/tempo/duration/complexity/creativity/instruments. **Acceptance:** User inputs validated; 4/4 bar estimate clearly approximate.

```text
/speckit.specify MG-108 Composition wizard: Expose natural language prompt and editable genre/key/tempo/duration/complexity/creativity/instruments. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: User inputs validated; 4/4 bar estimate clearly approximate. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-108: Resolve ambiguities in Composition wizard against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: User inputs validated; 4/4 bar estimate clearly approximate. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-108: Design Expose natural language prompt and editable genre/key/tempo/duration/complexity/creativity/instruments using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of User inputs validated; 4/4 bar estimate clearly approximate. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-108: Check completeness of requirements for Composition wizard, especially User inputs validated; 4/4 bar estimate clearly approximate; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-108: Produce ordered test-first tasks for Expose natural language prompt and editable genre/key/tempo/duration/complexity/creativity/instruments; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for User inputs validated; 4/4 bar estimate clearly approximate. Map every task to requirement IDs.
/speckit.analyze MG-108: Cross-check spec, plan, checklist and tasks for Composition wizard; identify missing coverage, contract conflicts or untestable claims, specifically User inputs validated; 4/4 bar estimate clearly approximate. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-108: Execute all tasks for Expose natural language prompt and editable genre/key/tempo/duration/complexity/creativity/instruments. Run relevant tests and native builds, demonstrate User inputs validated; 4/4 bar estimate clearly approximate, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Composition wizard, rerun acceptance User inputs validated; 4/4 bar estimate clearly approximate, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-109 — Arrangement timeline

**Dependency:** MG-108. **Spec slug:** mg-109-arrangement-timeline. **Scope:** Render sections, track clips and energy arc with zoom, selection and markers. **Acceptance:** QtTest verifies selection, scrolling and exact tick mapping.

```text
/speckit.specify MG-109 Arrangement timeline: Render sections, track clips and energy arc with zoom, selection and markers. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: QtTest verifies selection, scrolling and exact tick mapping. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-109: Resolve ambiguities in Arrangement timeline against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: QtTest verifies selection, scrolling and exact tick mapping. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-109: Design Render sections, track clips and energy arc with zoom, selection and markers using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of QtTest verifies selection, scrolling and exact tick mapping. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-109: Check completeness of requirements for Arrangement timeline, especially QtTest verifies selection, scrolling and exact tick mapping; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-109: Produce ordered test-first tasks for Render sections, track clips and energy arc with zoom, selection and markers; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for QtTest verifies selection, scrolling and exact tick mapping. Map every task to requirement IDs.
/speckit.analyze MG-109: Cross-check spec, plan, checklist and tasks for Arrangement timeline; identify missing coverage, contract conflicts or untestable claims, specifically QtTest verifies selection, scrolling and exact tick mapping. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-109: Execute all tasks for Render sections, track clips and energy arc with zoom, selection and markers. Run relevant tests and native builds, demonstrate QtTest verifies selection, scrolling and exact tick mapping, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Arrangement timeline, rerun acceptance QtTest verifies selection, scrolling and exact tick mapping, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-110 — Piano roll

**Dependency:** MG-109. **Spec slug:** mg-110-piano-roll. **Scope:** Implement note create/move/resize/delete, snap, velocity editing and undo. **Acceptance:** UI edits exact ticks and preserve locked notes; keyboard operation tested.

```text
/speckit.specify MG-110 Piano roll: Implement note create/move/resize/delete, snap, velocity editing and undo. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: UI edits exact ticks and preserve locked notes; keyboard operation tested. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-110: Resolve ambiguities in Piano roll against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: UI edits exact ticks and preserve locked notes; keyboard operation tested. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-110: Design Implement note create/move/resize/delete, snap, velocity editing and undo using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of UI edits exact ticks and preserve locked notes; keyboard operation tested. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-110: Check completeness of requirements for Piano roll, especially UI edits exact ticks and preserve locked notes; keyboard operation tested; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-110: Produce ordered test-first tasks for Implement note create/move/resize/delete, snap, velocity editing and undo; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for UI edits exact ticks and preserve locked notes; keyboard operation tested. Map every task to requirement IDs.
/speckit.analyze MG-110: Cross-check spec, plan, checklist and tasks for Piano roll; identify missing coverage, contract conflicts or untestable claims, specifically UI edits exact ticks and preserve locked notes; keyboard operation tested. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-110: Execute all tasks for Implement note create/move/resize/delete, snap, velocity editing and undo. Run relevant tests and native builds, demonstrate UI edits exact ticks and preserve locked notes; keyboard operation tested, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Piano roll, rerun acceptance UI edits exact ticks and preserve locked notes; keyboard operation tested, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-111 — Chord editor

**Dependency:** MG-110. **Spec slug:** mg-111-chord-editor. **Scope:** Show chord symbols and harmonic timeline; edit progression and inversions. **Acceptance:** Changes propagate only to authorized regeneration region.

```text
/speckit.specify MG-111 Chord editor: Show chord symbols and harmonic timeline; edit progression and inversions. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Changes propagate only to authorized regeneration region. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-111: Resolve ambiguities in Chord editor against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Changes propagate only to authorized regeneration region. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-111: Design Show chord symbols and harmonic timeline; edit progression and inversions using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Changes propagate only to authorized regeneration region. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-111: Check completeness of requirements for Chord editor, especially Changes propagate only to authorized regeneration region; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-111: Produce ordered test-first tasks for Show chord symbols and harmonic timeline; edit progression and inversions; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Changes propagate only to authorized regeneration region. Map every task to requirement IDs.
/speckit.analyze MG-111: Cross-check spec, plan, checklist and tasks for Chord editor; identify missing coverage, contract conflicts or untestable claims, specifically Changes propagate only to authorized regeneration region. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-111: Execute all tasks for Show chord symbols and harmonic timeline; edit progression and inversions. Run relevant tests and native builds, demonstrate Changes propagate only to authorized regeneration region, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Chord editor, rerun acceptance Changes propagate only to authorized regeneration region, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-112 — Track controls

**Dependency:** MG-111. **Spec slug:** mg-112-track-controls. **Scope:** Implement mute/solo, program, channel, range, lock and role. **Acceptance:** Playback and regeneration obey lock and mute semantics.

```text
/speckit.specify MG-112 Track controls: Implement mute/solo, program, channel, range, lock and role. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Playback and regeneration obey lock and mute semantics. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-112: Resolve ambiguities in Track controls against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Playback and regeneration obey lock and mute semantics. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-112: Design Implement mute/solo, program, channel, range, lock and role using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Playback and regeneration obey lock and mute semantics. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-112: Check completeness of requirements for Track controls, especially Playback and regeneration obey lock and mute semantics; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-112: Produce ordered test-first tasks for Implement mute/solo, program, channel, range, lock and role; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Playback and regeneration obey lock and mute semantics. Map every task to requirement IDs.
/speckit.analyze MG-112: Cross-check spec, plan, checklist and tasks for Track controls; identify missing coverage, contract conflicts or untestable claims, specifically Playback and regeneration obey lock and mute semantics. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-112: Execute all tasks for Implement mute/solo, program, channel, range, lock and role. Run relevant tests and native builds, demonstrate Playback and regeneration obey lock and mute semantics, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Track controls, rerun acceptance Playback and regeneration obey lock and mute semantics, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-113 — Selective regeneration

**Dependency:** MG-112. **Spec slug:** mg-113-selective-regeneration. **Scope:** Regenerate selected track/measure range with context and boundary repair. **Acceptance:** Four-bar test preserves byte-equivalent events outside selection and all locked tracks.

```text
/speckit.specify MG-113 Selective regeneration: Regenerate selected track/measure range with context and boundary repair. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Four-bar test preserves byte-equivalent events outside selection and all locked tracks. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-113: Resolve ambiguities in Selective regeneration against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Four-bar test preserves byte-equivalent events outside selection and all locked tracks. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-113: Design Regenerate selected track/measure range with context and boundary repair using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Four-bar test preserves byte-equivalent events outside selection and all locked tracks. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-113: Check completeness of requirements for Selective regeneration, especially Four-bar test preserves byte-equivalent events outside selection and all locked tracks; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-113: Produce ordered test-first tasks for Regenerate selected track/measure range with context and boundary repair; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Four-bar test preserves byte-equivalent events outside selection and all locked tracks. Map every task to requirement IDs.
/speckit.analyze MG-113: Cross-check spec, plan, checklist and tasks for Selective regeneration; identify missing coverage, contract conflicts or untestable claims, specifically Four-bar test preserves byte-equivalent events outside selection and all locked tracks. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-113: Execute all tasks for Regenerate selected track/measure range with context and boundary repair. Run relevant tests and native builds, demonstrate Four-bar test preserves byte-equivalent events outside selection and all locked tracks, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Selective regeneration, rerun acceptance Four-bar test preserves byte-equivalent events outside selection and all locked tracks, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-114 — Variation browser

**Dependency:** MG-113. **Spec slug:** mg-114-variation-browser. **Scope:** Compare candidate previews, scores, lineage and alternative melodies/bass/arrangements. **Acceptance:** Select variant without modifying source; undo and compare tests.

```text
/speckit.specify MG-114 Variation browser: Compare candidate previews, scores, lineage and alternative melodies/bass/arrangements. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Select variant without modifying source; undo and compare tests. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-114: Resolve ambiguities in Variation browser against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Select variant without modifying source; undo and compare tests. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-114: Design Compare candidate previews, scores, lineage and alternative melodies/bass/arrangements using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Select variant without modifying source; undo and compare tests. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-114: Check completeness of requirements for Variation browser, especially Select variant without modifying source; undo and compare tests; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-114: Produce ordered test-first tasks for Compare candidate previews, scores, lineage and alternative melodies/bass/arrangements; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Select variant without modifying source; undo and compare tests. Map every task to requirement IDs.
/speckit.analyze MG-114: Cross-check spec, plan, checklist and tasks for Variation browser; identify missing coverage, contract conflicts or untestable claims, specifically Select variant without modifying source; undo and compare tests. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-114: Execute all tasks for Compare candidate previews, scores, lineage and alternative melodies/bass/arrangements. Run relevant tests and native builds, demonstrate Select variant without modifying source; undo and compare tests, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Variation browser, rerun acceptance Select variant without modifying source; undo and compare tests, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-115 — Quality dashboard

**Dependency:** MG-114. **Spec slug:** mg-115-quality-dashboard. **Scope:** Show 30+ metrics, adjustable weights and explanations with warnings for missing data. **Acceptance:** Weight changes recompute ranking without altering notes.

```text
/speckit.specify MG-115 Quality dashboard: Show 30+ metrics, adjustable weights and explanations with warnings for missing data. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Weight changes recompute ranking without altering notes. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-115: Resolve ambiguities in Quality dashboard against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Weight changes recompute ranking without altering notes. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-115: Design Show 30+ metrics, adjustable weights and explanations with warnings for missing data using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Weight changes recompute ranking without altering notes. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-115: Check completeness of requirements for Quality dashboard, especially Weight changes recompute ranking without altering notes; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-115: Produce ordered test-first tasks for Show 30+ metrics, adjustable weights and explanations with warnings for missing data; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Weight changes recompute ranking without altering notes. Map every task to requirement IDs.
/speckit.analyze MG-115: Cross-check spec, plan, checklist and tasks for Quality dashboard; identify missing coverage, contract conflicts or untestable claims, specifically Weight changes recompute ranking without altering notes. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-115: Execute all tasks for Show 30+ metrics, adjustable weights and explanations with warnings for missing data. Run relevant tests and native builds, demonstrate Weight changes recompute ranking without altering notes, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Quality dashboard, rerun acceptance Weight changes recompute ranking without altering notes, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-116 — Job manager

**Dependency:** MG-115. **Spec slug:** mg-116-job-manager. **Scope:** Run long AI/evolution/render jobs off GUI thread with progress, cancel, timeout and retry. **Acceptance:** UI remains responsive; cancellation yields no corrupted state.

```text
/speckit.specify MG-116 Job manager: Run long AI/evolution/render jobs off GUI thread with progress, cancel, timeout and retry. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: UI remains responsive; cancellation yields no corrupted state. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-116: Resolve ambiguities in Job manager against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: UI remains responsive; cancellation yields no corrupted state. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-116: Design Run long AI/evolution/render jobs off GUI thread with progress, cancel, timeout and retry using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of UI remains responsive; cancellation yields no corrupted state. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-116: Check completeness of requirements for Job manager, especially UI remains responsive; cancellation yields no corrupted state; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-116: Produce ordered test-first tasks for Run long AI/evolution/render jobs off GUI thread with progress, cancel, timeout and retry; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for UI remains responsive; cancellation yields no corrupted state. Map every task to requirement IDs.
/speckit.analyze MG-116: Cross-check spec, plan, checklist and tasks for Job manager; identify missing coverage, contract conflicts or untestable claims, specifically UI remains responsive; cancellation yields no corrupted state. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-116: Execute all tasks for Run long AI/evolution/render jobs off GUI thread with progress, cancel, timeout and retry. Run relevant tests and native builds, demonstrate UI remains responsive; cancellation yields no corrupted state, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Job manager, rerun acceptance UI remains responsive; cancellation yields no corrupted state, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-117 — Model manager

**Dependency:** MG-116. **Spec slug:** mg-117-model-manager. **Scope:** Display available engines, endpoint/model settings, license warnings and resource limits. **Acceptance:** No automatic weight downloads or remote calls; unsupported model disabled.

```text
/speckit.specify MG-117 Model manager: Display available engines, endpoint/model settings, license warnings and resource limits. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: No automatic weight downloads or remote calls; unsupported model disabled. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-117: Resolve ambiguities in Model manager against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: No automatic weight downloads or remote calls; unsupported model disabled. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-117: Design Display available engines, endpoint/model settings, license warnings and resource limits using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of No automatic weight downloads or remote calls; unsupported model disabled. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-117: Check completeness of requirements for Model manager, especially No automatic weight downloads or remote calls; unsupported model disabled; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-117: Produce ordered test-first tasks for Display available engines, endpoint/model settings, license warnings and resource limits; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for No automatic weight downloads or remote calls; unsupported model disabled. Map every task to requirement IDs.
/speckit.analyze MG-117: Cross-check spec, plan, checklist and tasks for Model manager; identify missing coverage, contract conflicts or untestable claims, specifically No automatic weight downloads or remote calls; unsupported model disabled. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-117: Execute all tasks for Display available engines, endpoint/model settings, license warnings and resource limits. Run relevant tests and native builds, demonstrate No automatic weight downloads or remote calls; unsupported model disabled, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Model manager, rerun acceptance No automatic weight downloads or remote calls; unsupported model disabled, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-118 — Project library

**Dependency:** MG-117. **Spec slug:** mg-118-project-library. **Scope:** Search, sort, tag, favorite, audition and export compositions from SQLite. **Acceptance:** Large fixture query and migration tests; deletes require explicit confirmation.

```text
/speckit.specify MG-118 Project library: Search, sort, tag, favorite, audition and export compositions from SQLite. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Large fixture query and migration tests; deletes require explicit confirmation. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-118: Resolve ambiguities in Project library against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Large fixture query and migration tests; deletes require explicit confirmation. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-118: Design Search, sort, tag, favorite, audition and export compositions from SQLite using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Large fixture query and migration tests; deletes require explicit confirmation. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-118: Check completeness of requirements for Project library, especially Large fixture query and migration tests; deletes require explicit confirmation; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-118: Produce ordered test-first tasks for Search, sort, tag, favorite, audition and export compositions from SQLite; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Large fixture query and migration tests; deletes require explicit confirmation. Map every task to requirement IDs.
/speckit.analyze MG-118: Cross-check spec, plan, checklist and tasks for Project library; identify missing coverage, contract conflicts or untestable claims, specifically Large fixture query and migration tests; deletes require explicit confirmation. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-118: Execute all tasks for Search, sort, tag, favorite, audition and export compositions from SQLite. Run relevant tests and native builds, demonstrate Large fixture query and migration tests; deletes require explicit confirmation, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Project library, rerun acceptance Large fixture query and migration tests; deletes require explicit confirmation, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-119 — Accessibility and polish

**Dependency:** MG-118. **Spec slug:** mg-119-accessibility-and-polish. **Scope:** Keyboard navigation, accessible names, scaling, high contrast and reduced animation. **Acceptance:** Qt accessibility smoke and manual checklist recorded.

```text
/speckit.specify MG-119 Accessibility and polish: Keyboard navigation, accessible names, scaling, high contrast and reduced animation. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Qt accessibility smoke and manual checklist recorded. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-119: Resolve ambiguities in Accessibility and polish against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Qt accessibility smoke and manual checklist recorded. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-119: Design Keyboard navigation, accessible names, scaling, high contrast and reduced animation using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Qt accessibility smoke and manual checklist recorded. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-119: Check completeness of requirements for Accessibility and polish, especially Qt accessibility smoke and manual checklist recorded; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-119: Produce ordered test-first tasks for Keyboard navigation, accessible names, scaling, high contrast and reduced animation; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Qt accessibility smoke and manual checklist recorded. Map every task to requirement IDs.
/speckit.analyze MG-119: Cross-check spec, plan, checklist and tasks for Accessibility and polish; identify missing coverage, contract conflicts or untestable claims, specifically Qt accessibility smoke and manual checklist recorded. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-119: Execute all tasks for Keyboard navigation, accessible names, scaling, high contrast and reduced animation. Run relevant tests and native builds, demonstrate Qt accessibility smoke and manual checklist recorded, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Accessibility and polish, rerun acceptance Qt accessibility smoke and manual checklist recorded, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-120 — Extension SDK

**Dependency:** MG-119. **Spec slug:** mg-120-extension-sdk. **Scope:** Define versioned Qt plugin interface or isolated worker API, sample plugin, discovery and capability manifests. **Acceptance:** ABI/version mismatch safely refused; no arbitrary plugin auto-load.

```text
/speckit.specify MG-120 Extension SDK: Define versioned Qt plugin interface or isolated worker API, sample plugin, discovery and capability manifests. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: ABI/version mismatch safely refused; no arbitrary plugin auto-load. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-120: Resolve ambiguities in Extension SDK against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: ABI/version mismatch safely refused; no arbitrary plugin auto-load. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-120: Design Define versioned Qt plugin interface or isolated worker API, sample plugin, discovery and capability manifests using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of ABI/version mismatch safely refused; no arbitrary plugin auto-load. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-120: Check completeness of requirements for Extension SDK, especially ABI/version mismatch safely refused; no arbitrary plugin auto-load; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-120: Produce ordered test-first tasks for Define versioned Qt plugin interface or isolated worker API, sample plugin, discovery and capability manifests; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for ABI/version mismatch safely refused; no arbitrary plugin auto-load. Map every task to requirement IDs.
/speckit.analyze MG-120: Cross-check spec, plan, checklist and tasks for Extension SDK; identify missing coverage, contract conflicts or untestable claims, specifically ABI/version mismatch safely refused; no arbitrary plugin auto-load. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-120: Execute all tasks for Define versioned Qt plugin interface or isolated worker API, sample plugin, discovery and capability manifests. Run relevant tests and native builds, demonstrate ABI/version mismatch safely refused; no arbitrary plugin auto-load, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Extension SDK, rerun acceptance ABI/version mismatch safely refused; no arbitrary plugin auto-load, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-121 — Command line

**Dependency:** MG-120. **Spec slug:** mg-121-command-line. **Scope:** Generate, validate, analyze, render, export and batch from reproducible CLI config. **Acceptance:** Exit codes and headless integration tested; same core as GUI.

```text
/speckit.specify MG-121 Command line: Generate, validate, analyze, render, export and batch from reproducible CLI config. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Exit codes and headless integration tested; same core as GUI. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-121: Resolve ambiguities in Command line against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Exit codes and headless integration tested; same core as GUI. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-121: Design Generate, validate, analyze, render, export and batch from reproducible CLI config using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Exit codes and headless integration tested; same core as GUI. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-121: Check completeness of requirements for Command line, especially Exit codes and headless integration tested; same core as GUI; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-121: Produce ordered test-first tasks for Generate, validate, analyze, render, export and batch from reproducible CLI config; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Exit codes and headless integration tested; same core as GUI. Map every task to requirement IDs.
/speckit.analyze MG-121: Cross-check spec, plan, checklist and tasks for Command line; identify missing coverage, contract conflicts or untestable claims, specifically Exit codes and headless integration tested; same core as GUI. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-121: Execute all tasks for Generate, validate, analyze, render, export and batch from reproducible CLI config. Run relevant tests and native builds, demonstrate Exit codes and headless integration tested; same core as GUI, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Command line, rerun acceptance Exit codes and headless integration tested; same core as GUI, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-122 — Session resilience

**Dependency:** MG-121. **Spec slug:** mg-122-session-resilience. **Scope:** Implement autosave, undo/redo history, crash recovery and safe shutdown. **Acceptance:** Forced interruption recovery and invalid project handling.

```text
/speckit.specify MG-122 Session resilience: Implement autosave, undo/redo history, crash recovery and safe shutdown. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Forced interruption recovery and invalid project handling. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-122: Resolve ambiguities in Session resilience against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Forced interruption recovery and invalid project handling. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-122: Design Implement autosave, undo/redo history, crash recovery and safe shutdown using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Forced interruption recovery and invalid project handling. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-122: Check completeness of requirements for Session resilience, especially Forced interruption recovery and invalid project handling; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-122: Produce ordered test-first tasks for Implement autosave, undo/redo history, crash recovery and safe shutdown; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Forced interruption recovery and invalid project handling. Map every task to requirement IDs.
/speckit.analyze MG-122: Cross-check spec, plan, checklist and tasks for Session resilience; identify missing coverage, contract conflicts or untestable claims, specifically Forced interruption recovery and invalid project handling. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-122: Execute all tasks for Implement autosave, undo/redo history, crash recovery and safe shutdown. Run relevant tests and native builds, demonstrate Forced interruption recovery and invalid project handling, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Session resilience, rerun acceptance Forced interruption recovery and invalid project handling, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-123 — Windows deployment

**Dependency:** MG-122. **Spec slug:** mg-123-windows-deployment. **Scope:** Use windeployqt and CMake install/package; include required runtime/Qt plugins and third-party notices. **Acceptance:** Clean Windows VM launch without developer Qt path; package manifest verified.

```text
/speckit.specify MG-123 Windows deployment: Use windeployqt and CMake install/package; include required runtime/Qt plugins and third-party notices. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Clean Windows VM launch without developer Qt path; package manifest verified. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-123: Resolve ambiguities in Windows deployment against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Clean Windows VM launch without developer Qt path; package manifest verified. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-123: Design Use windeployqt and CMake install/package; include required runtime/Qt plugins and third-party notices using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Clean Windows VM launch without developer Qt path; package manifest verified. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-123: Check completeness of requirements for Windows deployment, especially Clean Windows VM launch without developer Qt path; package manifest verified; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-123: Produce ordered test-first tasks for Use windeployqt and CMake install/package; include required runtime/Qt plugins and third-party notices; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Clean Windows VM launch without developer Qt path; package manifest verified. Map every task to requirement IDs.
/speckit.analyze MG-123: Cross-check spec, plan, checklist and tasks for Windows deployment; identify missing coverage, contract conflicts or untestable claims, specifically Clean Windows VM launch without developer Qt path; package manifest verified. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-123: Execute all tasks for Use windeployqt and CMake install/package; include required runtime/Qt plugins and third-party notices. Run relevant tests and native builds, demonstrate Clean Windows VM launch without developer Qt path; package manifest verified, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Windows deployment, rerun acceptance Clean Windows VM launch without developer Qt path; package manifest verified, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-124 — Performance and memory

**Dependency:** MG-123. **Spec slug:** mg-124-performance-and-memory. **Scope:** Profile event generation, scoring, GUI drawing and large batches; set measured budgets. **Acceptance:** Publish p50/p95 and memory with machine configuration; no invented results.

```text
/speckit.specify MG-124 Performance and memory: Profile event generation, scoring, GUI drawing and large batches; set measured budgets. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Publish p50/p95 and memory with machine configuration; no invented results. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-124: Resolve ambiguities in Performance and memory against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Publish p50/p95 and memory with machine configuration; no invented results. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-124: Design Profile event generation, scoring, GUI drawing and large batches; set measured budgets using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Publish p50/p95 and memory with machine configuration; no invented results. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-124: Check completeness of requirements for Performance and memory, especially Publish p50/p95 and memory with machine configuration; no invented results; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-124: Produce ordered test-first tasks for Profile event generation, scoring, GUI drawing and large batches; set measured budgets; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Publish p50/p95 and memory with machine configuration; no invented results. Map every task to requirement IDs.
/speckit.analyze MG-124: Cross-check spec, plan, checklist and tasks for Performance and memory; identify missing coverage, contract conflicts or untestable claims, specifically Publish p50/p95 and memory with machine configuration; no invented results. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-124: Execute all tasks for Profile event generation, scoring, GUI drawing and large batches; set measured budgets. Run relevant tests and native builds, demonstrate Publish p50/p95 and memory with machine configuration; no invented results, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Performance and memory, rerun acceptance Publish p50/p95 and memory with machine configuration; no invented results, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-125 — Security and privacy

**Dependency:** MG-124. **Spec slug:** mg-125-security-and-privacy. **Scope:** Audit untrusted MIDI/JSON/plugin input, local endpoints, logs, secrets and file permissions. **Acceptance:** Fuzz and negative tests; no telemetry/network by default except explicit local model use.

```text
/speckit.specify MG-125 Security and privacy: Audit untrusted MIDI/JSON/plugin input, local endpoints, logs, secrets and file permissions. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Fuzz and negative tests; no telemetry/network by default except explicit local model use. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-125: Resolve ambiguities in Security and privacy against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Fuzz and negative tests; no telemetry/network by default except explicit local model use. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-125: Design Audit untrusted MIDI/JSON/plugin input, local endpoints, logs, secrets and file permissions using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Fuzz and negative tests; no telemetry/network by default except explicit local model use. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-125: Check completeness of requirements for Security and privacy, especially Fuzz and negative tests; no telemetry/network by default except explicit local model use; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-125: Produce ordered test-first tasks for Audit untrusted MIDI/JSON/plugin input, local endpoints, logs, secrets and file permissions; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Fuzz and negative tests; no telemetry/network by default except explicit local model use. Map every task to requirement IDs.
/speckit.analyze MG-125: Cross-check spec, plan, checklist and tasks for Security and privacy; identify missing coverage, contract conflicts or untestable claims, specifically Fuzz and negative tests; no telemetry/network by default except explicit local model use. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-125: Execute all tasks for Audit untrusted MIDI/JSON/plugin input, local endpoints, logs, secrets and file permissions. Run relevant tests and native builds, demonstrate Fuzz and negative tests; no telemetry/network by default except explicit local model use, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Security and privacy, rerun acceptance Fuzz and negative tests; no telemetry/network by default except explicit local model use, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-126 — User documentation

**Dependency:** MG-125. **Spec slug:** mg-126-user-documentation. **Scope:** Write concise README, build guide, tutorial, engine guide, troubleshooting and example projects. **Acceptance:** Fresh setup walkthrough and every feature claim linked to test/evidence.

```text
/speckit.specify MG-126 User documentation: Write concise README, build guide, tutorial, engine guide, troubleshooting and example projects. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Fresh setup walkthrough and every feature claim linked to test/evidence. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-126: Resolve ambiguities in User documentation against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Fresh setup walkthrough and every feature claim linked to test/evidence. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-126: Design Write concise README, build guide, tutorial, engine guide, troubleshooting and example projects using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Fresh setup walkthrough and every feature claim linked to test/evidence. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-126: Check completeness of requirements for User documentation, especially Fresh setup walkthrough and every feature claim linked to test/evidence; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-126: Produce ordered test-first tasks for Write concise README, build guide, tutorial, engine guide, troubleshooting and example projects; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Fresh setup walkthrough and every feature claim linked to test/evidence. Map every task to requirement IDs.
/speckit.analyze MG-126: Cross-check spec, plan, checklist and tasks for User documentation; identify missing coverage, contract conflicts or untestable claims, specifically Fresh setup walkthrough and every feature claim linked to test/evidence. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-126: Execute all tasks for Write concise README, build guide, tutorial, engine guide, troubleshooting and example projects. Run relevant tests and native builds, demonstrate Fresh setup walkthrough and every feature claim linked to test/evidence, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for User documentation, rerun acceptance Fresh setup walkthrough and every feature claim linked to test/evidence, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

### Phase — Integration and release

#### MG-127 — End-to-end algorithmic composition

**Dependency:** MG-126. **Spec slug:** mg-127-end-to-end-algorithmic-composition. **Scope:** Generate original five-minute multitrack progressive electronic song offline and export complete package. **Acceptance:** 128 BPM D minor 160 bars in 4/4 with seven requested roles; MIDI and audio validation, listening review pending if unavailable.

```text
/speckit.specify MG-127 End-to-end algorithmic composition: Generate original five-minute multitrack progressive electronic song offline and export complete package. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: 128 BPM D minor 160 bars in 4/4 with seven requested roles; MIDI and audio validation, listening review pending if unavailable. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-127: Resolve ambiguities in End-to-end algorithmic composition against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: 128 BPM D minor 160 bars in 4/4 with seven requested roles; MIDI and audio validation, listening review pending if unavailable. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-127: Design Generate original five-minute multitrack progressive electronic song offline and export complete package using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of 128 BPM D minor 160 bars in 4/4 with seven requested roles; MIDI and audio validation, listening review pending if unavailable. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-127: Check completeness of requirements for End-to-end algorithmic composition, especially 128 BPM D minor 160 bars in 4/4 with seven requested roles; MIDI and audio validation, listening review pending if unavailable; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-127: Produce ordered test-first tasks for Generate original five-minute multitrack progressive electronic song offline and export complete package; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for 128 BPM D minor 160 bars in 4/4 with seven requested roles; MIDI and audio validation, listening review pending if unavailable. Map every task to requirement IDs.
/speckit.analyze MG-127: Cross-check spec, plan, checklist and tasks for End-to-end algorithmic composition; identify missing coverage, contract conflicts or untestable claims, specifically 128 BPM D minor 160 bars in 4/4 with seven requested roles; MIDI and audio validation, listening review pending if unavailable. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-127: Execute all tasks for Generate original five-minute multitrack progressive electronic song offline and export complete package. Run relevant tests and native builds, demonstrate 128 BPM D minor 160 bars in 4/4 with seven requested roles; MIDI and audio validation, listening review pending if unavailable, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for End-to-end algorithmic composition, rerun acceptance 128 BPM D minor 160 bars in 4/4 with seven requested roles; MIDI and audio validation, listening review pending if unavailable, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-128 — End-to-end hybrid composition

**Dependency:** MG-127. **Spec slug:** mg-128-end-to-end-hybrid-composition. **Scope:** Run configured local planner plus approved optional neural backend, compare to algorithmic baseline. **Acceptance:** Actual model identity and runtime recorded; offline fallback validated; missing model remains blocked not claimed.

```text
/speckit.specify MG-128 End-to-end hybrid composition: Run configured local planner plus approved optional neural backend, compare to algorithmic baseline. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Actual model identity and runtime recorded; offline fallback validated; missing model remains blocked not claimed. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-128: Resolve ambiguities in End-to-end hybrid composition against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Actual model identity and runtime recorded; offline fallback validated; missing model remains blocked not claimed. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-128: Design Run configured local planner plus approved optional neural backend, compare to algorithmic baseline using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Actual model identity and runtime recorded; offline fallback validated; missing model remains blocked not claimed. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-128: Check completeness of requirements for End-to-end hybrid composition, especially Actual model identity and runtime recorded; offline fallback validated; missing model remains blocked not claimed; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-128: Produce ordered test-first tasks for Run configured local planner plus approved optional neural backend, compare to algorithmic baseline; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Actual model identity and runtime recorded; offline fallback validated; missing model remains blocked not claimed. Map every task to requirement IDs.
/speckit.analyze MG-128: Cross-check spec, plan, checklist and tasks for End-to-end hybrid composition; identify missing coverage, contract conflicts or untestable claims, specifically Actual model identity and runtime recorded; offline fallback validated; missing model remains blocked not claimed. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-128: Execute all tasks for Run configured local planner plus approved optional neural backend, compare to algorithmic baseline. Run relevant tests and native builds, demonstrate Actual model identity and runtime recorded; offline fallback validated; missing model remains blocked not claimed, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for End-to-end hybrid composition, rerun acceptance Actual model identity and runtime recorded; offline fallback validated; missing model remains blocked not claimed, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-129 — Overnight composition campaign

**Dependency:** MG-128. **Spec slug:** mg-129-overnight-composition-campaign. **Scope:** Run budgeted batch/evolution with checkpoints and resource limits on native Windows. **Acceptance:** Resume interrupted campaign; report wall time and measured GPU/CPU usage; no fabricated overnight execution.

```text
/speckit.specify MG-129 Overnight composition campaign: Run budgeted batch/evolution with checkpoints and resource limits on native Windows. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Resume interrupted campaign; report wall time and measured GPU/CPU usage; no fabricated overnight execution. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-129: Resolve ambiguities in Overnight composition campaign against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Resume interrupted campaign; report wall time and measured GPU/CPU usage; no fabricated overnight execution. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-129: Design Run budgeted batch/evolution with checkpoints and resource limits on native Windows using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Resume interrupted campaign; report wall time and measured GPU/CPU usage; no fabricated overnight execution. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-129: Check completeness of requirements for Overnight composition campaign, especially Resume interrupted campaign; report wall time and measured GPU/CPU usage; no fabricated overnight execution; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-129: Produce ordered test-first tasks for Run budgeted batch/evolution with checkpoints and resource limits on native Windows; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Resume interrupted campaign; report wall time and measured GPU/CPU usage; no fabricated overnight execution. Map every task to requirement IDs.
/speckit.analyze MG-129: Cross-check spec, plan, checklist and tasks for Overnight composition campaign; identify missing coverage, contract conflicts or untestable claims, specifically Resume interrupted campaign; report wall time and measured GPU/CPU usage; no fabricated overnight execution. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-129: Execute all tasks for Run budgeted batch/evolution with checkpoints and resource limits on native Windows. Run relevant tests and native builds, demonstrate Resume interrupted campaign; report wall time and measured GPU/CPU usage; no fabricated overnight execution, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Overnight composition campaign, rerun acceptance Resume interrupted campaign; report wall time and measured GPU/CPU usage; no fabricated overnight execution, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-130 — VisualCore and projectM bridge

**Dependency:** MG-129. **Spec slug:** mg-130-visualcore-and-projectm-bridge. **Scope:** Export MIDI-derived onset/tempo/energy event metadata and optional local audio preview integration; no mandatory external repo dependency. **Acceptance:** Versioned interchange fixture consumed by sample adapter; real VisualCore/projectM integration marked separately.

```text
/speckit.specify MG-130 VisualCore and projectM bridge: Export MIDI-derived onset/tempo/energy event metadata and optional local audio preview integration; no mandatory external repo dependency. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Versioned interchange fixture consumed by sample adapter; real VisualCore/projectM integration marked separately. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-130: Resolve ambiguities in VisualCore and projectM bridge against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Versioned interchange fixture consumed by sample adapter; real VisualCore/projectM integration marked separately. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-130: Design Export MIDI-derived onset/tempo/energy event metadata and optional local audio preview integration; no mandatory external repo dependency using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Versioned interchange fixture consumed by sample adapter; real VisualCore/projectM integration marked separately. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-130: Check completeness of requirements for VisualCore and projectM bridge, especially Versioned interchange fixture consumed by sample adapter; real VisualCore/projectM integration marked separately; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-130: Produce ordered test-first tasks for Export MIDI-derived onset/tempo/energy event metadata and optional local audio preview integration; no mandatory external repo dependency; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Versioned interchange fixture consumed by sample adapter; real VisualCore/projectM integration marked separately. Map every task to requirement IDs.
/speckit.analyze MG-130: Cross-check spec, plan, checklist and tasks for VisualCore and projectM bridge; identify missing coverage, contract conflicts or untestable claims, specifically Versioned interchange fixture consumed by sample adapter; real VisualCore/projectM integration marked separately. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-130: Execute all tasks for Export MIDI-derived onset/tempo/energy event metadata and optional local audio preview integration; no mandatory external repo dependency. Run relevant tests and native builds, demonstrate Versioned interchange fixture consumed by sample adapter; real VisualCore/projectM integration marked separately, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for VisualCore and projectM bridge, rerun acceptance Versioned interchange fixture consumed by sample adapter; real VisualCore/projectM integration marked separately, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-131 — Audiovisual production

**Dependency:** MG-130. **Spec slug:** mg-131-audiovisual-production. **Scope:** Provide optional local export workflow for generated MIDI, WAV and synchronized procedural visual metadata, research fractal animation bridge. **Acceptance:** Reference timestamp alignment and output manifest; no unverified video codec or integration claims.

```text
/speckit.specify MG-131 Audiovisual production: Provide optional local export workflow for generated MIDI, WAV and synchronized procedural visual metadata, research fractal animation bridge. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Reference timestamp alignment and output manifest; no unverified video codec or integration claims. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-131: Resolve ambiguities in Audiovisual production against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Reference timestamp alignment and output manifest; no unverified video codec or integration claims. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-131: Design Provide optional local export workflow for generated MIDI, WAV and synchronized procedural visual metadata, research fractal animation bridge using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Reference timestamp alignment and output manifest; no unverified video codec or integration claims. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-131: Check completeness of requirements for Audiovisual production, especially Reference timestamp alignment and output manifest; no unverified video codec or integration claims; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-131: Produce ordered test-first tasks for Provide optional local export workflow for generated MIDI, WAV and synchronized procedural visual metadata, research fractal animation bridge; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Reference timestamp alignment and output manifest; no unverified video codec or integration claims. Map every task to requirement IDs.
/speckit.analyze MG-131: Cross-check spec, plan, checklist and tasks for Audiovisual production; identify missing coverage, contract conflicts or untestable claims, specifically Reference timestamp alignment and output manifest; no unverified video codec or integration claims. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-131: Execute all tasks for Provide optional local export workflow for generated MIDI, WAV and synchronized procedural visual metadata, research fractal animation bridge. Run relevant tests and native builds, demonstrate Reference timestamp alignment and output manifest; no unverified video codec or integration claims, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Audiovisual production, rerun acceptance Reference timestamp alignment and output manifest; no unverified video codec or integration claims, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-132 — Cross-platform preparation

**Dependency:** MG-131. **Spec slug:** mg-132-cross-platform-preparation. **Scope:** Keep Qt and core portable while Windows MSVC is release target; document future macOS/Linux/iOS/iPadOS paths. **Acceptance:** No WSL/MinGW substituted for required Windows build; portability audit only.

```text
/speckit.specify MG-132 Cross-platform preparation: Keep Qt and core portable while Windows MSVC is release target; document future macOS/Linux/iOS/iPadOS paths. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: No WSL/MinGW substituted for required Windows build; portability audit only. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-132: Resolve ambiguities in Cross-platform preparation against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: No WSL/MinGW substituted for required Windows build; portability audit only. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-132: Design Keep Qt and core portable while Windows MSVC is release target; document future macOS/Linux/iOS/iPadOS paths using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of No WSL/MinGW substituted for required Windows build; portability audit only. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-132: Check completeness of requirements for Cross-platform preparation, especially No WSL/MinGW substituted for required Windows build; portability audit only; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-132: Produce ordered test-first tasks for Keep Qt and core portable while Windows MSVC is release target; document future macOS/Linux/iOS/iPadOS paths; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for No WSL/MinGW substituted for required Windows build; portability audit only. Map every task to requirement IDs.
/speckit.analyze MG-132: Cross-check spec, plan, checklist and tasks for Cross-platform preparation; identify missing coverage, contract conflicts or untestable claims, specifically No WSL/MinGW substituted for required Windows build; portability audit only. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-132: Execute all tasks for Keep Qt and core portable while Windows MSVC is release target; document future macOS/Linux/iOS/iPadOS paths. Run relevant tests and native builds, demonstrate No WSL/MinGW substituted for required Windows build; portability audit only, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Cross-platform preparation, rerun acceptance No WSL/MinGW substituted for required Windows build; portability audit only, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-133 — License release audit

**Dependency:** MG-132. **Spec slug:** mg-133-license-release-audit. **Scope:** Review actual source, dependencies, Qt LGPL/commercial obligations, model weights, datasets, SoundFonts and notices. **Acceptance:** SBOM and review register; hold distribution of unresolved components.

```text
/speckit.specify MG-133 License release audit: Review actual source, dependencies, Qt LGPL/commercial obligations, model weights, datasets, SoundFonts and notices. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: SBOM and review register; hold distribution of unresolved components. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-133: Resolve ambiguities in License release audit against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: SBOM and review register; hold distribution of unresolved components. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-133: Design Review actual source, dependencies, Qt LGPL/commercial obligations, model weights, datasets, SoundFonts and notices using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of SBOM and review register; hold distribution of unresolved components. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-133: Check completeness of requirements for License release audit, especially SBOM and review register; hold distribution of unresolved components; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-133: Produce ordered test-first tasks for Review actual source, dependencies, Qt LGPL/commercial obligations, model weights, datasets, SoundFonts and notices; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for SBOM and review register; hold distribution of unresolved components. Map every task to requirement IDs.
/speckit.analyze MG-133: Cross-check spec, plan, checklist and tasks for License release audit; identify missing coverage, contract conflicts or untestable claims, specifically SBOM and review register; hold distribution of unresolved components. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-133: Execute all tasks for Review actual source, dependencies, Qt LGPL/commercial obligations, model weights, datasets, SoundFonts and notices. Run relevant tests and native builds, demonstrate SBOM and review register; hold distribution of unresolved components, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for License release audit, rerun acceptance SBOM and review register; hold distribution of unresolved components, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-134 — Acceptance and regression

**Dependency:** MG-133. **Spec slug:** mg-134-acceptance-and-regression. **Scope:** Run all feature gates, clean configure/build/test, fuzz, package, user journeys and evidence reconciliation. **Acceptance:** Every mandatory feature passes or explicitly blocked with owner action; mocks never count as real hardware/model/DAW tests.

```text
/speckit.specify MG-134 Acceptance and regression: Run all feature gates, clean configure/build/test, fuzz, package, user journeys and evidence reconciliation. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Every mandatory feature passes or explicitly blocked with owner action; mocks never count as real hardware/model/DAW tests. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-134: Resolve ambiguities in Acceptance and regression against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Every mandatory feature passes or explicitly blocked with owner action; mocks never count as real hardware/model/DAW tests. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-134: Design Run all feature gates, clean configure/build/test, fuzz, package, user journeys and evidence reconciliation using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Every mandatory feature passes or explicitly blocked with owner action; mocks never count as real hardware/model/DAW tests. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-134: Check completeness of requirements for Acceptance and regression, especially Every mandatory feature passes or explicitly blocked with owner action; mocks never count as real hardware/model/DAW tests; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-134: Produce ordered test-first tasks for Run all feature gates, clean configure/build/test, fuzz, package, user journeys and evidence reconciliation; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Every mandatory feature passes or explicitly blocked with owner action; mocks never count as real hardware/model/DAW tests. Map every task to requirement IDs.
/speckit.analyze MG-134: Cross-check spec, plan, checklist and tasks for Acceptance and regression; identify missing coverage, contract conflicts or untestable claims, specifically Every mandatory feature passes or explicitly blocked with owner action; mocks never count as real hardware/model/DAW tests. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-134: Execute all tasks for Run all feature gates, clean configure/build/test, fuzz, package, user journeys and evidence reconciliation. Run relevant tests and native builds, demonstrate Every mandatory feature passes or explicitly blocked with owner action; mocks never count as real hardware/model/DAW tests, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Acceptance and regression, rerun acceptance Every mandatory feature passes or explicitly blocked with owner action; mocks never count as real hardware/model/DAW tests, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-135 — Release candidate

**Dependency:** MG-134. **Spec slug:** mg-135-release-candidate. **Scope:** Create reproducible release notes, versioned binaries if permitted, checksums and known limitations. **Acceptance:** Install on clean native Windows and run smoke; do not tag or publish without authorization.

```text
/speckit.specify MG-135 Release candidate: Create reproducible release notes, versioned binaries if permitted, checksums and known limitations. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Install on clean native Windows and run smoke; do not tag or publish without authorization. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-135: Resolve ambiguities in Release candidate against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: Install on clean native Windows and run smoke; do not tag or publish without authorization. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-135: Design Create reproducible release notes, versioned binaries if permitted, checksums and known limitations using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of Install on clean native Windows and run smoke; do not tag or publish without authorization. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-135: Check completeness of requirements for Release candidate, especially Install on clean native Windows and run smoke; do not tag or publish without authorization; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-135: Produce ordered test-first tasks for Create reproducible release notes, versioned binaries if permitted, checksums and known limitations; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for Install on clean native Windows and run smoke; do not tag or publish without authorization. Map every task to requirement IDs.
/speckit.analyze MG-135: Cross-check spec, plan, checklist and tasks for Release candidate; identify missing coverage, contract conflicts or untestable claims, specifically Install on clean native Windows and run smoke; do not tag or publish without authorization. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-135: Execute all tasks for Create reproducible release notes, versioned binaries if permitted, checksums and known limitations. Run relevant tests and native builds, demonstrate Install on clean native Windows and run smoke; do not tag or publish without authorization, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Release candidate, rerun acceptance Install on clean native Windows and run smoke; do not tag or publish without authorization, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

#### MG-136 — Final review and handoff

**Dependency:** MG-135. **Spec slug:** mg-136-final-review-and-handoff. **Scope:** Audit ledger, scope map, README, licenses and future backlog; report unresolved items and commands to resume. **Acceptance:** No missing IDs, dependencies or fake evidence; final commit and exact next action documented.

```text
/speckit.specify MG-136 Final review and handoff: Audit ledger, scope map, README, licenses and future backlog; report unresolved items and commands to resume. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: No missing IDs, dependencies or fake evidence; final commit and exact next action documented. Respect locks, offline operation, existing architecture, and applicable IP constraints.
/speckit.clarify MG-136: Resolve ambiguities in Final review and handoff against the product specification and prior contracts; address failure behavior, inputs, outputs, portability and measurable acceptance: No missing IDs, dependencies or fake evidence; final commit and exact next action documented. Record assumptions and blockers, never invent approvals.
/speckit.plan MG-136: Design Audit ledger, scope map, README, licenses and future backlog; report unresolved items and commands to resume using native C++20/MSVC, target-based CMake and Qt6 only at appropriate boundaries. Identify exact target/files/interfaces, data contracts, dependencies, risks, provenance, unit/integration/negative fixtures and verification of No missing IDs, dependencies or fake evidence; final commit and exact next action documented. Preserve prior gates and keep optional model workers isolated.
/speckit.checklist MG-136: Check completeness of requirements for Final review and handoff, especially No missing IDs, dependencies or fake evidence; final commit and exact next action documented; verify error paths, testability, user locks, reproducibility, resource bounds, licensing and evidence applicability; resolve gaps.
/speckit.tasks MG-136: Produce ordered test-first tasks for Audit ledger, scope map, README, licenses and future backlog; report unresolved items and commands to resume; include fixtures, implementation, integration, failure handling, docs, native builds and evidence for No missing IDs, dependencies or fake evidence; final commit and exact next action documented. Map every task to requirement IDs.
/speckit.analyze MG-136: Cross-check spec, plan, checklist and tasks for Final review and handoff; identify missing coverage, contract conflicts or untestable claims, specifically No missing IDs, dependencies or fake evidence; final commit and exact next action documented. Fix high-severity gaps and rerun before coding.
/speckit.implement MG-136: Execute all tasks for Audit ledger, scope map, README, licenses and future backlog; report unresolved items and commands to resume. Run relevant tests and native builds, demonstrate No missing IDs, dependencies or fake evidence; final commit and exact next action documented, preserve prior behavior, document limits, record raw evidence and update ledger only after passing the defined gate. If blocked, persist blocker and exact resume step.
```

**Post-implementation review:** independently inspect changes for Final review and handoff, rerun acceptance No missing IDs, dependencies or fake evidence; final commit and exact next action documented, compare source/fixture hashes and regression logs, use installed converge workflow if available, record real vs mock evidence separately, update scoped documentation and commit. No pass on missing or failed checks.

## 8. Release artifacts and quality acceptance

Example export:
```text
Composition_0001/
  full_composition.mid
  preview.wav
  composition.json
  chord_progression.json
  musical_structure.json
  generation_settings.json
  quality_report.json
  manifest.json
  tracks/{01_drums,02_bass,03_piano,04_lead,05_strings,06_pad,07_arpeggio}.mid
  variations/{alternative_melody,alternative_bass,alternative_arrangement}.mid
  score.musicxml
```
Verify independent MIDI parser, timing, tempo, track synchronization, note lifecycle, locks, exact section durations and export integrity. Test malformed files, impossible constraints, silent/empty tracks, resource caps, cancellation, corrupted saves, missing devices/models, and unavailable licensed assets. Quality campaign compares rule-only, hybrid, optional neural and evolution with identical prompts, fixed seeds where possible, consistent instruments and blind human preference if available. Publish distributions, latency, memory, GPU information and uncertainty rather than cherry-picked claims. Keep original example fixtures and explicit license provenance. No generated songs claimed until actual output exists.

## 9. Claude Code desktop configuration and operation

Open the local MidiGenesis checkout in Claude Code desktop, select a capable coding model and high reasoning effort when available; avoid assuming a particular subscription or feature. Enable local workspace edits and native developer shell, Git and approved GitHub access. Allow web research only for official specs, dependencies and historical literature, not arbitrary downloads or unsafe commands; any extra integrations must be explicitly authorized. Confirm repository and current branch before writing. Review commands with side effects, maintain clean worktrees, do not bypass permission controls. Use project-level CLAUDE.md generated by MG-001/005 to mirror constitution and this runbook. Never commit secrets, personal paths, model weights or unlicensed datasets. Use subagents for read-only research or scoped disjoint tasks; lead owns ledger, integration and evidence. If context resets, reload this document, constitution, ledger, current spec, git status and last logs; continue pending feature, not a new roadmap. Work through all 136 features without stopping merely at round boundaries, within actual session/tool limits; do not promise background execution or fake completion.

## 10. One-shot Claude prompt (copy everything inside the block into Claude Code desktop)

```text
You are the lead C++/Qt6 engineering agent for MidiGenesis. Open the existing local Coastrnaut/MidiGenesis checkout and read autocreator.md in full, the current README, LICENSE, CLAUDE.md if present, git status/history, and any existing .specify and .autonomy artifacts. Your task is to implement the entire 136-feature ledger in dependency order, not merely produce a plan. Preserve all design requirements and the existing MIT license.

Preflight native Windows x64: confirm Visual Studio MSVC, SDK, CMake, matching Qt6 MSVC ABI, Git, available disk and optional GPU/model capability. No WSL, MinGW or Python GUI. Use C++20, Qt6 Widgets/Core/Gui/Network/Multimedia/Sql/Test, CMake presets, CTest and QtTest. Check official pinned Spec Kit release and Claude integration; initialize safely in the existing repo if needed, inspect actual installed commands and invoke them in Claude Code. Run the constitution workflow with the principles in AutoCreator. Bootstrap only required scaffolding, then backfill the first features' true SpecKit artifacts. Create CLAUDE.md and an authoritative machine-readable .autonomy/ledger.json from every ID, all initially pending unless existing verified evidence proves otherwise.

For each next feature, set active feature and isolated spec slug; execute its exact specify, clarify, plan, checklist, tasks, analyze and implement prompts in AutoCreator. Resolve reversible questions using documented defaults, record assumptions, fix high-severity analysis gaps, build test-first and independently verify every acceptance criterion, native Debug/Release CMake/CTest when applicable, negative cases, license/provenance, and prior regression gates. Use converge if actually installed. Record raw commands, exit codes, logs, source revision, environment, fixture hashes and evidence. Do not fabricate tests, model use, listening, DAW imports, device measurements or package results. A mocked adapter is not a real model. Track optional external validation separately, and mark legal/tool/human blockers honestly. Continue independent feasible work when a blocker occurs; never mark unmet mandatory gates passed. Commit each completed feature and checkpoint, preserving user changes; no force pushes, destructive operations, publication or unapproved downloads. Respect branch protections and actual tool permissions.

Implement the local deterministic algorithmic engine first: canonical tick score, MIDI import/export, theory, composition, at least 100 real documented generator strategies, math, song arrangement, expression and seven-track five-minute reference composition. Then implement optional local LLM planning, symbolic adapters only after license review, hybrid routing, 30+ metrics, evolutionary generation, blind listening and local preference learning. Add isolated algorithm discovery, safe plugin SDK, Qt native studio, piano roll, selective regeneration, audio preview, MusicXML, complete MIDI production bundles, CLI, batch processing, SQLite library, optional VisualCore/projectM metadata bridge and reproducible Windows packaging. No servers, no telemetry, no mandatory GPU, no unapproved models/data/SoundFonts, no artist imitation. All model integrations optional and rights-checked; core works offline.

Use available agents only for disjoint scoped work; lead reviews, merges and serializes ledger updates. Continue through every feature without asking for routine design choices, but stop affected actions for genuine rights, permissions or destructive-operation blockers. When session context runs low, write checkpoint with exact next command and commit completed work; resume by reading ledger and current feature. Do not replace this specification with a shorter plan or silently omit features. Keep README concise and accurate. At completion reconcile all 136 IDs, list passed/blocked/failed and separate real vs mock results, document measured performance, known limitations, clean Windows build/package status, unresolved owner actions, git commits and exact next steps. Do not claim complete until evidence supports it. Begin now with repo preflight and the next uncompleted feature.
```
