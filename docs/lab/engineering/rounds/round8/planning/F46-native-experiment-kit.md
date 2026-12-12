# R8F46 planning note: reusable native experiment kit and release improvement

Status: static planning only (no MG ids yet, no builds, no runs). Branch round8/plan-f27-f06. Every paid path
(real_validation, key ring, share caps, operator contract) stays untouched until the paid window closes
(Sat 2026-12-12 23:59 EST) and X06; this note only inventories it.

## 1. Scope (from the plan handle)

Master plan §5 (5.1-5.5) and the R8F46 handle: implement KIT-01..06 over existing mg_evidence; absorb F29, F30,
F32 and F37 (plan §6.1 aliases); typed definitions over named native operations; explicit no-send and
authorization; provenance and recovery; independent checks and paired statistics; blind MIDI packets and recipe
decisions; separate research build and extended preset; all-attempt evidence and a versioned dev corpus.
No second runner, no workflow engine, DSL, GUI, daemon or scheduler, no duplicate research data model.

Exit: a new comparison by data only (no code, no rebuild); a new native operation when needed; strict schema;
actual MIDI and index; no-send, timeout and resume negatives; independent paired output; actual blind packet and
decision; new-experiment effort and build/gate impact measured.

Acceptance references (§6.2 "F46 acceptance references"):
- R8F29-AC01..06: definition (typed, duplicate/missing id fails), mode (zero transport or refusal under mock),
  environment (not_run/environment_mismatch before a call), schema (explicit migration or refusal), no docs read,
  redesign (successor mapped, old result unchanged).
- R8F30-AC01..06: native generation (fixed seed, invalid plan fails), loop failure (prior attempts kept), CLI
  boundary (real executable timeout/nonzero, no direct-call substitution), serialization parity, cancel during
  write, overhead (fewer layers/processes if achieved).
- R8F32-AC01..06: attempt lineage (retry not a new N), artifact integrity (tamper caught), privacy (sanitized
  view), atomicity (no phantom success), curated collection (labelled, not unbiased evidence), replay (no model call).
- R8F37-AC01..05: dev corpus deterministic and offline, planted regression caught, blind packet (key outside
  listener folder, ties/neither), promotion evidence level explicit, corpus drift as a separate version.

## 2. Current code inventory (file:line)

mg_evidence (tools/evidence, 110 .cpp; static lib mg_evidence_lib at tools/evidence/CMakeLists.txt:7, exe :130,
links mg_core and mg_ledger_lib at :127). Largest units: release.cpp 989, run.cpp 798, cards.cpp 757, bundle.cpp
735, op_lint.cpp 707, run_steps.cpp 702, tables.cpp 690, runall.cpp 682, runner_checks.cpp 674, lineage.cpp 640,
op_verbs.cpp 638, run_state.cpp 598, op_replay.cpp 592; 60 files under tools/evidence/entries (42 entries + support).

- Execution: run.cpp (entry run; secretLike at :114, holdsAbsolutePath at :146, removeTree at :222); runall.cpp
  (all entries; child through mg_evidence_poll exec with a 7200 s entry bound at :185 and :216); op.h:38
  kChildTimeout = 900 s for operator children.
- State and recovery: run_state.cpp (saveState :113, appendAttempt :119, writeDeviationsPrewrite :259, OValue
  :328 = Python value emulation); journal.cpp (pausePoint :23 and installPauseHook :57 for kill tests, read :112,
  append :163, rerun :234).
- Checks: runner_checks.cpp (checkEvidenceBuild :142-151 refuses a missing configuration folder under --bin-root;
  :185-193 registered runs use only the frozen folder; clean-room rule).
- Registration: experiments.cpp parses Markdown `## E<n>` headings with std::regex (:7, :32-37) and hashes the
  old scripts tree scripts/experiments (:57-93). Plan §5.3: replace with schema validation.
- Step emulation: run_steps.cpp (keepOutputs :174, missingKey :223), pyfmt.cpp 409 lines, pyvalue (OValue).
  Plan §5.3: retire after consumers are mapped.
- Scaffold: op_experiment.cpp (MG-959 port of studio.py op_new_experiment; Markdown prereg field list at :16-20,
  uses <regex> :10). Plan: reuse the concept as a tiny typed scaffold.
- Process boundary: tools/evidence/poll/poll_main.cpp 441 lines (mg_evidence_poll: real kill/restart, bounded
  child, also the E15 poller).
- Python still in use: scripts/experiments has 65 tracked files, 14,036 lines (thin run_experiment.py/studio.py
  wrappers plus oracles; F35 retires them).

Generation seam (what the first kit operations call)
- include/midigenesis/generators/math.h:99-114 GeneratorRegistry: add, setEnabled, declareSeedPolicy, info, list,
  run(id, StrategyInput, RandomStream, substreamById) and builtin(). StrategyInput at :66-75 (form, ctx, role,
  startBar, bars, low/high, params). StrategyInfo at :26-36 has id, name, version, category, roles, description,
  provenance, params, seedPolicy. There is no lifecycle/maturity or evidence-level field today.
- Example caller: src/ai/ai.cpp:761 (builtin().run with a named substream).

Paid and safety code the kit must reuse but not change now: see the F39 note (real_validation, key ring, budget,
consent, privacy, wire log).

## 3. Proposed design

3.1 Definitions (KIT-01). One strict JSON schema (`mg.kit.definition/1`), stored outside docs (canonical resource
folder from F07, e.g. resources/experiments/). Fields as in plan §5.1 (id, question, brief_set+version, seeds,
design unit/pairing, arms = operation id + version + params, checks, analysis method id, outputs,
requested_mode, requested_budget_usd). Unknown field, id or version => refusal. Paths are ids, never free paths.
A definition never grants authorization: mode and caps come from a separate authorization record (F39).

3.2 Operations (KIT-02). A small native registry of versioned operation ids, each a plain C++ function with typed
input and output:
- `generate_strategy/1`: thin adapter over GeneratorRegistry::builtin().run (no second registry).
- `generate_song/1` (existing full composition or recipe), `regenerate_scoped/1` (F14/F15),
  `arrange_source/1` (F17), `export_smf/1` (F11), `evaluate_events/1` (independent reader, F11/F13).
- Baseline and candidate use the same interface. Real CLI and kill boundaries stay where a test needs them.

3.3 Records (KIT-03, absorbs F32). Reuse mg_evidence manifest, journal and index.csv. Add only: attempt (id,
parent, unit, arm, seed, build/version, status, cost known/uncertain, reason), artifact (path, size, sha256, type,
canonical note digest), evaluation (method version, value/status, denominator), optional blind review, promotion.
Atomic write then index; crash between them leaves an explicit incomplete status.

3.4 Verification and statistics (KIT-04). Independent SMF reader (F11) and lock/intent checks (F13/F14); paired
brief-level statistics through the independent oracles (F33/F34) with all-attempt denominators.

3.5 Listening packet (KIT-05). Paired complete MIDI, optional lawful render, neutral labels, key outside the
listener folder, ties/neither/not evaluated, no generated responses.

3.6 Release and promotion (KIT-06, absorbs F37). Versioned dev corpus (synthetic public briefs), same seed policy,
paired report against the prior qualified version, decision record:
`mg.kit.promotion/1` = {subject kind (strategy | recipe), subject id, subject version, use case/role, corpus
version, comparison ids (definition + attempt ids), evidence level (technical | owner_listening | study),
decision (promote | keep_experimental | demote | retire_candidate), limits, next hypothesis, date, reviewer}.
No universal score field.

3.7 Seams other features need from F46
- F19 (recipes, lifecycle): needs (a) the promotion record above, keyed by stable strategy/recipe id + version;
  (b) a lifecycle field the catalog can read (status and evidence level) that today does not exist on StrategyInfo
  (math.h:26-36). Recommendation: keep StrategyInfo unchanged (ABI and golden stability) and let F19 own a separate
  catalog lifecycle table that references promotion record ids; F46 owns the record format and the writer.
  (c) a recipe operation id (`generate_recipe/1`) so a recipe A/B is data-only (R8F19-AC06).
- F18 (groove, kick-bass guide): needs a paired comparison of the existing pop route vs the opt-in coordinated
  recipe on identical brief/seed/locks, with the unused-guide goldens run as a technical check and final-event
  accent relations as the evaluation (R8F18-AC02, AC05). F46 gives: operation versioning (the guided bass is a new
  operation version, the unguided route unchanged), the pairing rule and the evaluate_events hook. F18 owns the
  guide type and the accent metric.
- F27-C: the research build option (MIDIGENESIS_BUILD_RESEARCH_TOOLS) builds mg_evidence and the kit; the product
  build does not. The paid program leaves mg_qt_tests (see F39 note §3.5) so no test executable can spend.

## 4. File ownership

F46 will touch: tools/evidence/** except the frozen-record and freeze code paths used by RC1 (freeze.cpp,
build_record.cpp, runner_checks.cpp registered-run rules stay unchanged until X06), new kit sources under
tools/evidence/kit/ (or the F09 capability path), the definition schema and dev corpus under the F07 resource
folder, tests for the kit (tests/evidence/kit/), op_experiment.cpp (scaffold).
F46 will not touch: tests/tools/real_validation.* and src/ai, src/qt provider/consent/budget code (F39);
CMake options and presets (F27); generators (F18/F19 and others); stats/theory oracles (F33/F34); entry retirement
(F31).

## 5. Predecessors

F07 resources (definition location), F08 utilities/errors, F09 layout, F10 bounded parsers, F39 early guard
(transport spy, authorization record) before any kit execution; F11/F13/F14/F33/F34 as each check is used; F19
interface before recipe promotion; X06 before any change to live runner semantics.

## 6. Independent oracle and test plan

- Data-only proof: add a second two-arm comparison as a JSON file only; build graph unchanged (no relink of any
  target); it validates, plans and runs offline (R8F29-AC01, R8F37-AC01).
- Negative schema cases: unknown field, unknown operation version, duplicate arm id, path escape, budget > 0 in
  offline mode => refusal with code.
- Transport spy (src/qt/transport_counters.cpp:13-24 counters, or the F39 spy) shows zero attempts in dev, mock,
  replay and dry modes (R8F29-AC02).
- Kill tests via journal pause hooks (journal.cpp:23, :57) at each write point: no phantom success (R8F32-AC04,
  R8F30-AC05).
- Tamper: change one MIDI byte after write => sha256 and canonical parse mismatch (R8F32-AC02).
- Paired statistics checked against the independent oracle on hand fixtures; product never produces oracle values.
- Blind packet: label leakage check (no arm id, seed or build in listener file names or metadata).

## 7. Risks

- Rebuilding a runner: guarded by reuse of run.cpp/runall.cpp/journal and a code review rule "no second state
  machine".
- Scope creep into a workflow engine: operations are fixed functions; definitions select, never sequence code.
- Touching live paths during the window: kit code goes in new files; registered-run checks unchanged until X06.
- Promotion becoming a score: record has no numeric overall score field.

## 8. Open questions (recommended default)

1. Definition location before F07 lands: default tests/evidence/kit/definitions for dev only, moved by F07.
2. Lifecycle field on StrategyInfo vs separate table: default separate F19 table (keeps goldens and ABI).
3. Verb names: default `mg_evidence kit validate|plan|run|compare|scaffold`, chosen after the runner inventory.
4. Dev corpus content: default the five MIDI-for-Ableton fixture briefs reduced to synthetic POP-01..06 first;
   research approves.
