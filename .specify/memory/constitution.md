# MidiGenesis Constitution

## Core Principles

### I. Native Toolchains (Windows of Record)

MidiGenesis MUST build natively on Windows x64 with C++20, MSVC, target-based CMake presets and Qt 6
(Core, Gui, Widgets, Network, Multimedia, Sql, Test) using a Qt distribution whose MSVC x64 ABI
matches the compiler. WSL, MinGW, Electron, cross-compilation or a Python GUI MUST NOT substitute for
the native build. Personal absolute paths and credentials MUST NOT be committed; toolchain discovery
uses vswhere, presets or `CMAKE_PREFIX_PATH`.

Linux x64 (GCC and Clang presets, Qt 6 for Linux, linux-ci) and macOS arm64 (Apple Clang presets, Qt 6 for
macOS, macos-ci) are development platforms: they MUST build and pass their CI, through platform seams that leave
Windows outputs byte-identical. Native Windows x64 remains the only platform for runs of record.

### II. Local-First, Offline, Deterministic Core

The composition core MUST work fully offline with no GPU, no model, no network and no audio device.
The core library MUST NOT link Qt GUI, AI runtimes or audio backends. Identical deterministic
configuration, seed and engine version MUST produce byte-identical canonical MIDI. Time is integer
ticks with explicit tempo and meter maps; random streams are seeded and substreamed per engine.
Provider-generated output may vary and MUST be labeled as nondeterministic.

### III. Modular Engines and Safe Optional Integrations

Generators, analysis, evolution, AI, audio, persistence, GUI, CLI and extensions are separate modules
with enforced dependency directions. Every model, plugin, SoundFont, dataset or external worker is
optional, disabled by default, isolated and gated by a recorded license and provenance review. No automatic downloads, telemetry or required servers. The studio offers AI generation first and falls back to offline: it MUST open zero outbound connections before the person accepts the offer, cloud consent MUST be recorded before a remote provider is contacted, the offline fallback is always announced (never silent), there is no automatic switch from one provider to another (only the person switches, with the new provider's consent) and uncertain requests are never resent automatically; reopening a project never contacts a provider by itself. Explicitly opted-in Claude HTTPS and user-approved compatible HTTPS providers, plus loopback HTTP, are permitted solely in the transport layer. TLS validation, allowlisted destinations, consent, secure credentials, data minimization, rate/cost budgets, cancellation and no hidden fallback are mandatory. No specialized neural music models, training or token-vocabulary modification in active scope. Generated or experimental code is never loaded automatically.

### IV. Verified MIDI Correctness

MIDI import, export and the canonical score MUST be verified by tests against independent parsing,
including malformed, truncated and adversarial inputs with bounded allocation. Track locks and
immutable regions apply across all engines and fail closed when constraints are impossible. Original
imports are never overwritten; saves and exports are atomic.

### V. Test-First, Evidence-Backed Delivery (NON-NEGOTIABLE)

Every change maps to a requirement, a test and recorded evidence. Tests are written before or with
the implementation and MUST fail without it. A feature passes only when its acceptance gate, prior
regressions, native Debug/Release build and CTest succeed, with raw command, exit code, log hash,
environment and source revision recorded in `.autonomy/`. Skipped tests, placeholders and mocks
MUST NOT count as passes for real capabilities; mocked adapters are never reported as real models.

### VI. Honest, Measurable Quality and No Unsupported Claims

Quality metrics are explained estimates, not aesthetic truth. Performance numbers are measured, never
invented. Human listening, DAW imports, real device playback, real model inference and clean-VM
installs are reported only when actually performed. There is no claim of originality guarantee
or copyright noninfringement. No artist imitation and no copied songs.

### VII. Provenance, Privacy and License Preservation

The existing MIT license for original code MUST be preserved. Third-party code, Qt LGPL obligations,
models, weights, datasets and assets are inventoried with license, version and source; unresolved
items are held from release. Personal preference data stays local. Logs MUST NOT contain secrets.

## Scope and Engineering Constraints

- The 610-feature cumulative AutoCreator ledger (29 Round 4 features MG-582..MG-610 in the active `docs/lab/engineering/autocreator.md`; the first 581 records preserved, earlier plans archived in `docs/lab/engineering/rounds/archive/`) is the authoritative scope. No silent scope
  reduction: features are implemented, or explicitly blocked with a recorded reason and owner action.
- Proposed layout: `src/{core,midi,theory,generators,analysis,evolution,ai,audio,storage,cli,gui,
  extensions}`, `include/midigenesis/`, `tests/`, `docs/`, `specs/`, `.autonomy/`.
- Resource bounds (event counts, recursion depth, file sizes, worker time and memory) are explicit
  and enforced with typed failures, not crashes.
- At least 250 distinct runnable generation strategies, at least 100 named metrics, 50 genre profiles, 100 form templates, MGL, MCP and optional Claude composition, and a seven-track
  five-minute reference composition fixture are product requirements.

## Studio 2.0 durable composition and human control

- One authoritative workspace service and revision transaction path for GUI, CLI, MCP, MGL and agents. Locks, scope and stale revision checks MUST precede every mutation. Persistent revision branching, compatible .mgproj import/export, project-directory storage and portable archive.
- Musical state, validated results, candidates, tasks, decisions and minimal provenance MUST survive restart independently of raw transcripts. Acknowledge saved only after durable transaction commit; periodic checkpoint, safe backup, tested crash recovery, and pause billable work on storage failure. Uncertain dispatched requests MUST NOT be silently retried.
- Guided, collaborative and autonomous modes; autonomous edits a draft with explicit promotion. Provider is selected per role, common consent/security/budget pipeline; reopening cannot trigger requests without explicit resume. Raw transcripts optional encrypted local, excluded from archives by default; no secrets in projects.
- Native Qt Widgets with switchable AI-first/pro workspaces; accelerated layered piano roll with software fallback, accessible noncolor cues and keyboard paths. Research-backed design and measured native acceptance; human judgments and physical/real-provider checks separate from automation.

## Development Workflow and Quality Gates

- One feature at a time in dependency order, each with a canonical `specs/NNN-mg-XXX-slug/`
  directory holding spec, plan, tasks and checklists produced through the installed Spec Kit
  workflow (specify, clarify, plan, checklist, tasks, analyze, implement; converge when installed).
- Reversible ambiguities are resolved with documented defaults and recorded assumptions; rights,
  permission and destructive-operation questions block the affected action only.
- Each gate: acceptance criteria, negative cases, regression of prior gates, Debug and Release
  build, CTest, documentation and license/security check. Three failed repair attempts make a
  blocker with truthful resume instructions.
- Commits are scoped per feature and include artifacts and evidence. No force pushes, destructive
  history operations, publication, tagging or unapproved downloads.

## Governance

This constitution supersedes conflicting practices. Amendments require a documented rationale, a
semantic version bump (MAJOR for principle removal or redefinition, MINOR for added or expanded
principles, PATCH for clarifications) and a review that dependent Spec Kit artifacts remain
consistent. Every plan MUST include a Constitution Check; violations need written justification in
the plan's complexity tracking. Runtime guidance for agents lives in `CLAUDE.md`; the execution
ledger lives in `.autonomy/ledger.json`.

Amendment 2.2.0 (2026-12-01): owner amendment for Round 4 (MG-585). Principle III no longer makes offline the
default; the studio offers AI generation first with the safeguards stated there (no outbound connection before
acceptance, cloud consent recorded, announced offline fallback, no automatic provider switch, no automatic resend of
uncertain requests). Principle II is unchanged: the composition core still works fully offline. Rationale: the owner
asked for an AI-first studio with a visible offline fallback. Verified by `mg_repo_check online-offer-docs` (CTest
`docs.online_offer_policy`) and the offline probe's `pre-acceptance` check.

Amendment 2.3.0 (2026-12-07): owner amendment for Round 7. Principle I adds Linux x64 and macOS arm64 as
development platforms with their own CI (linux-ci, macos-ci), built through platform seams that keep Windows outputs
byte-identical; native Windows x64 stays the only platform for runs of record. Rationale: the owner asked for all three
platforms building and green on CI before the MG-769 freeze (Linux reproduction Track B and the macOS evaluation).

**Version**: 2.3.0 | **Ratified**: 2026-11-29 | **Last Amended**: 2026-12-07
