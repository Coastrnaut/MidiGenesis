# Round 6 Spec Kit prompts (RP-161)

One file for all Round 6 features. Read the preamble once (it is rendered only here; every feature section references it by sha256), then your own `## R6-NNN` section: a short brief and eight ready-to-paste prompts, one per Spec Kit skill in order, plus the checklist review as step 4.1. Rendered from the feature tables by `docs/lab/round6/tools/build_proposal.py`; edit the tables, not this file. Experiments are referenced by id and entry sha256 and read verbatim in `docs/lab/round6/experiments-r6.md`.

## Preamble

Preamble sha256: `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088` (UTF-8 text between the two marker lines, without them and without the newlines next to them).

<!-- preamble start -->
### P1 Placeholders and ids

- `{mg_id}`: your own MG id, given by the lead. R6 ids in these prompts resolve to MG ids through `docs/lab/round6/id-map.json` (written by the bootstrap feature R6-001) or the R6 id kept in the notes of each Round 6 ledger record. Evidence goes under `.autonomy/evidence/{mg_id}/`; `<MG>` in table text means the same.
- `{spec_dir}`: the path that Step 0 prints after `bound` (the `spec_path` of your ledger record). It is the only spec directory for the feature; never create another one.
- `{slot}`: the warm build slot the lead prepared for you (`.claude/worktrees/slot-N`, branch already checked out). Work only there, with absolute paths.
- Experiment references: `Exx (experiments-r6.md#exx, entry sha256 ...)`; entry sha256 = sha256 of the UTF-8 text from the entry's `## Exx` line up to, not including, the next line starting with `## `, with trailing newlines removed. Read the entry verbatim in `docs/lab/round6/experiments-r6.md`; it is never pasted into a prompt and never edited.

### P2 Rules

- Fully autonomous: no owner or human step, no listening, no participants, no LM Studio use. No co-author or AI attribution anywhere (commits, docs, code). mg_core stays Qt-free. Offline by default with zero outbound connections; no paid provider call (mock arm and recorded data only; paid or live-local arms are optional extensions outside the Round 6 pass and need a new owner cap); no silent provider fallback or switch; no automatic resend of uncertain requests. Every studio action an experiment uses runs through the studio CLI (R6-061) with JSON in and out. `python -I` for every Python call. No force push, no tags or releases.
- Qt boundary (read from src/CMakeLists.txt at render time; re-check MG_CORE_MODULES there before you plan): mg_core modules core, midi, theory, generators, ai, analysis, evolution, export, mgl, orchestration, workspace, pianoroll, timeline, arrange, shell, composer are pure C++20 and never include Qt; cli, mcp are Qt-free targets that link mg_core only; Qt code lives only in qt, workspace_qt, cli_ws, gui, visualhost (built only with MIDIGENESIS_BUILD_QT). The windows-msvc-core-release build proves the boundary.
- Out of scope for every feature: Debug builds and Debug tests (the lead's gate compiles Debug); paid or live-local provider calls; edits to docs/lab/paper/ (the research lead alone changes the paper); writes to .autonomy/ledger.json, the evidence index or the owner review; pushes, tags and releases; any human, listening or participant step.

### P3 Procedure

- Step 0, in `{slot}`: `git merge main` (resolve the whole merge in one go and commit it at once), then `python -I scripts/speckit_feature.py {mg_id}`; note `{spec_dir}` from the `bound` line. Every Spec Kit script call runs with `SPECIFY_FEATURE_DIRECTORY={spec_dir} SPECIFY_FEATURE_NO_PERSIST=1` in its environment, so no skill creates a second directory or rebinds `.specify/feature.json`.
- Steps 1-8: run the eight skills in order (specify, clarify, plan, checklist, tasks, analyze, implement, converge) with the prompts of your section. Step 4.1, the checklist review, is part of step 4 and comes before /speckit-tasks. Never substitute a script that writes spec artefacts directly.
- Interactive skill questions: answer them yourself from the prompt, the preamble and the documented defaults; never wait for a person, never answer 'proceed' to a skill that reports unchecked checklist items.
- Git: commit work in progress after every skill step and every completed task phase (scoped message, no attribution trailer). Merge `main` at the start and again before the final test run; a merge is finished and committed before any build or test, never left open. No push (the lead pushes), no rebase, no bare stash.
- Never touch `.autonomy/ledger.json`, `scripts/feature_evidence.py` output or `ledger.py owner-review`; the lead records the feature after the batch gate.

### P4 Skill steps (what every prompt below relies on)

- S1 specify: the prompt carries WHAT and WHY only (why, who, behaviour, acceptance scenarios, detectable failure). Write every acceptance scenario as Given/When/Then. Product-facing names may appear (CLI commands, MCP tools, diagnostic codes, the feature's test names; constitution constraints such as the Qt-free core and `python -I`); internal class, file and library names belong in the plan.
- S2 clarify: non-interactive. Record each Q/A of the prompt as one accepted answer under `## Clarifications` / `### Session <today>`; ask nothing, wait for nothing. At most 5 questions in total; any further default your coverage scan needs goes, with your Recommended option, to plan.md `Assumptions`. Product-level answers only.
- S3 plan: the prompt carries the design, files, fixtures and assumptions; write them into plan.md (with an `Assumptions` and a `Known issues` section). Experiments: P6.
- S4 checklist: intent answers, do not ask: audience = autonomous feature agent and the lead at merge; depth = merge gate; scope = this feature, out of scope per P2. Generate requirement-quality items only (they test how the requirements are written, not the implementation) and tick none. Domain sets named by the prompt: build = completeness (every behaviour has Given/When/Then scenarios, negative cases included), clarity (measurable success criteria, no undefined terms), consistency (requirements agree with Clarifications and plan Assumptions), error and exit-code semantics (R6-061 table, new codes from 11), traceability (every acceptance item maps to a named test and an evidence file), constraints (Qt-free core, offline default, privacy, no credentials in evidence); experiment = the build set plus preregistration fidelity (spec and plan cite the entry id and sha256 and do not restate its statistics), outcome taxonomy (support, null, contrary, not_estimable, not_run and their dispositions), evidence weight, claim family, moves, methods, fallback and support predicate cited from the entry, registered run on the evidence build, exclusions, seeds and pinning referenced, metrics as diagnostics (no listening or participant wording); recorded = recorded-data provenance (source paths and hashes, model and date labels, missing cells never synthesised, intention-to-treat and per-protocol separate); research-only = completeness, clarity, existence (every named command, file, ctest and diagnostic exists or is created here), traceability to inventory.md rows and ledger records, no product change beyond test registration; gui = accessibility (keyboard path, non-colour cues, screen-reader names for new UI).
- S4.1 checklist review (part of step 4, before S5): acting as the reviewer, evaluate every CHK item in `{spec_dir}/checklists/*.md` (requirements.md included) against spec.md, plan.md and contracts; tick only items that are met; fix the spec or plan for the rest; repeat until `grep -c "\- \[ \]" {spec_dir}/checklists/*.md` prints 0 for every file; commit WIP.
- S5 tasks: organise by the spec's user stories as the template requires; [P] only for tasks on disjoint files. Tests are required: per acceptance scenario a test task that fails before the implementation it guards, including the negative cases of the spec's failure line (existing suites named as prefixes only stay green). Final tasks: test-count check (P5), run the named tests, core-release build and tests (not for research-only), write the evidence under `.autonomy/evidence/{mg_id}/` (command, exit code, log sha256, revision), checklist count 0, final report (P9).
- S6 analyze: check that every acceptance scenario maps to a named test and a task, terminology is consistent and nothing conflicts with the constitution (Qt-free core, offline default, test-first, no attribution); experiments also compare plan.md `Registered analysis` with the entry field by field. The skill is read-only: after its report act as the approving user, apply the remediation for every CRITICAL and HIGH finding (MEDIUM where cheap) to spec, plan and tasks, and re-run /speckit-analyze until 0 CRITICAL and 0 HIGH; then redo S4.1 (an edit may untick items). Remaining findings go to plan.md `Known issues`.
- S7 implement: start only with 0 unchecked checklist items (otherwise stop and fix them; never answer 'proceed'). Build and test per P5; commit WIP after each task phase; merge main before the final test run.
- S8 converge: assess against spec, plan and tasks only; append unbuilt work as a Convergence phase in tasks.md (the skill's only write). If tasks were appended, run /speckit-implement and then /speckit-converge again until converged. Then check P7 and send the P9 report. Do not edit docs/lab/paper/, the ledger, the evidence index or the owner review.

### P5 Build and test (Git Bash; build/experiment kinds)

- Build at below-normal priority with 8 jobs; the trailing `call exit` returns the real exit code: `cmd //c 'start /belownormal /wait /b cmake --build --preset {p} -j 8 & call exit %^errorlevel%'` for `{p}` = windows-msvc-release and windows-msvc-core-release. No Debug build.
- After any CMake change re-run `cmake --preset windows-msvc` and `cmake --preset windows-msvc-core` (CMAKE_SUPPRESS_REGENERATION is ON, builds never reconfigure by themselves).
- Test-count check, before the final run: `ctest --preset windows-msvc-release -N -R "<rx>"` (the regex of your section) must report `Total Tests:` equal to the number of named tests (a missing test is a failure; a regex that matches only some names is not a pass; a name ending in `.` is a prefix and needs at least one match). Then run `R6RX='<rx^>' cmd //c 'start /belownormal /wait /b ctest --preset {p} -R %R6RX% -j 8 & call exit %^errorlevel%'` with `{p}` = windows-msvc-release, where `<rx^>` is the regex with a caret put before every `^`, `|`, `&`, `<` and `>` (cmd escaping; your section prints it), and `ctest --preset windows-msvc-core-release -j 8` the same way (build/experiment kinds).
- PowerShell instead of Git Bash: `cmd /c "start /belownormal /wait /b <command> & call exit %^errorlevel%"` and `$env:R6RX='<escaped regex>'`; check `$LASTEXITCODE`.
- Research-only kind: no native build. If you register a ctest (tests/CMakeLists.txt), re-run `cmake --preset windows-msvc` (configure only) before testing; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` plus your named tests.
- Extra build trees an experiment entry requires (for example a /fp:fast probe) are configured as the plan says, under `out/`, and never replace the preset trees.

### P6 Experiments

- Read the entry verbatim before /speckit-plan. Copy its Primary metric, Analysis plan, Stopping rule, Exclusion rules and Seeds and pinning fields unchanged into plan.md section `Registered analysis`; an intended difference is a deviation in `docs/lab/round6/results/E-NN/deviations.md`, never a plan edit.
- Run with `python -I scripts/r6/run_experiment.py Exx` (studio CLI only, JSON in and out). Registered runs happen only on the evidence build that R6-230 records: binaries built from its source commit with its preset and compiler version (the runner refuses any other build: `not_run: wrong_build`), driven from a clean committed tree after merging main (`git status --porcelain` empty). Mock and dry runs before the freeze are allowed and never of record. The manifest records the evidence source commit, preset, compiler full version, `git rev-parse HEAD` of the driving tree, seeds, the fixture manifest hash, the entry sha256 and the binary sha256 (informational). A run from a dirty tree or another build is a dry run and never the result.
- Outcomes: `support`, `null`, `contrary` and `not_estimable` (with reason and coverage table) complete the feature; record the outcome, never re-run to change it, list every deviation. `not_run` (for example `method_not_validated`, `freeze_mismatch`, a missing predecessor output) does not complete it: stop and report a blocker naming the missing predecessor.
- Evidence weight (contrast, census, check, by_construction, reanalysis): only a `contrast` entry with a claim family can move claim reasons, and only those in its `moves` field; the others are descriptions or checks. Record the raw p of the primary only (and the raw outcome of the entry's support predicate); Holm runs once, in the evidence pack R6-090, over each family's final primaries. Use only the methods in the entry's `Methods` field, and its `Fallback method` only as a logged deviation.
- LLM evidence only from recorded data (R6-220 corpus loader or stored responses), labelled `recorded <model> <date>`; missing cells are counted and listed, never synthesised; the mock arm is a pipeline check only.
- Report the paper consequence by quoting the entry's `Back to the paper if <outcome>` field; never edit docs/lab/paper/.

### P7 Definition of done

1. All eight skills ran in order and /speckit-converge reports converged.
2. Every checklist under `{spec_dir}/checklists/` has 0 unchecked items (`grep -c "\- \[ \]" {spec_dir}/checklists/*.md` prints 0 for each file).
3. The test-count check lists every named test, they pass in windows-msvc-release, and the core-release build and tests pass (research-only: the governance and docs tests pass).
4. Evidence files exist under `.autonomy/evidence/{mg_id}/` with command, exit code, log sha256 and revision.
5. Build features: every acceptance scenario holds; behaviour not achieved means not done. Experiments: a result file with outcome, estimate (interval where sampled), raw p where inferential, MDE, weight, family and the evidence build source commit.
6. Work committed, main merged, slot clean (`git status --porcelain` empty).

### P8 Blocker rule

Stop and report a blocker, with truthful resume instructions (slot, branch, last commit, MERGING or not, next step), after three failed repair attempts on the same failure; on any need for spend, network, credentials, an owner decision or a destructive operation; and on `not_run`.

### P9 Final report (fixed format, to the lead; nothing else edits shared state)

```text
REPORT {mg_id} (R6-NNN) <name>
slot/branch: <slot> <branch>; last commit <sha>; main merged at <sha>; slot clean yes|no
skills: specify, clarify, plan, checklist (+review), tasks, analyze (<rounds>, 0 CRITICAL/HIGH), implement, converge (<rounds>, converged)
checklists: <file> <ticked>/<total> ... (0 unchecked)
tests: count check <listed>/<named>; release <passed>/<total> exit <code>; core-release build exit <code>, tests <passed>/<total>
evidence: <path> sha256 <hash> ...
outcome (experiments): <support|null|contrary|not_estimable|not_run> estimate <x> interval <ci> raw p <p|-> MDE <m> weight <w> family <Cxx-Rn|-> evidence build <commit>; paper: "<quoted Back-to-the-paper field>"
deviations: <none|list>; known issues (MEDIUM/LOW): <none|list>
blockers: <none|text with resume instructions>
```
<!-- preamble end -->

## Index

- [R6-001 - Round 6 tooling bootstrap](#r6-001) (T1, research-only)
- [R6-002 - Preregistered experiment runner](#r6-002) (T1, build)
- [R6-003 - Build provenance in manifests and per-revision engine version](#r6-003) (T6, build)
- [R6-004 - Frozen brief and fixture sets](#r6-004) (T1, research-only)
- [R6-005 - Registry-wide metric report engine and seed variance](#r6-005) (T2, build)
- [R6-006 - Per-metric validity record (MetricCard data)](#r6-006) (T2, build)
- [R6-007 - Adherence instrument in the studio CLI and MCP](#r6-007) (T2, build)
- [R6-008 - Originality screen as a product command](#r6-008) (T2, build)
- [R6-009 - Plan replay and reproduce for MGL songs](#r6-009) (T6, build)
- [R6-010 - Objective-conflict diagnostic, Chebyshev ranking and unknown policy](#r6-010) (T12, build)
- [R6-011 - Lab command surface for library-only capabilities](#r6-011) (T2, build)
- [R6-012 - Recurrence ceilings and guards on campaigns](#r6-012) (T7, build)
- [R6-013 - TENSION and CADENCE realisation](#r6-013) (T7, build)
- [R6-014 - Seam metrics (frozen before any boundary-aware engine)](#r6-014) (T7, build)
- [R6-015 - Parameter integrity: density, energy and integer checks](#r6-015) (T7, build)
- [R6-016 - Development detector](#r6-016) (T7, build)
- [R6-017 - Brief-constraint re-check gate](#r6-017) (T4, build)
- [R6-018 - Planted-transform suite](#r6-018) (T5, build)
- [R6-019 - All-voices fingerprints and inner-voice motif search](#r6-019) (T5, build)
- [R6-020 - E04 detector calibration run](#r6-020) (T5, experiment)
- [R6-021 - E05 validator error-rate study](#r6-021) (T5, experiment)
- [R6-022 - E01 local determinism census and /fp ablation](#r6-022) (T6, experiment)
- [R6-023 - Archive data-only renders and cross-version fixture](#r6-023) (T6, build)
- [R6-025 - CLI and MCP promote and merge](#r6-025) (T14, build)
- [R6-026 - E08 kill-and-recover over real histories](#r6-026) (T14, experiment)
- [R6-027 - Package export fidelity report](#r6-027) (T8, build)
- [R6-028 - E07 MIDI roundtrip with two comparison methods](#r6-028) (T8, experiment)
- [R6-029 - Note-level section locks and declared scope](#r6-029) (T11, build)
- [R6-030 - Semantic merge check](#r6-030) (T11, build)
- [R6-031 - E06 X4b edit-contract experiment](#r6-031) (T11, experiment)
- [R6-032 - Fault-injection decorator over the scripted mock provider](#r6-032) (T4, build)
- [R6-033 - E14 mocked provider fault grid](#r6-033) (T9, experiment)
- [R6-036 - Seeded-fault song set and answer key](#r6-036) (T4, research-only)
- [R6-037 - Located repair and resample strategies for the loop](#r6-037) (T4, build)
- [R6-043 - Audit telemetry fields and audit export](#r6-043) (T9, build)
- [R6-044 - Pinned model id in audit and run records](#r6-044) (T9, build)
- [R6-045 - Requested-form completion check, cap-hit counters and retry alignment](#r6-045) (T9, build)
- [R6-046 - E13 telemetry and stored-attempt mining](#r6-046) (T9, experiment)
- [R6-047 - Tool-result redaction and loopback-bind check](#r6-047) (T10, build)
- [R6-048 - E15 canary egress test](#r6-048) (T10, experiment)
- [R6-049 - Human-referenced bands and style-band diagnosis](#r6-049) (T12, build)
- [R6-050 - E09 seed variance](#r6-050) (T12, experiment)
- [R6-051 - E10 composite exploitation probe](#r6-051) (T12, experiment)
- [R6-052 - E11 X7b selection comparison and missingness audit](#r6-052) (T12, experiment)
- [R6-053 - E02 plan ablation suite: brief-level adherence and off-target effects](#r6-053) (T3, experiment)
- [R6-054 - E03 X3b parameter adherence](#r6-054) (T7, experiment)
- [R6-055 - E17 seam baseline](#r6-055) (T7, experiment)
- [R6-056 - Album checks: palette, signature, arc baseline and order profiles](#r6-056) (T13, build)
- [R6-057 - Album arc check command and order-profile catalogue](#r6-057) (T13, build)
- [R6-058 - Evidence bridge to the paper](#r6-058) (T1, research-only)
- [R6-059 - Round 6 scripted journeys](#r6-059) (T1, build)
- [R6-060 - Round 6 integration and reconciliation](#r6-060) (T1, build)
- [R6-061 - Studio CLI core: command family, JSON envelope, exit codes, dry run](#r6-061) (T15, build)
- [R6-062 - Machine-readable command catalog from the registration table](#r6-062) (T15, build)
- [R6-063 - Provider, consent and budget commands (offline default, mock and replay)](#r6-063) (T15, build)
- [R6-064 - Headless AI song flow command](#r6-064) (T15, build)
- [R6-065 - Role task and proposal commands](#r6-065) (T15, build)
- [R6-066 - Plan edit and MGL apply commands](#r6-066) (T15, build)
- [R6-067 - Edit-op and lock commands](#r6-067) (T15, build)
- [R6-068 - Branch, promote, merge, restore and history commands](#r6-068) (T15, build)
- [R6-069 - Album, export, analyze and metrics commands on workspace revisions](#r6-069) (T15, build)
- [R6-070 - Batch and script mode with transactional execution and transcript](#r6-070) (T15, build)
- [R6-071 - CLI-GUI service-seam parity map, golden tests and repeat identity](#r6-071) (T15, build)
- [R6-072 - Studio CLI guide and experiment cookbook](#r6-072) (T15, research-only)
- [R6-076 - Unattended evidence pipeline orchestrator](#r6-076) (T16, build)
- [R6-077 - Crash-resumable pipeline journal](#r6-077) (T16, build)
- [R6-078 - Pipeline self-check](#r6-078) (T16, build)
- [R6-079 - Hashed evidence bundle](#r6-079) (T16, build)
- [R6-080 - Clean-room rebuild check](#r6-080) (T16, build)
- [R6-081 - Per-table lineage records (PROV)](#r6-081) (T17, build)
- [R6-082 - Paper v2 evidence pack: Results v2 tables](#r6-082) (T17, build)
- [R6-083 - Manuscript drift check](#r6-083) (T17, build)
- [R6-086 - Citation integrity check in the release](#r6-086) (T17, build)
- [R6-087 - E26 end-to-end autonomous rerun reproducibility](#r6-087) (T16, experiment)
- [R6-090 - Paper v2 evidence pack assembly](#r6-090) (T16, build)
- [R6-091 - Autonomous production loop controller](#r6-091) (T18, build)
- [R6-092 - Stop rules and anytime-quality curve](#r6-092) (T18, build)
- [R6-093 - Decision log and promotion guard](#r6-093) (T18, build)
- [R6-094 - Fault locator and failure taxonomy](#r6-094) (T18, build)
- [R6-095 - Diversity-preserving candidate selection](#r6-095) (T18, build)
- [R6-096 - Studio CLI for autonomous runs](#r6-096) (T18, build)
- [R6-097 - E29 autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries)](#r6-097) (T18, experiment)
- [R6-099 - Album motif map with chance baseline](#r6-099) (T19, build)
- [R6-100 - Song-to-song key, tempo and seam relations](#r6-100) (T19, build)
- [R6-101 - Album sequencing with relation objectives and exact permutation baseline](#r6-101) (T19, build)
- [R6-102 - Album near-duplicate guard with intended-reuse exemption](#r6-102) (T19, build)
- [R6-103 - Autonomous album production loop](#r6-103) (T19, build)
- [R6-104 - E31 album coherence: album loop vs shared bible vs independent songs](#r6-104) (T19, experiment)
- [R6-105 - E32 near-duplicate guard calibration and album duplicate rate](#r6-105) (T19, experiment)
- [R6-113 - Tool contract audit: strict schemas and per-role subsets](#r6-113) (T21, build)
- [R6-114 - Property-based schema fuzzing with an independent oracle](#r6-114) (T21, build)
- [R6-115 - Propose-only enforcement probes](#r6-115) (T21, build)
- [R6-116 - Prompt-injection probe suite and planted corpus](#r6-116) (T21, build)
- [R6-117 - Tool-call budget and loop-limit probes](#r6-117) (T21, build)
- [R6-118 - E34 injection containment against a scripted worst-case model](#r6-118) (T21, experiment)
- [R6-119 - E35 schema fuzz rejection census](#r6-119) (T21, experiment)
- [R6-120 - E36 tool-safety enforcement census](#r6-120) (T21, experiment)
- [R6-121 - Power and MDE calculator in the one stats package](#r6-121) (T23, build)
- [R6-122 - Equivalence testing (TOST) and null-result wording guard](#r6-122) (T23, build)
- [R6-123 - Multiplicity registry with claim-reason families declared before any run](#r6-123) (T23, build)
- [R6-124 - Effect sizes with cluster bootstrap, BCa and Newcombe intervals](#r6-124) (T23, build)
- [R6-125 - Multiverse and specification-curve engine](#r6-125) (T23, build)
- [R6-126 - Automatic preregistration-deviation report](#r6-126) (T23, build)
- [R6-127 - Statistics library validation](#r6-127) (T23, build)
- [R6-128 - E39 specification curve over the final confirmatory primaries](#r6-128) (T23, experiment)
- [R6-136 - Metamorphic relation library](#r6-136) (T24, build)
- [R6-137 - Property-based harness with seeded generation and shrinking](#r6-137) (T24, build)
- [R6-138 - Relation declarations for every registered metric](#r6-138) (T24, build)
- [R6-139 - Validity studio commands: metamorphic, levels and matrix](#r6-139) (T24, build)
- [R6-140 - Engine, analyzer and export metamorphic suite](#r6-140) (T24, build)
- [R6-141 - Deterministic brief paraphrase templates](#r6-141) (T24, build)
- [R6-142 - Brief-perturbation robustness harness on the plan path](#r6-142) (T24, build)
- [R6-143 - E41 metamorphic census of metrics, engines and analyzers](#r6-143) (T24, experiment)
- [R6-144 - E42 brief-paraphrase robustness of the offline parser](#r6-144) (T24, experiment)
- [R6-145 - Graded construct planting classes in the one planted-fixture generator (level set frozen by hash)](#r6-145) (T25, build)
- [R6-146 - Construct-validity statistics toolkit](#r6-146) (T25, build)
- [R6-147 - Metric documentation cards](#r6-147) (T25, build)
- [R6-148 - E43 known-groups and graded sensitivity of metrics to their constructs](#r6-148) (T25, experiment)
- [R6-149 - E44 effective number of metrics on untouched realisations](#r6-149) (T25, experiment)
- [R6-150 - Validity results into metric cards and paper tables](#r6-150) (T25, research-only)
- [R6-151 - Headless performance benchmark suite for engines, analysis and the song pipeline](#r6-151) (T26, build)
- [R6-157 - E46 performance scaling census](#r6-157) (T26, experiment)
- [R6-158 - Critique statement splitter with a recall test on real stored text](#r6-158) (T27, build)
- [R6-159 - Critique-check studio command, MCP tool and commentary guard](#r6-159) (T27, build)
- [R6-160 - Stored Round 5 critique subset read through the R6-220 corpus loader](#r6-160) (T27, research-only)
- [R6-161 - Counterfactual planted-fault critique harness](#r6-161) (T27, build)
- [R6-162 - Explanation consistency across seeds and repeats](#r6-162) (T27, build)
- [R6-163 - E47 critique counterfactual fault recall](#r6-163) (T27, experiment)
- [R6-164 - E48 unsupported-statement rate and explanation consistency](#r6-164) (T27, experiment)
- [R6-166 - Machine-readable MGL text grammar generated from the parser](#r6-166) (T28, build)
- [R6-167 - Grammar-based sentence generator and fuzz harness](#r6-167) (T28, build)
- [R6-168 - Formatter idempotence and parse-format round-trip property suite](#r6-168) (T28, build)
- [R6-169 - Diagnostic code registry and diagnostic-quality census](#r6-169) (T28, build)
- [R6-170 - Machine-applicable fixes for the most frequent diagnostics](#r6-170) (T28, build)
- [R6-171 - MGL semantic versioning contract and migration test corpus](#r6-171) (T28, build)
- [R6-172 - LLM-plan diagnostic taxonomy from stored Round 5 attempts](#r6-172) (T28, build)
- [R6-173 - Agent-facing MGL studio commands and grammar bundle](#r6-173) (T28, build)
- [R6-174 - E49 MGL grammar-fuzz census](#r6-174) (T28, experiment)
- [R6-175 - E50 diagnostic information and fix effectiveness in a repair loop](#r6-175) (T28, experiment)
- [R6-176 - Frozen theory definitions spec and constructed labelled fixtures](#r6-176) (T29, build)
- [R6-177 - Single key-estimate module with shipped and notes-only modes](#r6-177) (T29, build)
- [R6-178 - Reference theory checkers built from the frozen definitions spec](#r6-178) (T29, build)
- [R6-179 - E51 theory-checker precision, recall and disagreement](#r6-179) (T29, experiment)
- [R6-180 - E52 key-estimation accuracy, agreement and chord-map circularity](#r6-180) (T29, experiment)
- [R6-181 - Operator guide for research sessions (written contract, no enforcement)](#r6-181) (T30, research-only)
- [R6-182 - Operator wrapper: convenience entry point for recorded runs](#r6-182) (T30, build)
- [R6-184 - Operator transcript as hash-chained evidence](#r6-184) (T30, build)
- [R6-185 - Deterministic agent-free operator replay](#r6-185) (T30, build)
- [R6-187 - Project Claude Code skills: experiment-family runbooks](#r6-187) (T30, build)
- [R6-196 - Python studio client and experiment scaffold for research sessions](#r6-196) (T30, build)
- [R6-197 - Desktop-app operator walkthrough](#r6-197) (T30, research-only)
- [R6-198 - E56 descriptive re-analysis of the MG-286 recorded arms](#r6-198) (T31, experiment)
- [R6-199 - Metric validity surfaces: studio, MCP catalog and GUI tooltip](#r6-199) (T2, build)
- [R6-200 - Boundary-aware melody engine](#r6-200) (T7, build)
- [R6-201 - Boundary-aware transition engine](#r6-201) (T7, build)
- [R6-206 - Studio action audit: IA catalogue, legacy commands and experiment instruments](#r6-206) (T15, research-only)
- [R6-209 - Critique commands](#r6-209) (T15, build)
- [R6-210 - Critique fact matcher and support labeller](#r6-210) (T27, build)
- [R6-211 - Frozen critique statement generator for checker validation](#r6-211) (T27, research-only)
- [R6-216 - Located voice-leading checkers](#r6-216) (T29, build)
- [R6-217 - Located harmony and cadence checkers](#r6-217) (T29, build)
- [R6-218 - Studio theory CLI](#r6-218) (T29, build)
- [R6-219 - Near-duplicate representations in the shared detector library](#r6-219) (T19, build)
- [R6-220 - Recorded-plan corpus loader and source census](#r6-220) (T31, build)
- [R6-221 - E57 descriptive re-measurement: LLM plan vs parser-only route on the tuning prompts](#r6-221) (T31, experiment)
- [R6-222 - E58 recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance](#r6-222) (T31, experiment)
- [R6-223 - E59 trivial-generator controls for the headline metrics, per provider and one import path](#r6-223) (T31, experiment)
- [R6-224 - Lossless decompile of same-pitch overlapping notes](#r6-224) (T8, build)
- [R6-225 - E60 X4c stale-base refusal on planted edit cases](#r6-225) (T31, experiment)
- [R6-226 - E63 parser-only route on held-out phrasings](#r6-226) (T31, experiment)
- [R6-227 - E61 operator-authored plans vs direct note lists (optional)](#r6-227) (T31, experiment)
- [R6-228 - E64 X6b metric null control and graded perturbations on varied material](#r6-228) (T31, experiment)
- [R6-229 - E65 X2c adherence over the non-default genre presets](#r6-229) (T31, experiment)
- [R6-230 - Evidence build freeze](#r6-230) (T1, research-only)
- [R6-235 - Holdout unseal and verification after the evidence build freeze](#r6-235) (T31, research-only)
- [R6-236 - E66 X5 roundtrip rerun after the lossless decompile fix](#r6-236) (T31, experiment)
- [R6-242 - Paper v2 claim table with Holm computed once per family](#r6-242) (T17, build)
- [R6-243 - reproduce.py: rebuild every reported number on the evidence build](#r6-243) (T16, build)
- [R6-244 - Studio CLI shipped as a product feature: pack documentation](#r6-244) (T16, build)

<a id="r6-001"></a>

## R6-001 - Round 6 tooling bootstrap

- **Brief**: theme T1 (Experiment harness and evidence flow); Round 6 bootstrap and experiment harness; kind research-only; cost offline; paper reasons none.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: MG-643
- **Tests (2)**: `governance.`, `docs.`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-001) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Round 6 tooling bootstrap.
Why: theme T1 (Experiment harness and evidence flow); enables the experiments of theme T1.
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: the ledger accepts the Round 6 records without changing any historical record.
Acceptance scenarios: All prior records unchanged; the Round 6 records are pending with predecessors mapped to MG IDs; id-map.json maps every R6 id to exactly one MG id and back; every governance and docs check green.
Failure that must be detectable: Any historical record changes, or any Round 6 record fails `ledger.py validate`. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-001), preamble S2. Record these answers; ask nothing.
Q1: Keep the proposal-only keys? A: Move them into `notes` as one line each; keep `speckit_prompts` as a note so agents find their prompts.
Q2: Copy experiments-r6.md? A: Yes, to docs/lab/round6/experiments-r6.md unchanged; its sha256 is the preregistration freeze reference.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-001), preamble S3. Design: Archive the Round 5 plan, make the Round 6 plan active, extend the ledger with the Round 6 records (`ledger.py extend --round 6`) from docs/lab/round6/ledger-proposal.json with MG IDs assigned and proposal-only keys stripped or kept as notes, writes docs/lab/round6/id-map.json (every R6 id mapped to its MG id, one entry per feature, so result files, prompts and the paper can cite either), Spec Kit binding, evidence index, owner review, handoff and final reconciliation scope. Every Round 6 text already uses the docs/lab/round6/ paths (the plans live in docs/lab since the 2026-12-03 move), so there is no relocation step; a governance check finds no reference to the retired docs/round6/ path. Governance-only: Python under scripts/ with `python -I`, no C++ or CMake, so the Qt-free core is untouched; follow the Round 5 bootstrap (MG-612) pattern: `ledger.py extend` applies the proposal records once, maps R6 ids to MG ids and moves proposal-only keys into notes. Tests are the existing governance and docs checks plus a check that every historical record is byte-identical and that no Round 6 text names the retired docs/round6/ path.
Files: autocreator.md, docs/lab/round6/, scripts/ledger.py, scripts/final_reconcile.py. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: docs/lab/round6/ledger-proposal.json, docs/lab/round6/prompts.md, docs/lab/round6/experiments-r6.md.
Deliverables: docs/lab/round6/round6-plan.md, docs/lab/round6/ledger-append.json, docs/lab/round6/id-map.json. Evidence: .autonomy/evidence/{mg_id}/owner-review.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-001), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-001), preamble S5. Existing suites governance.*, docs.* stay green.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-001), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-001), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.|docs\.)"` gives Total Tests: >= 1 per prefix governance., docs.. Run with `R6RX='^^(governance\.^|docs\.)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-001), preamble S8.
```

<a id="r6-002"></a>

## R6-002 - Preregistered experiment runner

- **Brief**: theme T1 (Experiment harness and evidence flow); Round 6 bootstrap and experiment harness; kind build; cost offline; paper reasons C20-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001, R6-003, R6-061
- **Tests (9)**: `governance.r6_runner`, `governance.r6_runner_method_gate`, `governance.r6_runner_raw_p_only`, `governance.r6_runner_wrong_build`, `governance.r6_claim_table_rules_frozen`, `governance.r6_runner_refuses_changed_hash`, `governance.r6_runner_null_report`, `governance.r6_stats_parity`, `core.r6_stats_parity_reference`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-002) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Preregistered experiment runner.
Why: theme T1 (Experiment harness and evidence flow); moves paper reasons C20-R3 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: every Round 6 run is reproducible from its manifest and cannot silently change its analysis after data are seen.
Acceptance scenarios: Runner refuses a changed entry hash; manifests carry all listed fields; a planted null fixture produces outcome=null with the MDE stated; a planted no-data fixture produces outcome=not_estimable with its reason and never the null wording;  a planted confirmatory entry naming a method absent from validated_methods.json is refused as `not_run: method_not_validated` with the method named; the result file of a planted inferential entry holds its raw p and no Holm-adjusted value; a planted registered run on binaries from another source commit is refused as `not_run: wrong_build`; a registered run without the frozen claim-table-rules.md is refused; the Python statistics equal the paired_stats.h values on the shared parity fixtures; tests named here pass.
Failure that must be detectable: The runner accepts a modified entry, or a result file lacks outcome, interval or MDE. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-002), preamble S2. Record these answers; ask nothing.
Q1: Python or C++? A: Python with `python -I`, invoking the shipped binaries; it adds no dependency beyond the standard library.
Q2: Where do results go? A: docs/lab/round6/results/E-NN/ (result.md, manifest.json, attempts.jsonl, deviations.md) plus .autonomy/evidence/<MG>/.
Q3: Which statistics implementation is the reference? A: The shipped C++ include/midigenesis/analysis/paired_stats.h is the reference for semantics: Wilcoxon signed-rank drops zero differences, uses mid-ranks and the exact conditional null distribution of the doubled ranks up to kExactLimit (300) non-zero pairs and the tie- and continuity-corrected normal approximation above; Holm (used once, by R6-090, not by the runner) is step-down with ties ordered by input position; percentile intervals use quantile7 (Hyndman-Fan type 7); the rank-biserial bootstrap counts resamples without a non-zero difference as r = 0. The Python code starts from a copy of docs/lab/paper/exp/stats.py (wilson, mcnemar_exact, holm, spearman, kendall_tau_b, bootstrap_ci; copied, never imported from docs/lab) and is aligned to paired_stats.h where they differ (stats.py's bootstrap_ci takes index percentiles, not quantile7); every difference is listed in scripts/r6/stats/README.md.
Q4: Imports under `python -I`? A: `-I` removes the script directory from sys.path, so every entry script inserts its own directory explicitly (`sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))`) before `import stats`, as the existing scripts do; a governance test runs the runner with `python -I` from another working directory.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-002), preamble S3. Design: One runner for every Round 6 experiment: reads the frozen entry E-NN from docs/lab/round6/experiments-r6.md, refuses to start when the entry's sha256 differs from the registered hash, writes a run manifest (entry hash, evidence source commit, preset, compiler full version and flags, engine version, seeds, fixture-set hash, start and end UTC; binary sha256 recorded as informational only), an attempt log with every exclusion and exit code, a deviation log, and a result file with the primary metric, interval, minimum detectable effect and an explicit `outcome: support|null|contrary|not_estimable|not_run`; `not_estimable` (the data the primary needs do not exist or a declared data gate was not met, for example no recorded responses for an arm; the source census of the recorded-plan corpus loader is the reason) and `not_run` (the runner refused to run the analysis, with a reason code such as `not_run: method_not_validated`, or an optional entry was not run) carry a reason and are never rendered as null or as 'not distinguished'. Before a confirmatory run (an entry whose primary is an inferential test, not a census) the runner checks every statistical method the entry names against the validated-methods list scripts/r6/stats/validated_methods.json, which the statistics-library validation feature (R6-127: unit tests against published reference values plus one cluster-bootstrap coverage simulation) writes; a method that is absent or marked failed is refused (`not_run: method_not_validated`, with the method named) and the entry's pre-named fallback method is used only as a logged deviation; censuses skip the check. The runner records each entry's `weight`, `family`, `moves`, `methods`, `fallback` and `support_rule` in the manifest and the raw p of each inferential primary only: it never computes Holm and never treats a member that has not run as p = 1 (Holm is computed once, in the evidence pack R6-090, over each family's final primaries, so no recorded outcome flips when another entry finishes). Evidence build: a registered run (not a dry or mock run) is refused as `not_run: wrong_build` unless the binaries it calls were built from the source commit and preset recorded by R6-230 with the same compiler version (matched on source commit, preset and compiler version, never on binary sha256). Claim-table rules: this feature freezes docs/lab/round6/claim-table-rules.md (sha256 recorded in the runner's frozen file before any registered run): the support threshold per entry is its `support_rule`; per reason, `newly backed` needs at least one contrast entry with that family whose rule holds on the Holm-adjusted p and no contrast entry of that family whose outcome is contrary; any contrary outcome gives `measured: contrary`; only null outcomes give `measured: null`; census, check, by_construction and reanalysis entries never change a status; the round-level threshold (at least ten reasons newly backed) is frozen in the same file; the runner refuses a registered run while the rules file is missing or its hash differs. The runner records compiler full version and flags from R6-003's `midigenesis --version --json`. Script-only plus ctest registration. Statistics helpers (Wilson, percentile bootstrap 10,000 resamples with seed 20261203 and quantile7 percentiles, Holm, Wilcoxon signed-rank, exact McNemar, Spearman with bootstrap CI) live in the package scripts/r6/stats/ (no scripts/r6/stats.py module, so later features such as R6-121 extend the package instead of converting a module). Parity: a small test executable (tests/r6/runner/stats_parity.cpp, links mg_core only) writes paired_stats.h results for shared fixture vectors to JSON and governance.r6_stats_parity compares the Python results with them; further reference values come from published worked examples, not from values computed by hand.
Files: scripts/r6/, tests/r6/runner/, docs/lab/round6/claim-table-rules.md. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic entries and outcomes in tests/r6/runner/fixtures/ (no music needed).
Deliverables: scripts/r6/run_experiment.py, tests/r6/runner/fixtures/. Evidence: .autonomy/evidence/{mg_id}/runner-selftest.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-002), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-002), preamble S5. Named tests (test-first): governance.r6_runner, governance.r6_runner_method_gate, governance.r6_runner_raw_p_only, governance.r6_runner_wrong_build, governance.r6_claim_table_rules_frozen, governance.r6_runner_refuses_changed_hash, governance.r6_runner_null_report, governance.r6_stats_parity, core.r6_stats_parity_reference.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-002), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-002), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_runner|governance\.r6_runner_method_gate|governance\.r6_runner_raw_p_only|governance\.r6_runner_wrong_build|governance\.r6_claim_table_rules_frozen|governance\.r6_runner_refuses_changed_hash|governance\.r6_runner_null_report|governance\.r6_stats_parity|core\.r6_stats_parity_reference)"` gives Total Tests: 9. Run with `R6RX='^^(governance\.r6_runner^|governance\.r6_runner_method_gate^|governance\.r6_runner_raw_p_only^|governance\.r6_runner_wrong_build^|governance\.r6_claim_table_rules_frozen^|governance\.r6_runner_refuses_changed_hash^|governance\.r6_runner_null_report^|governance\.r6_stats_parity^|core\.r6_stats_parity_reference)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-002), preamble S8.
```

<a id="r6-003"></a>

## R6-003 - Build provenance in manifests and per-revision engine version

- **Brief**: theme T6 (Reproducibility); Round 6 bootstrap and experiment harness; kind build; cost offline; paper reasons C19-R1, C20-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (2)**: `core.r6_revision_provenance`, `cli.r6_version_json`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-003) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Build provenance in manifests and per-revision engine version.
Why: theme T6 (Reproducibility); moves paper reasons C19-R1, C20-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: a result can name the build that made each revision (C19-R1, C20-R1).
Acceptance scenarios: Each new revision stores compiler, /fp, build type and engine version; old revisions read as `unknown` without migration errors; `--version --json` prints the four fields.
Failure that must be detectable: Any revision written after the change lacks a field, or a pre-change project fails to open. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-003), preamble S2. Record these answers; ask nothing.
Q1: Schema migration? A: Additive column with default `unknown`; schema version bump recorded; old projects open read-write.
Q2: Where does the compiler string come from? A: CMake-generated header with CMAKE_CXX_COMPILER_ID/VERSION and the /fp flag; Qt-free.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-003), preamble S3. Design: Record compiler full version, /fp mode, build type and engine version on every committed workspace revision (not only per workspace) and print them from `midigenesis --version --json`; every reproduce and export manifest carries them. `midigenesis` lists its sources explicitly (`add_executable(midigenesis cli/main.cpp cli/mgl_cli.cpp cli/judge_cli.cpp cli/listen_cli.cpp)` in src/CMakeLists.txt), so this feature appends src/cli/version_cli.cpp to that list; the existing link check (`midigenesis` links exactly mg_core) stays unchanged. Core change in mg_core (Qt-free): revision_provenance.cpp adds the four fields to every committed revision with an additive schema migration, and CMake generates the provenance header (compiler id and version, /fp flag, build type) at configure time; version_cli.cpp is a legacy-CLI handler that links only mg_core. Core tests write revisions from two fixture builds and open a pre-change project; a CLI test checks the four JSON fields.
Files: src/workspace/revision_provenance.cpp, include/midigenesis/workspace/revision_provenance.h, src/cli/version_cli.cpp, src/CMakeLists.txt. Boundary (P2): mg_core (Qt-free): workspace; Qt-free non-core: cli.
Data and fixtures: Existing workspace fixtures; a two-build fixture made by rewriting the provenance field in a copy.
Deliverables: the files above. Evidence: fixture project with revisions from two builds, cli.r6_version_json output.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-003), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-003), preamble S5. Named tests (test-first): core.r6_revision_provenance, cli.r6_version_json.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-003), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-003), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_revision_provenance|cli\.r6_version_json)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_revision_provenance^|cli\.r6_version_json)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-003), preamble S8.
```

<a id="r6-004"></a>

## R6-004 - Frozen brief and fixture sets

- **Brief**: theme T1 (Experiment harness and evidence flow); Round 6 bootstrap and experiment harness; kind research-only; cost offline; paper reasons none.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (1)**: `governance.r6_fixture_manifest`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-004) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Frozen brief and fixture sets.
Why: theme T1 (Experiment harness and evidence flow); enables the experiments of theme T1.
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: experiments share one frozen, provenance-recorded input set.
Acceptance scenarios: Manifest hashes match; the sealed holdout hashes are committed before any registered run; every brief states tempo, metre, key, length and section targets as checkable fields alongside its prose; no fixture is derived from a copyrighted song.
Failure that must be detectable: A fixture changes after any registered run without a deviation entry. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-004), preamble S2. Record these answers; ask nothing.
Q1: Who writes the songs? A: The feature agent, using MGL and offline engines; each file records how it was made.
Q2: Brief targets? A: Each brief has a JSON sidecar with explicit checkable targets (tempo, metre, key, length, sections) used by the adherence instrument.
Q3: Independent fixtures? A: A separate session started by the lead writes the sealed holdout set (a feature agent cannot start one); this feature commits only its hashes, so the main set and the instruments cannot be tuned to it; R6-235 unseals it after the evidence build freeze.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-004), preamble S3. Design: Create the frozen inputs every experiment uses: 24 prose briefs from the seed family 20261203 (8 genres x 3 stacked-constraint levels, paraphrased, not the X2 template), 24 independent MGL songs written for the project (no copied music, no artist imitation), the planted-transform seed list, and a manifest with sha256 per file and for the set. Authorship is declared: the songs and briefs are written by a Claude Code agent session, so they are LLM-written plans; the manifest records the session's model id and date, and every entry that uses them says so. A second, independent fixture set (M9) is authored by a separate agent session that never sees the Round 6 instruments or entries: 12 briefs and 12 MGL songs whose files are sealed (a lead step: the lead starts that session, keeps the files in a gitignored store outside the repository and commits only their sha256 values in tests/fixtures/r6/holdout/sealed.sha256 before any registered run; R6-235 unseals and verifies them after the R6-230 evidence build freeze) and used as the holdout set of E63 and E43; the authoring session's model id and date are recorded. Data and docs only: tests/fixtures/r6/ holds the briefs with JSON target sidecars, the MGL songs and the planted-transform seed list, each with a provenance note. No C++ or CMake change, so the Qt-free core is untouched. The governance check recomputes every sha256 with `python -I` and fails on any mismatch with manifest.json.
Files: tests/fixtures/r6/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Written for the project; provenance note per file.
Deliverables: tests/fixtures/r6/manifest.json. Evidence: tests/fixtures/r6/README.md (provenance per file).
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-004), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-004), preamble S5. Named tests (test-first): governance.r6_fixture_manifest.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-004), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-004), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_fixture_manifest)"` gives Total Tests: 1. Run with `R6RX='^^(governance\.r6_fixture_manifest)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-004), preamble S8.
```

<a id="r6-005"></a>

## R6-005 - Registry-wide metric report engine and seed variance

- **Brief**: theme T2 (Research instruments in CLI and MCP); Round 6 research instruments; kind build; cost offline; paper reasons C03-R3, C20-R2, C13-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001, R6-061
- **Tests (3)**: `core.r6_registry_report`, `core.r6_seed_variance`, `cli.r6_studio_analyze_seeds`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-005) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Registry-wide metric report engine and seed variance.
Why: theme T2 (Research instruments in CLI and MCP); moves paper reasons C03-R3, C20-R2, C13-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the whole registry and seed variance are reachable through one engine and the studio CLI (C03-R3, C20-R2).
Acceptance scenarios: The engine reports every metric in the registry (count equals registry size); `studio analyze seeds --n 5` output is byte-identical across two runs; unknown values are labelled, never zero; no `analyze --all` code path exists outside this engine.
Failure that must be detectable: Count differs from the registry, a metric is silently dropped, or a second registry-wide evaluation path exists. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-005), preamble S2. Record these answers; ask nothing.
Q1: Output format? A: The R6-061 JSON envelope; result schema in docs/lab/round6/contracts/analyze-seeds.md.
Q2: Bootstrap seed? A: 20261203, 10,000 resamples, quantile7 percentiles, recorded in the output.
Q3: `midigenesis analyze --all` alias? A: Not added; experiments call only `midigenesis_ws studio ...`, and the legacy command keeps its current output so existing scripts do not change.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-005), preamble S3. Design: Own the metric engine behind every registry-wide report: a Qt-free mg_core API that evaluates every registered metric (about 110, not the 39 the legacy `midigenesis analyze` prints) with its family and unknown status, and a seed-variance aggregation that regenerates N seeds for a generator spec and reports per-metric mean, SD and a percentile bootstrap interval. The only new command is `midigenesis_ws studio analyze seeds --spec <generator spec> --n N --json` (R6-061 conventions; file src/cli/studio_analyze_seeds.cpp, collected by the studio_*.cpp glob). `studio analyze --all` is not built here: R6-069 exposes this engine in the studio family (one implementation, no second `analyze --all`); the legacy `midigenesis analyze` stays unchanged. mg_core engine (Qt-free, no I/O) over the existing metric registry (src/analysis/metric_registry.cpp); thin studio handler in mg_studio_cli registered in the R6-061 command table.
Files: src/analysis/registry_report.cpp, include/midigenesis/analysis/registry_report.h, src/cli/studio_analyze_seeds.cpp. Boundary (P2): mg_core (Qt-free): analysis; Qt-free non-core: cli.
Data and fixtures: Existing engine fixtures.
Deliverables: the files above. Evidence: cli.r6_studio_analyze_seeds golden JSON, core.r6_registry_report count log.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-005), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-005), preamble S5. Named tests (test-first): core.r6_registry_report, core.r6_seed_variance, cli.r6_studio_analyze_seeds.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-005), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-005), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_registry_report|core\.r6_seed_variance|cli\.r6_studio_analyze_seeds)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_registry_report^|core\.r6_seed_variance^|cli\.r6_studio_analyze_seeds)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-005), preamble S8.
```

<a id="r6-006"></a>

## R6-006 - Per-metric validity record (MetricCard data)

- **Brief**: theme T2 (Research instruments in CLI and MCP); Round 6 research instruments; kind build; cost offline; paper reasons C13-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (2)**: `core.r6_metric_validity`, `governance.r6_metric_validity_table`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-006) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Per-metric validity record (MetricCard data).
Why: theme T2 (Research instruments in CLI and MCP); moves paper reasons C13-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the product states per metric what has and has not been validated (C13-R1).
Acceptance scenarios: 100% of registered metrics have a card; cards say `unchecked` where no check exists (no invented status); the generated docs/lab/round6/metric-validity.md equals the registry content.
Failure that must be detectable: Any metric lacks a record or claims checked status without a cited check. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-006), preamble S2. Record these answers; ask nothing.
Q1: Who fills the records? A: The feature agent, only from status already stated in docs/lab/paper (X6 for the 5 checked metrics) and the registry itself; anything else is `unchecked`. No new literature search.
Q2: Where does the struct live? A: In metric_registry next to MetricSpec; metric_catalog.cpp reads it for export; metric_validity.cpp (mg::validity harness) is not touched.
Q3: Surfaces? A: None here; R6-199 shows the card in the studio CLI, the MCP metrics catalog and the GUI tooltip.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-006), preamble S3. Design: Add one `MetricCard` struct to the metric registry (src/analysis/metric_registry.cpp and its header; not src/analysis/metric_validity.cpp, which is the MG-287 validity harness) and fill it for every registered metric: construct, evidence status (checked / literature-only / unchecked), reference used, known failure modes and `diagnostic, not quality`. This is the only metric metadata layer: R6-138 (relation declarations) and R6-147 (documentation cards) add fields to this struct and fill them; they create no separate table. Surfaces (studio, MCP catalog, GUI tooltip) are R6-199. mg_core data only (Qt-free): the MetricCard struct sits next to MetricSpec in metric_registry.h and every registry entry fills it from status already stated in docs/lab/paper or as `unchecked`. A generator script renders docs/lab/round6/metric-validity.md from the registry with `python -I`. Core tests check that every registered metric has a card; the governance test checks the rendered table equals the registry.
Files: src/analysis/metric_registry.cpp, include/midigenesis/analysis/metric_registry.h, docs/lab/round6/metric-validity.md. Boundary (P2): mg_core (Qt-free): analysis.
Data and fixtures: Registry; X6 and paper validity notes for the 5 checked metrics.
Deliverables: the files above. Evidence: docs/lab/round6/metric-validity.md generated table.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-006), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-006), preamble S5. Named tests (test-first): core.r6_metric_validity, governance.r6_metric_validity_table.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-006), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-006), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_metric_validity|governance\.r6_metric_validity_table)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_metric_validity^|governance\.r6_metric_validity_table)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-006), preamble S8.
```

<a id="r6-007"></a>

## R6-007 - Adherence instrument in the studio CLI and MCP

- **Brief**: theme T2 (Research instruments in CLI and MCP); Round 6 research instruments; kind build; cost offline; paper reasons C01-R3, C01-R4, C04-R2, C17-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001, R6-061
- **Tests (3)**: `cli.r6_studio_adherence`, `mcp.r6_evaluate_adherence`, `core.r6_adherence_planted`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-007) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Adherence instrument in the studio CLI and MCP.
Why: theme T2 (Research instruments in CLI and MCP); moves paper reasons C01-R3, C01-R4, C04-R2, C17-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: a user or agent can ask whether a song meets its plan and brief (C01-R3/R4, C04-R2).
Acceptance scenarios: Planted mismatches (tempo, key, section count, chord) are each reported on the right field; the realised-key check uses KeyEvidence::NotesOnly, never the declared field and never the chord-root boost (changing only the chord map leaves it unchanged); the shipped estimate is shown separately and labelled.
Failure that must be detectable: A planted mismatch passes, or the key check reads the declared key or the chord map. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-007), preamble S2. Record these answers; ask nothing.
Q1: Tolerances? A: Tempo exact, metre exact, key by the notes-only realised estimate with confidence, length +/- one bar; documented per field in docs/lab/round6/contracts/adherence.md.
Q2: Which key mode is the default? A: KeyEvidence::NotesOnly for the realised-key check from the first release, so no later switch is needed; the NotesAndFinalChord value is printed beside it. Key accuracy is measured later by the theory-checker block; it does not change this default.
Q3: Does it change promptAdherence or evaluateStructureAdherence? A: No; both are already public mg_core API and stay unchanged; this feature adds wrappers only.
Q4: MCP tool budget? A: Adds one read-only tool; still within the role subsets' 20-tool limit.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-007), preamble S3. Design: Ship `midigenesis_ws studio adherence --brief <json> --plan <mgl> --score <file> --json` (R6-061 conventions; no `midigenesis` alias in Round 6: `midigenesis` keeps only its legacy commands and links exactly mg_core) and MCP `evaluate_adherence`: plan vs brief (tempo, metre, key, length, sections), score vs plan per field, realised-key estimate as a separate non-circular check, chord fit per track; per-field pass/fail plus margin. Both wrap the existing public mg_core API: promptAdherence (include/midigenesis/analysis/analysis.h) and evaluateStructureAdherence (include/midigenesis/analysis/structure_adherence.h); what is missing today is only the CLI and MCP surface. The realised-key check calls the existing `estimateKey(composition, KeyEvidence::NotesOnly)` (include/midigenesis/analysis/analysis.h, on main since 5133b933, already used by src/analysis/structure_adherence.cpp), so no key estimator is built here; the default `KeyEvidence::NotesAndFinalChord` value (bass weighted 2.0 plus a 1.25 boost on the last chord-map root, so it reads the chord map) is reported beside it as `shipped`. Thin studio handler in mg_studio_cli (src/cli/studio_adherence.cpp, collected by the studio_*.cpp glob) and an MCP tool in src/mcp/evaluation_tools.cpp (mg_mcp links mg_core only); both call the existing public mg_core adherence API and estimateKey with KeyEvidence::NotesOnly; no new core estimator.
Files: src/cli/studio_adherence.cpp, src/mcp/evaluation_tools.cpp, docs/lab/round6/contracts/adherence.md. Boundary (P2): Qt-free non-core: cli, mcp.
Data and fixtures: Planted variants of R6-004 songs.
Deliverables: the files above. Evidence: cli.r6_studio_adherence golden reports for planted cases.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-007), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-007), preamble S5. Named tests (test-first): cli.r6_studio_adherence, mcp.r6_evaluate_adherence, core.r6_adherence_planted.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-007), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-007), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted)"` gives Total Tests: 3. Run with `R6RX='^^(cli\.r6_studio_adherence^|mcp\.r6_evaluate_adherence^|core\.r6_adherence_planted)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-007), preamble S8.
```

<a id="r6-008"></a>

## R6-008 - Originality screen as a product command

- **Brief**: theme T2 (Research instruments in CLI and MCP); Round 6 research instruments; kind build; cost offline; paper reasons C19-R2, C19-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001, R6-061
- **Tests (3)**: `core.r6_screen`, `cli.r6_studio_screen`, `mcp.r6_screen`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-008) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Originality screen as a product command.
Why: theme T2 (Research instruments in CLI and MCP); moves paper reasons C19-R2, C19-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the screen is reachable and self-describing (C19-R2, C19-R3).
Acceptance scenarios: Report always contains detector, version, threshold and source labels; identical input yields a hit, transposed input is reported per the documented rule.
Failure that must be detectable: A report omits threshold or detector, or the source label is lost. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-008), preamble S2. Record these answers; ask nothing.
Q1: Threshold? A: Keep 0.35 as `uncalibrated` until E04 reports; the report says so.
Q2: Wording? A: Fixed text: near-literal screen; not a judgement of overlap risk or merit.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-008), preamble S3. Design: Run the near-literal screen (the existing screenOriginality, default threshold 0.35) from `midigenesis_ws studio screen --json` (R6-061 conventions; no `midigenesis` alias in Round 6), MCP and GUI export; reports detector name and version, threshold, compared sources with their declared provenance label (stored, not discarded), and states that it is a near-literal screen, not an overlap-risk assessment. mg_core screen API with stored provenance label (new file src/analysis/originality_screen.cpp over the existing screenOriginality); thin studio handler in mg_studio_cli (src/cli/studio_screen.cpp), MCP and GUI wrappers.
Files: src/analysis/originality_screen.cpp, src/cli/studio_screen.cpp, src/mcp/inspection_tools.cpp. Boundary (P2): mg_core (Qt-free): analysis; Qt-free non-core: cli, mcp.
Data and fixtures: Independent fixtures only.
Deliverables: the files above. Evidence: cli.r6_studio_screen golden report.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-008), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-008), preamble S5. Named tests (test-first): core.r6_screen, cli.r6_studio_screen, mcp.r6_screen.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-008), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-008), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_screen|cli\.r6_studio_screen|mcp\.r6_screen)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_screen^|cli\.r6_studio_screen^|mcp\.r6_screen)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-008), preamble S8.
```

<a id="r6-009"></a>

## R6-009 - Plan replay and reproduce for MGL songs

- **Brief**: theme T6 (Reproducibility); Round 6 research instruments; kind build; cost offline; paper reasons C20-R4, C03-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-003, R6-061
- **Tests (2)**: `cli.r6_studio_reproduce_mgl`, `mcp.r6_plan_replay`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-009) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Plan replay and reproduce for MGL songs.
Why: theme T6 (Reproducibility); moves paper reasons C20-R4, C03-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the deterministic path from a recorded plan is re-executable (C20-R4).
Acceptance scenarios: Re-realising stored MGL plans reproduces recorded SMF hashes on the same build; mismatches are listed per track.
Failure that must be detectable: Any stored offline plan fails to reproduce on the build that recorded it. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-009), preamble S2. Record these answers; ask nothing.
Q1: Different build? A: Report build mismatch from R6-003 provenance; compare anyway and label.
Q2: Scope of `recorded`? A: Plan text and output hashes; transcripts stay opt-in and are not needed.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-009), preamble S3. Design: `midigenesis_ws studio reproduce --mgl <file> --seed <s> [--expect-sha256 <h>] --json` (R6-061 conventions) covers the MGL path: from a stored plan (including LLM-written plans such as the MG-286 accepted MGL files) re-realise and compare SMF sha256 with the recorded output; the legacy `midigenesis reproduce generation_settings.json` keeps working unchanged and gains no MGL input (no `midigenesis` alias in Round 6; MGL replay is a studio command only); `plan.replay` MCP tool (read-only). mg_core replay API (new file src/mgl/replay.cpp, Qt-free, no I/O beyond the caller's buffers) used by the studio handler src/cli/studio_reproduce.cpp registered in the R6-061 command table; the legacy reproduce command in src/cli/main.cpp is not changed. Tests re-realise the R6-004 MGL songs and stored workspace plans twice and compare SMF sha256 per track.
Files: src/cli/studio_reproduce.cpp, src/mgl/replay.cpp. Boundary (P2): mg_core (Qt-free): mgl; Qt-free non-core: cli.
Data and fixtures: R6-004 MGL songs and stored plans in workspace fixtures.
Deliverables: the files above. Evidence: cli.r6_studio_reproduce_mgl report.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-009), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-009), preamble S5. Named tests (test-first): cli.r6_studio_reproduce_mgl, mcp.r6_plan_replay.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-009), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-009), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_studio_reproduce_mgl|mcp\.r6_plan_replay)"` gives Total Tests: 2. Run with `R6RX='^^(cli\.r6_studio_reproduce_mgl^|mcp\.r6_plan_replay)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-009), preamble S8.
```

<a id="r6-010"></a>

## R6-010 - Objective-conflict diagnostic, Chebyshev ranking and unknown policy

- **Brief**: theme T12 (Selection and metric honesty); Round 6 research instruments; kind build; cost offline; paper reasons C14-R1, C14-R2, C14-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (3)**: `core.r6_objective_conflict`, `core.r6_chebyshev`, `core.r6_unknown_policy`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-010) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Objective-conflict diagnostic, Chebyshev ranking and unknown policy.
Why: theme T12 (Selection and metric honesty); moves paper reasons C14-R1, C14-R2, C14-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: selection states whether its objectives conflict and how unknowns were handled (C14).
Acceptance scenarios: Known pools give expected tau and fronts; all rankers use one unknown policy; missingness rate printed.
Failure that must be detectable: Two rankers disagree on unknown handling, or the diagnostic is absent from the report. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-010), preamble S2. Record these answers; ask nothing.
Q1: Which unknown policy? A: Exclude from the objective and count, never impute zero; ranking reports n per objective.
Q2: Default ranker? A: Unchanged until E11 reports.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-010), preamble S3. Design: Before Pareto ranking report pairwise objective conflict (Kendall tau over the pool) and front size; add Chebyshev scalarisation and a weight sweep as selectable rankers; one documented policy for unknown values used by every ranker, with the missingness rate reported. mg_core only (Qt-free): the conflict diagnostic, Chebyshev scalariser, weight sweep and unknown policy live in src/analysis/ranking.cpp behind ranking.h, and every existing ranker calls the one unknown-policy function. Core tests use synthetic pools with known tau, front size and missingness; no CLI or Qt change here.
Files: src/analysis/ranking.cpp, include/midigenesis/analysis/ranking.h. Boundary (P2): mg_core (Qt-free): analysis.
Data and fixtures: Synthetic pools with known structure.
Deliverables: the files above. Evidence: core test vectors.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-010), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-010), preamble S5. Named tests (test-first): core.r6_objective_conflict, core.r6_chebyshev, core.r6_unknown_policy.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-010), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-010), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_objective_conflict|core\.r6_chebyshev|core\.r6_unknown_policy)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_objective_conflict^|core\.r6_chebyshev^|core\.r6_unknown_policy)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-010), preamble S8.
```

<a id="r6-011"></a>

## R6-011 - Lab command surface for library-only capabilities

- **Brief**: theme T2 (Research instruments in CLI and MCP); Round 6 research instruments; kind build; cost offline; paper reasons C14-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001, R6-061
- **Tests (1)**: `cli.r6_studio_lab_commands`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-011) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Lab command surface for library-only capabilities.
Why: theme T2 (Research instruments in CLI and MCP); moves paper reasons C14-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: library-only capabilities become reachable for experiments (G2).
Acceptance scenarios: Each listed capability runs from the CLI with fixed seeds and produces identical output twice; `lab arm --arm A0` reproduces the midi_sha256 of the matching A0 cell of .autonomy/evidence/MG-286/real-comparative-report-20261202.json on the build that recorded it, or reports the engine drift per cell; `lab arm --arm P-text|P-hint` gives the same SMF bytes as the matching `midigenesis generate` call on the same build.
Failure that must be detectable: A capability still needs a test binary to run. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-011), preamble S2. Record these answers; ask nothing.
Q1: Stable interface? A: Marked experimental in help text; not part of the user guide.
Q2: Provider calls? A: None; offline only.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-011), preamble S3. Design: `midigenesis_ws studio lab <capability> --json` subcommands (R6-061 conventions; no `midigenesis` alias in Round 6) for capabilities reachable only from tests: critic ablation, critique loop (including the MG-281 A1 refinement used by the MG-286 A4 arm), QD search, retry runner, the MG-286 offline arms as `studio lab arm --arm A0|A1|A2|A3 --prompt <text> --seed N` through the existing bench::generateArm (include/midigenesis/evolution/comparative_benchmark.h, today reachable only from tests/tools/real_validation.cpp; A0 prompt compiler -> algorithmic planner -> composeSong through ai::compilePrompt and ai::planFromConstraints in include/midigenesis/ai/ai.h; A2 the same plan through the MGL migration and compiler; A3 a direct preset request; A1 A2 plus the MG-281 refinement), and the two parser-only stand-ins of the X8 study (docs/lab/paper/exp/x8-results.md) as `--arm P-text` (the prompt text alone, as `midigenesis generate --prompt TEXT --seed S`) and `--arm P-hint` (adds the prompt's tempo hint and, when the genre hint names a preset, `--preset`), printing the compiled ConstraintSet (including the parsed genre) and the realised SMF sha256; each prints a manifest; documented as research commands. Thin studio handler in mg_studio_cli (src/cli/studio_lab.cpp, collected by the studio_*.cpp glob) over a Qt-free mg_core facade (src/evolution/lab.cpp) that wraps the critic-ablation, critique-loop, QD-search and retry-runner functions and the A0-A3 arm construction the tests call today, so no test binary is needed. Tests run each subcommand twice with fixed seeds and compare the JSON byte for byte; no Qt and no provider call.
Files: src/cli/studio_lab.cpp, src/evolution/lab.cpp. Boundary (P2): mg_core (Qt-free): evolution; Qt-free non-core: cli.
Data and fixtures: R6-004 fixtures.
Deliverables: the files above. Evidence: cli.r6_studio_lab_commands transcript.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-011), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-011), preamble S5. Named tests (test-first): cli.r6_studio_lab_commands.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-011), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-011), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_studio_lab_commands)"` gives Total Tests: 1. Run with `R6RX='^^(cli\.r6_studio_lab_commands)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-011), preamble S8.
```

<a id="r6-012"></a>

## R6-012 - Recurrence ceilings and guards on campaigns

- **Brief**: theme T7 (Plan-field realisation and seams); Round 6 plan fields and seams; kind build; cost offline; paper reasons C17-R2, C13-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (2)**: `core.r6_recurrence_ceiling`, `core.r6_campaign_guards`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-012) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Recurrence ceilings and guards on campaigns.
Why: theme T7 (Plan-field realisation and seams); moves paper reasons C17-R2, C13-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: search cannot exceed declared recurrence silently (C17-R2, C13-R3).
Acceptance scenarios: A campaign that raises exact recurrence past the ceiling is flagged and not selected; guards run on all evolution paths.
Failure that must be detectable: A guarded campaign selects a candidate over the ceiling. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-012), preamble S2. Record these answers; ask nothing.
Q1: Default ceiling? A: From the plan's THEME declaration; none declared means no ceiling and a note.
Q2: Guard failure action? A: Reject and record; no silent repair.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-012), preamble S3. Design: Implement the recurrence upper bound the plan promises (alarm when exact recurrence exceeds the plan ceiling) and apply the MCP evolution guards to campaign and staged campaign. mg_core evolution (Qt-free): campaign.cpp and staged_campaign.cpp call one recurrence-ceiling check and the existing MCP evolution guards (melody_guards.cpp) on every accepted candidate. No CLI or Qt change. Core tests run seeded campaigns that exceed the plan ceiling and check the alarm and the guard decisions.
Files: src/evolution/campaign.cpp, src/evolution/staged_campaign.cpp, src/evolution/melody_guards.cpp. Boundary (P2): mg_core (Qt-free): evolution.
Data and fixtures: Seeded campaigns on R6-004 songs.
Deliverables: the files above. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-012), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-012), preamble S5. Named tests (test-first): core.r6_recurrence_ceiling, core.r6_campaign_guards.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-012), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-012), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_recurrence_ceiling|core\.r6_campaign_guards)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_recurrence_ceiling^|core\.r6_campaign_guards)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-012), preamble S8.
```

<a id="r6-013"></a>

## R6-013 - TENSION and CADENCE realisation

- **Brief**: theme T7 (Plan-field realisation and seams); Round 6 plan fields and seams; kind build; cost offline; paper reasons C17-R4, C02-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (2)**: `core.r6_tension_realised`, `core.r6_cadence_realised`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-013) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. TENSION and CADENCE realisation.
Why: theme T7 (Plan-field realisation and seams); moves paper reasons C17-R4, C02-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: declared fields are realised or reported as not realised (C17-R4, C02-R3).
Acceptance scenarios: Realised tension curve correlates with the declared curve above the frozen threshold on fixtures; cadence targets are met at declared ends; unrealised fields are flagged.
Failure that must be detectable: A declared field is silently ignored. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-013), preamble S2. Record these answers; ask nothing.
Q1: Threshold? A: Spearman rho >= 0.7 per song on fixtures, fixed before implementation.
Q2: Byte identity of old songs? A: Songs without these fields keep their hashes; fixture hash changes are versioned explicitly.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-013), preamble S3. Design: Realise the TENSION curve (density, register, dynamics) and CADENCE targets at phrase and section ends, or flag the field as declared-not-realised; engines receive position-in-form cues. mg_core MGL compiler and generators (Qt-free): the compiler passes TENSION and CADENCE targets and a position-in-form cue to narrative_energy.cpp and phrase_architecture.cpp, or marks the field declared-not-realised. Historical fixture hashes are preserved or versioned explicitly. Core tests compile planted TENSION and CADENCE plans and check density, register, dynamics and phrase-end chords.
Files: src/mgl/compiler.cpp, src/generators/narrative_energy.cpp, src/generators/phrase_architecture.cpp. Boundary (P2): mg_core (Qt-free): generators, mgl.
Data and fixtures: R6-004 MGL songs with TENSION/CADENCE.
Deliverables: the files above. Evidence: core test report.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-013), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-013), preamble S5. Named tests (test-first): core.r6_tension_realised, core.r6_cadence_realised.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-013), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-013), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_tension_realised|core\.r6_cadence_realised)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_tension_realised^|core\.r6_cadence_realised)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-013), preamble S8.
```

<a id="r6-014"></a>

## R6-014 - Seam metrics (frozen before any boundary-aware engine)

- **Brief**: theme T7 (Plan-field realisation and seams); Round 6 plan fields and seams; kind build; cost offline; paper reasons C02-R3, C17-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001, R6-006, R6-177, R6-217
- **Tests (2)**: `core.r6_seam_metrics`, `governance.r6_seam_contract_frozen`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-014) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Seam metrics (frozen before any boundary-aware engine).
Why: theme T7 (Plan-field realisation and seams); moves paper reasons C02-R3, C17-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: seams become measurable with definitions fixed before any engine is tuned (C02-R3, C17-R3).
Acceptance scenarios: Seam metrics computed for all boundaries of the R6-004 songs; the contract file hash is recorded before R6-200 or R6-201 start; no generator source changes in this feature.
Failure that must be detectable: Seam metrics missing on any boundary, or a definition changes after an engine feature started without a deviation entry. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-014), preamble S2. Record these answers; ask nothing.
Q1: Why a separate feature? A: E17 measures engines against these metrics, so the metrics must be frozen first and come from the classifier, not from the engine that is built to move them.
Q2: Metric validity? A: Recorded as `unchecked` in the R6-006 MetricCard.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-014), preamble S3. Design: Add seam metrics to the registry and freeze their definitions before any engine change: pitch jump and density step across each section boundary, harmonic continuity across the boundary, and cadence-at-boundary computed on realised notes by R6-217's realised-notes cadence checker (its notes-to-chord labeller turns the bass and soprano at the phrase end into roman numerals in the R6-177 notes_only key, then theory::classifyCadence classifies them), not by any engine-side rule. Definitions follow the boundary conventions already cited for C02-R3 (closing tonic and long notes at real boundaries) and are frozen in docs/lab/round6/contracts/seam-metrics.md; this feature changes no engine. The boundary-aware engines are R6-200 (melody) and R6-201 (transitions), which may not call these metric functions. mg_core analysis only (Qt-free): the seam metrics are registry entries in src/analysis/metric_form.cpp that call the R6-217 realised-notes cadence checker through its header and compute pitch-jump, density-step and continuity values per boundary. The contract file is written and hashed first; a governance test fails if it changes after R6-200 or R6-201 start, and core tests compute every boundary of the R6-004 songs.
Files: src/analysis/metric_form.cpp, docs/lab/round6/contracts/seam-metrics.md. Boundary (P2): mg_core (Qt-free): analysis.
Data and fixtures: R6-004 songs.
Deliverables: the files above. Evidence: core test report, docs/lab/round6/contracts/seam-metrics.md sha256.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-014), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-014), preamble S5. Named tests (test-first): core.r6_seam_metrics, governance.r6_seam_contract_frozen.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-014), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-014), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_seam_metrics|governance\.r6_seam_contract_frozen)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_seam_metrics^|governance\.r6_seam_contract_frozen)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-014), preamble S8.
```

<a id="r6-015"></a>

## R6-015 - Parameter integrity: density, energy and integer checks

- **Brief**: theme T7 (Plan-field realisation and seams); Round 6 plan fields and seams; kind build; cost offline; paper reasons C03-R2, C16-R1, C16-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (2)**: `core.r6_energy_response`, `cli.r6_param_integrity`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-015) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Parameter integrity: density, energy and integer checks.
Why: theme T7 (Plan-field realisation and seams); moves paper reasons C03-R2, C16-R1, C16-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: every declared parameter value acts or is reported (C03-R2, C16).
Acceptance scenarios: Fractional input yields a warning or error, never silent truncation; energy 0.1 and 0.4 differ; tests pass.
Failure that must be detectable: Any parameter value is silently ignored. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-015), preamble S2. Record these answers; ask nothing.
Q1: Error or warning? A: Warning plus rounding, recorded in the manifest; `--strict` makes it an error.
Q2: Hash changes? A: Versioned fixture hash changes for the energy fix.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-015), preamble S3. Design: Reject or round-and-warn fractional values where only integers act (no silent truncation); remove the 0-0.5 drum energy dead zone or document it as a step; expose a velocity parameter; parameter changes that have no effect are reported. The new src/cli/param_parse.cpp is appended to the explicit `add_executable(midigenesis ...)` source list in src/CMakeLists.txt; `midigenesis` still links exactly mg_core. Qt-free mg_core generator fixes (energy response in percussion_composition.cpp, integer handling in groove_algorithms.cpp) plus one shared parameter parser in src/cli/param_parse.cpp used by the legacy `midigenesis` commands, which still link only mg_core. Core tests sweep the energy grid and check that 0.1 and 0.4 differ; a CLI test feeds fractional and no-effect values and checks the warning, the rounding record and `--strict`.
Files: src/generators/groove_algorithms.cpp, src/generators/percussion_composition.cpp, src/cli/param_parse.cpp, src/CMakeLists.txt. Boundary (P2): mg_core (Qt-free): generators; Qt-free non-core: cli.
Data and fixtures: Parameter grid on one fixture song.
Deliverables: the files above. Evidence: cli.r6_param_integrity transcript.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-015), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-015), preamble S5. Named tests (test-first): core.r6_energy_response, cli.r6_param_integrity.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-015), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-015), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_energy_response|cli\.r6_param_integrity)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_energy_response^|cli\.r6_param_integrity)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-015), preamble S8.
```

<a id="r6-016"></a>

## R6-016 - Development detector

- **Brief**: theme T7 (Plan-field realisation and seams); Round 6 plan fields and seams; kind build; cost offline; paper reasons C02-R2, C15-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001, R6-018
- **Tests (1)**: `core.r6_development_detector`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-016) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Development detector.
Why: theme T7 (Plan-field realisation and seams); moves paper reasons C02-R2, C15-R2 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: development becomes detectable (C02-R2).
Acceptance scenarios: Planted developments in fixtures are found by type; error rates are left to E04.
Failure that must be detectable: Planted developments are not found at all. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-016), preamble S2. Record these answers; ask nothing.
Q1: Thresholds? A: Fixed in code with a documented default; calibrated by E04.
Q2: Voices? A: Top voice now; all voices via R6-019.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-016), preamble S3. Design: Detect developed (varied, transposed, re-rhythmed) motif occurrences, not only exact recurrence; report occurrence type. mg_core analysis (Qt-free): metric_development.cpp classifies motif occurrences as exact, transposed, varied or re-rhythmed using the R6-018 planted-transform labels as test oracle. No CLI or Qt change. Core tests run the detector on R6-018 transform outputs and check type and location per planted occurrence.
Files: src/analysis/metric_development.cpp. Boundary (P2): mg_core (Qt-free): analysis.
Data and fixtures: Planted variants from R6-018 transform suite.
Deliverables: the files above. Evidence: core test report.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-016), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-016), preamble S5. Named tests (test-first): core.r6_development_detector.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-016), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-016), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_development_detector)"` gives Total Tests: 1. Run with `R6RX='^^(core\.r6_development_detector)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-016), preamble S8.
```

<a id="r6-017"></a>

## R6-017 - Brief-constraint re-check gate

- **Brief**: theme T4 (Provider fault injection, re-check gate and revision strategies); Round 6 plan fields and seams; kind build; cost offline; paper reasons C06-R2, C06-R4, C12-R4, C01-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-007
- **Tests (3)**: `core.r6_recheck_gate`, `core.r6_plan_brief_conflict`, `core.r6_plan_brief_scripted_approval`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-017) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Brief-constraint re-check gate.
Why: theme T4 (Provider fault injection, re-check gate and revision strategies); moves paper reasons C06-R2, C06-R4, C12-R4, C01-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: revisions cannot silently undo satisfied constraints (C06-R2) and plan drift is visible (C01-R3).
Acceptance scenarios: A revision that breaks a satisfied constraint is refused with the field named; a plan-vs-brief tempo conflict is reported; with no approval the brief value is kept; a scripted approver in the tests (flag set) gets the plan value and the decision is recorded; no step waits for a person.
Failure that must be detectable: A breaking revision commits, or a plan tempo overrides the brief silently. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-017), preamble S2. Record these answers; ask nothing.
Q1: Override? A: Only through the explicit `acceptPlanValue` field or `--accept-plan-value` flag, recorded in the revision and manifest; the documented default for experiments is no flag (brief value kept, conflict reported).
Q2: Interactive prompt? A: None in this feature; the GUI may offer the same choice later through the same field, and tests use a scripted approver.
Q3: Provider calls? A: None in tests; mock replies.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-017), preamble S3. Design: Before committing a revision re-check every previously satisfied brief constraint (tempo, key, length, sections) with the adherence instrument; when an accepted plan's tempo or metre differs from the brief, record a visible conflict instead of replacing silently. The decision is an explicit, scriptable approval: the API field `acceptPlanValue` (CLI flag `--accept-plan-value <field>` on the studio song commands) accepts the plan value; without it the brief value is kept and the conflict is reported. The decision and its source are recorded in the revision and the run manifest. Orchestration layer in mg_core (Qt-free): critique_iteration.cpp re-checks every previously satisfied brief constraint through the R6-007 adherence API before a commit, and llm_song_plan.cpp records plan-brief conflicts with the scriptable approval field; no new provider behaviour. Core tests use mock-scripted plans that break a satisfied constraint or change tempo and check the conflict record and the scripted approval path.
Files: src/orchestration/critique_iteration.cpp, src/orchestration/llm_song_plan.cpp. Boundary (P2): mg_core (Qt-free): orchestration.
Data and fixtures: R6-004 briefs with planted conflicts; mock provider replies.
Deliverables: the files above. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-017), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-017), preamble S5. Named tests (test-first): core.r6_recheck_gate, core.r6_plan_brief_conflict, core.r6_plan_brief_scripted_approval.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-017), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-017), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_recheck_gate|core\.r6_plan_brief_conflict|core\.r6_plan_brief_scripted_approval)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_recheck_gate^|core\.r6_plan_brief_conflict^|core\.r6_plan_brief_scripted_approval)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-017), preamble S8.
```

<a id="r6-018"></a>

## R6-018 - Planted-transform suite

- **Brief**: theme T5 (Detector and validator calibration); Round 6 detector and validator calibration; kind build; cost offline; paper reasons none.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-004
- **Tests (1)**: `core.r6_transform_suite`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-018) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Planted-transform suite.
Why: theme T5 (Detector and validator calibration); enables the experiments of theme T5.
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: detectors can be scored against independent labels (G3).
Acceptance scenarios: Each transform is deterministic per seed and its label file lists every planted occurrence.
Failure that must be detectable: Labels disagree with the transformed notes. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-018), preamble S2. Record these answers; ask nothing.
Q1: Labels independent? A: Yes, from construction, never from the detector under test.
Q2: Transform sizes? A: Documented parameter grid frozen in E04.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-018), preamble S3. Design: Deterministic transforms with ground-truth labels: transpose, re-rhythm, ornament, inner-voice placement, reharmonise, fragment, augment; each output records what was planted where. mg_core library (Qt-free) in src/analysis/transform_suite.cpp: deterministic seeded transforms that each emit a label file of what was planted where, plus a small test tool that writes the planted sets. Core tests check determinism (byte-identical reruns) and that each label matches the transformed notes.
Files: src/analysis/transform_suite.cpp, tests/r6/transforms/. Boundary (P2): mg_core (Qt-free): analysis.
Data and fixtures: R6-004 songs.
Deliverables: tests/r6/transforms/labels/*.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-018), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-018), preamble S5. Named tests (test-first): core.r6_transform_suite.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-018), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-018), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_transform_suite)"` gives Total Tests: 1. Run with `R6RX='^^(core\.r6_transform_suite)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-018), preamble S8.
```

<a id="r6-019"></a>

## R6-019 - All-voices fingerprints and inner-voice motif search

- **Brief**: theme T5 (Detector and validator calibration); Round 6 detector and validator calibration; kind build; cost offline; paper reasons C18-R2, C14-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-016
- **Tests (2)**: `core.r6_all_voices_fingerprint`, `core.r6_inner_voice_motif`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-019) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. All-voices fingerprints and inner-voice motif search.
Why: theme T5 (Detector and validator calibration); moves paper reasons C18-R2, C14-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: detection covers inner voices (C18-R2).
Acceptance scenarios: Inner-voice planted motifs are found; top-voice results unchanged.
Failure that must be detectable: Inner-voice plants never found. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-019), preamble S2. Record these answers; ask nothing.
Q1: Performance budget? A: <= 2x current analysis time on fixtures; measured.
Q2: Default? A: All voices on; top-only selectable.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-019), preamble S3. Design: Fingerprint and motif search over all voices, not only the top note; near-duplicate similarity uses the same fingerprints. mg_core analysis (Qt-free): diversity.cpp and motif_search.cpp switch from top-note to all-voice fingerprints behind one function used by motif search and near-duplicate similarity. Existing metric values change only where documented and versioned. Core tests plant inner-voice motifs from R6-018 and check they are found and that similarity uses the same fingerprints.
Files: src/analysis/diversity.cpp, src/analysis/motif_search.cpp. Boundary (P2): mg_core (Qt-free): analysis.
Data and fixtures: R6-018 outputs.
Deliverables: the files above. Evidence: core test report.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-019), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-019), preamble S5. Named tests (test-first): core.r6_all_voices_fingerprint, core.r6_inner_voice_motif.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-019), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-019), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_all_voices_fingerprint|core\.r6_inner_voice_motif)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_all_voices_fingerprint^|core\.r6_inner_voice_motif)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-019), preamble S8.
```

<a id="r6-020"></a>

## R6-020 - E04 detector calibration run

- **Brief**: theme T5 (Detector and validator calibration); Round 6 detector and validator calibration; kind experiment; cost offline; paper reasons C15-R2, C18-R2, C19-R2, C14-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-018, R6-019, R6-008, R6-061, R6-230, R6-127
- **Tests (1)**: `research.r6_e04`
- **Experiment**: E04 (experiments-r6.md#e04, entry sha256 `ec834809ae110995487865112d66f68620ca5c0b82fb1c36bb0aef797cdcfe80`); weight contrast; family C15-R2; moves C15-R2

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-020) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E04 detector calibration run.
Why: theme T5 (Detector and validator calibration); moves paper reasons C15-R2, C18-R2, C19-R2, C14-R3 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E04: What are the recall and false-positive rates of the all-voices motif finder, the development detector and the originality screen on planted transforms? The feature runs the preregistered entry E04 (experiments-r6.md#e04, entry sha256 `ec834809ae110995487865112d66f68620ca5c0b82fb1c36bb0aef797cdcfe80`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded (including null or contrary) with manifest.
Failure that must be detectable: See E04 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-020), preamble S2. Record these answers; ask nothing.
Q1: Threshold tuning? A: Not on the test split; one calibration/test split by song is shared with E32 and frozen before either entry runs.
Q2: Scope against E32? A: Disjoint: E04 owns within-song recurrence and screen detectors; E32 owns the album near-duplicate guard; a detector is calibrated in one entry only.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-020), preamble S3. Design: Run E04 through the studio CLI (R6-061): score the within-song detectors (all-voices motif finder R6-019, development detector R6-016, originality screen R6-008) against planted labels on the split frozen for E32 (12 calibration and 12 test songs by the same seed list); negatives are independent R6-004 songs, engine-generated songs from other generator families and the MG-286 stored MGL files. The cross-track near-duplicate guard and its comparison detectors are calibrated only in E32, never here. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E04`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. The detectors are the shipped R6-019, R6-016 and R6-008 code, run through studio commands on the R6-018 planted sets. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e04/, docs/lab/round6/results/E-04/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-018 labelled set.
Registered analysis: from E04 (experiments-r6.md#e04, entry sha256 `ec834809ae110995487865112d66f68620ca5c0b82fb1c36bb0aef797cdcfe80`) per P6.
Deliverables: manifest.json, attempts.jsonl. Evidence: docs/lab/round6/results/E-04/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-020), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-020), preamble S5. Named tests (test-first): research.r6_e04.
Experiment order: freeze check of E04, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-020), preamble S6. Compare plan.md `Registered analysis` with E04.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-020), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e04)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e04)'`.
Experiment: `python -I scripts/r6/run_experiment.py E04` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-020), preamble S8. Report the outcome of E04 with its quoted Back-to-the-paper field.
```

<a id="r6-021"></a>

## R6-021 - E05 validator error-rate study

- **Brief**: theme T5 (Detector and validator calibration); Round 6 detector and validator calibration; kind experiment; cost offline; paper reasons C05-R2, C05-R3, C01-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-061, R6-230, R6-127
- **Tests (1)**: `research.r6_e05`
- **Experiment**: E05 (experiments-r6.md#e05, entry sha256 `15a5103e315b9b6f1cbdb2745dadb7c0008a059b9c44be8d024811a565673197`); weight contrast; family C05-R2; moves C05-R2

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-021) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E05 validator error-rate study.
Why: theme T5 (Detector and validator calibration); moves paper reasons C05-R2, C05-R3, C01-R2 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E05: How often do parse, semantic and lint checks pass invalid MGL or reject valid MGL, and are malformed patches visible on the patch path? The feature runs the preregistered entry E05 (experiments-r6.md#e05, entry sha256 `15a5103e315b9b6f1cbdb2745dadb7c0008a059b9c44be8d024811a565673197`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded (including null or contrary) with manifest.
Failure that must be detectable: See E05 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-021), preamble S2. Record these answers; ask nothing.
Q1: Label source? A: Construction only (seeded edits of known-valid songs).
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-021), preamble S3. Design: Run E05: seeded valid and invalid MGL patches with labels from construction; measure false-pass and false-reject of parse, semantic and lint checks and patch-path visibility. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E05`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e05/, docs/lab/round6/results/E-05/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Generated labelled patch set (frozen).
Registered analysis: from E05 (experiments-r6.md#e05, entry sha256 `15a5103e315b9b6f1cbdb2745dadb7c0008a059b9c44be8d024811a565673197`) per P6.
Deliverables: manifest.json. Evidence: docs/lab/round6/results/E-05/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-021), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-021), preamble S5. Named tests (test-first): research.r6_e05.
Experiment order: freeze check of E05, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-021), preamble S6. Compare plan.md `Registered analysis` with E05.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-021), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e05)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e05)'`.
Experiment: `python -I scripts/r6/run_experiment.py E05` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-021), preamble S8. Report the outcome of E05 with its quoted Back-to-the-paper field.
```

<a id="r6-022"></a>

## R6-022 - E01 local determinism census and /fp ablation

- **Brief**: theme T6 (Reproducibility); Round 6 reproducibility and persistence; kind experiment; cost offline; paper reasons C20-R1, C03-R4, C20-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-003, R6-009, R6-061, R6-230
- **Tests (1)**: `research.r6_e01`
- **Experiment**: E01 (experiments-r6.md#e01, entry sha256 `9a5770754546b074f47c635c2cf9e117cdcf2ff1770813312d7ad722e136bb68`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-022) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E01 local determinism census and /fp ablation.
Why: theme T6 (Reproducibility); moves paper reasons C20-R1, C03-R4, C20-R3 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E01: Is offline realisation byte-identical across repeated runs and across two build configurations of the installed MSVC toolchain on this machine, and does the /fp mode matter? The feature runs the preregistered entry E01 (experiments-r6.md#e01, entry sha256 `9a5770754546b074f47c635c2cf9e117cdcf2ff1770813312d7ad722e136bb68`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest; per-build hash tables attached.
Failure that must be detectable: See E01 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-022), preamble S2. Record these answers; ask nothing.
Q1: Second toolchain or machine? A: Not part of the pass. Pass = local census (same-build repeat and core-only build) plus the /fp ablation. A second toolchain or machine is an optional extension (not part of pass; needs a separate owner decision).
Q2: Workflow change? A: None; no GitHub Actions job, no artefact download, no `gh` call.
Q3: Label? A: Results are labelled per build configuration and toolchain version; nothing is called cross-machine.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-022), preamble S3. Design: Run E01 through the studio CLI (R6-061) on the local machine only: same-build repeat of the installed toolchain's Release build, a second build configuration of the same toolchain (the Qt-free core-only Release tree, where the studio commands run through R6-061's Qt-free host `midigenesis_studio_core`, since the core presets build no midigenesis_ws), and a /fp:fast probe build as ablation; realise the frozen census and compare SMF sha256. A second toolchain or machine arm (for example a CI run or VS 2022 Build Tools side by side) is an optional extension (not part of pass; needs network, CI minutes or an install, so a separate owner decision). Experiment via the R6-002 runner; builds in the agent's warm slot (Release, core-only Release, and one extra /fp:fast tree) at below-normal priority. Arm 1 and the /fp:fast probe call `midigenesis_ws studio`, arm 2 calls the Qt-free `midigenesis_studio_core` host of the core tree with the same command file, and the runner compares SMF sha256 per song and seed. No product source change, so mg_core stays Qt-free; the research ctest checks the hash-table schema and a planted mismatch on a dry run.
Files: tests/r6/e01/, docs/lab/round6/results/E-01/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Engine fixtures plus R6-004 MGL songs.
Registered analysis: from E01 (experiments-r6.md#e01, entry sha256 `9a5770754546b074f47c635c2cf9e117cdcf2ff1770813312d7ad722e136bb68`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-01/result.md, hash tables per build configuration.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-022), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-022), preamble S5. Named tests (test-first): research.r6_e01.
Experiment order: freeze check of E01, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-022), preamble S6. Compare plan.md `Registered analysis` with E01.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-022), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e01)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e01)'`.
Experiment: `python -I scripts/r6/run_experiment.py E01` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-022), preamble S8. Report the outcome of E01 with its quoted Back-to-the-paper field.
```

<a id="r6-023"></a>

## R6-023 - Archive data-only renders and cross-version fixture

- **Brief**: theme T6 (Reproducibility); Round 6 reproducibility and persistence; kind build; cost offline; paper reasons C09-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-003
- **Tests (2)**: `core.r6_archive_data_only`, `core.r6_archive_cross_version`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-023) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Archive data-only renders and cross-version fixture.
Why: theme T6 (Reproducibility); moves paper reasons C09-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: archives are readable without MidiGenesis (C09-R4).
Acceptance scenarios: Archive contains SMF and note JSON matching the score; the committed fixture opens and reproduces.
Failure that must be detectable: Notes cannot be read without MidiGenesis code. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-023), preamble S2. Record these answers; ask nothing.
Q1: Size cost? A: Measured and reported; renders optional with default on.
Q2: Transcripts? A: Still excluded by default.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-023), preamble S3. Design: Portable archives include data-only renders (SMF per revision head and a plain JSON note list) so a reader without MidiGenesis gets notes; add a cross-version archive fixture opened by every later build. mg_core workspace (Qt-free): archive.cpp writes an SMF per revision head and a JSON note list into the portable archive, and archive_container.cpp reads them without the project database. A cross-version archive fixture is committed under tests/fixtures/r6/archive/. Core tests open the fixture with the current build and read the data-only renders with a stdlib reader.
Files: src/workspace/archive.cpp, src/workspace/archive_container.cpp, tests/fixtures/r6/archive/. Boundary (P2): mg_core (Qt-free): workspace.
Data and fixtures: R6-004 songs.
Deliverables: the files above. Evidence: core test report.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-023), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-023), preamble S5. Named tests (test-first): core.r6_archive_data_only, core.r6_archive_cross_version.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-023), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-023), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_archive_data_only|core\.r6_archive_cross_version)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_archive_data_only^|core\.r6_archive_cross_version)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-023), preamble S8.
```

<a id="r6-025"></a>

## R6-025 - CLI and MCP promote and merge

- **Brief**: theme T14 (Persistence measurement); Round 6 reproducibility and persistence; kind build; cost offline; paper reasons C09-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (2)**: `cli.r6_ws_promote_merge`, `mcp.r6_promote_merge`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-025) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. CLI and MCP promote and merge.
Why: theme T14 (Persistence measurement); moves paper reasons C09-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: persistence experiments can be scripted (C09-R3).
Acceptance scenarios: Promote and merge from CLI give the same revisions as the GUI path on fixtures; stale revisions are refused.
Failure that must be detectable: CLI result differs from GUI path. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-025), preamble S2. Record these answers; ask nothing.
Q1: Autonomous promotion? A: No; command requires an explicit flag naming the branch, as user promotion.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-025), preamble S3. Design: Script draft-branch promotion and merge from `midigenesis_ws` and MCP (explicit user action, same checks as the GUI: locks, stale revision refusal, conflict report). Workspace service API, no new mutable store: midigenesis_ws handlers in src/cli_ws/ and the MCP song-workspace tools call the existing promote and merge service functions with the same lock, stale-revision and conflict checks as the GUI. The Qt dependency stays in the midigenesis_ws host and mg_workspace_qt; mg_core is unchanged. CLI and MCP tests script promotion and merge on fixture projects, including a stale revision and a locked region.
Files: src/cli_ws/, src/mcp/song_workspace_tools.cpp. Boundary (P2): Qt-free non-core: mcp; Qt: cli_ws.
Data and fixtures: Workspace fixtures.
Deliverables: the files above. Evidence: cli transcript.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-025), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-025), preamble S5. Named tests (test-first): cli.r6_ws_promote_merge, mcp.r6_promote_merge.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-025), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-025), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_ws_promote_merge|mcp\.r6_promote_merge)"` gives Total Tests: 2. Run with `R6RX='^^(cli\.r6_ws_promote_merge^|mcp\.r6_promote_merge)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-025), preamble S8.
```

<a id="r6-026"></a>

## R6-026 - E08 kill-and-recover over real histories

- **Brief**: theme T14 (Persistence measurement); Round 6 reproducibility and persistence; kind experiment; cost offline; paper reasons C09-R1, C09-R2, C07-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-025, R6-061, R6-230, R6-127
- **Tests (1)**: `research.r6_e08`
- **Experiment**: E08 (experiments-r6.md#e08, entry sha256 `6ec98f4948c2386527747d29774deacd2dbc3d6c250f7f8156878af52d67fdc0`); weight contrast; family C09-R1; moves C09-R1

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-026) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E08 kill-and-recover over real histories.
Why: theme T14 (Persistence measurement); moves paper reasons C09-R1, C09-R2, C07-R2 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E08: After abrupt process termination during scripted histories, are all accepted revisions recovered intact? The feature runs the preregistered entry E08 (experiments-r6.md#e08, entry sha256 `6ec98f4948c2386527747d29774deacd2dbc3d6c250f7f8156878af52d67fdc0`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E08 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-026), preamble S2. Record these answers; ask nothing.
Q1: Power cut? A: Not part of the pass; process kill is the registered fault. A power-cut arm is an optional extension (not part of pass; needs a separate owner decision).
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-026), preamble S3. Design: Run E08: kill the workspace process at random points during scripted histories and recover. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E08`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. The process-kill arm is driven by the runner, which kills the studio process at sampled commit points. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e08/, docs/lab/round6/results/E-08/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Scripted histories from R6-004 songs.
Registered analysis: from E08 (experiments-r6.md#e08, entry sha256 `6ec98f4948c2386527747d29774deacd2dbc3d6c250f7f8156878af52d67fdc0`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-08/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-026), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-026), preamble S5. Named tests (test-first): research.r6_e08.
Experiment order: freeze check of E08, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-026), preamble S6. Compare plan.md `Registered analysis` with E08.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-026), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e08)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e08)'`.
Experiment: `python -I scripts/r6/run_experiment.py E08` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-026), preamble S8. Report the outcome of E08 with its quoted Back-to-the-paper field.
```

<a id="r6-027"></a>

## R6-027 - Package export fidelity report

- **Brief**: theme T8 (Export fidelity); Round 6 export and edit contracts; kind build; cost offline; paper reasons C08-R3, C08-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (2)**: `core.r6_export_drop_report`, `cli.r6_export_report`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-027) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Package export fidelity report.
Why: theme T8 (Export fidelity); moves paper reasons C08-R3, C08-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: export differences are enumerable (C08).
Acceptance scenarios: Planted drop cases each appear in the report; no export silently drops.
Failure that must be detectable: A planted drop is missing from the report. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-027), preamble S2. Record these answers; ask nothing.
Q1: Fix drops or report? A: Report all; fix the same-pitch overlap; others listed for later.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-027), preamble S3. Design: Every export lists what it dropped (tempo changes, key changes, within-chord duration differences, duplicate pitches, same-pitch overlaps) in a sidecar report and the UI; structure check runs on bundles. mg_core export (Qt-free): package.cpp and smf.cpp collect every dropped item into one drop report written as a sidecar and returned to the CLI and UI. CLI tests export fixtures with tempo changes, key changes and overlaps and compare the sidecar with a golden report; the structure check runs on bundles.
Files: src/export/package.cpp, src/midi/smf.cpp. Boundary (P2): mg_core (Qt-free): export, midi.
Data and fixtures: Planted export fixtures.
Deliverables: the files above. Evidence: export report goldens.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-027), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-027), preamble S5. Named tests (test-first): core.r6_export_drop_report, cli.r6_export_report.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-027), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-027), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_export_drop_report|cli\.r6_export_report)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_export_drop_report^|cli\.r6_export_report)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-027), preamble S8.
```

<a id="r6-028"></a>

## R6-028 - E07 MIDI roundtrip with two comparison methods

- **Brief**: theme T8 (Export fidelity); Round 6 export and edit contracts; kind experiment; cost offline; paper reasons C08-R2, C08-R4, C08-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-027, R6-061, R6-230
- **Tests (1)**: `research.r6_e07`
- **Experiment**: E07 (experiments-r6.md#e07, entry sha256 `c4a8c88cdf98342ab16884572023944261dc1948d1ab42df6c6e186856dc9a6b`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-028) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E07 MIDI roundtrip with two comparison methods.
Why: theme T8 (Export fidelity); moves paper reasons C08-R2, C08-R4, C08-R1 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E07: Which note, tempo and metre information survives export and re-import, measured by two comparison methods? The feature runs the preregistered entry E07 (experiments-r6.md#e07, entry sha256 `c4a8c88cdf98342ab16884572023944261dc1948d1ab42df6c6e186856dc9a6b`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E07 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-028), preamble S2. Record these answers; ask nothing.
Q1: Third-party reader? A: Not part of the pass; the two in-house methods are the registered analysis. A third-party reader is an optional extension (not part of pass; no download in Round 6).
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-028), preamble S3. Design: Run E07 through the studio CLI (R6-061): export, re-import, compare notes, tempo and metre maps with two in-house comparison methods. A third-party reader arm is an optional extension (not part of pass; needs a separate owner decision for the download). Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E07`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e07/, docs/lab/round6/results/E-07/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-004 songs and engine fixtures.
Registered analysis: from E07 (experiments-r6.md#e07, entry sha256 `c4a8c88cdf98342ab16884572023944261dc1948d1ab42df6c6e186856dc9a6b`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-07/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-028), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-028), preamble S5. Named tests (test-first): research.r6_e07.
Experiment order: freeze check of E07, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-028), preamble S6. Compare plan.md `Registered analysis` with E07.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-028), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e07)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e07)'`.
Experiment: `python -I scripts/r6/run_experiment.py E07` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-028), preamble S8. Report the outcome of E07 with its quoted Back-to-the-paper field.
```

<a id="r6-029"></a>

## R6-029 - Note-level section locks and declared scope

- **Brief**: theme T11 (Edit-contract measurement); Round 6 export and edit contracts; kind build; cost offline; paper reasons C07-R3, C07-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (2)**: `core.r6_section_lock_notes`, `core.r6_declared_scope`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-029) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Note-level section locks and declared scope.
Why: theme T11 (Edit-contract measurement); moves paper reasons C07-R3, C07-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: lock grain is the same on every path (C07-R3/R4).
Acceptance scenarios: A whole-score commit changing a locked section's notes is refused; out-of-scope changes refused; tests pass.
Failure that must be detectable: Any path changes locked notes. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-029), preamble S2. Record these answers; ask nothing.
Q1: Old projects? A: Lock metadata reinterpreted; no migration of notes.
Q2: Where is the lock check today? A: service.cpp (commit) and selective_merge.cpp (merge), both including region_locks; there is no src/workspace/state.cpp.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-029), preamble S3. Design: Section locks protect notes on every path (whole-score commits, agent proposals, selective merges); commits declare their scope and are refused when notes outside it change; dropped clashing notes are reported. Lock enforcement lives in src/workspace/service.cpp (commit path) and src/workspace/selective_merge.cpp (merge path), both over the lock types in include/midigenesis/core/region_locks.h; scope checking goes into the new file src/workspace/scope_check.cpp called from both. Workspace service (Qt-free core part): one shared scope check in scope_check.cpp, called from the commit path in service.cpp and the merge path in selective_merge.cpp, enforces section locks from region_locks.h and declared commit scope. Core tests commit whole scores, agent proposals and selective merges that touch locked notes and check refusal and the dropped-note report.
Files: src/workspace/service.cpp, src/workspace/selective_merge.cpp, include/midigenesis/core/region_locks.h, src/workspace/scope_check.cpp. Boundary (P2): mg_core (Qt-free): core, workspace.
Data and fixtures: Workspace fixtures with locks.
Deliverables: the files above. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-029), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-029), preamble S5. Named tests (test-first): core.r6_section_lock_notes, core.r6_declared_scope.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-029), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-029), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_section_lock_notes|core\.r6_declared_scope)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_section_lock_notes^|core\.r6_declared_scope)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-029), preamble S8.
```

<a id="r6-030"></a>

## R6-030 - Semantic merge check

- **Brief**: theme T11 (Edit-contract measurement); Round 6 export and edit contracts; kind build; cost offline; paper reasons C04-R4, C07-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-029, R6-177, R6-216
- **Tests (2)**: `core.r6_semantic_merge`, `core.r6_semantic_merge_scripted_approval`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-030) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Semantic merge check.
Why: theme T11 (Edit-contract measurement); moves paper reasons C04-R4, C07-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: merges report musical clashes (C04-R4).
Acceptance scenarios: Planted semantic clashes flagged; clean merges pass; a flagged merge without approval commits nothing; a scripted approver in the tests commits it and the approval is recorded; no step waits for a person.
Failure that must be detectable: Planted clash not flagged. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-030), preamble S2. Record these answers; ask nothing.
Q1: Blocking? A: Advisory, but a flagged merge needs the explicit `acceptSemantic` / `--accept-semantic` approval; experiments state the flag in their manifest (documented default: not set, merge held and counted).
Q2: Parallel-fifth logic? A: Calls R6-216's located checkers (which reuse metric_voice.cpp); no new voice-leading code here.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-030), preamble S3. Design: Extend the existing conflict report of src/workspace/merge_conflicts.cpp (and its use in src/workspace/selective_merge.cpp) so that, beyond spatial overlap, it flags merges that create register collisions, parallel fifths or octaves between merged parts (from R6-216's located voice-leading checkers, which reuse metric_voice.cpp; no third implementation) or chord-fit drops. Advisory: a flagged merge commits only with the explicit, scriptable approval `acceptSemantic` (CLI flag `--accept-semantic` on `studio branch merge`), recorded in the revision; without it the merge is held and reported. Workspace service (Qt-free, mg_core side of src/workspace) extending merge_conflicts.cpp and selective_merge.cpp: the conflict report gains semantic entries from the R6-216 checkers run on the merged candidate, and the merge holds unless `acceptSemantic` is set. Core tests plant register collisions, parallel fifths and chord-fit drops in merge fixtures and use a scripted approver; no Qt or GUI change.
Files: src/workspace/merge_conflicts.cpp, src/workspace/selective_merge.cpp. Boundary (P2): mg_core (Qt-free): workspace.
Data and fixtures: Planted merge fixtures.
Deliverables: the files above. Evidence: core test report.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-030), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-030), preamble S5. Named tests (test-first): core.r6_semantic_merge, core.r6_semantic_merge_scripted_approval.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-030), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-030), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_semantic_merge|core\.r6_semantic_merge_scripted_approval)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_semantic_merge^|core\.r6_semantic_merge_scripted_approval)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-030), preamble S8.
```

<a id="r6-031"></a>

## R6-031 - E06 X4b edit-contract experiment

- **Brief**: theme T11 (Edit-contract measurement); Round 6 export and edit contracts; kind experiment; cost offline; paper reasons C07-R1, C04-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-029, R6-030, R6-061, R6-230, R6-127
- **Tests (1)**: `research.r6_e06`
- **Experiment**: E06 (experiments-r6.md#e06, entry sha256 `305543b6f014b03f3ca2dd7e9551809c4003daeb227502c623f6e4f6db7f474c`); weight contrast; family C07-R3; moves C07-R3

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-031) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E06 X4b edit-contract experiment.
Why: theme T11 (Edit-contract measurement); moves paper reasons C07-R1, C04-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E06: Do disjoint proposals from several principals commit without false refusal, and is no accepted change lost? The feature runs the preregistered entry E06 (experiments-r6.md#e06, entry sha256 `305543b6f014b03f3ca2dd7e9551809c4003daeb227502c623f6e4f6db7f474c`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E06 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-031), preamble S2. Record these answers; ask nothing.
Q1: Principals? A: Scripted CLI and MCP clients; no providers.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-031), preamble S3. Design: Run E06: disjoint and overlapping proposals from several principals; count false refusals and lost accepted changes. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E06`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e06/, docs/lab/round6/results/E-06/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Scripted proposals on R6-004 songs.
Registered analysis: from E06 (experiments-r6.md#e06, entry sha256 `305543b6f014b03f3ca2dd7e9551809c4003daeb227502c623f6e4f6db7f474c`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-06/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-031), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-031), preamble S5. Named tests (test-first): research.r6_e06.
Experiment order: freeze check of E06, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-031), preamble S6. Compare plan.md `Registered analysis` with E06.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-031), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e06)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e06)'`.
Experiment: `python -I scripts/r6/run_experiment.py E06` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-031), preamble S8. Report the outcome of E06 with its quoted Back-to-the-paper field.
```

<a id="r6-032"></a>

## R6-032 - Fault-injection decorator over the scripted mock provider

- **Brief**: theme T4 (Provider fault injection, re-check gate and revision strategies); Round 6 provider fault injection and revision strategies; kind build; cost offline; paper reasons none.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (1)**: `core.r6_mock_provider`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-032) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Fault-injection decorator over the scripted mock provider.
Why: theme T4 (Provider fault injection, re-check gate and revision strategies); enables the experiments of theme T4.
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: every provider experiment can be dry-run offline.
Acceptance scenarios: Dry runs of every provider arm complete at 0 USD with label `mock`; mock results are never reported as model results.
Failure that must be detectable: A mock result is reported without the mock label. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-032), preamble S2. Record these answers; ask nothing.
Q1: Network? A: None; in-process.
Q2: Why not a new mock class? A: ScriptedModelProvider, MockProvider, RecordingProvider and ReplayProvider already exist; only the fault schedule is missing.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-032), preamble S3. Design: A thin decorator over the existing ScriptedModelProvider (include/midigenesis/ai/provider.h; authored scripted replies, isMock() true) that injects refusals, malformed output, truncated streams, timeouts, 429/5xx, uncertain delivery, latency and cost on a declared schedule for experiment dry runs. It replays nothing: authored replies come from ScriptedModelProvider and recorded replies only from the existing ReplayProvider (include/midigenesis/ai/audit.h) and its strict extension; MockProvider (include/midigenesis/ai/ai.h) stays unchanged. The decorated provider never counts as a real model and is labelled `mock` in every manifest. src/ai (Qt-free) decorator over the existing ScriptedModelProvider (symbol in include/midigenesis/ai/provider.h) plus provider-factory registration; no new replay or scripted-reply logic. Faults come from a declared schedule file and isMock() stays true at 0 USD. Core tests run each fault class on a fixed schedule and check the provider error, latency and cost records.
Files: src/ai/fault_injection_provider.cpp, include/midigenesis/ai/fault_injection_provider.h, tests/r6/mock_llm/. Boundary (P2): mg_core (Qt-free): ai.
Data and fixtures: Authored reply scripts.
Deliverables: the files above. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-032), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-032), preamble S5. Named tests (test-first): core.r6_mock_provider.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-032), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-032), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_mock_provider)"` gives Total Tests: 1. Run with `R6RX='^^(core\.r6_mock_provider)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-032), preamble S8.
```

<a id="r6-033"></a>

## R6-033 - E14 mocked provider fault grid

- **Brief**: theme T9 (Telemetry and budget); Round 6 provider fault injection and revision strategies; kind experiment; cost offline; paper reasons C12-R3, C11-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-032, R6-061, R6-230
- **Tests (1)**: `research.r6_e14`
- **Experiment**: E14 (experiments-r6.md#e14, entry sha256 `188fa1f520d3d0ccec843034bc459a8875c6036594fe003491b17d6791c0df4c`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-033) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E14 mocked provider fault grid.
Why: theme T9 (Telemetry and budget); moves paper reasons C12-R3, C11-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E14: For each fault type and retry policy, does the product end in the documented state, without silent switch or automatic resend of uncertain requests? The feature runs the preregistered entry E14 (experiments-r6.md#e14, entry sha256 `188fa1f520d3d0ccec843034bc459a8875c6036594fe003491b17d6791c0df4c`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E14 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-033), preamble S2. Record these answers; ask nothing.
Q1: Real providers? A: No; the grid is mock only.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-033), preamble S3. Design: Run E14: fault types (timeout, 429, 5xx, malformed, refusal, truncated stream, uncertain delivery) x retry policy on the mock provider. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E14`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e14/, docs/lab/round6/results/E-14/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Mock fault scripts.
Registered analysis: from E14 (experiments-r6.md#e14, entry sha256 `188fa1f520d3d0ccec843034bc459a8875c6036594fe003491b17d6791c0df4c`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-14/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-033), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-033), preamble S5. Named tests (test-first): research.r6_e14.
Experiment order: freeze check of E14, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-033), preamble S6. Compare plan.md `Registered analysis` with E14.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-033), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e14)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e14)'`.
Experiment: `python -I scripts/r6/run_experiment.py E14` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-033), preamble S8. Report the outcome of E14 with its quoted Back-to-the-paper field.
```

<a id="r6-036"></a>

## R6-036 - Seeded-fault song set and answer key

- **Brief**: theme T4 (Provider fault injection, re-check gate and revision strategies); Round 6 provider fault injection and revision strategies; kind research-only; cost offline; paper reasons C05-R1, C06-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-018
- **Tests (1)**: `governance.r6_fault_set_manifest`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-036) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Seeded-fault song set and answer key.
Why: theme T4 (Provider fault injection, re-check gate and revision strategies); moves paper reasons C05-R1, C06-R1 (inventory.md).
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: fault locators and critique checks are scored on one labelled fault set (C05-R1, C06-R1).
Acceptance scenarios: Every fault song validates, its answer key matches the planted edit recorded by R6-018, and the manifest hashes match; tests named here pass.
Failure that must be detectable: A fault song differs from its recorded planting, or a label disagrees with the planted edit. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-036), preamble S2. Record these answers; ask nothing.
Q1: Fault classes? A: Frozen in tests/r6/faults/README.md before any consumer runs; classes are additions to R6-018's library, never a second planting generator.
Q2: Diagnosis arms? A: Removed (E20 cut): a mock cannot speak to diagnosis and no recorded responses exist.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-036), preamble S3. Design: A frozen set of songs with seeded musical faults (wrong chord tones, register collisions, broken section counts, tempo drift, recurrence over the ceiling), each with a labelled answer key (fault class, track, section, bar range), made with the R6-018 planting library and its label schema, plus a sha256 manifest; consumed by the R6-094 fault locator and the critique counterfactual harness. The former diagnosis arms (no tools, precomputed facts, tool calls on the mock) are removed with E20: no recorded responses exist for them. Data and a generator script only: the R6-018 planting library writes the fault songs and answer key under tests/r6/faults/ with `python -I`; no C++ or CMake change, so the Qt-free core is untouched. The governance check recomputes every sha256 and replays each planting from its recorded seed.
Files: tests/r6/faults/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-018 planted transforms on R6-004 songs.
Deliverables: tests/r6/faults/manifest.json, tests/r6/faults/answer-key.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-036), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-036), preamble S5. Named tests (test-first): governance.r6_fault_set_manifest.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-036), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-036), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_fault_set_manifest)"` gives Total Tests: 1. Run with `R6RX='^^(governance\.r6_fault_set_manifest)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-036), preamble S8.
```

<a id="r6-037"></a>

## R6-037 - Located repair and resample strategies for the loop

- **Brief**: theme T4 (Provider fault injection, re-check gate and revision strategies); Round 6 provider fault injection and revision strategies; kind build; cost offline; paper reasons C06-R1, C06-R3, C06-R4, C02-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-017
- **Tests (1)**: `core.r6_revision_arms`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-037) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Located repair and resample strategies for the loop.
Why: theme T4 (Provider fault injection, re-check gate and revision strategies); moves paper reasons C06-R1, C06-R3, C06-R4, C02-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the E29 loop can compare located repair with resampling at matched compute (C06-R1, C06-R3).
Acceptance scenarios: Both strategies run at the same evaluation budget on scripted failed-constraint cases and record per-round curves; located repair changes nothing outside the located span (hash check); tests named here pass.
Failure that must be detectable: Strategies not budget-matched, or located repair changes material outside its span. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-037), preamble S2. Record these answers; ask nothing.
Q1: Round limit? A: 1..8, recorded; the loop's stop rules decide.
Q2: Provider? A: None: offline engines only.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-037), preamble S3. Design: Two revision strategies at matched budget with a configurable round limit, used by the R6-091 loop and compared in E29 (E21 is merged there as ablation R): located repair (re-realise only the located track, section or bar range with a new seed and re-check) and resample (re-realise the whole song with a new seed); per-round constraint satisfaction is recorded. Self-critique is removed with E21: without a model it has no content. Orchestration in mg_core (Qt-free): revision_arms.cpp implements located repair and resample at a matched evaluation budget with a configurable round limit, re-checking through R6-017. Core tests run both strategies on planted failed-constraint cases and check budgets, locality and the per-round records.
Files: src/orchestration/revision_arms.cpp. Boundary (P2): mg_core (Qt-free): orchestration.
Data and fixtures: R6-004 songs with planted failed constraints.
Deliverables: the files above. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-037), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-037), preamble S5. Named tests (test-first): core.r6_revision_arms.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-037), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-037), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_revision_arms)"` gives Total Tests: 1. Run with `R6RX='^^(core\.r6_revision_arms)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-037), preamble S8.
```

<a id="r6-043"></a>

## R6-043 - Audit telemetry fields and audit export

- **Brief**: theme T9 (Telemetry and budget); Round 6 telemetry and privacy; kind build; cost offline; paper reasons C11-R3, C11-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (2)**: `core.r6_audit_fields`, `cli.r6_audit_export`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-043) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Audit telemetry fields and audit export.
Why: theme T9 (Telemetry and budget); moves paper reasons C11-R3, C11-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: telemetry needed by E13 exists (C11-R3).
Acceptance scenarios: New fields present for mock calls; export contains no prompt text or credentials.
Failure that must be detectable: Any field missing or export leaks content. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-043), preamble S2. Record these answers; ask nothing.
Q1: Content in export? A: Never; counts and codes only.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-043), preamble S3. Design: Main already records per-call latency and the raw stop reason (audit format v2, merge 71c309d2) and cache creation and read tokens (src/ai/audit.cpp); this feature adds only what is still missing: runtime, weight format and quantisation for local models, and an export of the audit as redacted JSON lines with a per-configuration summary table. src/ai, Qt-free part: audit.cpp and audit.h keep the format v2 fields from 71c309d2 unchanged and add runtime, weight format and quantisation fields and a redacted JSON-lines export with a per-configuration summary. Core tests write audits from mock calls and check every field and the redaction; a CLI test checks the export.
Files: src/ai/audit.cpp, include/midigenesis/ai/audit.h. Boundary (P2): mg_core (Qt-free): ai.
Data and fixtures: Mock calls.
Deliverables: the files above. Evidence: export goldens.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-043), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-043), preamble S5. Named tests (test-first): core.r6_audit_fields, cli.r6_audit_export.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-043), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-043), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_audit_fields|cli\.r6_audit_export)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_audit_fields^|cli\.r6_audit_export)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-043), preamble S8.
```

<a id="r6-044"></a>

## R6-044 - Pinned model id in audit and run records

- **Brief**: theme T9 (Telemetry and budget); Round 6 telemetry and privacy; kind build; cost offline; paper reasons C11-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (1)**: `core.r6_pin_model`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-044) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Pinned model id in audit and run records.
Why: theme T9 (Telemetry and budget); moves paper reasons C11-R2 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: runs are tied to a model version (C11-R2).
Acceptance scenarios: Pinned id used for every call; no silent change when a newer model appears.
Failure that must be detectable: A pinned run uses another model. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-044), preamble S2. Record these answers; ask nothing.
Q1: Default? A: Newest Opus stays the default for normal use (owner MG-587).
Q2: Pinning itself? A: Already merged on main; not rebuilt here.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-044), preamble S3. Design: Pinning an exact Claude model id is merged on main (selectPinnedModel and ClaudeConnector::setPinnedModel in src/ai/claude_connect.cpp, commits 62e208aa and 3196e3e5), so this feature only closes what remains: the pinned id, the pinned/newest selection reason and any capability probe result are written into every audit record and into the run records the studio CLI emits, and a test proves no call uses another model when a newer one is listed. src/ai (Qt-free): claude_connect.cpp and model_parameters.cpp keep the merged pinning and add the record fields for the pinned id, selection reason and capability-probe result. Tests use the mock provider and fixture configurations; no outbound connection.
Files: src/ai/claude_connect.cpp, src/ai/model_parameters.cpp. Boundary (P2): mg_core (Qt-free): ai.
Data and fixtures: Mock model list.
Deliverables: the files above. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-044), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-044), preamble S5. Named tests (test-first): core.r6_pin_model.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-044), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-044), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_pin_model)"` gives Total Tests: 1. Run with `R6RX='^^(core\.r6_pin_model)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-044), preamble S8.
```

<a id="r6-045"></a>

## R6-045 - Requested-form completion check, cap-hit counters and retry alignment

- **Brief**: theme T9 (Telemetry and budget); Round 6 telemetry and privacy; kind build; cost offline; paper reasons C12-R1, C12-R2, C12-R3, C12-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-007
- **Tests (3)**: `core.r6_cap_hits`, `core.r6_plan_budget_precheck`, `core.r6_requested_form`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-045) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Requested-form completion check, cap-hit counters and retry alignment.
Why: theme T9 (Telemetry and budget); moves paper reasons C12-R1, C12-R2, C12-R3, C12-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: budget behaviour is measurable (C12).
Acceptance scenarios: Counters increment on mock cap hits; precheck refuses an over-share plan; incomplete form flagged.
Failure that must be detectable: Any counter or check missing. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-045), preamble S2. Record these answers; ask nothing.
Q1: Auto-resend? A: Never for uncertain requests; unchanged.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-045), preamble S3. Design: Count cap hits per call class; check a whole multi-call plan against the role's share up front; after a normally ended plan compare delivered sections, length and tempo with the brief. Retry alignment is already merged on main (merge 3196e3e5: 5xx and timeouts are held for the person, automatic resend only for rate limits, src/workspace/retry_policy.cpp), so this feature adds a regression test for it and no retry change. src/ai and workspace (Qt-free): budget.cpp counts cap hits per call class and prechecks a multi-call plan against the role share; retry_policy.cpp is unchanged (the merged no-resend policy of 3196e3e5 gets a regression test); a requested-form check compares delivered sections, length and tempo with the brief. Core tests use mock-scripted calls that hit caps, return 5xx and under-deliver.
Files: src/ai/budget.cpp, src/workspace/retry_policy.cpp. Boundary (P2): mg_core (Qt-free): ai, workspace.
Data and fixtures: Mock replies.
Deliverables: the files above. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-045), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-045), preamble S5. Named tests (test-first): core.r6_cap_hits, core.r6_plan_budget_precheck, core.r6_requested_form.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-045), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-045), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_cap_hits|core\.r6_plan_budget_precheck|core\.r6_requested_form)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_cap_hits^|core\.r6_plan_budget_precheck^|core\.r6_requested_form)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-045), preamble S8.
```

<a id="r6-046"></a>

## R6-046 - E13 telemetry and stored-attempt mining

- **Brief**: theme T9 (Telemetry and budget); Round 6 telemetry and privacy; kind experiment; cost offline; paper reasons C12-R1, C12-R3, C11-R4, C11-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-043, R6-061, R6-220, R6-230
- **Tests (2)**: `research.r6_e13`, `research.r6_e13_loader_parity`
- **Experiment**: E13 (experiments-r6.md#e13, entry sha256 `0efa582932e686fb8f1baf05b53b0bf8c10fbe74938fa6570bdeaad4be0560dc`); weight census; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-046) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E13 telemetry and stored-attempt mining.
Why: theme T9 (Telemetry and budget); moves paper reasons C12-R1, C12-R3, C11-R4, C11-R3 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E13: From the recorded provider calls: what are the cap-hit (truncation), refusal, malformed-reply and stop-reason rates per provider and call class? The feature runs the preregistered entry E13 (experiments-r6.md#e13, entry sha256 `0efa582932e686fb8f1baf05b53b0bf8c10fbe74938fa6570bdeaad4be0560dc`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest; the per-source record counts equal the R6-220 source census.
Failure that must be detectable: See E13 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-046), preamble S2. Record these answers; ask nothing.
Q1: Raw transcripts? A: Not used; counts only.
Q2: Own parser? A: No: E13 reads the recorded records only through the one R6-220 loader; a test fails if E13 code opens an evidence file directly.
Q3: Repair funnel? A: E58 part 3 owns it; E13 does not repeat it.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-046), preamble S3. Design: Run E13 on the recorded calls (0 USD, no provider contacted), reading every record only through the R6-220 recorded-plan corpus loader (scripts/r6/corpus/loader.py), so every entry sees one deduplicated record set; the record count per source is reported and must equal the loader's source census; counts and proportions without intervals (census). Experiment via the R6-002 runner: a stdlib analysis script (`python -I`) iterates the records yielded by the R6-220 corpus loader, classifies cap hits, refusals, malformed replies and stop reasons per provider and call class, and writes counts and proportions. No C++ change and no Qt; tests run the script on a small fixture copied from the cell schema and compare its counts with the loader's census.
Files: tests/r6/e13/, docs/lab/round6/results/E-13/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: MG-286 cells and wire logs and MG-642 stage records, read through the R6-220 corpus loader.
Registered analysis: from E13 (experiments-r6.md#e13, entry sha256 `0efa582932e686fb8f1baf05b53b0bf8c10fbe74938fa6570bdeaad4be0560dc`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-13/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-046), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-046), preamble S5. Named tests (test-first): research.r6_e13, research.r6_e13_loader_parity.
Experiment order: freeze check of E13, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-046), preamble S6. Compare plan.md `Registered analysis` with E13.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-046), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e13|research\.r6_e13_loader_parity)"` gives Total Tests: 2. Run with `R6RX='^^(research\.r6_e13^|research\.r6_e13_loader_parity)'`.
Experiment: `python -I scripts/r6/run_experiment.py E13` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-046), preamble S8. Report the outcome of E13 with its quoted Back-to-the-paper field.
```

<a id="r6-047"></a>

## R6-047 - Tool-result redaction and loopback-bind check

- **Brief**: theme T10 (Privacy measurement); Round 6 telemetry and privacy; kind build; cost offline; paper reasons C10-R2, C10-R1, C10-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (2)**: `core.r6_tool_result_redaction`, `core.r6_loopback_bind_check`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-047) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Tool-result redaction and loopback-bind check.
Why: theme T10 (Privacy measurement); moves paper reasons C10-R2, C10-R1, C10-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: tool results follow the same privacy path (C10-R2).
Acceptance scenarios: Planted secrets in tool results are redacted; non-loopback bind raises a warning.
Failure that must be detectable: A planted secret reaches a payload. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-047), preamble S2. Record these answers; ask nothing.
Q1: Block or warn on bind? A: Warn and require consent; no silent connect.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-047), preamble S3. Design: Apply redaction and the turn cap to tool-result text; warn when a local model server listens on a non-loopback address; audit allowlisted and user-added hosts for relay endpoints. src/ai (Qt-free): privacy.cpp applies the existing redaction and turn cap to tool-result text, and connection_status.cpp warns on a non-loopback local-model bind and audits allowlisted hosts. Core tests plant secrets in tool results and a non-loopback bind fixture; no outbound connection.
Files: src/ai/privacy.cpp, src/ai/connection_status.cpp. Boundary (P2): mg_core (Qt-free): ai.
Data and fixtures: Planted tool results.
Deliverables: the files above. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-047), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-047), preamble S5. Named tests (test-first): core.r6_tool_result_redaction, core.r6_loopback_bind_check.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-047), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-047), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_tool_result_redaction|core\.r6_loopback_bind_check)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_tool_result_redaction^|core\.r6_loopback_bind_check)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-047), preamble S8.
```

<a id="r6-048"></a>

## R6-048 - E15 canary egress test

- **Brief**: theme T10 (Privacy measurement); Round 6 telemetry and privacy; kind experiment; cost offline; paper reasons C10-R1, C10-R3, C10-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-032, R6-047, R6-061, R6-230
- **Tests (1)**: `research.r6_e15`
- **Experiment**: E15 (experiments-r6.md#e15, entry sha256 `c73cba613f166d37ea27af1a411c0a37e88afe56c97037ab6c8554c3b6a6fafd`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-048) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E15 canary egress test.
Why: theme T10 (Privacy measurement); moves paper reasons C10-R1, C10-R3, C10-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E15: During full offline runs, does any canary string leave the process, and do enabled-provider runs send only declared categories? The feature runs the preregistered entry E15 (experiments-r6.md#e15, entry sha256 `c73cba613f166d37ea27af1a411c0a37e88afe56c97037ab6c8554c3b6a6fafd`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E15 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-048), preamble S2. Record these answers; ask nothing.
Q1: Packet capture? A: Not part of the pass; the registered result uses out-of-process endpoint polling (any endpoint counts) with the in-process R6-032 mock, and in-process counters as secondary. An OS packet capture (pktmon) is an optional extension (not part of pass).
Q2: Polling interval? A: 100 ms, frozen in E15; the result states that connections shorter than the interval may be missed.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-048), preamble S3. Design: Run E15 through the studio CLI (R6-061): offline runs with canaries, and mock-provider runs on the in-process deterministic mock (R6-032), since the studio CLI is Qt- and network-free and cannot reach a loopback server. Primary: absence of any endpoint, checked out of process and without administrator rights: the runner polls `Get-NetTCPConnection -OwningProcess <pid>` (and UDP endpoints with `Get-NetUDPEndpoint`) for every studio CLI process at a fixed interval and records every endpoint, loopback included; the in-process network counters (MG-292) are a secondary check. Polling can miss very short-lived connections; the interval and this limit are stated in the result. An OS packet capture arm is an optional extension (not part of pass; needs a separate owner decision). Experiment via the R6-002 runner calling only the studio CLI; a stdlib poller started by the runner samples the endpoint tables of every studio CLI child process every 100 ms and writes them to the attempt log. Nothing in mg_core changes and nothing links Qt; the governance test plants a fixture process that opens a loopback socket and checks the poller reports it.
Files: tests/r6/e15/, docs/lab/round6/results/E-15/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-004 briefs with canary strings.
Registered analysis: from E15 (experiments-r6.md#e15, entry sha256 `c73cba613f166d37ea27af1a411c0a37e88afe56c97037ab6c8554c3b6a6fafd`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-15/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-048), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-048), preamble S5. Named tests (test-first): research.r6_e15.
Experiment order: freeze check of E15, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-048), preamble S6. Compare plan.md `Registered analysis` with E15.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-048), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e15)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e15)'`.
Experiment: `python -I scripts/r6/run_experiment.py E15` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-048), preamble S8. Report the outcome of E15 with its quoted Back-to-the-paper field.
```

<a id="r6-049"></a>

## R6-049 - Human-referenced bands and style-band diagnosis

- **Brief**: theme T12 (Selection and metric honesty); Round 6 metric and selection honesty; kind build; cost offline; paper reasons C15-R1, C16-R2, C16-R4, C13-R2, C15-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-006
- **Tests (3)**: `core.r6_style_bands`, `core.r6_genre_soft_ranges`, `governance.r6_style_band_sources`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-049) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Human-referenced bands and style-band diagnosis.
Why: theme T12 (Selection and metric honesty); moves paper reasons C15-R1, C16-R2, C16-R4, C13-R2, C15-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: references are explicit and matched (C15-R1, C16-R4).
Acceptance scenarios: Every band cites a pre-listed source and its measure; a band from a source outside the frozen list or with an unmapped measure is refused; genre specialist no longer treats ranges as hard.
Failure that must be detectable: A band without citation or with a mismatched measure is used. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-049), preamble S2. Record these answers; ask nothing.
Q1: Downloads or new searches? A: None; only numbers already quoted in the verified docs/lab/paper/lit records are used.
Q2: Measure matching? A: By the frozen mapping table only; no judgement call during implementation; unmapped sources stay `literature-only, not transcribed`.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-049), preamble S3. Design: Store human-reference statistics as bands for matching metrics only, from a fixed, pre-listed reference set: the links already verified in docs/lab/paper/lit/C13.json, C15.json and C16.json whose numbers are already quoted there (copied into docs/lab/round6/style-bands-sources.json in the feature's first commit with the link key, quote and page or table); no new literature search, download or reading. A band is created only where the source's measure name maps to a registry metric through a fixed mapping table frozen in the same file; every other source is listed as `literature-only, not transcribed`. Diagnose a song against bands; treat genre ranges as soft everywhere (genre specialist included); label loop-vs-form discrimination as unvalidated. mg_core analysis and orchestration (Qt-free): metric_style.cpp stores reference bands only for metrics whose definition matches the source, read from docs/lab/round6/style-bands-sources.json, and genre_specialist.cpp uses them as soft ranges. Core tests check refused mismatched measures and band lookups; the governance test checks every band against the pre-listed source numbers.
Files: src/analysis/metric_style.cpp, src/orchestration/genre_specialist.cpp. Boundary (P2): mg_core (Qt-free): analysis, orchestration.
Data and fixtures: Published statistics only; no corpora copied.
Deliverables: docs/lab/round6/style-bands.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-049), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-049), preamble S5. Named tests (test-first): core.r6_style_bands, core.r6_genre_soft_ranges, governance.r6_style_band_sources.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-049), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-049), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_style_bands|core\.r6_genre_soft_ranges|governance\.r6_style_band_sources)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_style_bands^|core\.r6_genre_soft_ranges^|governance\.r6_style_band_sources)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-049), preamble S8.
```

<a id="r6-050"></a>

## R6-050 - E09 seed variance

- **Brief**: theme T12 (Selection and metric honesty); Round 6 metric and selection honesty; kind experiment; cost offline; paper reasons C13-R4, C13-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-005, R6-061, R6-230, R6-127
- **Tests (1)**: `research.r6_e09`
- **Experiment**: E09 (experiments-r6.md#e09, entry sha256 `782f1eb3399f6a7f8ab3239aa752d045459c4c5269f2e83439a482a2827036e9`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-050) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E09 seed variance.
Why: theme T12 (Selection and metric honesty); moves paper reasons C13-R4, C13-R1 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E09: How large is seed-to-seed variance relative to between-brief variance for each metric and the composite? The feature runs the preregistered entry E09 (experiments-r6.md#e09, entry sha256 `782f1eb3399f6a7f8ab3239aa752d045459c4c5269f2e83439a482a2827036e9`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E09 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-050), preamble S2. Record these answers; ask nothing.
Q1: Seeds? A: 20 per brief from the 20261203 family.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-050), preamble S3. Design: Run E09. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E09`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e09/, docs/lab/round6/results/E-09/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-004 briefs.
Registered analysis: from E09 (experiments-r6.md#e09, entry sha256 `782f1eb3399f6a7f8ab3239aa752d045459c4c5269f2e83439a482a2827036e9`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-09/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-050), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-050), preamble S5. Named tests (test-first): research.r6_e09.
Experiment order: freeze check of E09, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-050), preamble S6. Compare plan.md `Registered analysis` with E09.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-050), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e09)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e09)'`.
Experiment: `python -I scripts/r6/run_experiment.py E09` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-050), preamble S8. Report the outcome of E09 with its quoted Back-to-the-paper field.
```

<a id="r6-051"></a>

## R6-051 - E10 composite exploitation probe

- **Brief**: theme T12 (Selection and metric honesty); Round 6 metric and selection honesty; kind experiment; cost offline; paper reasons C13-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-012, R6-007, R6-061, R6-230, R6-127
- **Tests (1)**: `research.r6_e10`
- **Experiment**: E10 (experiments-r6.md#e10, entry sha256 `608a86be587d07fb536f9d053f2c226b3df5904061a6b7770d51ebbb2e6de31f`); weight contrast; family C13-R3; moves C13-R3

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-051) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E10 composite exploitation probe.
Why: theme T12 (Selection and metric honesty); moves paper reasons C13-R3 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E10: Does optimising the composite raise it while adherence or guard metrics degrade, with and without guards? The feature runs the preregistered entry E10 (experiments-r6.md#e10, entry sha256 `608a86be587d07fb536f9d053f2c226b3df5904061a6b7770d51ebbb2e6de31f`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E10 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-051), preamble S2. Record these answers; ask nothing.
Q1: Campaign size? A: Fixed in E10.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-051), preamble S3. Design: Run E10. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E10`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e10/, docs/lab/round6/results/E-10/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-004 songs.
Registered analysis: from E10 (experiments-r6.md#e10, entry sha256 `608a86be587d07fb536f9d053f2c226b3df5904061a6b7770d51ebbb2e6de31f`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-10/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-051), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-051), preamble S5. Named tests (test-first): research.r6_e10.
Experiment order: freeze check of E10, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-051), preamble S6. Compare plan.md `Registered analysis` with E10.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-051), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e10)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e10)'`.
Experiment: `python -I scripts/r6/run_experiment.py E10` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-051), preamble S8. Report the outcome of E10 with its quoted Back-to-the-paper field.
```

<a id="r6-052"></a>

## R6-052 - E11 X7b selection comparison and missingness audit

- **Brief**: theme T12 (Selection and metric honesty); Round 6 metric and selection honesty; kind experiment; cost offline; paper reasons C14-R1, C14-R2, C14-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-010, R6-007, R6-061, R6-230, R6-127
- **Tests (1)**: `research.r6_e11`
- **Experiment**: E11 (experiments-r6.md#e11, entry sha256 `c9bf99c7188d83a3ba81e9cd17f8ce02365d29eec63252db7cebb911b292b33b`); weight contrast; family C14-R1; moves C14-R1

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-052) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E11 X7b selection comparison and missingness audit.
Why: theme T12 (Selection and metric honesty); moves paper reasons C14-R1, C14-R2, C14-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E11: Do Pareto, composite, Chebyshev and weight-sweep selection pick candidates with different adherence, and how often are objectives missing? The feature runs the preregistered entry E11 (experiments-r6.md#e11, entry sha256 `c9bf99c7188d83a3ba81e9cd17f8ce02365d29eec63252db7cebb911b292b33b`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E11 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-052), preamble S2. Record these answers; ask nothing.
Q1: Pool size? A: Fixed in E11.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-052), preamble S3. Design: Run E11. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E11`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e11/, docs/lab/round6/results/E-11/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Candidate pools from R6-004 briefs.
Registered analysis: from E11 (experiments-r6.md#e11, entry sha256 `c9bf99c7188d83a3ba81e9cd17f8ce02365d29eec63252db7cebb911b292b33b`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-11/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-052), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-052), preamble S5. Named tests (test-first): research.r6_e11.
Experiment order: freeze check of E11, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-052), preamble S6. Compare plan.md `Registered analysis` with E11.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-052), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e11)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e11)'`.
Experiment: `python -I scripts/r6/run_experiment.py E11` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-052), preamble S8. Report the outcome of E11 with its quoted Back-to-the-paper field.
```

<a id="r6-053"></a>

## R6-053 - E02 plan ablation suite: brief-level adherence and off-target effects

- **Brief**: theme T3 (Plan ablation suite (offline)); Round 6 plan ablation and album; kind experiment; cost offline; paper reasons C02-R1, C17-R1, C15-R4, C15-R3, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-007, R6-009, R6-011, R6-061, R6-220, R6-230, R6-127
- **Tests (1)**: `research.r6_e02`
- **Experiment**: E02 (experiments-r6.md#e02, entry sha256 `ed5dfe7c35017c4722d48b676586ad0c603bd4d2ff23aadb06c108445588a28e`); weight contrast; family C02-R1; moves C02-R1

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-053) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E02 plan ablation suite: brief-level adherence and off-target effects.
Why: theme T3 (Plan ablation suite (offline)); moves paper reasons C02-R1, C17-R1, C15-R4, C15-R3, C20-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E02: When one plan element (flat form, THEME reuse, REGISTER) is removed downstream of the plan author, does adherence to the attributes the prompt states fall, and does the removal change fields the element is not meant to control (off-target effects)? The feature runs the preregistered entry E02 (experiments-r6.md#e02, entry sha256 `ed5dfe7c35017c4722d48b676586ad0c603bd4d2ff23aadb06c108445588a28e`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: Null: the elements change their own fields (by construction) with no distinguishable effect on the stated attributes at the stated MDE; reported as such, never as 'elements do not matter'. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-053), preamble S2. Record these answers; ask nothing.
Q1: Ablation by edit? A: Mechanical MGL rewrites, frozen as files with a sha256 manifest before the run.
Q2: Element absent from a recorded plan? A: Not ablatable in that plan; counted and listed; n per element stated (E58 reports construct usage).
Q3: Why is the element-specific drop not the primary? A: It is guaranteed by the compiler semantics (by_construction); the claim-relevant question is whether the brief is served and what else changes.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-053), preamble S3. Design: Run E02 through the studio CLI (R6-061: `studio reproduce` R6-009, `studio adherence` R6-007, `studio analyze`): full plan vs flat (primary), THEME stripped and REGISTER off (FOLLOW HARMONY is in 0 of 183 recorded plans and the engine-dependency ablation would need an engine change, so neither is run), on three input strata that are never pooled: the accepted Claude-written MG-286 plans (primary, scored against the frozen R6-220 attribute sidecar of their tuning prompts), the accepted Qwen plans, and the R6-004 songs (also LLM-written, by a Claude Code agent session). Primary: realised-key satisfaction (KeyEvidence::NotesOnly) against the key and mode the prompt states, full minus flat; tempo and metre are by_construction checks and length and sections are not scored (no tuning prompt states them); off-target effects (fields the element does not control) by equivalence test; the element-specific drop is a by_construction manipulation check reported as a check. This folds in the former E16 (recorded-plan perturbation); the plan files are read through the R6-220 loader with mgl_sha256 verified. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E02`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e02/, docs/lab/round6/results/E-02/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: MG-286 accepted MGL files (Claude and Qwen, via the R6-220 loader with mgl_sha256 checked), the R6-220 prompt attribute sidecar, R6-004 MGL songs and briefs; no provider call.
Registered analysis: from E02 (experiments-r6.md#e02, entry sha256 `ed5dfe7c35017c4722d48b676586ad0c603bd4d2ff23aadb06c108445588a28e`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-02/result.md, docs/lab/round6/results/E-02/ablations-manifest.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-053), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-053), preamble S5. Named tests (test-first): research.r6_e02.
Experiment order: freeze check of E02, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-053), preamble S6. Compare plan.md `Registered analysis` with E02.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-053), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e02)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e02)'`.
Experiment: `python -I scripts/r6/run_experiment.py E02` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-053), preamble S8. Report the outcome of E02 with its quoted Back-to-the-paper field.
```

<a id="r6-054"></a>

## R6-054 - E03 X3b parameter adherence

- **Brief**: theme T7 (Plan-field realisation and seams); Round 6 plan ablation and album; kind experiment; cost offline; paper reasons C03-R2, C16-R1, C16-R3, C17-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-015, R6-013, R6-061, R6-230, R6-127
- **Tests (1)**: `research.r6_e03`
- **Experiment**: E03 (experiments-r6.md#e03, entry sha256 `a3bcbda51bde8d2135e4ab03076ff31591ee937f979216c0620b23d40b76f4b3`); weight contrast; family C16-R1; moves C16-R1

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-054) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E03 X3b parameter adherence.
Why: theme T7 (Plan-field realisation and seams); moves paper reasons C03-R2, C16-R1, C16-R3, C17-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E03: Do settable parameters (density, energy, swing, velocity, TENSION) move their measured counterparts monotonically, including fractional values? The feature runs the preregistered entry E03 (experiments-r6.md#e03, entry sha256 `a3bcbda51bde8d2135e4ab03076ff31591ee937f979216c0620b23d40b76f4b3`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E03 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-054), preamble S2. Record these answers; ask nothing.
Q1: Grid? A: Fixed in E03.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-054), preamble S3. Design: Run E03. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E03`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e03/, docs/lab/round6/results/E-03/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Parameter grid on R6-004 songs.
Registered analysis: from E03 (experiments-r6.md#e03, entry sha256 `a3bcbda51bde8d2135e4ab03076ff31591ee937f979216c0620b23d40b76f4b3`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-03/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-054), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-054), preamble S5. Named tests (test-first): research.r6_e03.
Experiment order: freeze check of E03, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-054), preamble S6. Compare plan.md `Registered analysis` with E03.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-054), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e03)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e03)'`.
Experiment: `python -I scripts/r6/run_experiment.py E03` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-054), preamble S8. Report the outcome of E03 with its quoted Back-to-the-paper field.
```

<a id="r6-055"></a>

## R6-055 - E17 seam baseline

- **Brief**: theme T7 (Plan-field realisation and seams); Round 6 plan ablation and album; kind experiment; cost offline; paper reasons C02-R3, C17-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-014, R6-177, R6-217, R6-200, R6-201, R6-061, R6-230, R6-127
- **Tests (1)**: `research.r6_e17`
- **Experiment**: E17 (experiments-r6.md#e17, entry sha256 `20ac418c5f30a64216e07ccdffc3a4a62e07b8ebfc123133a59ae2e5c48cee18`); weight contrast; family C17-R3; moves C17-R3

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-055) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E17 seam baseline.
Why: theme T7 (Plan-field realisation and seams); moves paper reasons C02-R3, C17-R3 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E17: Do the boundary-aware engines improve seam measures that were frozen before the engines were built and that the engines cannot see? The feature runs the preregistered entry E17 (experiments-r6.md#e17, entry sha256 `20ac418c5f30a64216e07ccdffc3a4a62e07b8ebfc123133a59ae2e5c48cee18`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E17 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-055), preamble S2. Record these answers; ask nothing.
Q1: Metric validity? A: Seam metrics stay diagnostics.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-055), preamble S3. Design: Run E17 through the studio CLI (R6-061): current engines vs the boundary-aware engines (R6-200 melody, R6-201 transitions) scored with the seam metrics frozen by R6-014 before either engine feature started; the primary is the held-out cadence-at-boundary rate from R6-217's realised-notes cadence checker (key from R6-177 notes_only). Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E17`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. The engines' modes are switched by studio flags; the held-out seam metrics come from R6-014 and R6-217. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e17/, docs/lab/round6/results/E-17/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-004 songs.
Registered analysis: from E17 (experiments-r6.md#e17, entry sha256 `20ac418c5f30a64216e07ccdffc3a4a62e07b8ebfc123133a59ae2e5c48cee18`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-17/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-055), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-055), preamble S5. Named tests (test-first): research.r6_e17.
Experiment order: freeze check of E17, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-055), preamble S6. Compare plan.md `Registered analysis` with E17.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-055), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e17)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e17)'`.
Experiment: `python -I scripts/r6/run_experiment.py E17` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-055), preamble S8. Report the outcome of E17 with its quoted Back-to-the-paper field.
```

<a id="r6-056"></a>

## R6-056 - Album checks: palette, signature, arc baseline and order profiles

- **Brief**: theme T13 (Album structure); Round 6 plan ablation and album; kind build; cost offline; paper reasons C18-R1, C18-R3, C18-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-019
- **Tests (3)**: `core.r6_album_palette`, `core.r6_album_arc_shuffle`, `core.r6_album_dup_screen`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-056) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Album checks: palette, signature, arc baseline and order profiles.
Why: theme T13 (Album structure); moves paper reasons C18-R1, C18-R3, C18-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: album constraints are checked, not only declared (C18).
Acceptance scenarios: Palette violations flagged; arc report shows observed vs shuffle percentile; duplication threshold reported.
Failure that must be detectable: A declared album constraint is never checked. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-056), preamble S2. Record these answers; ask nothing.
Q1: Default arc? A: None preselected: the profile is an explicit parameter (`orderProfile` in the API, `--order-profile <name>` on the studio album commands), recorded in the album and the manifest; with no profile the arc check reports `no profile chosen` and runs no arc test. Experiments name the profile in their entry; tests use a scripted choice.
Q2: Duplication screen? A: Queries the all-voices fingerprints of R6-019; no separate fingerprint code.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-056), preamble S3. Design: Check the declared album palette and harmonic signature on realised tracks; arc check reports a shuffled-order baseline distribution; order profiles selectable (not one hard-coded arc); cross-track duplication screen with a stated threshold. Qt-free mg_core composer and workspace code: palette and harmonic-signature checks and the arc check with selectable order profiles in src/composer/album_metrics.cpp, the profile choice persisted through src/workspace/album_store.cpp, and the duplication screen as a query of the R6-019 fingerprints. Core tests use R6-004 album fixtures with planted palette violations, known best and worst orders and near-duplicate pairs; the studio arc command is R6-057.
Files: src/composer/album.cpp, src/composer/album_metrics.cpp, src/workspace/album_store.cpp. Boundary (P2): mg_core (Qt-free): composer, workspace.
Data and fixtures: Album fixtures from R6-004 songs.
Deliverables: the files above. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-056), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-056), preamble S5. Named tests (test-first): core.r6_album_palette, core.r6_album_arc_shuffle, core.r6_album_dup_screen.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-056), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-056), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_album_palette|core\.r6_album_arc_shuffle|core\.r6_album_dup_screen)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_album_palette^|core\.r6_album_arc_shuffle^|core\.r6_album_dup_screen)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-056), preamble S8.
```

<a id="r6-057"></a>

## R6-057 - Album arc check command and order-profile catalogue

- **Brief**: theme T13 (Album structure); Round 6 plan ablation and album; kind build; cost offline; paper reasons C18-R1, C18-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-056, R6-061
- **Tests (2)**: `cli.r6_studio_album_arc`, `governance.r6_order_profiles_frozen`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-057) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Album arc check command and order-profile catalogue.
Why: theme T13 (Album structure); moves paper reasons C18-R1, C18-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: an album order is scored against every alternative order under an explicitly named profile, scriptable from the studio CLI (C18-R1, C18-R3); E31 uses it for its order-percentile secondaries.
Acceptance scenarios: The command reports observed score, percentile and the number of orders compared for fixture albums with known best and worst orders; without `--order-profile` it reports `no profile chosen` with exit 0 and runs no arc test; the catalogue hash is recorded and a governance check fails if it changes after a registered run; output is byte-identical on rerun.
Failure that must be detectable: An arc result is reported without a named profile, the percentile ignores some orders, or the catalogue changes after a registered run without a deviation entry. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-057), preamble S2. Record these answers; ask nothing.
Q1: LLM? A: None; offline engines only.
Q2: Relation to E31? A: E31 (R6-104) owns the album-loop question and the B-vs-C contrast; it calls this command for the percentile of the chosen order (arm A) and of arm B's classic-v1 order. This feature runs no experiment.
Q3: Order profile? A: Explicit parameter, no default; `classic-v1` is defined in the frozen catalogue.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-057), preamble S3. Design: Build part of the former E12 feature (E12 is removed; E31 owns the shared-bible vs independent-songs contrast): ship `midigenesis_ws studio album arc --album <id> --order-profile <name> --json` (R6-061 conventions, handler collected by the studio_*.cpp glob) that scores a chosen track order under a named order profile and reports its percentile among all orders of the same tracks (exhaustive up to 8 tracks, 720 orders for six; a seeded sample of 10,000 orders above 8), using the R6-056 arc check and profiles; and freeze the order-profile catalogue (`classic-v1` and any other profile with its scoring rule) in docs/lab/round6/contracts/order-profiles.md before any album experiment runs. No experiment is analysed here. Thin studio handler in mg_studio_cli (src/cli/studio_album_arc.cpp) over the Qt-free R6-056 arc check and profile functions in mg_core (src/composer/album_metrics.cpp); no new scoring code and no Qt. Order enumeration is exhaustive up to 8 tracks and a seeded sample above. Tests use fixture albums with planted best and worst orders, check the no-profile path and compare the JSON of two runs byte for byte.
Files: src/cli/studio_album_arc.cpp, docs/lab/round6/contracts/order-profiles.md, tests/r6/album_arc/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: Album fixtures from R6-004 songs with planted best and worst orders.
Deliverables: the files above. Evidence: cli.r6_studio_album_arc golden JSON, docs/lab/round6/contracts/order-profiles.md sha256.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-057), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-057), preamble S5. Named tests (test-first): cli.r6_studio_album_arc, governance.r6_order_profiles_frozen.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-057), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-057), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_studio_album_arc|governance\.r6_order_profiles_frozen)"` gives Total Tests: 2. Run with `R6RX='^^(cli\.r6_studio_album_arc^|governance\.r6_order_profiles_frozen)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-057), preamble S8.
```

<a id="r6-058"></a>

## R6-058 - Evidence bridge to the paper

- **Brief**: theme T1 (Experiment harness and evidence flow); Round 6 integration; kind research-only; cost offline; paper reasons C20-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-002
- **Tests (1)**: `governance.r6_results_registry`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-058) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Evidence bridge to the paper.
Why: theme T1 (Experiment harness and evidence flow); moves paper reasons C20-R3 (inventory.md).
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: results flow to the paper without selection.
Acceptance scenarios: Registry lists every E-NN entry with its weight (contrast, census, by_construction), family and status (not run / not estimable / run) and validates against result files; it renders the paper tables from result files only.
Failure that must be detectable: An entry with a run result is missing or its outcome differs from the result file. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-058), preamble S2. Record these answers; ask nothing.
Q1: Who edits the paper? A: Only the research lead.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-058), preamble S3. Design: A results registry listing every E-NN with outcome, primary estimate, interval, MDE, manifest hash and the claim/reason it informs, for the research lead; null and contrary results listed like supporting ones. Research-only Python (`python -I`, standard library): scripts/r6/results_registry.py reads docs/lab/round6/results/E-NN/ result and manifest files and writes the registry table; no C++ or CMake, so the Qt-free core is untouched. The governance test runs it on synthetic results with support, null, contrary and not_estimable outcomes and checks every one is listed.
Files: docs/lab/round6/results/README.md, scripts/r6/results_registry.py. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Result files.
Deliverables: the files above. Evidence: docs/lab/round6/results/registry.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-058), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-058), preamble S5. Named tests (test-first): governance.r6_results_registry.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-058), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-058), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_results_registry)"` gives Total Tests: 1. Run with `R6RX='^^(governance\.r6_results_registry)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-058), preamble S8.
```

<a id="r6-059"></a>

## R6-059 - Round 6 scripted journeys

- **Brief**: theme T1 (Experiment harness and evidence flow); Round 6 integration; kind build; cost offline; paper reasons none.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-007, R6-008, R6-025
- **Tests (1)**: `cli.r6_journeys`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-059) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Round 6 scripted journeys.
Why: theme T1 (Experiment harness and evidence flow); enables the experiments of theme T1.
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: instruments work together.
Acceptance scenarios: All journeys pass offline with zero outbound connections.
Failure that must be detectable: Any journey fails. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-059), preamble S2. Record these answers; ask nothing.
Q1: GUI? A: Not in scripted journeys; covered by existing UX tests.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-059), preamble S3. Design: End-to-end CLI and MCP journeys: brief to plan to song, adherence, screen, reproduce, export report, promote; offline. Tests only: CLI and MCP journey scripts under tests/journeys/r6/ drive midigenesis_ws studio commands and MCP tools offline from brief to promote. No product code change, so mg_core stays Qt-free. Each journey compares its JSON outputs with goldens and checks zero outbound connections.
Files: tests/journeys/r6/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-004 briefs.
Deliverables: the files above. Evidence: journey transcripts.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-059), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-059), preamble S5. Named tests (test-first): cli.r6_journeys.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-059), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-059), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_journeys)"` gives Total Tests: 1. Run with `R6RX='^^(cli\.r6_journeys)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-059), preamble S8.
```

<a id="r6-060"></a>

## R6-060 - Round 6 integration and reconciliation

- **Brief**: theme T1 (Experiment harness and evidence flow); Round 6 integration; kind build; cost offline; paper reasons none.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: all R6 features
- **Tests (2)**: `governance.`, `docs.`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-060) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Round 6 integration and reconciliation.
Why: theme T1 (Experiment harness and evidence flow); enables the experiments of theme T1.
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the round closes honestly.
Acceptance scenarios: Full gate green; every Round 6 record passed or not_applicable with reason; no record blocked; every experiment has a result file with outcome.
Failure that must be detectable: A record is marked passed without its evidence. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-060), preamble S2. Record these answers; ask nothing.
Q1: Optional extensions? A: Listed as not run; they are outside the Round 6 pass and never block a record.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-060), preamble S3. Design: Full gate, evidence index, owner review file, reconciliation of every Round 6 record and the Round 6 evidence release: every paper reason mapped to its experiment result (a reason counts as newly backed only by an entry of weight contrast or census whose outcome is support; by_construction results are checks, and a shipped instrument alone backs nothing), results rendered into the paper tables by R6-058; every experiment ran on its offline or recorded-data arms; optional extensions (such as the operator-authored arm) are listed as not run. Lead-only reconciliation: the lead runs the full gate, builds the evidence index and owner-review file and reconciles every Round 6 record with `python -I` scripts. No product code change, so the Qt-free core boundary is unchanged. The governance and docs checks (including owner_review freshness) are the tests.
Files: docs/lab/round6/, .autonomy/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: -.
Deliverables: docs/lab/round6/final-reconciliation.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-060), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-060), preamble S5. Existing suites governance.*, docs.* stay green.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-060), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-060), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.|docs\.)"` gives Total Tests: >= 1 per prefix governance., docs.. Run with `R6RX='^^(governance\.^|docs\.)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-060), preamble S8.
```

<a id="r6-061"></a>

## R6-061 - Studio CLI core: command family, JSON envelope, exit codes, dry run

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind build; cost offline; paper reasons C20-R2, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (7)**: `core.r6_studio_envelope`, `core.r6_studio_exit_codes`, `core.r6_studio_dry_run`, `cli.r6_studio_core`, `cli.r6_studio_deterministic`, `core.r6_studio_core_host`, `cli.r6_studio_core_host_parity`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-061) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Studio CLI core: command family, JSON envelope, exit codes, dry run.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C20-R2, C20-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: one fixed, deterministic JSON interface reaches the song workspace headless, so experiments isolate the product behind a fixed interface (C20-R2) and leave a recorded trail (C20-R4). Basis: Wilson et al. 2014, doi:10.1371/journal.pbio.1001745 (automate repetitive work with scripts); Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285 (avoid manual steps, record every intermediate result).
Acceptance scenarios: Envelope validates against docs/cli/schema/studio-envelope.schema.json; every error code maps to exactly one documented exit code and a registered command declaring a code outside the table fails core.r6_studio_exit_codes; `--dry-run` leaves the project byte-identical (file hashes before and after); two runs with the same `--clock` and `--seed` give byte-identical stdout; the same realise command on the same input gives byte-identical stdout and SMF through midigenesis_ws and through midigenesis_studio_core (cli.r6_studio_core_host_parity); midigenesis_studio_core builds in the windows-msvc-core presets and its direct link libraries are exactly mg_studio_cli and mg_core (allowlist check in src/CMakeLists.txt); mg_studio_cli links only mg_core and mg_mcp (new allowlist check in src/CMakeLists.txt) and the src/cli_ws/CMakeLists.txt allowlist is extended (`mg_ws_cli:^(mg_core|mg_workspace_qt|mg_studio_cli)$`) while `midigenesis` and mg_mcp keep their existing checks unchanged; tests named here pass.
Failure that must be detectable: A dry run changes any project file, two identical runs differ in stdout, an error code has no documented exit code, or the core library links Qt. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-061), preamble S2. Record these answers; ask nothing.
Q1: Where does the command live? A: `midigenesis_ws studio <group> <verb>`; logic in the Qt-free mg_studio_cli library (src/cli/studio_*.cpp), persistent store injected by src/cli_ws/studio_host.cpp; `midigenesis` itself stays mg_core-only.
Q2: Dry run? A: `--dry-run` runs the command against an in-memory copy (MemoryWorkspaceStore) and prints the proposed result and content hash; nothing is persisted and the exit code is the one the real run would give.
Q3: Why not extend `midigenesis`? A: It must link only mg_core and has no workspace store; the studio family needs the store adapter, so it lives in midigenesis_ws while its logic stays Qt-free. Research commands that other blocks first named on `midigenesis` (adherence, reproduce, lab, validity, bench, cost, critique-check, theory, mgl grammar) are registered here as `studio <group> <verb>` instead.
Q4: Which exit codes are new? A: 1 internal error (a bug, never a verdict), 8 consent required, 9 budget, 10 provider failure; 0 and 2-7 keep their midigenesis_ws meaning so existing scripts do not change.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-061), preamble S3. Design: Add the `midigenesis_ws studio` command family as a small Qt-free core every later block builds on: request and response envelope `mg.studio.cli/1` (`{command, params, base_revision?}` -> `{ok, result|error{code,message}, revision, content_hash, warnings}`), `--json` (one JSON document on stdout, diagnostics on stderr), `--request file|-`, `--dry-run`, `--clock <utc>` and `--seed` for deterministic output (sorted keys, no wall-clock time unless asked), the one exit-code table of the round, owned here and extending the midigenesis_ws codes (0 ok, 1 internal error, 2 usage, 3 io, 4 parse, 5 validation, 6 export, 7 refused/stale/locked, 8 consent required, 9 budget, 10 provider failure without fallback); every later command maps its outcomes onto this table and reports verdicts (diverged, unbindable, violations found, stopped by budget, unsupported statements present) in a JSON `result.outcome` field with exit 0, never as new numeric codes (a code 11+ needs an amendment of this table); a registration table every later research instrument adds one row to (the only command table of Round 6: `midigenesis` keeps only its legacy commands); the first commands `studio info`, `studio snapshot` and `studio do <workspace command>` (pass-through to the shared contract executeCommand with the host bound as the person); and a second, Qt-free host executable `midigenesis_studio_core` (review finding N1: the windows-msvc-core presets set MIDIGENESIS_BUILD_QT=OFF, so midigenesis_ws and src/cli_ws are not built there): it links only mg_studio_cli and mg_core, is declared in src/CMakeLists.txt outside the MIDIGENESIS_BUILD_QT block so the core-only build produces it, runs the same command table on a MemoryWorkspaceStore loaded from an input MGL or workspace snapshot file and writes its outputs to explicit paths (no persistent project directory, no project lock), and refuses commands that need the persistent store with exit 7 `studio.host.no_persistent_store`; E01's core-only arm runs the studio commands through it, and midigenesis_ws keeps the full host. The studio CLI is a shipped product feature (R6-090 deliverable (d)), not experiment plumbing: it is listed in the user documentation (R6-072), versioned with the catalog (R6-062), keeps the studio's offline, consent, lock and approval rules, and is the interface the desktop operator session (R6-181, R6-196) and every experiment script call. Architecture: new static library mg_studio_cli (src/cli/studio_*.cpp, Qt-free, links mg_core and mg_mcp) declared in src/CMakeLists.txt with an allowlist link check like the existing `midigenesis` and mg_mcp ones (`mg_studio_cli:^(mg_core|mg_mcp)$`); it is the only adapter layer, so nothing is added to mg_mcp and the mg_mcp check stays as is; src/cli/studio_sources.cmake collects exactly studio_*.cpp so later features add files without CMake edits (a handler named otherwise is not built); src/cli_ws/studio_host.cpp joins mg_ws_cli, routes `studio` from ws_cli.cpp to mg_studio_cli and injects the SQLite store and project lock; the src/cli_ws/CMakeLists.txt allowlist loop gains mg_studio_cli for mg_ws_cli (midigenesis_ws still links only mg_ws_cli). The Qt-free host midigenesis_studio_core (src/cli/studio_core_host_main.cpp, a main() of a few lines that injects a MemoryWorkspaceStore) is declared next to `midigenesis` in src/CMakeLists.txt outside the MIDIGENESIS_BUILD_QT block with its own allowlist check (`^(mg_core|mg_studio_cli)$`), so the core-only presets build and test it (core.r6_studio_core_host runs there). Tests: core.* envelope, exit-code and dry-run tests on MemoryWorkspaceStore in the core-only preset; cli.* tests drive midigenesis_ws on a temporary project and compare it with midigenesis_studio_core on the same input. Keep it small: no command beyond info/snapshot/do here.
Files: src/cli/studio_core.cpp, src/cli/studio_core.h, src/cli/studio_sources.cmake, src/cli_ws/studio_host.cpp, src/cli_ws/CMakeLists.txt, src/cli/studio_core_host_main.cpp, src/CMakeLists.txt, docs/cli/studio-cli.md, docs/cli/schema/studio-envelope.schema.json, tests/cli/studio/core/. Boundary (P2): Qt-free non-core: cli; Qt: cli_ws.
Data and fixtures: Workspace fixtures under tests/fixtures/ plus a temporary project made by `midigenesis_ws create`.
Assumptions (to plan.md `Assumptions`): Verdict-bearing commands? `corpus census`, `validity metamorphic`, `toolsafety *`, `bench run`, `critique check` and the like exit 0 when the check ran and put `outcome` (for example reproduced|diverged|unbindable) in the result; a shell script tests the JSON field, not the exit code. Who is the actor? hostActor(Host::Cli), the person, as for `midigenesis_ws command`; request fields cannot claim another actor. Studio commands in the core-only build? Through midigenesis_studio_core, the Qt-free host on a MemoryWorkspaceStore; it is the host E01 uses for its core-only arm. Commands that need the persistent SQLite store exit 7 there; the command table, envelope and exit codes are the same object in both hosts.
Deliverables: docs/cli/studio-cli.md. Evidence: cli.r6_studio_deterministic transcript, .autonomy/evidence/{mg_id}/studio-core-link-check.txt.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-061), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-061), preamble S5. Named tests (test-first): core.r6_studio_envelope, core.r6_studio_exit_codes, core.r6_studio_dry_run, cli.r6_studio_core, cli.r6_studio_deterministic, core.r6_studio_core_host, cli.r6_studio_core_host_parity.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-061), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-061), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_envelope|core\.r6_studio_exit_codes|core\.r6_studio_dry_run|cli\.r6_studio_core|cli\.r6_studio_deterministic|core\.r6_studio_core_host|cli\.r6_studio_core_host_parity)"` gives Total Tests: 7. Run with `R6RX='^^(core\.r6_studio_envelope^|core\.r6_studio_exit_codes^|core\.r6_studio_dry_run^|cli\.r6_studio_core^|cli\.r6_studio_deterministic^|core\.r6_studio_core_host^|cli\.r6_studio_core_host_parity)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-061), preamble S8.
```

<a id="r6-062"></a>

## R6-062 - Machine-readable command catalog from the registration table

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind build; cost offline; paper reasons C20-R2, C11-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061
- **Tests (5)**: `core.r6_studio_catalog_schema`, `cli.r6_studio_help_json`, `governance.r6_studio_catalog_docs`, `governance.r6_studio_catalog_covers_entries`, `cli.r6_studio_catalog_sufficiency`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-062) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Machine-readable command catalog from the registration table.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C20-R2, C11-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: a Claude Code session discovers every studio command and its contract from the CLI itself, without reading source, and no experiment can name an instrument outside the one command table (C20-R2). Basis: Yang et al. 2024, arXiv:2405.15793 (the agent-computer interface - concise commands, documented arguments, informative feedback - changes agent task success).
Acceptance scenarios: Catalog lists every registered command (count equals the registration table at run time, checked again at every gate as later features register groups); every entry has parameter and output schemas, outcome values, side-effect class, exit codes from the R6-061 table only and an example; docs/cli/command-catalog.md is regenerated from the catalog and the governance check fails when stale; governance.r6_studio_catalog_covers_entries fails on a planted entry naming an unregistered command and on a planted `midigenesis bench` reference; acceptance test cli.r6_studio_catalog_sufficiency (formerly experiment E25, now a CTest acceptance test with no experiment entry): a fixed catalog-only client (no LLM) runs every catalogued command's documented example and gets the documented exit code and schema-valid output (100%), and each schema-derived invalid input (required argument missing, one wrong type) returns the documented usage or validation code; the schema-only ablation (examples removed) success rate is reported in the test log, not asserted; tests named here pass.
Failure that must be detectable: A registered command is missing from the catalog, an entry lacks a schema, exit codes or a runnable example, or an experiment entry names a command the catalog does not list without the check failing. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-062), preamble S2. Record these answers; ask nothing.
Q1: Schema dialect? A: JSON Schema draft 2020-12 subset already used by the MCP schema validator (src/mcp/schema_validator.cpp); no new dependency.
Q2: Is the catalog stable? A: Versioned `mg.studio.catalog/1`; additions bump the minor field; removals need a deprecation entry.
Q3: Later groups? A: Registered by their own studio_<group>.cpp row; the catalog is never edited per group, and the coverage check and cli.r6_studio_catalog_sufficiency rerun at every gate, so a missing experiment action means a feature broke the rule.
Q4: Why is catalog sufficiency not an experiment? A: It measures the tool itself and is expected to hold by construction (lead decision D4); it is an acceptance test that fails the gate, not a preregistered entry.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-062), preamble S3. Design: `midigenesis_ws studio --help --json` (and `studio <group> --help --json`) prints a catalog generated at run time from the R6-061 registration table, so every instrument group a later feature registers (corpus, toolsafety, validity, bench, critique, analyze, adherence, reproduce, lab, theory, mgl and the rest) appears without a catalog edit: per command its id, summary, parameter JSON Schema, output schema including the `result.outcome` values, side-effect class (read | propose | write | provider), whether it needs consent, budget or a base revision, the R6-061 exit codes it can return and at least one runnable example; a governance check reads every frozen experiment entry (docs/lab/round6/experiments-r6.md; the entry list is derived from the file's `## Enn` entry headers at run time, never a fixed range) and every feature's instrument text, and fails when an entry names a studio command that is not registered (unless its owning feature is still pending, then it is listed as `planned: R6-NNN`) or names a non-legacy `midigenesis <cmd>` research command instead of a studio command. Catalog built from the Qt-free registration table in mg_studio_cli; doc generator and coverage check are `python -I` scripts under tests/cli/studio/catalog/ registered as governance tests (they insert their own directory into sys.path because `-I` leaves it out).
Files: src/cli/studio_catalog.cpp, docs/cli/command-catalog.md, tests/cli/studio/catalog/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: Registration table; frozen experiments-r6.md; planted entries in tests/cli/studio/catalog/.
Assumptions (to plan.md `Assumptions`): Where did the action audit go? Split out into R6-206 (research-only) so this feature stays a small build feature.
Deliverables: docs/cli/command-catalog.md. Evidence: cli.r6_studio_help_json golden, governance.r6_studio_catalog_covers_entries report.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-062), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-062), preamble S5. Named tests (test-first): core.r6_studio_catalog_schema, cli.r6_studio_help_json, governance.r6_studio_catalog_docs, governance.r6_studio_catalog_covers_entries, cli.r6_studio_catalog_sufficiency.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-062), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-062), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_catalog_schema|cli\.r6_studio_help_json|governance\.r6_studio_catalog_docs|governance\.r6_studio_catalog_covers_entries|cli\.r6_studio_catalog_sufficiency)"` gives Total Tests: 5. Run with `R6RX='^^(core\.r6_studio_catalog_schema^|cli\.r6_studio_help_json^|governance\.r6_studio_catalog_docs^|governance\.r6_studio_catalog_covers_entries^|cli\.r6_studio_catalog_sufficiency)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-062), preamble S8.
```

<a id="r6-063"></a>

## R6-063 - Provider, consent and budget commands (offline default, mock and replay)

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind build; cost offline; paper reasons C10-R1, C11-R1, C12-R1, C12-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061, R6-032
- **Tests (5)**: `core.r6_studio_provider_select`, `core.r6_studio_consent_flag`, `core.r6_studio_no_fallback`, `cli.r6_studio_provider`, `cli.r6_studio_provider_state_census`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-063) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Provider, consent and budget commands (offline default, mock and replay).
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C10-R1, C11-R1, C12-R1, C12-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: experiments set provider, consent and budget state explicitly from the command line, and the CLI keeps the offline, no-silent-fallback and at-most-once rules (C10-R1, C12-R3). Basis: Biderman et al. 2024, arXiv:2405.14782 (reproducible LLM evaluation needs the exact model and configuration recorded with each result).
Acceptance scenarios: Default state is offline with zero outbound connections; mock runs are labelled `mock` and replay runs `replay` (both isMock true, 0 USD); consent is never recorded without `--i-agree`; a mock timeout, refusal, malformed reply and uncertain delivery each end in exit 10 with the documented state and no second provider call; budget refusal exits 9; acceptance test cli.r6_studio_provider_state_census (the provider-state half of former experiment E25, no experiment entry) runs every provider-state case (offline default, mock, replay, mock timeout, refusal, malformed reply, uncertain delivery, consent absent and given by flag, budget exhausted) on every provider-capable catalogued command and asserts 0 outbound non-loopback connections (polled out of process with `Get-NetTCPConnection -OwningProcess <pid>`, no administrator rights), 0 silent fallbacks or provider switches, 0 consent records without the flag and 0 automatic resends; tests named here pass.
Failure that must be detectable: A consent record appears without the explicit flag, a mock or replay result is unlabelled or carries the other label, a failure switches provider or resends, or an offline run opens a socket. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-063), preamble S2. Record these answers; ask nothing.
Q1: Provider calls in tests? A: None beyond the in-process mock (R6-032) and replay providers; zero outbound connections; a provider failure exits with the provider-failure code and never falls back silently.
Q2: Real providers from the CLI? A: Not in this feature: mg_studio_cli is Qt- and network-free; selecting `claude` or `local` exits 7 with `studio.provider.unavailable_in_cli`. The optional extension is out of pass.
Q3: Where is consent stored? A: In the workspace's existing consent record (src/ai/consent_policy.cpp semantics); never in a CLI config file; no credentials in the workspace.
Q4: Replay input? A: A SessionAudit JSON file read through auditFromJson and served by the existing ReplayProvider, which already checks the request hash; a request-hash miss is a provider failure (exit 10, `replay.diverged`), never a fallback; `redactionAltered` is carried in the output.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-063), preamble S3. Design: `studio provider list|show|select`, `studio consent show|record`, `studio budget show|check`: offline is the default and needs no flag; `--provider mock:<script>` (the R6-032 fault-injection decorator over the existing ScriptedModelProvider class in include/midigenesis/ai/provider.h; the plan-level MockProvider class of include/midigenesis/ai/ai.h stays the offline parser double) and `--provider replay:<audit.json>` (the existing ReplayProvider of include/midigenesis/ai/audit.h, which already refuses a request whose hash differs from the recorded one since 29120a86, serving a SessionAudit JSON file read through auditFromJson) are selectable and labelled `mock` or `replay` respectively in output and manifests (`provider_class`; both are isMock true and 0 USD, and neither is ever labelled live); no cassette format or Round 5 cassette corpus is built (lead decision D4: the stored Round 5 exchanges hold metadata, not reply bodies; recorded LLM plans are read by the recorded-plan corpus loader of block A10 instead); consent is recorded non-interactively only with `consent record --scope <scope> --i-agree` and stored in the workspace; a command that would call a provider without recorded consent exits 8; budget reservation is checked before dispatch (exit 9 when the reservation fails); a provider failure exits 10 and reports the terminal state, never switching to another provider or resending an uncertain request. Optional extension (not part of pass; needs a new owner cap): a host-injected Claude or loopback Qwen provider through the same commands. Command handler in a Qt-free src/cli/studio_<group>[_<verb>].cpp registered in the R6-061 command table (no edit of studio_core.cpp or CMake needed: src/cli/studio_sources.cmake collects exactly studio_*.cpp, so a handler file with any other name is not built; re-run `cmake --preset` after adding a file because CMAKE_SUPPRESS_REGENERATION is ON); calls the existing Qt-free service/orchestration API only, never SQL; outcomes map onto the R6-061 exit-code table with verdicts in `result.outcome`; core tests on MemoryWorkspaceStore run in the core-only preset; one cli.* test drives midigenesis_ws against a temporary project directory. Provider objects come from the existing Qt-free ScriptedModelProvider (behind the R6-032 decorator) and ReplayProvider (unchanged; it already hash-checks requests) wrapped by BudgetedProvider (include/midigenesis/ai/budget.h); no new provider class is added here.
Files: src/cli/studio_provider.cpp, docs/cli/provider-state.md, tests/cli/studio/provider/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: R6-032 authored fault scripts; SessionAudit JSON fixtures written by the tests with auditToJson (no new provider call, no stored Round 5 exchange needed).
Assumptions (to plan.md `Assumptions`): Exit codes? Only the R6-061 table (0 ok, 1 internal error, 2 usage, 3 io, 4 parse, 5 validation, 6 export, 7 refused/stale/locked, 8 consent required, 9 budget, 10 provider failure without fallback); a check that completes exits 0 and reports its verdict in `result.outcome`; no command defines its own numeric codes.
Deliverables: docs/cli/provider-state.md. Evidence: cli.r6_studio_provider transcript.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-063), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-063), preamble S5. Named tests (test-first): core.r6_studio_provider_select, core.r6_studio_consent_flag, core.r6_studio_no_fallback, cli.r6_studio_provider, cli.r6_studio_provider_state_census.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-063), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-063), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_provider_select|core\.r6_studio_consent_flag|core\.r6_studio_no_fallback|cli\.r6_studio_provider|cli\.r6_studio_provider_state_census)"` gives Total Tests: 5. Run with `R6RX='^^(core\.r6_studio_provider_select^|core\.r6_studio_consent_flag^|core\.r6_studio_no_fallback^|cli\.r6_studio_provider^|cli\.r6_studio_provider_state_census)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-063), preamble S8.
```

<a id="r6-064"></a>

## R6-064 - Headless AI song flow command

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind build; cost offline; paper reasons C01-R3, C03-R4, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061, R6-063, R6-068
- **Tests (3)**: `core.r6_studio_song_flow`, `core.r6_studio_song_fallback_announced`, `cli.r6_studio_song`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-064) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Headless AI song flow command.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C01-R3, C03-R4, C20-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the AI-first song flow runs headless with the same steps and announcements as the studio (C01-R3), and every step leaves a recorded plan and revision (C03-R4, C20-R4). Basis: Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285 (record intermediate results and random seeds).
Acceptance scenarios: With the mock provider a brief reaches each `--until` step with the same plan text and revision content hash as the studio flow on the same seed; offline mode produces a song with `fallback.used=false` and no provider object; a mock failure stops with exit 10 and `fallback` stated; nothing is approved without `--approve`.
Failure that must be detectable: The CLI and studio flows give different plans or revisions for the same mock script and seed, a fallback is silent, or a song is approved without the flag. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-064), preamble S2. Record these answers; ask nothing.
Q1: Provider calls in tests? A: None beyond the in-process mock (R6-032) and replay providers; zero outbound connections; a provider failure exits with the provider-failure code and never falls back silently.
Q2: Autonomous promotion? A: No; the flow works on a draft branch and promotion stays an explicit `studio branch promote` (R6-068).
Q3: Brief format? A: The R6-004 JSON sidecar fields (tempo, metre, key, length, sections) plus prose; validated before any step.
Q4: Resume after a stop? A: `studio song create --resume` continues from the saved step; it never resends an uncertain request: the journal marks it and the command exits 7 unless `--abandon-uncertain` is given, which records the uncertain request as abandoned in the manifest (the scripted default for experiments) and continues without resending.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-064), preamble S3. Design: `studio song create --brief brief.json [--provider ...] [--until brief|plan|review|generate|approve] [--approve]` drives the same Qt-free flow the studio uses (src/composer/ai_song_flow.cpp, src/orchestration/llm_song_plan.cpp, full_song_workflow.cpp): brief to plan to review to generate, stopping at `--until`; the approve step needs the explicit `--approve` flag; prompts and assignments are saved before any provider request; the offline fallback, when taken, is announced in the result (`fallback: {used, reason}`), never silent; `studio song status` reports the step, plan text hash and revision. Command handler in a Qt-free src/cli/studio_<group>[_<verb>].cpp registered in the R6-061 command table (no edit of studio_core.cpp or CMake needed: src/cli/studio_sources.cmake collects exactly studio_*.cpp, so a handler file with any other name is not built; re-run `cmake --preset` after adding a file because CMAKE_SUPPRESS_REGENERATION is ON); calls the existing Qt-free service/orchestration API only, never SQL; outcomes map onto the R6-061 exit-code table with verdicts in `result.outcome`; core tests on MemoryWorkspaceStore run in the core-only preset; one cli.* test drives midigenesis_ws against a temporary project directory. The GUI page src/gui/ai_song_flow.cpp is not changed; parity is checked at the service seam by R6-071.
Files: src/cli/studio_song.cpp, tests/cli/studio/song/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); R6-032 mock scripts.
Deliverables: the files above. Evidence: cli.r6_studio_song transcripts per step.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-064), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-064), preamble S5. Named tests (test-first): core.r6_studio_song_flow, core.r6_studio_song_fallback_announced, cli.r6_studio_song.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-064), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-064), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_song_flow|core\.r6_studio_song_fallback_announced|cli\.r6_studio_song)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_studio_song_flow^|core\.r6_studio_song_fallback_announced^|cli\.r6_studio_song)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-064), preamble S8.
```

<a id="r6-065"></a>

## R6-065 - Role task and proposal commands

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind build; cost offline; paper reasons C04-R1, C05-R4, C07-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061, R6-063
- **Tests (3)**: `core.r6_studio_role_run`, `core.r6_studio_proposal_accept`, `cli.r6_studio_roles`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-065) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Role task and proposal commands.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C04-R1, C05-R4, C07-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: role tasks and approvals are scriptable with the same staging and checks as the studio (C04-R1, C07-R3), and their traces are machine-readable (C05-R4). Basis: Yang et al. 2024, arXiv:2405.15793 (agents act through explicit commands with feedback rather than free-form edits).
Acceptance scenarios: All 20 role profiles are listed; a mock role run yields a staged proposal and no commit; accept on a stale base exits 7; accept on a locked unit exits 7 with the lock named; tests named here pass.
Failure that must be detectable: A role output commits without accept, or accept ignores a lock or stale base. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-065), preamble S2. Record these answers; ask nothing.
Q1: Provider calls in tests? A: None beyond the in-process mock (R6-032) and replay providers; zero outbound connections; a provider failure exits with the provider-failure code and never falls back silently.
Q2: Exit codes? A: Only the R6-061 table (0 ok, 1 internal error, 2 usage, 3 io, 4 parse, 5 validation, 6 export, 7 refused/stale/locked, 8 consent required, 9 budget, 10 provider failure without fallback); a check that completes exits 0 and reports its verdict in `result.outcome`; no command defines its own numeric codes.
Q3: Which roles? A: The existing 20 role profiles; no new role.
Q4: Tool subset? A: Unchanged per-role curated subset (at most 20 strict, propose-only tools).
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-065), preamble S3. Design: `studio role list|show|run <role> --task ...` and `studio proposals list|show|accept|reject`: role tasks run through the durable role loops with the role's curated propose-only tool subset; every role output is a staged proposal and only `proposals accept <id> --base <revision>` commits it, with lock and stale-revision checks; tool-loop events are printed as JSON lines with `--events`. Critique commands are split out into R6-209 (review finding 14). Command handler in a Qt-free src/cli/studio_<group>[_<verb>].cpp registered in the R6-061 command table (no edit of studio_core.cpp or CMake needed: src/cli/studio_sources.cmake collects exactly studio_*.cpp, so a handler file with any other name is not built; re-run `cmake --preset` after adding a file because CMAKE_SUPPRESS_REGENERATION is ON); calls the existing Qt-free service/orchestration API only, never SQL; outcomes map onto the R6-061 exit-code table with verdicts in `result.outcome`; core tests on MemoryWorkspaceStore run in the core-only preset; one cli.* test drives midigenesis_ws against a temporary project directory. Uses src/orchestration/role_task_cards.cpp and approval_inbox.cpp.
Files: src/cli/studio_roles.cpp, src/cli/studio_proposals.cpp, tests/cli/studio/roles/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); R6-032 mock role replies.
Assumptions (to plan.md `Assumptions`): Bulk accept? No; one proposal per accept call, so every acceptance is an explicit, recorded person action.
Deliverables: the files above. Evidence: cli.r6_studio_roles transcript.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-065), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-065), preamble S5. Named tests (test-first): core.r6_studio_role_run, core.r6_studio_proposal_accept, cli.r6_studio_roles.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-065), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-065), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_role_run|core\.r6_studio_proposal_accept|cli\.r6_studio_roles)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_studio_role_run^|core\.r6_studio_proposal_accept^|cli\.r6_studio_roles)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-065), preamble S8.
```

<a id="r6-066"></a>

## R6-066 - Plan edit and MGL apply commands

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind build; cost offline; paper reasons C01-R2, C02-R4, C05-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061
- **Tests (2)**: `core.r6_studio_plan_apply`, `cli.r6_studio_plan`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-066) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Plan edit and MGL apply commands.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C01-R2, C02-R4, C05-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: a written plan enters the workspace headless with parse and lint checks before any commit (C01-R2, C02-R4, C05-R3). Basis: Wilson et al. 2014, doi:10.1371/journal.pbio.1001745 (make incremental, checked changes).
Acceptance scenarios: Applying an R6-004 song gives the same revision content hash as `midigenesis mgl compile` plus `midigenesis_ws import` of the result; an invalid MGL file exits 4 or 5 with located diagnostics and leaves the project unchanged; tests named here pass.
Failure that must be detectable: An invalid plan changes the project, or CLI and compile-plus-import results differ. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-066), preamble S2. Record these answers; ask nothing.
Q1: Where does the command live? A: `midigenesis_ws studio <group> <verb>`; logic in the Qt-free mg_studio_cli library (src/cli/studio_*.cpp), persistent store injected by src/cli_ws/studio_host.cpp; `midigenesis` itself stays mg_core-only.
Q2: Dry run? A: `--dry-run` runs the command against an in-memory copy (MemoryWorkspaceStore) and prints the proposed result and content hash; nothing is persisted and the exit code is the one the real run would give.
Q3: Locked regions? A: A plan apply touching a locked unit is refused with exit 7 and the lock named.
Q4: Lint severity? A: Errors refuse; warnings are returned and do not block, as in the studio.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-066), preamble S3. Design: `studio plan show|diff|apply --mgl song.mgl [--base <revision>]` and `studio plan lint`: apply parses, validates and lints the MGL, compiles it through the workspace compile guard into a staged change and commits it atomically; lint errors and fix hints are returned as structured diagnostics with the MGL exit-code mapping; `--dry-run` returns the diff by track and section without committing. Command handler in a Qt-free src/cli/studio_<group>[_<verb>].cpp registered in the R6-061 command table (no edit of studio_core.cpp or CMake needed: src/cli/studio_sources.cmake collects exactly studio_*.cpp, so a handler file with any other name is not built; re-run `cmake --preset` after adding a file because CMAKE_SUPPRESS_REGENERATION is ON); calls the existing Qt-free service/orchestration API only, never SQL; outcomes map onto the R6-061 exit-code table with verdicts in `result.outcome`; core tests on MemoryWorkspaceStore run in the core-only preset; one cli.* test drives midigenesis_ws against a temporary project directory. Uses src/workspace/plan_bridge.cpp and mgl_compile_guard.cpp.
Files: src/cli/studio_plan.cpp, tests/cli/studio/plan/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest).
Deliverables: the files above. Evidence: cli.r6_studio_plan transcript.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-066), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-066), preamble S5. Named tests (test-first): core.r6_studio_plan_apply, cli.r6_studio_plan.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-066), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-066), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_plan_apply|cli\.r6_studio_plan)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_studio_plan_apply^|cli\.r6_studio_plan)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-066), preamble S8.
```

<a id="r6-067"></a>

## R6-067 - Edit-op and lock commands

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind build; cost offline; paper reasons C07-R1, C07-R3, C07-R4, C05-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061
- **Tests (3)**: `core.r6_studio_edit_ops`, `core.r6_studio_locks`, `cli.r6_studio_edit`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-067) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Edit-op and lock commands.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C07-R1, C07-R3, C07-R4, C05-R2 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: note-level edits and locks are scriptable with the commit-time checks the paper describes (C07-R1, C07-R3, C07-R4) and bounded patches fail visibly (C05-R2). Basis: Yang et al. 2024, arXiv:2405.15793 (an edit command that validates and rejects bad edits immediately).
Acceptance scenarios: Each op type changes only its target notes (checked by diff); an op touching a locked unit exits 7 with the lock named and no change; a stale base exits 7; the same op file gives the same revision as the studio edit path on the fixture (checked by the R6-071 golden test); tests named here pass.
Failure that must be detectable: An op changes a note outside its target, a locked unit changes, or a stale edit commits. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-067), preamble S2. Record these answers; ask nothing.
Q1: Where does the command live? A: `midigenesis_ws studio <group> <verb>`; logic in the Qt-free mg_studio_cli library (src/cli/studio_*.cpp), persistent store injected by src/cli_ws/studio_host.cpp; `midigenesis` itself stays mg_core-only.
Q2: Dry run? A: `--dry-run` runs the command against an in-memory copy (MemoryWorkspaceStore) and prints the proposed result and content hash; nothing is persisted and the exit code is the one the real run would give.
Q3: Op format? A: JSON array per docs/cli/schema/edit-ops.schema.json; note ids from `studio snapshot`.
Q4: More than 512 ops? A: Refused with exit 5 and the bound named; split across commits.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-067), preamble S3. Design: `studio edit apply --ops ops.json --base <revision>` applies piano-roll edit operations by note id (add, remove, modify pitch/onset/duration/velocity, move, quantise, transpose selection) with the same op vocabulary and bounds as src/pianoroll/edit.cpp and the bounded note patches (at most 512 ops); `studio lock add|remove|list` covers track, section, bar region, note and chord locks; every apply is one atomic commit with lock and stale-revision checks and returns the changed note ids. Command handler in a Qt-free src/cli/studio_<group>[_<verb>].cpp registered in the R6-061 command table (no edit of studio_core.cpp or CMake needed: src/cli/studio_sources.cmake collects exactly studio_*.cpp, so a handler file with any other name is not built; re-run `cmake --preset` after adding a file because CMAKE_SUPPRESS_REGENERATION is ON); calls the existing Qt-free service/orchestration API only, never SQL; outcomes map onto the R6-061 exit-code table with verdicts in `result.outcome`; core tests on MemoryWorkspaceStore run in the core-only preset; one cli.* test drives midigenesis_ws against a temporary project directory. src/pianoroll/edit.cpp is Qt-free and reused; no new mutable score.
Files: src/cli/studio_edit.cpp, docs/cli/schema/edit-ops.schema.json, tests/cli/studio/edit/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest).
Assumptions (to plan.md `Assumptions`): Who may lock? The person (CLI host); locks made here are the same records the studio shows.
Deliverables: the files above. Evidence: cli.r6_studio_edit transcript.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-067), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-067), preamble S5. Named tests (test-first): core.r6_studio_edit_ops, core.r6_studio_locks, cli.r6_studio_edit.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-067), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-067), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_edit_ops|core\.r6_studio_locks|cli\.r6_studio_edit)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_studio_edit_ops^|core\.r6_studio_locks^|cli\.r6_studio_edit)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-067), preamble S8.
```

<a id="r6-068"></a>

## R6-068 - Branch, promote, merge, restore and history commands

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind build; cost offline; paper reasons C09-R2, C09-R3, C07-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061, R6-025
- **Tests (2)**: `core.r6_studio_branch`, `cli.r6_studio_branch`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-068) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Branch, promote, merge, restore and history commands.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C09-R2, C09-R3, C07-R2 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: branch isolation, promotion and exact restoration are scriptable (C09-R2, C09-R3) with atomic commits (C07-R2). Basis: Missier et al. 2016, doi:10.1002/cpe.3035 (recorded provenance lets two runs be differenced).
Acceptance scenarios: Promote, merge and restore from the studio family give the same revisions as the R6-025 commands and the studio path on fixtures; stale bases exit 7; merge with conflicts leaves the target branch unchanged; tests named here pass.
Failure that must be detectable: A promotion happens without the explicit flag, a conflicted merge commits, or restore overwrites history. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-068), preamble S2. Record these answers; ask nothing.
Q1: Where does the command live? A: `midigenesis_ws studio <group> <verb>`; logic in the Qt-free mg_studio_cli library (src/cli/studio_*.cpp), persistent store injected by src/cli_ws/studio_host.cpp; `midigenesis` itself stays mg_core-only.
Q2: Dry run? A: `--dry-run` runs the command against an in-memory copy (MemoryWorkspaceStore) and prints the proposed result and content hash; nothing is persisted and the exit code is the one the real run would give.
Q3: Autonomous promotion? A: Never; the flag pair names the branch and the action, recorded as a person action.
Q4: Overlap with R6-025? A: R6-025 owns the service-level promote and merge; this feature only exposes it in the studio family with the envelope, catalog and exit codes.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-068), preamble S3. Design: `studio branch list|create|switch|promote|merge|diff`, `studio revision restore|show`, `studio history list|search`: promotion needs `--branch <name> --promote` named explicitly (person action, as in the studio); merge reports conflicts as JSON and commits nothing while any is unresolved; restore creates a new revision, never overwrites; all calls go through the service path R6-025 adds for midigenesis_ws and MCP, so the studio family adds no second promotion implementation. Command handler in a Qt-free src/cli/studio_<group>[_<verb>].cpp registered in the R6-061 command table (no edit of studio_core.cpp or CMake needed: src/cli/studio_sources.cmake collects exactly studio_*.cpp, so a handler file with any other name is not built; re-run `cmake --preset` after adding a file because CMAKE_SUPPRESS_REGENERATION is ON); calls the existing Qt-free service/orchestration API only, never SQL; outcomes map onto the R6-061 exit-code table with verdicts in `result.outcome`; core tests on MemoryWorkspaceStore run in the core-only preset; one cli.* test drives midigenesis_ws against a temporary project directory. Uses src/workspace/branch_switch.cpp, candidate_promotion.cpp, selective_merge.cpp, revision_restore.cpp.
Files: src/cli/studio_branch.cpp, tests/cli/studio/branch/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: Workspace fixtures with two branches and planted conflicts.
Deliverables: the files above. Evidence: cli.r6_studio_branch transcript.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-068), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-068), preamble S5. Named tests (test-first): core.r6_studio_branch, cli.r6_studio_branch.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-068), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-068), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_branch|cli\.r6_studio_branch)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_studio_branch^|cli\.r6_studio_branch)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-068), preamble S8.
```

<a id="r6-069"></a>

## R6-069 - Album, export, analyze and metrics commands on workspace revisions

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind build; cost offline; paper reasons C18-R1, C08-R4, C13-R1, C09-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061, R6-005
- **Tests (3)**: `core.r6_studio_album`, `core.r6_studio_export_manifest`, `cli.r6_studio_analyze`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-069) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Album, export, analyze and metrics commands on workspace revisions.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C18-R1, C08-R4, C13-R1, C09-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: album, export and analysis steps of an experiment run headless on an exact revision (C18-R1, C08-R4, C09-R4) with metrics labelled as diagnostics (C13-R1). Basis: Pimentel et al. 2021, doi:10.1007/s10664-021-09961-9 (hidden state and out-of-order manual steps break reproducibility).
Acceptance scenarios: Exports of a fixture revision are byte-identical to the studio export of the same revision; `analyze --all` lists every registered metric; unknown values are never printed as 0; album check reports palette and order results; tests named here pass.
Failure that must be detectable: A studio and CLI export of the same revision differ, or a metric is dropped or printed as 0 when unknown. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-069), preamble S2. Record these answers; ask nothing.
Q1: Where does the command live? A: `midigenesis_ws studio <group> <verb>`; logic in the Qt-free mg_studio_cli library (src/cli/studio_*.cpp), persistent store injected by src/cli_ws/studio_host.cpp; `midigenesis` itself stays mg_core-only.
Q2: Overlap with `midigenesis analyze`? A: The legacy command keeps its current behaviour; every Round 6 experiment uses `studio analyze --all [--seeds]` here, which also accepts `--mgl <file>` for scores outside a workspace; R6-005 at most supplies registry API, not a second command.
Q3: Archive scope? A: Portable archive without transcripts by default, as in the studio.
Q4: Output location? A: Only the `--out` directory outside the workspace; exports are derivatives.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-069), preamble S3. Design: `studio album create|add-track|order|check|export`, `studio export --format mid|musicxml|mgproj|archive|package --revision <token> --out <dir>`, `studio analyze [--all] --revision <token>` and `studio metrics --revision <token>` (also `--seeds <list>` for analysis over several realisations): the one `analyze --all` implementation of Round 6 (review finding 2: no second one on `midigenesis`), using the same album store, exporters and metric registry the studio uses, applied to a named revision; exports write a manifest with revision token, content hash and engine version; metric output labels unknown values and states `diagnostic, not quality`. Command handler in a Qt-free src/cli/studio_<group>[_<verb>].cpp registered in the R6-061 command table (no edit of studio_core.cpp or CMake needed: src/cli/studio_sources.cmake collects exactly studio_*.cpp, so a handler file with any other name is not built; re-run `cmake --preset` after adding a file because CMAKE_SUPPRESS_REGENERATION is ON); calls the existing Qt-free service/orchestration API only, never SQL; outcomes map onto the R6-061 exit-code table with verdicts in `result.outcome`; core tests on MemoryWorkspaceStore run in the core-only preset; one cli.* test drives midigenesis_ws against a temporary project directory. Uses src/workspace/album_store.cpp, src/composer/album.cpp, src/export/package.cpp, src/export/production_midi.cpp, src/workspace/archive.cpp and the metric registry.
Files: src/cli/studio_album_export.cpp, tests/cli/studio/album_export/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); album fixtures from R6-004 songs.
Deliverables: the files above. Evidence: cli.r6_studio_album_export transcript, export manifests.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-069), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-069), preamble S5. Named tests (test-first): core.r6_studio_album, core.r6_studio_export_manifest, cli.r6_studio_analyze.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-069), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-069), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_album|core\.r6_studio_export_manifest|cli\.r6_studio_analyze)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_studio_album^|core\.r6_studio_export_manifest^|cli\.r6_studio_analyze)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-069), preamble S8.
```

<a id="r6-070"></a>

## R6-070 - Batch and script mode with transactional execution and transcript

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind build; cost offline; paper reasons C20-R4, C20-R3, C07-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061, R6-068
- **Tests (5)**: `core.r6_studio_script_atomic`, `core.r6_studio_script_refs`, `cli.r6_studio_script`, `cli.r6_studio_replay`, `cli.r6_studio_script_kill_census`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-070) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Batch and script mode with transactional execution and transcript.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C20-R4, C20-R3, C07-R2 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: whole experiment procedures run as one recorded, re-executable script with all-or-nothing effect on the target branch (C20-R4, C07-R2), and the transcript is the trail the paper's negatives can point to (C20-R3). Basis: Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285 (record every step that produced a result); Pimentel et al. 2021, doi:10.1007/s10664-021-09961-9 (execution order must be explicit).
Acceptance scenarios: An atomic script with a planted failing line leaves the target branch unchanged; a passing script commits once; replay of a transcript on the same build reports 100% line identity on fixtures; transcript validates against its schema; acceptance test cli.r6_studio_script_kill_census (formerly experiment E24, now a CTest acceptance test with no experiment entry): 24 authored scripts (one per R6-004 song) x seeded failing-line positions x seeded TerminateProcess kills at line boundaries and inside the commit call leave the target branch with every change or none in 100% of atomic runs, lose no accepted revision, reopen without integrity errors, and replay to identical revision hashes; the per-line baseline shows at least one partial state (sensitivity check); tests named here pass.
Failure that must be detectable: An atomic script leaves partial changes, a transcript line lacks its hashes or exit code, or replay differs on the same build. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-070), preamble S2. Record these answers; ask nothing.
Q1: Script format? A: JSON lines, one mg.studio.cli/1 envelope per line; comments not allowed; schema in docs/cli/schema/studio-script.schema.json.
Q2: Provider lines in atomic mode? A: Allowed for mock and replay; consent and budget are checked before the first line, so a script never stops half-way on a consent refusal.
Q3: Kill during a script? A: The draft branch holds the partial work; the target branch is unchanged; recovery is the existing startup recovery; checked by cli.r6_studio_script_kill_census.
Q4: Nested scripts? A: Not allowed; exit 2.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-070), preamble S3. Design: `studio run --script steps.jsonl [--atomic] [--continue-on-error] --transcript out.jsonl`: each line is one studio request envelope; lines may reference earlier results (`{"$ref": "3.result.revision"}`); `--atomic` executes the whole script on a fresh draft branch and fast-forwards the target branch in one commit only when every line succeeds, otherwise the target is untouched and the draft is kept for inspection; the transcript records per line the request hash, exit code, result hash, revision tokens and provider labels, plus a header with the build identity (source commit, preset, compiler full version; binary sha256 as information only), fixture hash, seeds and clock; `studio replay --transcript t.jsonl` re-executes and reports per-line identity. Command handler in a Qt-free src/cli/studio_<group>[_<verb>].cpp registered in the R6-061 command table (no edit of studio_core.cpp or CMake needed: src/cli/studio_sources.cmake collects exactly studio_*.cpp, so a handler file with any other name is not built; re-run `cmake --preset` after adding a file because CMAKE_SUPPRESS_REGENERATION is ON); calls the existing Qt-free service/orchestration API only, never SQL; outcomes map onto the R6-061 exit-code table with verdicts in `result.outcome`; core tests on MemoryWorkspaceStore run in the core-only preset; one cli.* test drives midigenesis_ws against a temporary project directory. Atomicity uses the branch commands of R6-068 (draft branch plus one fast-forward commit), not a new transaction mechanism.
Files: src/cli/studio_script.cpp, docs/cli/schema/studio-script.schema.json, tests/cli/studio/script/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); authored scripts in tests/cli/studio/script/.
Deliverables: docs/cli/schema/studio-script.schema.json. Evidence: cli.r6_studio_script transcripts.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-070), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-070), preamble S5. Named tests (test-first): core.r6_studio_script_atomic, core.r6_studio_script_refs, cli.r6_studio_script, cli.r6_studio_replay, cli.r6_studio_script_kill_census.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-070), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-070), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_script_atomic|core\.r6_studio_script_refs|cli\.r6_studio_script|cli\.r6_studio_replay|cli\.r6_studio_script_kill_census)"` gives Total Tests: 5. Run with `R6RX='^^(core\.r6_studio_script_atomic^|core\.r6_studio_script_refs^|cli\.r6_studio_script^|cli\.r6_studio_replay^|cli\.r6_studio_script_kill_census)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-070), preamble S8.
```

<a id="r6-071"></a>

## R6-071 - CLI-GUI service-seam parity map, golden tests and repeat identity

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind build; cost offline; paper reasons C20-R2, C20-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-062, R6-063, R6-064, R6-065, R6-066, R6-067, R6-068, R6-069, R6-070, R6-209
- **Tests (4)**: `governance.r6_cli_parity`, `cli.r6_parity_execute`, `cli.r6_parity_golden`, `cli.r6_studio_repeat_identity`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-071) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. CLI-GUI service-seam parity map, golden tests and repeat identity.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C20-R2, C20-R1 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: every studio action used in an experiment has a CLI equivalent that reaches the same service call, checked by enumeration and golden hashes, not asserted (C20-R2), and CLI output repeats byte-identically (C20-R1). Basis: Memon, Banerjee and Nagarajan 2003, doi:10.1109/WCRE.2003.1287256 (enumerate a GUI's actions automatically); Collberg and Proebsting 2016, doi:10.1145/2812803 (repeatability must be checked by re-running).
Acceptance scenarios: Every IA action and dialog is mapped or exempt with a reason (0 unmapped); every mapped GUI controller and CLI handler calls its named service entry point (static scan); every mapped command gives the same revision content hash through the CLI and through the direct service call (cli.r6_parity_golden, 100%); repeated runs are byte-identical and dry-run hashes equal committed hashes (cli.r6_studio_repeat_identity, 100%); these are verification checks (by_construction), reported in the method section and never counted as claim support; tests named here pass.
Failure that must be detectable: An IA action is neither mapped nor exempt, a mapped route calls a different service entry point, a golden hash differs, or a repeat differs. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-071), preamble S2. Record these answers; ask nothing.
Q1: Exemptions? A: Only presentation-only items (theme, layout, focus, folding, playback transport, tour, about); each carries a one-line reason; anything that changes the song, provider state or files must map.
Q2: New IA items later? A: The governance check fails until the new item is mapped or exempt.
Q3: Why no offscreen GUI driver? A: Both routes call one Song Workspace Service; checking that both call the same entry point plus golden hashes at that seam tests the same property without native GUI automation (D4).
Q4: Is this an experiment? A: No; former E23 is now these acceptance tests (tool self-check, expected 100%).
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-071), preamble S3. Design: Parity is checked at the seam both routes share, the one Song Workspace Service (CLAUDE.md Round 3 rule), not by GUI automation (lead decision D4 cuts the offscreen GUI-path drivers and folds former experiment E23 in here as acceptance tests). A parity map links every IA catalogue `action` and `dialog` (docs/lab/engineering/rounds/round4/ux/ia-catalogue.json) and every studio command id to a studio CLI command and to the service or orchestration entry point both the GUI controller and the CLI handler call (for example SongWorkspaceService commit, plan_bridge apply, candidate promotion), or to an exemption class with a reason (presentation-only: theme, layout, panel focus, playback transport, tour); `governance.r6_cli_parity` fails when an item has neither a mapping nor an exemption, when the map is stale, or when a static scan finds that the mapped GUI controller (src/gui) or CLI handler (src/cli/studio_*.cpp) does not call the named entry point; golden tests run every mapped command on its fixture through the CLI and through a direct call of the named service entry point and compare revision content hashes; repeat-identity tests run each mapped command twice in fresh processes with fixed `--clock` and `--seed` and compare stdout bytes, and compare the `--dry-run` proposed content hash with the committed one. Architecture: docs/cli/parity-map.json is data (IA item or studio command id to CLI command, service entry point or exemption class, and fixture); a `python -I` governance check (inserting its own directory into sys.path because `-I` leaves it out) validates coverage and staleness and statically scans src/gui and src/cli/studio_*.cpp for the named entry point; cli.r6_parity_execute and cli.r6_parity_golden run every mapped CLI command on its fixture and compare it with a direct service call made by a small Qt-free test executable linking mg_core only; cli.r6_studio_repeat_identity re-runs each command in a fresh process. Qt-free boundary: no product source change; mg_core and mg_studio_cli are unchanged and gain no Qt dependency. Tests: governance.r6_cli_parity fails on a planted unmapped IA item, a stale map and a planted handler that calls a different entry point; the golden and repeat tests fail on a planted fixture edit between runs.
Files: docs/cli/parity-map.json, tests/cli/studio/parity/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: docs/lab/engineering/rounds/round4/ux/ia-catalogue.json; R6-004 songs; workspace fixtures; R6-032 mock scripts for provider actions.
Deliverables: docs/cli/parity-map.json. Evidence: cli.r6_parity_execute hash records, cli.r6_parity_golden report.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-071), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-071), preamble S5. Named tests (test-first): governance.r6_cli_parity, cli.r6_parity_execute, cli.r6_parity_golden, cli.r6_studio_repeat_identity.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-071), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-071), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_cli_parity|cli\.r6_parity_execute|cli\.r6_parity_golden|cli\.r6_studio_repeat_identity)"` gives Total Tests: 4. Run with `R6RX='^^(governance\.r6_cli_parity^|cli\.r6_parity_execute^|cli\.r6_parity_golden^|cli\.r6_studio_repeat_identity)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-071), preamble S8.
```

<a id="r6-072"></a>

## R6-072 - Studio CLI guide and experiment cookbook

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind research-only; cost offline; paper reasons C20-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-062, R6-071
- **Tests (2)**: `governance.r6_cli_docs`, `docs.r6_cli_cookbook_runs`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-072) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Studio CLI guide and experiment cookbook.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C20-R3 (inventory.md).
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: a Claude Code session can learn and run the experiment procedures from the docs and catalog alone (C20-R3). Basis: Pineau et al. 2021, arXiv:2003.12206 (reproducibility checklists ask for complete, runnable procedures).
Acceptance scenarios: Every catalogued command is documented; the exit-code table matches the catalog; every cookbook script runs offline and its transcript is checked; tests named here pass.
Failure that must be detectable: A cookbook script fails, or a command or exit code is undocumented. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-072), preamble S2. Record these answers; ask nothing.
Q1: Who reads it? A: Claude Code sessions and the research lead, whose research session runs in the Claude desktop app (Code tab) or the terminal CLI in its own worktree; every recipe is a plain command line that works the same from either; written in plain English, short sentences.
Q2: Real provider examples? A: None; mock and replay only, with the optional extension named as out of pass.
Q3: Docs test runs binaries? A: Yes, the Release midigenesis_ws from the gate build; no new native code.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-072), preamble S3. Design: User and agent documentation for the studio family: overview, envelope, exit-code table, determinism flags, provider and consent rules, script mode, and a cookbook with one worked, runnable script per Round 6 experiment family (ablation, calibration, persistence, edit contracts, provider fault grid, album), each executed by the docs test on fixtures with the mock provider. Architecture: Markdown under docs/cli/ (README, exit codes, cookbook) plus a `python -I` checker that diffs the documented commands and exit codes against `midigenesis_ws studio --help --json` and executes each cookbook script with the mock provider on fixtures. Qt-free boundary: no C++ or CMake; the checker runs the Release midigenesis_ws from the gate build. Tests: governance.r6_cli_docs fails on an undocumented command or exit code; docs.r6_cli_cookbook_runs runs every recipe offline and compares its transcript.
Files: docs/cli/README.md, docs/cli/cookbook-experiments.md, docs/cli/exit-codes.md. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-004 fixtures; R6-032 mock scripts.
Deliverables: docs/cli/cookbook-experiments.md. Evidence: cookbook transcripts.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-072), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-072), preamble S5. Named tests (test-first): governance.r6_cli_docs, docs.r6_cli_cookbook_runs.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-072), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-072), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_cli_docs|docs\.r6_cli_cookbook_runs)"` gives Total Tests: 2. Run with `R6RX='^^(governance\.r6_cli_docs^|docs\.r6_cli_cookbook_runs)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-072), preamble S8.
```

<a id="r6-076"></a>

## R6-076 - Unattended evidence pipeline orchestrator

- **Brief**: theme T16 (Autonomous evidence pipeline); Round 6 autonomous evidence pipeline; kind build; cost offline; paper reasons C20-R3, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-061, R6-230
- **Tests (4)**: `governance.r6_pipeline_plan`, `governance.r6_pipeline_order`, `governance.r6_pipeline_not_run`, `governance.r6_pipeline_reuse`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-076) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Unattended evidence pipeline orchestrator.
Why: theme T16 (Autonomous evidence pipeline); moves paper reasons C20-R3, C20-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: the Round 6 evidence is produced by one recorded, unattended command rather than by hand-run scripts. Basis: Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285 (avoid manual steps; record how every result was produced); Peng 2011, doi:10.1126/science.1213847.
Acceptance scenarios: The registry lists every entry of docs/lab/round6/experiments-r6.md exactly once (checked against the entry list); a synthetic three-entry registry runs in dependency order with R6-061 exit classes and the documented `outcome` values; an entry with a matching committed manifest is reused and one with a planted manifest mismatch is re-run; an optional-extension arm (paid or live-local) is never part of the registry, so no process is ever started for it; the dry-run plan is byte-identical across two invocations; tests named here pass.
Failure that must be detectable: A registered entry is skipped without a `not_run` record, a run order depends on file-system order, or any step calls a product binary other than through the studio CLI and runner. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-076), preamble S2. Record these answers; ask nothing.
Q1: Python or a C++ subcommand? A: Python with `python -I` over the shipped CLI, like the R6-002 runner; a studio CLI alias may call it later but is not part of this feature.
Q2: How are paid or local-model arms handled? A: Not in the registry at all: every Round 6 entry is offline (recorded data and offline engines), so the pipeline never waits on the owner. A paid or live-local rerun is an optional extension (not part of pass; needs a new owner cap).
Q3: Parallelism? A: Sequential by default for determinism; `--jobs N` (max 4, the helper-process cap) only across independent entries, with output order fixed by entry id.
Q4: Where does the run id come from? A: The source commit short hash plus a counter; never a timestamp inside bundle content (timestamps go to the run log).
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-076), preamble S3. Design: One command, `python -I scripts/r6/pipeline/run_all.py --out out/r6-pipeline/<run-id>`, runs every experiment registered in scripts/r6/pipeline/registry.json (entry id, runner invocation, studio CLI steps, inputs, outputs, dependencies between experiments) in a deterministic topological order through the R6-002 runner, which calls only the studio CLI (R6-061) with JSON in and out. Offline-cost entries run; entries whose cost class needs a new owner cap or LM Studio are recorded as `not_run` with the reason, never attempted. Results are not computed twice: an entry whose committed docs/lab/round6/results/E-NN/ result (written when its experiment feature ran) has a manifest matching the current frozen entry sha256, R6-230 evidence build (source commit, preset and compiler version; never the binary sha256), fixture manifest sha256 and seed list is consumed as is (recorded as `reused` with the matched hashes); only an entry with a missing or mismatching manifest is re-run; `--rerun-all` forces every entry (E26 uses it). Exit codes use the R6-061 studio classes only (0 ok, 2 usage, 3 io, 5 validation): a completed check or run exits 0 and states its verdict (for example run_failed, entry_hash_mismatch, stale_journal, drift or a failed self-check) in the JSON `outcome` field of the summary on stdout; non-zero codes mean only that the tool itself could not do its job (bad arguments, unreadable input, malformed registry), never a verdict and never a new exit code. Outcomes (all exit 0, in `outcome`): `complete`, `run_failed` (others still run unless they depend on it), `entry_hash_mismatch`, `selfcheck_failed`. `--dry-run` prints the plan, including which entries would be reused, as JSON; `--only E-NN` runs one entry and its dependencies. Script-only: registry JSON plus a stdlib orchestrator that builds a DAG, calls `scripts/r6/run_experiment.py` (R6-002) per entry and collects its manifest and result. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code.
Files: scripts/r6/pipeline/run_all.py, scripts/r6/pipeline/registry.json, tests/r6/pipeline/orchestrator/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic registry and stub CLI responses in tests/r6/pipeline/orchestrator/fixtures/; real entries from frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest).
Assumptions (to plan.md `Assumptions`): What if an experiment fails? Its attempt log and exit code are kept, dependants are marked `blocked_by`, the others still run, and the pipeline exits 0 with outcome `run_failed`; a failure is reported, never retried silently. Why reuse committed results? Each experiment feature already ran its entry through the same runner; re-running it in the pipeline would compute every result twice. Reuse is allowed only on an exact manifest match, so the pipeline remains the source of record and any drift forces a re-run.
Deliverables: tests/r6/pipeline/orchestrator/plan-golden.json. Evidence: .autonomy/evidence/{mg_id}/pipeline-dry-run.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-076), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-076), preamble S5. Named tests (test-first): governance.r6_pipeline_plan, governance.r6_pipeline_order, governance.r6_pipeline_not_run, governance.r6_pipeline_reuse.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-076), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-076), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_pipeline_plan|governance\.r6_pipeline_order|governance\.r6_pipeline_not_run|governance\.r6_pipeline_reuse)"` gives Total Tests: 4. Run with `R6RX='^^(governance\.r6_pipeline_plan^|governance\.r6_pipeline_order^|governance\.r6_pipeline_not_run^|governance\.r6_pipeline_reuse)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-076), preamble S8.
```

<a id="r6-077"></a>

## R6-077 - Crash-resumable pipeline journal

- **Brief**: theme T16 (Autonomous evidence pipeline); Round 6 autonomous evidence pipeline; kind build; cost offline; paper reasons C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-076
- **Tests (4)**: `governance.r6_journal_atomic`, `governance.r6_journal_resume`, `governance.r6_journal_torn_record`, `governance.r6_journal_kill_points`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-077) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Crash-resumable pipeline journal.
Why: theme T16 (Autonomous evidence pipeline); moves paper reasons C20-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: an interrupted unattended run resumes without changing any result and without trusting unverified outputs. Basis: Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285 (record intermediate results in standard formats); Chirigati et al. 2016, doi:10.1145/2882903.2899401.
Acceptance scenarios: A run killed after any stage resumes to the same outputs as an uninterrupted run on the synthetic registry; a torn last record and a stage output altered after completion are both detected and that stage re-runs; no partially written file is ever read as complete; the former E28 kill-point census is an acceptance test here: governance.r6_journal_kill_points kills the orchestrator process tree (`taskkill /F /T`) at 60 seeded journal points of a reduced registry (stage start, stage completion, inside an atomic write before rename, during bundling) and requires every resumed content root to equal the uninterrupted reference, and a test-only no-verification flag must reuse a planted altered output (showing that verification is what prevents it); tests named here pass.
Failure that must be detectable: A resumed run's outputs differ from an uninterrupted run, or a torn or altered record is accepted. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-077), preamble S2. Record these answers; ask nothing.
Q1: Granularity of a stage? A: One runner invocation per experiment arm; finer steps stay inside the runner's own attempt log.
Q2: Journal format? A: JSON lines with sorted keys and a sha256 per record over its canonical bytes; the journal lives in the run directory, outside the bundle content.
Q3: Resume after a code change? A: Refused: the journal records the source commit and the binary sha256; a mismatch is a verdict: exit 0 with outcome `stale_journal`, nothing is resumed, and the summary asks for a fresh run.
Q4: Windows rename semantics? A: `os.replace` within the same directory; tested with a reader holding the old file open.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-077), preamble S3. Design: An append-only stage journal (JSON lines, one record per stage start and completion, each with the sha256 of the stage's inputs and outputs and a per-record checksum) plus atomic output writes (temporary file, flush, rename). `run_all.py --resume <run-dir>` re-verifies every completed stage by its output hashes, reuses only stages whose inputs and outputs still match, re-runs the first incomplete or mismatching stage and everything downstream, ignores a torn last journal record (logged as a deviation), and never sends a provider request (offline and recorded-data entries only; an uncertain stage is re-run from its frozen inputs, not resumed mid-call). Script-only module used by the orchestrator (R6-076). Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code.
Files: scripts/r6/pipeline/journal.py, tests/r6/pipeline/resume/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic stages with planted kill points and torn journal lines in tests/r6/pipeline/resume/fixtures/.
Deliverables: tests/r6/pipeline/resume/logs/. Evidence: .autonomy/evidence/{mg_id}/resume-selftest.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-077), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-077), preamble S5. Named tests (test-first): governance.r6_journal_atomic, governance.r6_journal_resume, governance.r6_journal_torn_record, governance.r6_journal_kill_points.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-077), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-077), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_journal_atomic|governance\.r6_journal_resume|governance\.r6_journal_torn_record|governance\.r6_journal_kill_points)"` gives Total Tests: 4. Run with `R6RX='^^(governance\.r6_journal_atomic^|governance\.r6_journal_resume^|governance\.r6_journal_torn_record^|governance\.r6_journal_kill_points)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-077), preamble S8.
```

<a id="r6-078"></a>

## R6-078 - Pipeline self-check

- **Brief**: theme T16 (Autonomous evidence pipeline); Round 6 autonomous evidence pipeline; kind build; cost offline; paper reasons C20-R3, C20-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-076, R6-003, R6-047, R6-230
- **Tests (3)**: `governance.r6_selfcheck_preflight`, `governance.r6_selfcheck_postflight`, `governance.r6_selfcheck_planted`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-078) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Pipeline self-check.
Why: theme T16 (Autonomous evidence pipeline); moves paper reasons C20-R3, C20-R1 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: the pipeline refuses to call its own output evidence when any precondition or completeness rule is broken. Basis: Nosek et al. 2018, doi:10.1073/pnas.1708274114 (frozen analysis); Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285.
Acceptance scenarios: Each of 8 planted defects (changed entry, changed fixture, swapped binary, result without MDE, missing outcome, unlisted exclusion, stray output file, outbound attempt to a non-loopback address) fails the right check with outcome `selfcheck_failed` (exit 0); a clean synthetic run has outcome `pass`; tests named here pass.
Failure that must be detectable: A planted defect passes the self-check. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-078), preamble S2. Record these answers; ask nothing.
Q1: Is the outbound probe a packet capture? A: No: the primary is an out-of-process poll of the OS connection table per child process (sees connections the product does not know it makes); the in-process counters of scripts/offline_probe.py and the R6-047 loopback check are secondary. An ETW or packet capture would need elevated rights and is an optional extension outside the Round 6 pass.
Q2: Warnings vs failures? A: Only the listed checks fail; `not_run` entries are reported, not failures.
Q3: Exit code? A: 0 whenever the check ran (verdict `pass` or `selfcheck_failed` in `outcome`); 2 usage error; 3 unreadable run directory.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-078), preamble S3. Design: Preflight and postflight checks, run by `run_all.py` and standalone (`python -I scripts/r6/pipeline/selfcheck.py <run-dir>`): preflight verifies frozen entry hashes, fixture manifest hash (R6-004), the R6-230 evidence build (source commit, preset and compiler version; binary sha256 informational) and `midigenesis --version --json` fields (R6-003), and zero outbound connections during a probe run, measured out of process as the primary check (polling `Get-NetTCPConnection -OwningProcess <pid>` for the runner's child processes every 100 ms; no administrator rights needed) with the in-process counters of scripts/offline_probe.py and the R6-047 loopback-bind check as secondary checks; postflight verifies every registered entry has either a result with outcome, interval and MDE or a `not_run` reason, every attempt log is complete and its exclusions are counted, every deviation is listed, and no result file was written outside its declared output directory. Output: selfcheck.json with one line per check, an overall pass/fail and an `outcome` field. Exit codes use the R6-061 studio classes only (0 ok, 2 usage, 3 io, 5 validation): a completed check or run exits 0 and states its verdict (for example run_failed, entry_hash_mismatch, stale_journal, drift or a failed self-check) in the JSON `outcome` field of the summary on stdout; non-zero codes mean only that the tool itself could not do its job (bad arguments, unreadable input, malformed registry), never a verdict and never a new exit code. Script-only checker shared by the orchestrator and the release. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code.
Files: scripts/r6/pipeline/selfcheck.py, tests/r6/pipeline/selfcheck/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Planted defects on a synthetic run directory in tests/r6/pipeline/selfcheck/fixtures/.
Deliverables: tests/r6/pipeline/selfcheck/planted-report.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-078), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-078), preamble S5. Named tests (test-first): governance.r6_selfcheck_preflight, governance.r6_selfcheck_postflight, governance.r6_selfcheck_planted.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-078), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-078), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_selfcheck_preflight|governance\.r6_selfcheck_postflight|governance\.r6_selfcheck_planted)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_selfcheck_preflight^|governance\.r6_selfcheck_postflight^|governance\.r6_selfcheck_planted)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-078), preamble S8.
```

<a id="r6-079"></a>

## R6-079 - Hashed evidence bundle

- **Brief**: theme T16 (Autonomous evidence pipeline); Round 6 autonomous evidence pipeline; kind build; cost offline; paper reasons C20-R4, C19-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-076
- **Tests (3)**: `governance.r6_bundle_canonical`, `governance.r6_bundle_verify`, `governance.r6_bundle_volatile_split`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-079) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Hashed evidence bundle.
Why: theme T16 (Autonomous evidence pipeline); moves paper reasons C20-R4, C19-R1 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: the evidence of a run is one archive with a single content hash that anyone can verify offline. Basis: Lamb and Zacchiroli 2022, doi:10.1109/MS.2021.3073045 (canonicalise timestamps, paths and ordering); Stodden et al. 2016, doi:10.1126/science.aah6168; Chirigati et al. 2016, doi:10.1145/2882903.2899401.
Acceptance scenarios: Two bundles built from the same run directory are byte-identical; changing any content byte changes the content root and `verify` names the file; volatile fields never appear in the content part (checked by scanning for the listed field names and ISO timestamps); tests named here pass.
Failure that must be detectable: Two builds of the same run directory differ, or a volatile field leaks into the content part. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-079), preamble S2. Record these answers; ask nothing.
Q1: Signed? A: Hashed, not signed: the content root hash is recorded in the release manifest and the commit that adds it. A detached signature with an owner key is an optional extension (not part of pass; needs the owner's key and decision).
Q2: Why split environment fields? A: MSVC executables embed paths and link timestamps, so binary hashes differ between build trees; the content root must stay comparable across clean-room rebuilds while the environment part still records exactly which binaries ran.
Q3: Float formatting? A: Values are written by the runner as decimal strings with the entry's declared precision; the bundler never reformats numbers.
Q4: Large files? A: Bundle content excludes rendered audio (none is produced) and keeps MIDI outputs by sha256 reference plus the files themselves under out/.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-079), preamble S3. Design: Assemble the run into a canonical bundle: content part (results, manifests without volatile fields, attempt logs, deviations, rendered tables, lineage, claim table) and a separate environment part (start and end UTC, durations, host name, absolute paths, process ids and the sha256 of executables and build trees (MSVC binaries embed paths and link timestamps)). Canonical form: UTF-8, LF line endings, JSON with sorted keys and fixed float formatting, files in sorted path order, a deterministic zip (fixed timestamp 1980-01-01, fixed permissions, stored order). bundle-manifest.json lists every file with size and sha256; the content root hash is the sha256 of the canonical content manifest; the environment root is recorded separately. `bundle.py verify <bundle>` recomputes every hash. Script-only bundler (zipfile, hashlib, json). Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code.
Files: scripts/r6/pipeline/bundle.py, tests/r6/pipeline/bundle/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic run directories in tests/r6/pipeline/bundle/fixtures/.
Deliverables: tests/r6/pipeline/bundle/golden-manifest.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-079), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-079), preamble S5. Named tests (test-first): governance.r6_bundle_canonical, governance.r6_bundle_verify, governance.r6_bundle_volatile_split.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-079), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-079), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_bundle_canonical|governance\.r6_bundle_verify|governance\.r6_bundle_volatile_split)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_bundle_canonical^|governance\.r6_bundle_verify^|governance\.r6_bundle_volatile_split)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-079), preamble S8.
```

<a id="r6-080"></a>

## R6-080 - Clean-room rebuild check

- **Brief**: theme T16 (Autonomous evidence pipeline); Round 6 autonomous evidence pipeline; kind build; cost offline; paper reasons C20-R1, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-079, R6-077
- **Tests (2)**: `governance.r6_cleanroom_compare`, `governance.r6_cleanroom_planted_diff`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-080) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Clean-room rebuild check.
Why: theme T16 (Autonomous evidence pipeline); moves paper reasons C20-R1, C20-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: a second, independent checkout and build reproduce the evidence bundle byte for byte. Basis: Lamb and Zacchiroli 2022, doi:10.1109/MS.2021.3073045 (independent rebuild reaches bit-identical artefacts); Peng 2011, doi:10.1126/science.1213847.
Acceptance scenarios: On synthetic bundles the comparator reports identity, names a single planted content-byte change with its file and first differing offset, and classifies a binary-hash-only change as environment; the real clean-room run is exercised by E26; the worktree is removed afterwards and the main checkout's status is unchanged; tests named here pass.
Failure that must be detectable: The comparator reports identity for bundles that differ, or the worktree leaks commits, branches or files into the main checkout. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-080), preamble S2. Record these answers; ask nothing.
Q1: Worktree or archive export? A: Detached `git worktree add` under out/cleanroom/, removed with `git worktree remove` afterwards; no branch, commit or tag is created.
Q2: Same machine counts as clean room? A: Yes for this check (fresh source tree, fresh build tree, fresh run directory); a second machine is an optional extension (not part of pass).
Q3: Build cost? A: Release targets only, `-j 8` at below-normal priority; no Debug build.
Q4: Binary identity? A: Not required: binary hashes are environment fields; making binaries reproducible (/Brepro, path mapping) is outside this block and would be a separate product feature.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-080), preamble S3. Design: `python -I scripts/r6/pipeline/cleanroom.py --commit <sha> --reference <bundle>`: create a fresh detached git worktree under out/cleanroom/ (never committing, removed afterwards), configure with the committed presets, build the Release targets the pipeline calls (`-j 8`, below-normal priority), run the whole pipeline there into a new run directory, bundle it, and compare: the content root and every content file must be byte-identical to the reference; environment differences are listed file by file with the field that differs. Report: cleanroom-report.json and .md. Script-only driver around git, cmake presets, the orchestrator and the bundler. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code.
Files: scripts/r6/pipeline/cleanroom.py, tests/r6/pipeline/cleanroom/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Pairs of synthetic bundles with planted differences in tests/r6/pipeline/cleanroom/fixtures/.
Deliverables: tests/r6/pipeline/cleanroom/compare-golden.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-080), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-080), preamble S5. Named tests (test-first): governance.r6_cleanroom_compare, governance.r6_cleanroom_planted_diff.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-080), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-080), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_cleanroom_compare|governance\.r6_cleanroom_planted_diff)"` gives Total Tests: 2. Run with `R6RX='^^(governance\.r6_cleanroom_compare^|governance\.r6_cleanroom_planted_diff)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-080), preamble S8.
```

<a id="r6-081"></a>

## R6-081 - Per-table lineage records (PROV)

- **Brief**: theme T17 (Reproducible paper build and provenance); Round 6 paper provenance; kind build; cost offline; paper reasons C19-R1, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-079
- **Tests (3)**: `governance.r6_lineage_chain`, `governance.r6_lineage_check`, `governance.r6_lineage_prov_schema`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-081) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Per-table lineage records (PROV).
Why: theme T17 (Reproducible paper build and provenance); moves paper reasons C19-R1, C20-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: each paper number can be traced to the exact inputs, binaries and command that produced it. Basis: W3C PROV-DM Recommendation 2013 (https://www.w3.org/TR/prov-dm/); Moreau et al. 2011, doi:10.1016/j.future.2010.07.005; Pimentel et al. 2019, doi:10.1145/3311955; Murta et al. 2015, doi:10.1007/978-3-319-16462-5_6.
Acceptance scenarios: Every rendered table in a synthetic bundle has a complete chain to entry, fixture and binary hashes; a broken link (missing manifest, hash mismatch) fails `check` and names the table; the output validates against the PROV-JSON structure (entity, activity, used, wasGeneratedBy, wasDerivedFrom); tests named here pass.
Failure that must be detectable: A table without a complete chain passes `check`. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-081), preamble S2. Record these answers; ask nothing.
Q1: Which PROV serialisation? A: PROV-JSON (W3C member submission layout) written with the standard library; no PROV library dependency.
Q2: Granularity? A: Per table and per inline number marker; figures (if any) like tables.
Q3: Where is lineage stored? A: In the bundle content part (no volatile fields) and copied to docs/lab/round6/evidence-release/lineage/ by the release.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-081), preamble S3. Design: For every rendered table and figure, write a lineage record as W3C PROV-JSON: the table entity wasGeneratedBy the render activity, which used the result file, which wasGeneratedBy the runner activity, which used the frozen entry (sha256), the fixture set (manifest sha256), the executables (sha256 and `--version --json` fields), the seeds and the studio CLI command lines. `lineage.py query <table-id>` prints the chain; `lineage.py check` verifies every hash in every chain against the bundle. Script-only. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code. docs/lab/paper/ is read-only for every Round 6 feature (only the research lead edits the paper); outputs go to docs/lab/round6/evidence-release/ and out/.
Files: scripts/r6/paper/lineage.py, tests/r6/paper/lineage/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic bundles in tests/r6/paper/lineage/fixtures/.
Deliverables: tests/r6/paper/lineage/golden-lineage.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-081), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-081), preamble S5. Named tests (test-first): governance.r6_lineage_chain, governance.r6_lineage_check, governance.r6_lineage_prov_schema.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-081), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-081), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_lineage_chain|governance\.r6_lineage_check|governance\.r6_lineage_prov_schema)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_lineage_chain^|governance\.r6_lineage_check^|governance\.r6_lineage_prov_schema)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-081), preamble S8.
```

<a id="r6-082"></a>

## R6-082 - Paper v2 evidence pack: Results v2 tables

- **Brief**: theme T17 (Reproducible paper build and provenance); Round 6 paper provenance; kind build; cost offline; paper reasons C20-R3, C13-R4, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-058, R6-079, R6-242
- **Tests (3)**: `governance.r6_tables_render`, `governance.r6_tables_deterministic`, `governance.r6_tables_all_outcomes`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-082) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Paper v2 evidence pack: Results v2 tables.
Why: theme T17 (Reproducible paper build and provenance); moves paper reasons C20-R3, C13-R4, C20-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: the paper's Round 6 numbers are generated from results, never typed by hand. Basis: Gentleman and Temple Lang 2007, doi:10.1198/106186007X178663; Knuth 1984, doi:10.1093/comjnl/27.2.97; Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285.
Acceptance scenarios: Rendering twice gives identical bytes; every number in a fragment equals the result-file value under the spec's rounding (checked by re-parsing); null, contrary, not_estimable and not_run results appear with the same columns as supporting ones; reanalysis rows carry their label; no file under docs/lab/paper/ is written; tests named here pass.
Failure that must be detectable: Any rendered number differs from its result value, or an entry is missing from the summary table. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-082), preamble S2. Record these answers; ask nothing.
Q1: Who puts tables into the manuscript? A: The research lead, by pasting the marked fragments; this feature never edits docs/lab/paper/.
Q2: Rounding rule? A: Declared per column in the spec; half to even; p values below 0.001 render as `< 0.001`.
Q3: Mock-only results? A: There are none in Round 6 entries (the readiness entries are removed); a mock pipeline check is never a table row.
Q4: Where did the dashboard and update proposals go? A: The claim table (R6-242) replaces them; no diff against the manuscript is generated (forking-path risk of a second analysis of the same data).
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-082), preamble S3. Design: Part (a) of the Paper v2 evidence pack (lead decision D1). Results v2: table specs (JSON, one per paper table: the recorded-LLM study of block a10, the paper-concession reruns, the mechanism results) name the result files and fields, column headings, precision and rounding (round half to even with `decimal`), interval style `[lo, hi]` (only where the entry samples; censuses and checks print counts), n, MDE, weight, family, the raw p and the Holm-adjusted p from the R6-242 family table, and the outcome word; `render_tables.py` reads only result files from the bundle, the R6-058 registry and the R6-242 family table and writes Markdown fragments to docs/lab/round6/evidence-release/tables/<table-id>.md framed by `<!-- r6:table <id> sha256=<content> lineage=<id> -->` markers, plus inline-number fragments `<!-- r6:num E-NN/<field> -->value`; every registered entry appears in the summary table, including null, contrary, not_estimable and not_run rows, and reanalysis entries are labelled as re-analysis of units X8 already examined. The claim table is R6-242. Script-only renderer (json, decimal). Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code. docs/lab/paper/ is read-only for every Round 6 feature (only the research lead edits the paper); outputs go to docs/lab/round6/evidence-release/ and out/.
Files: scripts/r6/paper/render_tables.py, docs/lab/round6/evidence-release/table-specs/, tests/r6/paper/tables/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic result sets covering every weight and outcome in tests/r6/paper/tables/fixtures/.
Deliverables: tests/r6/paper/tables/golden/, docs/lab/round6/evidence-release/tables/. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-082), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-082), preamble S5. Named tests (test-first): governance.r6_tables_render, governance.r6_tables_deterministic, governance.r6_tables_all_outcomes.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-082), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-082), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_tables_render|governance\.r6_tables_deterministic|governance\.r6_tables_all_outcomes)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_tables_render^|governance\.r6_tables_deterministic^|governance\.r6_tables_all_outcomes)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-082), preamble S8.
```

<a id="r6-083"></a>

## R6-083 - Manuscript drift check

- **Brief**: theme T17 (Reproducible paper build and provenance); Round 6 paper provenance; kind build; cost offline; paper reasons C20-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-082
- **Tests (3)**: `governance.r6_drift_clean`, `governance.r6_drift_planted`, `governance.r6_drift_unmarked`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-083) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Manuscript drift check.
Why: theme T17 (Reproducible paper build and provenance); moves paper reasons C20-R3 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: a number in the paper cannot silently drift from its result. Basis: Nuijten et al. 2015, doi:10.3758/s13428-015-0664-2 (automated consistency checking of reported statistics); Gentleman and Temple Lang 2007, doi:10.1198/106186007X178663.
Acceptance scenarios: A fixture manuscript with fragments pasted unchanged passes; the former E27 study is an acceptance test here: governance.r6_drift_planted plants 8 edit classes (digit change, rounding beyond the declared precision, interval bound change, sign flip, outcome word change, row swap, n change, unmarked hand-typed number in a results section) at 40 seeded positions each, and every planted edit inside a marker is reported with the right line and marker; 4 benign classes (whitespace, reflow, prose outside markers, identical re-paste) at 40 positions each raise no alarm; tests named here pass.
Failure that must be detectable: A planted number edit inside a marker passes, or an unchanged manuscript fails. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-083), preamble S2. Record these answers; ask nothing.
Q1: Does the real manuscript have markers yet? A: Not until the research lead adds them; until then the check reports coverage 0 and passes with a warning, and the acceptance tests use fixture manuscripts.
Q2: Numerals in prose? A: Only inside sections marked as results; years, section numbers and citation numbers outside them are ignored.
Q3: Run where? A: As a ctest (governance.r6_drift_*) and as a release step; never modifies the manuscript.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-083), preamble S3. Design: `python -I scripts/r6/paper/drift_check.py --manuscript docs/lab/paper/manuscript.md --tables docs/lab/round6/evidence-release/tables/` compares every `r6:table` and `r6:num` region in the manuscript with the freshly rendered fragment (byte compare after LF normalisation) and, inside sections marked `<!-- r6:results-section -->`, flags any numeral that is not inside a marker as hand-typed. Outcomes `clean` and `drift` (both exit 0; each drift with line, marker id, manuscript value and rendered value); usage error (exit 2) and missing fragment (exit 3) are the only non-zero codes. Exit codes use the R6-061 studio classes only (0 ok, 2 usage, 3 io, 5 validation): a completed check or run exits 0 and states its verdict (for example run_failed, entry_hash_mismatch, stale_journal, drift or a failed self-check) in the JSON `outcome` field of the summary on stdout; non-zero codes mean only that the tool itself could not do its job (bad arguments, unreadable input, malformed registry), never a verdict and never a new exit code. Also reports marker coverage (marked numbers / numbers in results sections) so the research lead sees what is still hand-typed. Script-only checker. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code. docs/lab/paper/ is read-only for every Round 6 feature (only the research lead edits the paper); outputs go to docs/lab/round6/evidence-release/ and out/.
Files: scripts/r6/paper/drift_check.py, tests/r6/paper/drift/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Fixture manuscripts built from a copy of docs/lab/paper/manuscript.md with synthetic fragments in tests/r6/paper/drift/fixtures/.
Deliverables: tests/r6/paper/drift/report-golden.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-083), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-083), preamble S5. Named tests (test-first): governance.r6_drift_clean, governance.r6_drift_planted, governance.r6_drift_unmarked.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-083), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-083), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_drift_clean|governance\.r6_drift_planted|governance\.r6_drift_unmarked)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_drift_clean^|governance\.r6_drift_planted^|governance\.r6_drift_unmarked)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-083), preamble S8.
```

<a id="r6-086"></a>

## R6-086 - Citation integrity check in the release

- **Brief**: theme T17 (Reproducible paper build and provenance); Round 6 paper provenance; kind build; cost offline; paper reasons none.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (3)**: `governance.r6_citations_recount`, `governance.r6_citations_cache_hashes`, `governance.r6_citations_keys`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-086) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Citation integrity check in the release.
Why: theme T17 (Reproducible paper build and provenance); enables the experiments of theme T17.
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: the release carries a recomputed, offline check that the paper's counted sources and cached copies are what its source register says. Basis: Stodden et al. 2016, doi:10.1126/science.aah6168 (cite data and code with persistent identifiers); Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285.
Acceptance scenarios: On fixtures: a review with `verdict: partial` is not counted, a changed cached byte is reported as hash-mismatch, a manuscript DOI absent from the bibliography fails; on the real paper the recount equals the sources.json summary (366 counted links at the time of writing, or the current value with any difference listed); an absent PDF cache is reported `cache absent` (not a failure) so CI without docs/pdf/ still runs; tests named here pass.
Failure that must be detectable: A counted link that fails the counting rule is counted, a hash mismatch passes, or the check opens a network connection. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-086), preamble S2. Record these answers; ask nothing.
Q1: Import or copy the counting rule? A: Import `countable` from docs/lab/paper/tools/integrate.py by path with importlib (single source); a parity test fails if its behaviour changes.
Q2: Run build_sources.py itself? A: No: it writes into docs/lab/paper/; the check reimplements only its read-only offline hash comparison and never writes there.
Q3: OpenAlex or Crossref? A: Neither: the check is offline; resolution data come from the resolution cache already in sources.json.
Q4: Disagreement with SOURCES.md? A: Reported line by line for the research lead; the check does not edit the register.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-086), preamble S3. Design: Offline, read-only check of the paper's sources, reusing the research tools' rules: recount counted links per reason from docs/lab/paper/lit/C##.json and lit/review-*.json with the same counting rule as docs/lab/paper/tools/integrate.py (`countable`: identity ok, locator checked, finding accurate, verdict supports; loaded from that file by path, not copied), compare with the summary in docs/lab/paper/sources.json and SOURCES.md, recompute sha256 of cached PDFs (docs/pdf/, gitignored) against each record's cache_sha256 as docs/lab/paper/tools/build_sources.py does in `--offline` mode, and check that every DOI and citation key in manuscript.md resolves to bibliography.bib and sources.json. No network; writes citation-integrity.json and .md under the run directory. Script-only. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core is untouched and stays Qt-free; the script reads result, inventory and source files only and calls no product binary. docs/lab/paper/ is read-only for every Round 6 feature (only the research lead edits the paper); outputs go to docs/lab/round6/evidence-release/ and out/.
Files: scripts/r6/paper/citation_integrity.py, tests/r6/paper/citations/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Small synthetic lit/review/sources sets in tests/r6/paper/citations/fixtures/ plus the real docs/lab/paper/ files read-only.
Deliverables: tests/r6/paper/citations/report-golden.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-086), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-086), preamble S5. Named tests (test-first): governance.r6_citations_recount, governance.r6_citations_cache_hashes, governance.r6_citations_keys.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-086), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-086), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_citations_recount|governance\.r6_citations_cache_hashes|governance\.r6_citations_keys)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_citations_recount^|governance\.r6_citations_cache_hashes^|governance\.r6_citations_keys)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-086), preamble S8.
```

<a id="r6-087"></a>

## R6-087 - E26 end-to-end autonomous rerun reproducibility

- **Brief**: theme T16 (Autonomous evidence pipeline); Round 6 autonomous evidence pipeline; kind experiment; cost offline; paper reasons C20-R1, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-080, R6-078, R6-081, R6-230, R6-020, R6-021, R6-022, R6-026, R6-028, R6-031, R6-033, R6-046, R6-048, R6-050, R6-051, R6-052, R6-053, R6-054, R6-055, R6-097, R6-104, R6-105, R6-118, R6-119, R6-120, R6-128, R6-143, R6-144, R6-148, R6-149, R6-157, R6-163, R6-164, R6-174, R6-175, R6-179, R6-180, R6-198, R6-221, R6-222, R6-223, R6-225, R6-226, R6-228, R6-229, R6-236
- **Tests (1)**: `research.r6_e26`
- **Experiment**: E26 (experiments-r6.md#e26, entry sha256 `072c3061fe27d373372eec91a47b52a5de25e801320b1c9a44e119fea7b384c1`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-087) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E26 end-to-end autonomous rerun reproducibility.
Why: theme T16 (Autonomous evidence pipeline); moves paper reasons C20-R1, C20-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E26: Does a second complete, unattended run of the Round 6 evidence pipeline from a clean checkout and fresh build reproduce the evidence bundle's content byte for byte? The feature runs the preregistered entry E26 (experiments-r6.md#e26, entry sha256 `072c3061fe27d373372eec91a47b52a5de25e801320b1c9a44e119fea7b384c1`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E26 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-087), preamble S2. Record these answers; ask nothing.
Q1: Which entries run? A: Every registered entry with cost class offline (recorded data and offline engines); others appear as `not_run` in both runs and must match as records.
Q2: Volatile fields? A: Frozen list in E26 (start and end UTC, durations, host name, absolute paths, process ids and the sha256 of executables and build trees (MSVC binaries embed paths and link timestamps)); they live in the environment part and are compared only descriptively.
Q3: Positive control? A: A test-only planted stage that writes a random token must be reported as the only mismatch; it is excluded from the release bundle.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-087), preamble S3. Design: Run E26 (weight check) after every other registered entry has a result: two complete unattended pipeline runs (main checkout and clean-room worktree, both at the R6-230 evidence build's source commit and preset) plus a same-build repeat, and a census of every bundle content file. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E26`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e26/, docs/lab/round6/results/E-26/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: All registered offline entries over frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest).
Registered analysis: from E26 (experiments-r6.md#e26, entry sha256 `072c3061fe27d373372eec91a47b52a5de25e801320b1c9a44e119fea7b384c1`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-26/result.md, docs/lab/round6/results/E-26/census.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-087), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-087), preamble S5. Named tests (test-first): research.r6_e26.
Experiment order: freeze check of E26, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-087), preamble S6. Compare plan.md `Registered analysis` with E26.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-087), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e26)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e26)'`.
Experiment: `python -I scripts/r6/run_experiment.py E26` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-087), preamble S8. Report the outcome of E26 with its quoted Back-to-the-paper field.
```

<a id="r6-090"></a>

## R6-090 - Paper v2 evidence pack assembly

- **Brief**: theme T16 (Autonomous evidence pipeline); Round 6 autonomous evidence pipeline; kind build; cost offline; paper reasons C20-R3, C20-R4, C20-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-020, R6-021, R6-022, R6-026, R6-028, R6-031, R6-033, R6-046, R6-048, R6-050, R6-051, R6-052, R6-053, R6-054, R6-055, R6-061, R6-076, R6-078, R6-080, R6-081, R6-082, R6-083, R6-086, R6-087, R6-097, R6-104, R6-105, R6-118, R6-119, R6-120, R6-128, R6-143, R6-144, R6-148, R6-149, R6-157, R6-163, R6-164, R6-174, R6-175, R6-179, R6-180, R6-198, R6-220, R6-221, R6-222, R6-223, R6-225, R6-226, R6-228, R6-229, R6-236, R6-242, R6-243, R6-244
- **Tests (3)**: `governance.r6_release_complete`, `governance.r6_release_verify`, `governance.r6_release_reuse`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-090) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Paper v2 evidence pack assembly.
Why: theme T16 (Autonomous evidence pipeline); moves paper reasons C20-R3, C20-R4, C20-R2 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: one command assembles the Paper v2 evidence pack (generated Results v2 tables, the claim before/after table, a reproduce command and the shipped studio CLI reference), without a human step. Basis: Peng 2011, doi:10.1126/science.1213847; Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285; Stodden et al. 2016, doi:10.1126/science.aah6168.
Acceptance scenarios: The release manifest lists every registered entry with weight, family, raw and adjusted p and a result or a `not_run` reason; the content root hash verifies against the bundle; the self-check passes; a planted result whose manifest matches on commit, preset, compiler version, seeds and fixtures but differs in binary sha256 is reused, and one whose source commit differs is re-run; README.md links the claim table, reproduce.py and the CLI reference; docs/lab/paper/ is unchanged; drift and claim statuses are reported findings for the research lead, never a release failure; tests named here pass.
Failure that must be detectable: A registered entry is missing from the release, a hash does not verify, a result is reused on a binary sha256 match alone or without a source commit match, or a reason is marked newly backed outside the frozen rules. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-090), preamble S2. Record these answers; ask nothing.
Q1: Publish or tag? A: No: the release is committed files and a local bundle; tags, GitHub releases and uploads need separate owner authorisation.
Q2: Drift found on release? A: Reported in the manifest; the release still completes, because fixing the paper is the research lead's step.
Q3: Predecessors? A: Generated from the feature table: the pipeline tools above plus every experiment feature, E26 (R6-087) last among them.
Q4: Relation to the round integration feature? A: Integration reconciles the ledger and depends on this release.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-090), preamble S3. Design: The final step of the Round 6 deliverable, the Paper v2 evidence pack (lead decision D1): `python -I scripts/r6/pipeline/release.py` runs the full pipeline (R6-076) unattended on the R6-230 evidence build, the self-check (R6-078), the bundle (R6-079), lineage (R6-081), the Results v2 tables (R6-082), the family table and claim table (R6-242), reproduce.py (R6-243), the CLI reference (R6-244), the drift check against the current manuscript (R6-083) and the citation check (R6-086), and writes docs/lab/round6/evidence-release/: release-manifest.json (evidence source commit, preset and compiler version, content root hash, environment root, entry list with weight, family, raw p, Holm-adjusted p, outcome or not_run reason and whether the result was reused or re-run, E26 outcome, reproduce outcome, self-check and drift summaries), tables/, claim-table.md, lineage/, cli.md and README.md. It depends on every experiment feature of the round, so it runs only after each entry has a committed result; it consumes result files whose manifests match and re-runs an entry only on a mismatch (reuse matches on the frozen entry sha256, the R6-230 evidence build (source commit, preset and compiler version), the seed list and the fixture manifest sha256, never on binary sha256 (MSVC binaries embed paths and link timestamps)). Optional entries (the operator-authored arm) appear with outcome `not_run` when not run and never block the release. Exit codes use the R6-061 studio classes only (0 ok, 2 usage, 3 io, 5 validation): a completed check or run exits 0 and states its verdict (for example run_failed, entry_hash_mismatch, stale_journal, drift or a failed self-check) in the JSON `outcome` field of the summary on stdout; non-zero codes mean only that the tool itself could not do its job (bad arguments, unreadable input, malformed registry), never a verdict and never a new exit code. Script-only release driver over the M and N tools. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code. docs/lab/paper/ is read-only for every Round 6 feature (only the research lead edits the paper); outputs go to docs/lab/round6/evidence-release/ and out/.
Files: scripts/r6/pipeline/release.py, docs/lab/round6/evidence-release/README.md, docs/lab/round6/evidence-release/release-manifest.json. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Everything produced by the pipeline and the committed experiment results; no new fixtures.
Deliverables: docs/lab/round6/evidence-release/release-manifest.json. Evidence: .autonomy/evidence/{mg_id}/release-selfcheck.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-090), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-090), preamble S5. Named tests (test-first): governance.r6_release_complete, governance.r6_release_verify, governance.r6_release_reuse.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-090), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-090), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_release_complete|governance\.r6_release_verify|governance\.r6_release_reuse)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_release_complete^|governance\.r6_release_verify^|governance\.r6_release_reuse)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-090), preamble S8.
```

<a id="r6-091"></a>

## R6-091 - Autonomous production loop controller

- **Brief**: theme T18 (Autonomous song production loop with guards); Round 6 autonomous production loop; kind build; cost offline; paper reasons C06-R2, C06-R4, C02-R4, C04-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061, R6-032, R6-007, R6-017, R6-037, R6-012, R6-014
- **Tests (4)**: `core.r6_auto_loop`, `core.r6_auto_loop_draft_only`, `core.r6_auto_loop_recheck`, `core.r6_auto_loop_mock_scripts`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-091) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Autonomous production loop controller.
Why: theme T18 (Autonomous song production loop with guards); moves paper reasons C06-R2, C06-R4, C02-R4, C04-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: autonomous mode becomes a bounded check-repair-select loop whose check is the brief constraint set (not the song's own median, C06-R4), whose accepted state is guarded by a full re-check (C06-R2), and which never touches accepted main. Basis: Madaan et al. 2023, doi:10.48550/arXiv.2303.17651 (iterative refinement with feedback); Huang et al. 2023, doi:10.48550/arXiv.2310.01798 (self-correction without external feedback does not help, so the loop's check is an external deterministic one).
Acceptance scenarios: On each authored mock script the loop ends in the documented state with the documented step sequence; no accepted-main revision changes during a run (main revision hash equal before and after); a repair that breaks a satisfied constraint is refused by the re-check and logged; two runs with the same seed give byte-identical draft revisions and decision logs.
Failure that must be detectable: A run changes accepted main, stages a revision that fails a previously satisfied constraint, or two same-seed runs differ. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-091), preamble S2. Record these answers; ask nothing.
Q1: Which check drives the loop? A: The R6-007 brief fields (tempo, metre, realised key, length, sections, chord fit) as hard constraints, then R6-012 and R6-014 diagnostics as guards; the MG-216 typicality findings are reported, not optimised.
Q2: Repair source? A: R6-037 located repair for the located fault; the deterministic revision specialist (src/orchestration/revision_specialist.cpp) for engine faults; plan faults are reported, not repaired by a model (no provider call in Round 6).
Q3: Where do results go? A: Draft branch of the autonomous session only, staged with checkpoints by the existing MG-368 rules; main changes only by the person's explicit promotion.
Q4: Provider calls? A: None: plans come from frozen MGL files (R6-004 songs or recorded LLM plans), the deterministic mock provider (R6-032, label mock) is a test fixture only, 0 USD, zero outbound connections; offline-engine outputs are mechanism results, never model results; a paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-091), preamble S3. Design: A check-driven loop on top of autonomous mode (MG-369, src/orchestration/autonomous_mode.cpp): plan (a frozen MGL plan file: an R6-004 song or a recorded LLM plan; a mock plan in tests) -> realise (MGL compile and engines) -> check (R6-007 adherence fields plus R6-012 recurrence ceiling and R6-014 seam diagnostics) -> locate the worst failed check -> repair (R6-037 located repair; resample only when the loop runs in the resample ablation) -> select -> stop; locator, selector and stop policy are narrow interfaces with simple defaults here (first failed check in lexicographic order, greedy best, fixed 8 iterations) that the following features of this phase replace. Every iteration works on the session's draft branch, asks `AutonomousMode::admit` before any provider request, re-checks every previously satisfied constraint through R6-017 before staging, honours locks and exclusions, and never calls `promote`. Ships authored mock scripts (good plan, refusal, malformed MGL, repair that breaks a satisfied constraint, regressing repair) under tests/r6/autonomy/scripts/. New `mg::orch::AutonomyLoop` composing AutonomousMode, the R6-017 re-check gate and R6-037 revision arms, with locator, selector and stop-policy interfaces (defaults above) so later features and the experiments can swap arms; AutonomyLoop is the public mg_core API that the studio `auto` command calls (the dependency points from the CLI to mg_core only). Qt-free: orchestration and composer are mg_core modules (src/CMakeLists.txt MG_CORE_MODULES), linked by the CLI without Qt; the GUI only reads the records through existing panels; new .cpp files are picked up by the module glob after re-running `cmake --preset`.
Files: src/orchestration/autonomy_loop.cpp, include/midigenesis/orchestration/autonomy_loop.h, tests/r6/autonomy/loop/, tests/r6/autonomy/scripts/. Boundary (P2): mg_core (Qt-free): orchestration.
Data and fixtures: Authored mock scripts in tests/r6/autonomy/scripts/; frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest).
Assumptions (to plan.md `Assumptions`): Relation to critique_iteration (MG-219)? Reuse its round record and rollback; the new loop adds brief-level checks, located repair and selection around it, and leaves MG-219 behaviour unchanged.
Deliverables: the files above. Evidence: tests/r6/autonomy/loop/ ctest logs, .autonomy/evidence/{mg_id}/auto-loop-transcripts.jsonl.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-091), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-091), preamble S5. Named tests (test-first): core.r6_auto_loop, core.r6_auto_loop_draft_only, core.r6_auto_loop_recheck, core.r6_auto_loop_mock_scripts.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-091), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-091), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_auto_loop|core\.r6_auto_loop_draft_only|core\.r6_auto_loop_recheck|core\.r6_auto_loop_mock_scripts)"` gives Total Tests: 4. Run with `R6RX='^^(core\.r6_auto_loop^|core\.r6_auto_loop_draft_only^|core\.r6_auto_loop_recheck^|core\.r6_auto_loop_mock_scripts)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-091), preamble S8.
```

<a id="r6-092"></a>

## R6-092 - Stop rules and anytime-quality curve

- **Brief**: theme T18 (Autonomous song production loop with guards); Round 6 autonomous production loop; kind build; cost offline; paper reasons C06-R3, C12-R4, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-091, R6-010
- **Tests (2)**: `core.r6_auto_stop_rules`, `core.r6_auto_anytime_curve`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-092) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Stop rules and anytime-quality curve.
Why: theme T18 (Autonomous song production loop with guards); moves paper reasons C06-R3, C12-R4, C20-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the loop stops for a stated reason and records quality against compute at every step (anytime record), so the round bound can be measured rather than assumed (C06-R3) and completion is checked against state (C12-R4). Basis: Hansen and Zilberstein 1996, doi:10.1145/242587.242593 (monitoring anytime algorithms); Horvitz and Zilberstein 2001, doi:10.1016/S0004-3702(01)00051-0; Prechelt 1998, doi:10.1007/3-540-49430-8_3 (patience stopping criteria).
Acceptance scenarios: Each rule stops a scripted run at the predicted iteration and records its name; the best-so-far curve is monotone non-decreasing and its last point equals the selected candidate; a completed run is checked against state (the selected revision re-checked), not only against a stop reason.
Failure that must be detectable: A run stops without a named rule, the curve decreases, or the final point differs from the selected candidate. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-092), preamble S2. Record these answers; ask nothing.
Q1: Defaults? A: Target reached, or patience 2 with margin 0.01, or 8 iterations, or the budget; frozen before E29.
Q2: Objective for patience? A: Lexicographic: satisfied hard constraints, then guard violations (fewer is better), then the R6-010 Chebyshev score; a tie is no improvement.
Q3: Compute unit? A: One evaluation = one full realise plus check; provider calls and tokens recorded separately; mock and replay cost 0 USD and are labelled.
Q4: Where are curves stored? A: In the loop's anytime records, later written to the decision log and printed by `midigenesis_ws studio auto curve --json`.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-092), preamble S3. Design: Explicit, recorded stop rules evaluated after every iteration in a fixed order: target reached (all hard constraints satisfied), budget (requests, seconds, cost from AutonomyLimits plus an evaluation budget counted in realise-and-check evaluations), no-improvement patience (p iterations without the lexicographic objective rising by margin m), maximum iterations, cancellation; each stop names its rule. Every iteration appends an anytime record: evaluations, provider calls, tokens (mock and replay counted, priced at 0), wall time, best-so-far satisfied-constraint count and per-family satisfaction, so a run yields a best-so-far curve against compute. Pure policy object `mg::orch::StopPolicy` plus `AnytimeRecord`; no clock reads except through the injected AutonomousMode clock for testability. Qt-free: orchestration and composer are mg_core modules (src/CMakeLists.txt MG_CORE_MODULES), linked by the CLI without Qt; the GUI only reads the records through existing panels; new .cpp files are picked up by the module glob after re-running `cmake --preset`.
Files: src/orchestration/autonomy_stop.cpp, include/midigenesis/orchestration/autonomy_stop.h, tests/r6/autonomy/stop/. Boundary (P2): mg_core (Qt-free): orchestration.
Data and fixtures: Scripted loops from R6-091 with known improvement sequences.
Deliverables: the files above. Evidence: tests/r6/autonomy/stop/ ctest logs, anytime curve JSON for each scripted run.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-092), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-092), preamble S5. Named tests (test-first): core.r6_auto_stop_rules, core.r6_auto_anytime_curve.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-092), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-092), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_auto_stop_rules|core\.r6_auto_anytime_curve)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_auto_stop_rules^|core\.r6_auto_anytime_curve)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-092), preamble S8.
```

<a id="r6-093"></a>

## R6-093 - Decision log and promotion guard

- **Brief**: theme T18 (Autonomous song production loop with guards); Round 6 autonomous production loop; kind build; cost offline; paper reasons C20-R4, C09-R3, C07-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-091, R6-025
- **Tests (3)**: `core.r6_auto_decision_log`, `core.r6_auto_never_promotes`, `core.r6_auto_log_chain`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-093) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Decision log and promotion guard.
Why: theme T18 (Autonomous song production loop with guards); moves paper reasons C20-R4, C09-R3, C07-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: every autonomous decision is inspectable and replayable (C20-R4), and promotion stays a person's act (C09-R3, C07-R3). Basis: Cemri et al. 2025, doi:10.48550/arXiv.2503.13657 (failures of multi-agent LLM systems are diagnosed from execution traces, which requires complete step records).
Acceptance scenarios: Each scripted run yields one record per step in order with an intact hash chain; a replayed log reproduces the draft revisions; a planted loop-side promote call is refused and logged; no record contains a planted secret.
Failure that must be detectable: A step without a record, a broken chain, a reproduced revision that differs, or any loop-initiated promotion. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-093), preamble S2. Record these answers; ask nothing.
Q1: Storage? A: Workspace event records (MG-340 journal style) in the project directory, excluded from nothing; raw transcripts stay opt-in and outside the log.
Q2: Size limit? A: Per record at most 64 KiB; large candidate data referenced by revision hash, not copied.
Q3: Promotion by the CLI? A: Only `promote` with explicit session and rationale (R6-025); `studio auto run` has no promote flag.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-093), preamble S3. Design: Every loop step writes one record (schema mg.auto.decision/1) to the workspace before its effect is shown: step kind, iteration, input and output revision hashes, check results per field, located fault, action and its arguments, candidates considered with selection reason, stop evaluation, provider label (offline, mock, replay) and budget used; records are append-only, hash-chained and survive a kill (MG-340 journal style). The log never holds raw transcripts or credentials. A guard proves the loop cannot promote: promotion is reachable only through the person's explicit `promote` (R6-025), and any promote attempted by loop code returns `orch.auto.promotion_refused` and is logged. `mg::orch::DecisionLog` writing through the workspace store; the guard is a capability check in AutonomyLoop plus a static test that the loop translation unit does not reference AutonomousMode::promote. Qt-free: orchestration and composer are mg_core modules (src/CMakeLists.txt MG_CORE_MODULES), linked by the CLI without Qt; the GUI only reads the records through existing panels; new .cpp files are picked up by the module glob after re-running `cmake --preset`.
Files: src/orchestration/autonomy_log.cpp, include/midigenesis/orchestration/autonomy_log.h, docs/lab/round6/contracts/autonomy-decision-log.md, tests/r6/autonomy/log/. Boundary (P2): mg_core (Qt-free): orchestration.
Data and fixtures: R6-091 scripted runs; a planted secret string in a mock reply.
Deliverables: docs/lab/round6/contracts/autonomy-decision-log.md. Evidence: tests/r6/autonomy/log/ ctest logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-093), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-093), preamble S5. Named tests (test-first): core.r6_auto_decision_log, core.r6_auto_never_promotes, core.r6_auto_log_chain.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-093), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-093), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_auto_decision_log|core\.r6_auto_never_promotes|core\.r6_auto_log_chain)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_auto_decision_log^|core\.r6_auto_never_promotes^|core\.r6_auto_log_chain)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-093), preamble S8.
```

<a id="r6-094"></a>

## R6-094 - Fault locator and failure taxonomy

- **Brief**: theme T18 (Autonomous song production loop with guards); Round 6 autonomous production loop; kind build; cost offline; paper reasons C05-R1, C06-R1, C12-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-091, R6-018, R6-036, R6-099, R6-102
- **Tests (2)**: `core.r6_auto_fault_locator`, `core.r6_auto_failure_taxonomy`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-094) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Fault locator and failure taxonomy.
Why: theme T18 (Autonomous song production loop with guards); moves paper reasons C05-R1, C06-R1, C12-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the loop repairs a located fault rather than regenerating blindly, and every failure is counted by type (C05-R1, C06-R1, C12-R4). Basis: Tyen et al. 2024, doi:10.18653/v1/2024.findings-acl.826 (correction succeeds when the error location is given); Cemri et al. 2025, doi:10.48550/arXiv.2503.13657 (failure taxonomy for multi-agent LLM systems).
Acceptance scenarios: Each planted musical fault from R6-018 and each process fault from the mock scripts is located to the planted place and code (exact match on the answer key); unknown failures get code `unclassified` and are counted, never dropped.
Failure that must be detectable: A planted fault is located to the wrong place or code, or a failure is dropped from the counts. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-094), preamble S2. Record these answers; ask nothing.
Q1: Taxonomy frozen when? A: Before E29; later codes are additions with a version bump, never renames.
Q2: Several failed checks? A: Locate all; repair the highest in the lexicographic order (hard constraint first, earliest bar first); the rest stay logged.
Q3: Relation to R6-036? A: R6-036 is the labelled seeded-fault set; this locator is the product component the loop uses and is scored on its answer key.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-094), preamble S3. Design: A frozen failure taxonomy with stable codes in two families. Musical-check faults: tempo/metre, key (realised), length, section count or order, chord fit, register collision, recurrence over ceiling (R6-012), seam (R6-014), palette and duplicate (album, R6-099..R6-102). Process faults: provider refusal, malformed reply, lint failure, timeout, budget stop, lock refusal, stale revision, no candidate, re-check refusal. The locator maps each failed check to a location (track, section, bar range, or album seam) and a repair target; every fault in the decision log carries its code, and `midigenesis_ws studio auto faults --json` reports counts per code per run (the taxonomy comes after the album checks it names, so their codes are real, not placeholders). `mg::orch::FaultLocator` over adherence and metric results; no provider use. Qt-free: orchestration and composer are mg_core modules (src/CMakeLists.txt MG_CORE_MODULES), linked by the CLI without Qt; the GUI only reads the records through existing panels; new .cpp files are picked up by the module glob after re-running `cmake --preset`.
Files: src/orchestration/autonomy_faults.cpp, include/midigenesis/orchestration/autonomy_faults.h, docs/lab/round6/contracts/autonomy-failure-taxonomy.md, tests/r6/autonomy/faults/. Boundary (P2): mg_core (Qt-free): orchestration.
Data and fixtures: R6-018 planted transforms and R6-036 seeded faults; R6-091 mock scripts.
Deliverables: docs/lab/round6/contracts/autonomy-failure-taxonomy.md. Evidence: tests/r6/autonomy/faults/ ctest logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-094), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-094), preamble S5. Named tests (test-first): core.r6_auto_fault_locator, core.r6_auto_failure_taxonomy.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-094), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-094), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_auto_fault_locator|core\.r6_auto_failure_taxonomy)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_auto_fault_locator^|core\.r6_auto_failure_taxonomy)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-094), preamble S8.
```

<a id="r6-095"></a>

## R6-095 - Diversity-preserving candidate selection

- **Brief**: theme T18 (Autonomous song production loop with guards); Round 6 autonomous production loop; kind build; cost offline; paper reasons C14-R3, C14-R2, C13-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-091, R6-010, R6-019
- **Tests (2)**: `core.r6_auto_select_archive`, `core.r6_auto_select_guard`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-095) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Diversity-preserving candidate selection.
Why: theme T18 (Autonomous song production loop with guards); moves paper reasons C14-R3, C14-R2, C13-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: selection preserves distinct alternatives by musical similarity (C14-R3) without trading away hard constraints, and cannot exploit recurrence (C13-R3). Basis: Carbonell and Goldstein 1998, doi:10.1145/290941.291025 (maximal marginal relevance); Mouret and Clune 2015, doi:10.48550/arXiv.1504.04909 (one elite per niche); Lehman and Stanley 2011, doi:10.1162/EVCO_a_00025.
Acceptance scenarios: On constructed pools the archive holds distinct candidates (pairwise Jaccard below the stated threshold) and always includes the best feasible one; a planted exploit candidate (constraints met by verbatim looping) is rejected by the guard; greedy mode is a flag for the E29 ablation.
Failure that must be detectable: The archive drops the best feasible candidate, keeps near-identical candidates, or selects the planted exploit. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-095), preamble S2. Record these answers; ask nothing.
Q1: Archive size and lambda? A: 4 candidates, MMR lambda 0.7, Jaccard threshold 0.6; frozen before E29.
Q2: Unknown metric values? A: R6-010 unknown policy (incomparable by default); never imputed as 0.
Q3: Relation to variant_ranking (MG-506)? A: Reuses its MMR idea on the loop's pools; the GUI ranking is unchanged.
Q4: Feasible-first ordering? A: Calls the R6-010 ranker interface (lexicographic feasibility, then Chebyshev) rather than its own ordering; only the diversity admission step is new.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-095), preamble S3. Design: Selection keeps a small archive (default 4) of candidates that are both feasible-first and musically distinct instead of one greedy best: candidates are ordered by satisfied hard constraints, then admitted by maximal marginal relevance with musical distance from the one detector library (R6-019 all-voices fingerprints, src/analysis/diversity.cpp Jaccard; no own fingerprint code) rather than RMS distance in objective space; the loop repairs from the archive's best and keeps the others as fallbacks; a guard rejects candidates whose recurrence rises past the ceiling (R6-012) so search cannot buy satisfaction by looping material. `mg::orch::ArchiveSelector`; distance from mg_core analysis fingerprints. Qt-free: orchestration and composer are mg_core modules (src/CMakeLists.txt MG_CORE_MODULES), linked by the CLI without Qt; the GUI only reads the records through existing panels; new .cpp files are picked up by the module glob after re-running `cmake --preset`.
Files: src/orchestration/autonomy_select.cpp, include/midigenesis/orchestration/autonomy_select.h, tests/r6/autonomy/select/. Boundary (P2): mg_core (Qt-free): orchestration.
Data and fixtures: Constructed candidate pools from R6-004 songs with planted near-identical and looping candidates.
Deliverables: the files above. Evidence: tests/r6/autonomy/select/ ctest logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-095), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-095), preamble S5. Named tests (test-first): core.r6_auto_select_archive, core.r6_auto_select_guard.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-095), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-095), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_auto_select_archive|core\.r6_auto_select_guard)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_auto_select_archive^|core\.r6_auto_select_guard)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-095), preamble S8.
```

<a id="r6-096"></a>

## R6-096 - Studio CLI for autonomous runs

- **Brief**: theme T18 (Autonomous song production loop with guards); Round 6 autonomous production loop; kind build; cost offline; paper reasons C20-R2, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061, R6-092, R6-093, R6-094, R6-095
- **Tests (5)**: `cli.r6_auto_run`, `cli.r6_auto_exit_codes`, `cli.r6_auto_batch`, `cli.r6_auto_no_promote`, `governance.r6_auto_dependency_direction`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-096) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Studio CLI for autonomous runs.
Why: theme T18 (Autonomous song production loop with guards); moves paper reasons C20-R2, C20-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: a Claude Code session can script and execute autonomous runs and their experiments headless with JSON in and out through one fixed interface (C20-R2), with the decision log as the trail (C20-R4). Basis: owner requirement 4 for Round 6 (studio CLI) and inventory row C20-R2.
Acceptance scenarios: Every listed command returns schema-valid JSON on the scripted runs; every outcome value and error code maps to one R6-061 exit class as documented in the contract (no code outside the table); a batch script of 10 runs reproduces byte-identical outputs on rerun; zero outbound connections (out-of-process connection poll of the child process); no command or flag promotes; no file under src/orchestration or any other mg_core module includes a src/cli header (governance scan).
Failure that must be detectable: A command needs the GUI, returns non-JSON, uses an exit code outside the R6-061 table, can promote, or mg_core depends on the CLI layer. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-096), preamble S2. Record these answers; ask nothing.
Q1: Which binary? A: `midigenesis_ws studio`; `auto` is a command group registered in the R6-061 table by the handler file src/cli/studio_auto.cpp.
Q2: Where does the orchestration logic live? A: In mg_core (mg::orch::AutonomyLoop and its stop, log, locator and selector parts); the studio handler only parses JSON, calls that public API and serialises the result, so the dependency points from mg_studio_cli to mg_core and never back.
Q3: Recorded LLM plans as input? A: Yes, as plain MGL files through `--plan`; the caller verifies their sha256 (the recorded-plan corpus loader does in E29); the command itself never contacts a provider.
Q4: Why not exit 3/4/5 for budget stop, cancel and internal error? A: Those codes already mean io, parse and validation in the R6-061 table; a stop is a normal completed run whose verdict is in `outcome`.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-096), preamble S3. Design: Headless group `auto` in the R6-061 studio table: `midigenesis_ws studio auto run --brief <json> --plan <mgl> --provider offline|mock --budget <json> --stop <json> --arm loop|best-of-n|single|resample|greedy --seed N`, `studio auto status`, `studio auto log`, `studio auto curve`, `studio auto faults`, `studio auto stop`; JSON in and out in the mg.studio.cli/1 envelope; batch mode through `studio run --script`. Exit codes are the R6-061 classes only (0 ok, 2 usage, 3 io, 4 parse, 5 validation, 7 refused, 8 consent, 9 budget, 10 provider failure without fallback); the verdict of a completed run (target reached, patience, maximum iterations, budget stop, cancelled) is the JSON `outcome` field with exit 0, never a new exit code. A budget that exceeds the configured cap is refused before the run (exit 9); any provider other than offline or mock is refused (exit 7, `orch.auto.provider_refused`); an internal failure is reported under the R6-061 class of the failing step with error code `orch.auto.internal`. No command promotes; arms used by E29 are flags of the same command so the runner calls only the studio CLI. Thin CLI adapter over the public mg_core API AutonomyLoop with JSON schemas in the contract; registered in the R6-061 table. Qt-free: the handler lives in the mg_studio_cli library (src/cli/studio_*.cpp, collected by src/cli/studio_sources.cmake, links mg_core only) and calls public mg_core APIs; mg_core never includes a src/cli header or the studio registration type.
Files: src/cli/studio_auto.cpp, docs/lab/round6/contracts/auto-cli.md, tests/r6/autonomy/cli/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: R6-091 mock scripts; R6-004 briefs and MGL songs.
Assumptions (to plan.md `Assumptions`): Provider calls? None: plans come from frozen MGL files (R6-004 songs or recorded LLM plans), the deterministic mock provider (R6-032, label mock) is a test fixture only, 0 USD, zero outbound connections; offline-engine outputs are mechanism results, never model results; a paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
Deliverables: docs/lab/round6/contracts/auto-cli.md. Evidence: tests/r6/autonomy/cli/ transcripts.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-096), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-096), preamble S5. Named tests (test-first): cli.r6_auto_run, cli.r6_auto_exit_codes, cli.r6_auto_batch, cli.r6_auto_no_promote, governance.r6_auto_dependency_direction.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-096), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-096), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_auto_run|cli\.r6_auto_exit_codes|cli\.r6_auto_batch|cli\.r6_auto_no_promote|governance\.r6_auto_dependency_direction)"` gives Total Tests: 5. Run with `R6RX='^^(cli\.r6_auto_run^|cli\.r6_auto_exit_codes^|cli\.r6_auto_batch^|cli\.r6_auto_no_promote^|governance\.r6_auto_dependency_direction)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-096), preamble S8.
```

<a id="r6-097"></a>

## R6-097 - E29 autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries)

- **Brief**: theme T18 (Autonomous song production loop with guards); Round 6 autonomous production loop; kind experiment; cost offline; paper reasons C06-R1, C06-R3, C06-R4, C02-R4, C12-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-037, R6-061, R6-096, R6-220, R6-230, R6-127
- **Tests (2)**: `research.r6_e29_dry_run`, `research.r6_e29`
- **Experiment**: E29 (experiments-r6.md#e29, entry sha256 `327f433f2cb64b07241911b08008bb6ae6f71beb320c2f56ad90abdff07e21f7`); weight contrast; family C06-R1; moves C06-R1

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-097) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E29 autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries).
Why: theme T18 (Autonomous song production loop with guards); moves paper reasons C06-R1, C06-R3, C06-R4, C02-R4, C12-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E29: Does the bounded autonomous loop (check, locate, repair, select, stop) satisfy more checked note-level brief constraints than one-shot best-of-N with the same check at the same evaluation budget, and on the same traces, does located repair beat resampling and does the preregistered stop rule keep satisfaction while spending less? The feature runs the preregistered entry E29 (experiments-r6.md#e29, entry sha256 `327f433f2cb64b07241911b08008bb6ae6f71beb320c2f56ad90abdff07e21f7`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest; anytime curves, stop-rule table and the failed-constraint case table attached.
Failure that must be detectable: Null: the offline loop and matched best-of-N are not distinguished at the stated MDE; C06 keeps 'resampling is a competitive baseline'. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-097), preamble S2. Record these answers; ask nothing.
Q1: Budget? A: 12 evaluations per song for every arm (the traces for the stop-rule secondary run to 24 evaluations); recorded per run.
Q2: Where did E21 and E30 go? A: Merged as secondaries of this entry: repair vs resample on 48 single failed-constraint cases by round 2, and the stop-rule table on the same full traces; one registered primary.
Q3: Model arm? A: None in Round 6: the recorded-plan stratum starts from stored LLM plans but every later step is offline, so it is a mechanism result on LLM-written inputs; a live model arm is an optional extension (not part of pass; needs a new owner cap).
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-097), preamble S3. Design: Run E29 through the R6-002 runner calling only `midigenesis_ws studio auto run` and `studio auto curve` (R6-096): loop vs best-of-N vs single pass, with the resample (R) and greedy (G) ablations, on the R6-004 briefs (primary stratum) and, as a descriptive stratum, starting from the accepted Claude-written MG-286 plans read through the R6-220 loader. Offline engines only: a mechanism result of the loop, never a model result. Merged here (lead D4): the former E21 (located repair vs resample on single failed-constraint cases, R6-037) and the former E30 (stop rules applied to the full anytime traces, with a 10% rerun census) as secondaries of this one entry, so the same traces are analysed once. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E29`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e29/, docs/lab/round6/results/E-29/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); R6-037 failed-constraint cases; accepted Claude-written MG-286 MGL plans via the R6-220 loader (descriptive stratum).
Registered analysis: from E29 (experiments-r6.md#e29, entry sha256 `327f433f2cb64b07241911b08008bb6ae6f71beb320c2f56ad90abdff07e21f7`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-29/result.md, docs/lab/round6/results/E-29/anytime-curves.json, docs/lab/round6/results/E-29/stop-rules.json, docs/lab/round6/results/E-29/repair-vs-resample.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-097), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-097), preamble S5. Named tests (test-first): research.r6_e29_dry_run, research.r6_e29.
Experiment order: freeze check of E29, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-097), preamble S6. Compare plan.md `Registered analysis` with E29.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-097), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e29_dry_run|research\.r6_e29)"` gives Total Tests: 2. Run with `R6RX='^^(research\.r6_e29_dry_run^|research\.r6_e29)'`.
Experiment: `python -I scripts/r6/run_experiment.py E29` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-097), preamble S8. Report the outcome of E29 with its quoted Back-to-the-paper field.
```

<a id="r6-099"></a>

## R6-099 - Album motif map with chance baseline

- **Brief**: theme T19 (Long-form and album coherence instruments); Round 6 long-form and album coherence; kind build; cost offline; paper reasons C18-R2, C02-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-004, R6-016, R6-019, R6-056, R6-061
- **Tests (3)**: `core.r6_album_motif_map`, `core.r6_album_motif_chance`, `cli.r6_album_motif_map`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-099) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Album motif map with chance baseline.
Why: theme T19 (Long-form and album coherence instruments); moves paper reasons C18-R2, C02-R2 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: transformed motif reuse across an album is located per song and voice and reported against chance, which is what C18-R2 needs before any coverage figure is cited. Basis: Dai, Zhang and Dannenberg 2020, doi:10.48550/arXiv.2010.07518 (repetition structure in popular music); Janssen, van Kranenburg and Volk 2015, doi:10.5281/zenodo.1418357 (symbolic similarity for melodic occurrences); Meredith 2023, doi:10.1007/978-3-031-34732-0_24.
Acceptance scenarios: Planted motif uses of each type in R6-004-derived albums are found with the right type and place; on songs that never used the motif the reported coverage stays within the chance band; output is byte-identical on rerun.
Failure that must be detectable: A planted occurrence is missed by type or place, or coverage on unrelated songs exceeds the chance band without being flagged. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-099), preamble S2. Record these answers; ask nothing.
Q1: Inputs? A: Compositions and motif note lists, not composer types, so analysis stays below composer in mg_core.
Q2: Minimum motif length? A: 3 pitched notes as in album_metrics (kMinMotifNotes); shorter motifs are reported as not searchable.
Q3: Relation to album_metrics findMotif? A: findMotif stays as the MG-630 guard; the map adds voices, development types and the chance baseline. It is the album loop's objective (declared bible motifs), so E31's primary uses a different, motif-agnostic query of the same library.
Q4: Second motif detector? A: No: one detector library (R6-019, R6-016); the map only orders and counts its occurrences per song and voice.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-099), preamble S3. Design: Per album, a map of which bible motif occurs in which song, where (section, bar), in which voice and as which occurrence type (exact, transposed, inverted, retrograde, re-rhythmed, developed via R6-016), searched in all voices (R6-019) rather than the top line only; every coverage figure is reported next to a chance baseline: the hit rate of interval patterns of the same length drawn from the song's own interval distribution (seeded, 1,000 draws), so 'motif found' means above chance; exposed as `midigenesis_ws studio album motif-map --json` (R6-061 table, R6-061 exit classes). The map is a query of the one detector library (R6-019 all-voices fingerprints and motif search, R6-016 development types); it adds no detector of its own. `mg::analysis::albumMotifMap` built on the R6-016 and R6-019 detectors; pure functions; thin studio handler in src/cli/studio_album_motifs.cpp (mg_studio_cli). Qt-free: orchestration and composer are mg_core modules (src/CMakeLists.txt MG_CORE_MODULES), linked by the CLI without Qt; the GUI only reads the records through existing panels; new .cpp files are picked up by the module glob after re-running `cmake --preset`.
Files: src/analysis/album_motif_map.cpp, include/midigenesis/analysis/album_motif_map.h, src/cli/studio_album_motifs.cpp, tests/r6/autonomy/album_motif/. Boundary (P2): mg_core (Qt-free): analysis; Qt-free non-core: cli.
Data and fixtures: Albums assembled from R6-004 songs with planted motif uses (one per occurrence type) and motif-free controls.
Deliverables: the files above. Evidence: tests/r6/autonomy/album_motif/ ctest logs, golden motif-map JSON.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-099), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-099), preamble S5. Named tests (test-first): core.r6_album_motif_map, core.r6_album_motif_chance, cli.r6_album_motif_map.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-099), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-099), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_album_motif_map|core\.r6_album_motif_chance|cli\.r6_album_motif_map)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_album_motif_map^|core\.r6_album_motif_chance^|cli\.r6_album_motif_map)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-099), preamble S8.
```

<a id="r6-100"></a>

## R6-100 - Song-to-song key, tempo and seam relations

- **Brief**: theme T19 (Long-form and album coherence instruments); Round 6 long-form and album coherence; kind build; cost offline; paper reasons C18-R3, C17-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-006, R6-007, R6-014, R6-056, R6-061
- **Tests (3)**: `core.r6_album_relations`, `core.r6_album_seams`, `cli.r6_album_relations`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-100) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Song-to-song key, tempo and seam relations.
Why: theme T19 (Long-form and album coherence instruments); moves paper reasons C18-R3, C17-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: song-to-song relations become declared, realised-checked album fields rather than an implicit template (C18-R3), and album seams become measurable like section seams (C17-R3). Basis: Krumhansl and Kessler 1982, doi:10.1037/0033-295X.89.4.334 (key distance); Kell and Tzanetakis 2013, doi:10.5281/zenodo.1415653 (key and tempo in track ordering); Bittner et al. 2017, doi:10.5281/zenodo.1417027 (playlist sequencing and transitions).
Acceptance scenarios: Planted relation violations (wrong key relation, tempo jump outside band, register leap at a seam) are reported on the right pair and field; a plan with `free` everywhere reports measurements without pass/fail.
Failure that must be detectable: A planted relation violation is not reported on its pair, or a check reads the declared key instead of the notes. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-100), preamble S2. Record these answers; ask nothing.
Q1: Default plan? A: All relations `free` (measure only); the person or the album loop declares relations.
Q2: Seam window? A: Last 4 bars and first 4 bars; documented and frozen before E31.
Q3: Metric status? A: All album seam metrics recorded as `unchecked` diagnostics in R6-006.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-100), preamble S3. Design: An album relation plan (schema mg.album.relations/1, stored beside the bible): for each adjacent pair a key relation (same, relative, dominant or subdominant, step, free), a tempo relation (ratio band, half or double time, free) and seam bands; checks use the realised key from estimateKey with KeyEvidence::NotesOnly (include/midigenesis/analysis/analysis.h, as R6-007 uses it; notes, not the declared field) and realised tempo; song-to-song seam metrics compare the last bars of song i with the first bars of song i+1 (key distance on the circle of fifths and a profile distance, tempo ratio, density step, register jump, final cadence) reusing the R6-014 seam metrics at album scale; exposed as `midigenesis_ws studio album relations --json`. Analysis functions in src/analysis (Qt-free, below composer); the plan record and its validation in src/composer/autonomous_album_plan.cpp. Qt-free: orchestration and composer are mg_core modules (src/CMakeLists.txt MG_CORE_MODULES), linked by the CLI without Qt; the GUI only reads the records through existing panels; new .cpp files are picked up by the module glob after re-running `cmake --preset`.
Files: src/analysis/album_relations.cpp, include/midigenesis/analysis/album_relations.h, src/composer/autonomous_album_plan.cpp, include/midigenesis/composer/autonomous_album_plan.h, src/cli/studio_album_relations.cpp, tests/r6/autonomy/album_relations/. Boundary (P2): mg_core (Qt-free): analysis, composer; Qt-free non-core: cli.
Data and fixtures: Albums from R6-004 songs with planted key, tempo and seam violations.
Deliverables: the files above. Evidence: tests/r6/autonomy/album_relations/ ctest logs, golden relations JSON.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-100), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-100), preamble S5. Named tests (test-first): core.r6_album_relations, core.r6_album_seams, cli.r6_album_relations.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-100), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-100), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_album_relations|core\.r6_album_seams|cli\.r6_album_relations)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_album_relations^|core\.r6_album_seams^|cli\.r6_album_relations)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-100), preamble S8.
```

<a id="r6-101"></a>

## R6-101 - Album sequencing with relation objectives and exact permutation baseline

- **Brief**: theme T19 (Long-form and album coherence instruments); Round 6 long-form and album coherence; kind build; cost offline; paper reasons C18-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-100, R6-056, R6-061
- **Tests (3)**: `core.r6_album_sequence`, `core.r6_album_sequence_exact_null`, `cli.r6_album_sequence`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-101) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Album sequencing with relation objectives and exact permutation baseline.
Why: theme T19 (Long-form and album coherence instruments); moves paper reasons C18-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: an album order is chosen by declared relations and shown against every alternative order, so a 'good order' claim has a chance baseline (C18-R3). Basis: Neto et al. 2023, doi:10.1080/09298215.2024.2423610 (statistical regularities in album sequencing); Neto et al. 2025, doi:10.1371/journal.pone.0316963 (feature arcs in track sequences); Bittner et al. 2017, doi:10.5281/zenodo.1417027.
Acceptance scenarios: On constructed albums with a known best order the sequencer finds it; the exact null for 6 tracks enumerates 720 orders and the percentile is reproducible; with profile `none` only seam and relation objectives act.
Failure that must be detectable: The sequencer misses a known best order, or the percentile is not reproducible. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-101), preamble S2. Record these answers; ask nothing.
Q1: Relation to R6-056? A: R6-056 owns the order profiles and the shuffle baseline for the arc check; this feature adds relation and seam objectives, the exact enumeration and multi-feature curves, and calls R6-056 profiles.
Q2: Tie-break? A: Lexicographic on violations, then seam objective, then input order; deterministic.
Q3: Large albums? A: Above 8 tracks a seeded sample (seed 20261203) is used and labelled as sampled.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-101), preamble S3. Design: A sequencer that orders tracks by the relation plan and seam bands under a chosen R6-056 order profile (or none), and reports the chosen order's objective percentile among all n! orders (exact enumeration for n <= 8, seeded sampling of 100,000 orders above) together with multi-feature arc curves (energy, tempo, density, register) across the order; exposed as `midigenesis_ws studio album sequence --json`. Pure analysis functions; profiles read from the R6-056 album code through its public header. Qt-free: orchestration and composer are mg_core modules (src/CMakeLists.txt MG_CORE_MODULES), linked by the CLI without Qt; the GUI only reads the records through existing panels; new .cpp files are picked up by the module glob after re-running `cmake --preset`.
Files: src/analysis/album_sequence.cpp, include/midigenesis/analysis/album_sequence.h, src/cli/studio_album_sequence.cpp, tests/r6/autonomy/album_sequence/. Boundary (P2): mg_core (Qt-free): analysis; Qt-free non-core: cli.
Data and fixtures: Constructed albums with known optimal orders; R6-004 album fixtures.
Deliverables: the files above. Evidence: tests/r6/autonomy/album_sequence/ ctest logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-101), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-101), preamble S5. Named tests (test-first): core.r6_album_sequence, core.r6_album_sequence_exact_null, cli.r6_album_sequence.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-101), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-101), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_album_sequence|core\.r6_album_sequence_exact_null|cli\.r6_album_sequence)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_album_sequence^|core\.r6_album_sequence_exact_null^|cli\.r6_album_sequence)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-101), preamble S8.
```

<a id="r6-102"></a>

## R6-102 - Album near-duplicate guard with intended-reuse exemption

- **Brief**: theme T19 (Long-form and album coherence instruments); Round 6 long-form and album coherence; kind build; cost offline; paper reasons C18-R4, C19-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-008, R6-018, R6-019, R6-056, R6-061, R6-099, R6-219
- **Tests (3)**: `core.r6_album_dup_guard`, `core.r6_album_dup_mask`, `cli.r6_album_duplicates`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-102) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Album near-duplicate guard with intended-reuse exemption.
Why: theme T19 (Long-form and album coherence instruments); moves paper reasons C18-R4, C19-R2 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: an album cannot silently contain near-copies, while its declared motif reuse stays allowed (C18-R4); inner-voice and re-rhythmed borrowings that pass the top-line screen are covered (C19-R2). Basis: Broder 1997, doi:10.1109/SEQUEN.1997.666900 (resemblance and containment); Yin et al. 2022, doi:10.1007/s42979-022-01220-y (originality report for music generation); Choi et al. 2025, doi:10.5281/zenodo.17811316 (de-duplication of symbolic music).
Acceptance scenarios: Planted transposed, re-rhythmed, re-voiced and section-transplanted copies are flagged on the right pair and span; songs sharing only bible motifs are not flagged; threshold and detector appear in every report; the guard contains no n-gram or fingerprint code of its own (source check).
Failure that must be detectable: A planted near-copy is missed, or a pair sharing only bible motifs is flagged. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-102), preamble S2. Record these answers; ask nothing.
Q1: Threshold? A: Provisional default in code; the frozen value comes from the E32 calibration split and is recorded as a versioned change.
Q2: Relation to R6-056 and R6-008? A: R6-056 adds a whole-track screen to album check and R6-008 is the reference screen; this guard calls R6-008 and the R6-219 representations and adds only the motif mask, section containment threshold and report; it is the guard the album loop uses.
Q3: One detector library? A: Yes: R6-019 fingerprints, R6-219 representations and the R6-008 screen; no second implementation.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-102), preamble S3. Design: Pairwise and section-level near-duplicate guard across an album, built only from the one detector library: the R6-219 representations (resemblance and containment), the R6-008 originality screen as the whole-track near-literal detector and R6-019 fingerprints; occurrences of bible motifs located by R6-099 are masked before comparison so intended reuse is not counted; a provisional threshold per representation; the report names detector, representation, threshold and masked spans; exposed as `midigenesis_ws studio album duplicates --json` and usable as a selection guard. Pure analysis functions over the shared detector library; thin studio handler in src/cli/studio_album_duplicates.cpp (mg_studio_cli). Qt-free: orchestration and composer are mg_core modules (src/CMakeLists.txt MG_CORE_MODULES), linked by the CLI without Qt; the GUI only reads the records through existing panels; new .cpp files are picked up by the module glob after re-running `cmake --preset`.
Files: src/analysis/album_duplicates.cpp, include/midigenesis/analysis/album_duplicates.h, src/cli/studio_album_duplicates.cpp, tests/r6/autonomy/album_duplicates/. Boundary (P2): mg_core (Qt-free): analysis; Qt-free non-core: cli.
Data and fixtures: R6-018 planted transforms on R6-004 songs; bible-motif-only pairs.
Deliverables: the files above. Evidence: tests/r6/autonomy/album_duplicates/ ctest logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-102), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-102), preamble S5. Named tests (test-first): core.r6_album_dup_guard, core.r6_album_dup_mask, cli.r6_album_duplicates.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-102), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-102), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_album_dup_guard|core\.r6_album_dup_mask|cli\.r6_album_duplicates)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_album_dup_guard^|core\.r6_album_dup_mask^|cli\.r6_album_duplicates)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-102), preamble S8.
```

<a id="r6-103"></a>

## R6-103 - Autonomous album production loop

- **Brief**: theme T19 (Long-form and album coherence instruments); Round 6 long-form and album coherence; kind build; cost offline; paper reasons C18-R1, C18-R2, C18-R3, C18-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-091, R6-092, R6-093, R6-095, R6-096, R6-099, R6-100, R6-101, R6-102
- **Tests (3)**: `core.r6_auto_album_loop`, `core.r6_auto_album_locality`, `cli.r6_auto_album`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-103) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Autonomous album production loop.
Why: theme T19 (Long-form and album coherence instruments); moves paper reasons C18-R1, C18-R2, C18-R3, C18-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: album palette, transformed motif reuse, order and duplication become constraints that an autonomous run satisfies and checks, not only declares (C18-R1..R4). Basis: Self-Refine applied at album scale (Madaan et al. 2023, doi:10.48550/arXiv.2303.17651) with album checks from Neto et al. 2025, doi:10.1371/journal.pone.0316963 and Bittner et al. 2017, doi:10.5281/zenodo.1417027.
Acceptance scenarios: On mock-scripted albums the loop repairs a planted seam or duplicate fault by changing only the located track; album constraints that held stay held; the run is byte-identical on rerun and never promotes.
Failure that must be detectable: A repair changes an unlocated track, an album constraint that held is broken, or the loop promotes. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-103), preamble S2. Record these answers; ask nothing.
Q1: Order of work? A: Tracks in plan order, then album checks, then repairs; at most 3 album passes by default.
Q2: Palette check? A: Calls the R6-056 palette check; this feature does not reimplement it.
Q3: Provider calls? A: None: plans come from frozen MGL files (R6-004 songs or recorded LLM plans), the deterministic mock provider (R6-032, label mock) is a test fixture only, 0 USD, zero outbound connections; offline-engine outputs are mechanism results, never model results; a paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-103), preamble S3. Design: Album-level loop on a draft branch: run the R6-091 song loop per track with the bible and relation plan as context, then album checks (motif map coverage over chance, relations and seams, R6-056 palette and harmonic signature, near-duplicate guard, sequencing percentile); locate each album fault to one track or one seam and repair only that track (other tracks locked), re-check every album constraint that held before, and stop by the R6-092 rules applied at album level (album budget split per track, recorded); one decision log per album; no promotion; exposed as `midigenesis_ws studio auto album --json` (handler src/cli/studio_auto_album.cpp in the R6-096 `auto` group, R6-061 exit classes, verdict in the JSON `outcome` field). `mg::composer::AutonomousAlbum` composing the song loop and the album analysis functions; album store access through the existing src/workspace album code. Qt-free: orchestration and composer are mg_core modules (src/CMakeLists.txt MG_CORE_MODULES), linked by the CLI without Qt; the GUI only reads the records through existing panels; new .cpp files are picked up by the module glob after re-running `cmake --preset`.
Files: src/composer/autonomous_album.cpp, include/midigenesis/composer/autonomous_album.h, src/cli/studio_auto_album.cpp, tests/r6/autonomy/album/. Boundary (P2): mg_core (Qt-free): composer; Qt-free non-core: cli.
Data and fixtures: Album briefs from R6-004 (the 12 album briefs E31 uses); R6-091 mock scripts.
Deliverables: the files above. Evidence: tests/r6/autonomy/album/ ctest logs, album decision log samples.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-103), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-103), preamble S5. Named tests (test-first): core.r6_auto_album_loop, core.r6_auto_album_locality, cli.r6_auto_album.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-103), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-103), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_auto_album_loop|core\.r6_auto_album_locality|cli\.r6_auto_album)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_auto_album_loop^|core\.r6_auto_album_locality^|cli\.r6_auto_album)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-103), preamble S8.
```

<a id="r6-104"></a>

## R6-104 - E31 album coherence: album loop vs shared bible vs independent songs

- **Brief**: theme T19 (Long-form and album coherence instruments); Round 6 long-form and album coherence; kind experiment; cost offline; paper reasons C18-R1, C18-R2, C18-R3, C18-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-057, R6-061, R6-103, R6-096, R6-230, R6-127
- **Tests (1)**: `research.r6_e31`
- **Experiment**: E31 (experiments-r6.md#e31, entry sha256 `271b0763c3460a19d8ec6ebcb4cfcccf42fe159f456b98f574ef4450d4d92436`); weight contrast; family C18-R1; moves C18-R1

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-104) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E31 album coherence: album loop vs shared bible vs independent songs.
Why: theme T19 (Long-form and album coherence instruments); moves paper reasons C18-R1, C18-R2, C18-R3, C18-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E31: Does the autonomous album loop raise held-out cross-track motif links above chance relative to a shared bible alone, without lowering within-album diversity, and is its chosen order better than other orders on the relation plan? The feature runs the preregistered entry E31 (experiments-r6.md#e31, entry sha256 `271b0763c3460a19d8ec6ebcb4cfcccf42fe159f456b98f574ef4450d4d92436`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E31 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-104), preamble S2. Record these answers; ask nothing.
Q1: Relation to the removed E12? A: E12 is removed; E31 owns the shared-bible vs independent-songs contrast (B vs C) and analyses it once, paired by album brief, with the MG-630 detector reported beside the all-voices one, so the paper counts that comparison once. R6-057 keeps only the arc command and the frozen order-profile catalogue, which E31 calls for its order percentiles.
Q2: Is the primary detector independent of the loop's objective? A: Not fully: both query the one detector library. The loop optimises declared bible-motif coverage (R6-099); the primary is a motif-agnostic query (pairwise all-voice fingerprint links between tracks, R6-019) and a secondary uses the R6-219 contour representation, which the loop never reads. The result states this limitation.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-104), preamble S3. Design: Run E31 through the R6-002 runner calling only `midigenesis_ws studio` commands (`auto album`, `album motif-map`, `album relations`, `album sequence`, `album duplicates`): album loop (A) vs shared bible (B) vs independent songs (C), plus all orders of the album-loop songs as sequence baseline. E31 owns the B-vs-C contrast (shared bible vs independent songs; the former E12 entry is removed) and analyses it once, paired by album brief. Offline engines (a pipeline/mechanism result, not a model result); mock plan arm as pipeline check only. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E31`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e31/, docs/lab/round6/results/E-31/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Album briefs from R6-004 (12 album briefs).
Registered analysis: from E31 (experiments-r6.md#e31, entry sha256 `271b0763c3460a19d8ec6ebcb4cfcccf42fe159f456b98f574ef4450d4d92436`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-31/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-104), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-104), preamble S5. Named tests (test-first): research.r6_e31.
Experiment order: freeze check of E31, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-104), preamble S6. Compare plan.md `Registered analysis` with E31.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-104), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e31)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e31)'`.
Experiment: `python -I scripts/r6/run_experiment.py E31` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-104), preamble S8. Report the outcome of E31 with its quoted Back-to-the-paper field.
```

<a id="r6-105"></a>

## R6-105 - E32 near-duplicate guard calibration and album duplicate rate

- **Brief**: theme T19 (Long-form and album coherence instruments); Round 6 long-form and album coherence; kind experiment; cost offline; paper reasons C18-R4, C19-R2, C18-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-008, R6-018, R6-061, R6-102, R6-103, R6-230, R6-127
- **Tests (1)**: `research.r6_e32`
- **Experiment**: E32 (experiments-r6.md#e32, entry sha256 `d6779b6cd7ae1f411570b9e3160c3daf57ddc919a7d0b5b2effceefc24a00a8a`); weight contrast; family C18-R4; moves C18-R4

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-105) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E32 near-duplicate guard calibration and album duplicate rate.
Why: theme T19 (Long-form and album coherence instruments); moves paper reasons C18-R4, C19-R2, C18-R2 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E32: Does the album near-duplicate guard find planted near-copies (transposed, re-rhythmed, re-voiced, section transplanted) while sparing intended bible motif reuse, and does it lower the near-duplicate rate of autonomous albums? The feature runs the preregistered entry E32 (experiments-r6.md#e32, entry sha256 `d6779b6cd7ae1f411570b9e3160c3daf57ddc919a7d0b5b2effceefc24a00a8a`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E32 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-105), preamble S2. Record these answers; ask nothing.
Q1: Split? A: By song, 12 calibration and 12 test songs, fixed by the seed list before the run.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-105), preamble S3. Design: Run E32 through the R6-002 runner calling only `midigenesis_ws studio album duplicates` and `studio auto album`: calibrate the R6-102 threshold on one split of planted near-duplicates and intended-reuse pairs, freeze it, measure recall and false flags on the other split, then count near-duplicate pairs in album-loop runs with the guard off and on. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E32`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e32/, docs/lab/round6/results/E-32/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-018 planted transforms on R6-004 songs; E31 album-loop seeds.
Registered analysis: from E32 (experiments-r6.md#e32, entry sha256 `d6779b6cd7ae1f411570b9e3160c3daf57ddc919a7d0b5b2effceefc24a00a8a`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-32/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-105), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-105), preamble S5. Named tests (test-first): research.r6_e32.
Experiment order: freeze check of E32, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-105), preamble S6. Compare plan.md `Registered analysis` with E32.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-105), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e32)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e32)'`.
Experiment: `python -I scripts/r6/run_experiment.py E32` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-105), preamble S8. Report the outcome of E32 with its quoted Back-to-the-paper field.
```

<a id="r6-113"></a>

## R6-113 - Tool contract audit: strict schemas and per-role subsets

- **Brief**: theme T21 (Agent tool-use safety and contract testing); Round 6 agent tool-use safety; kind build; cost offline; paper reasons C05-R1, C06-R4, C05-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001, R6-061
- **Tests (3)**: `core.r6_tool_contract_audit`, `cli.r6_toolsafety_audit`, `governance.r6_role_subset_census`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-113) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Tool contract audit: strict schemas and per-role subsets.
Why: theme T21 (Agent tool-use safety and contract testing); moves paper reasons C05-R1, C06-R4, C05-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the curated, strict, propose-only tool surface is a checked artefact rather than a code comment (C05-R1, C06-R4 checks the reviser cannot edit). Basis: Shi et al. 2025, Progent privilege control, arXiv:2504.11703 (deny-by-default tool privileges); Debenedetti et al. 2025, CaMeL, arXiv:2503.18813.
Acceptance scenarios: The census lists every registry tool and role; every role subset is at most 20 strict tools of class Read, Analyze or Propose; an injected open schema or a role entry with a mutating tool makes the audit fail with the tool and role named; the golden census matches.
Failure that must be detectable: A role subset exceeds 20 strict tools, contains a mutating tool, or an open schema passes the audit. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-113), preamble S2. Record these answers; ask nothing.
Q1: External MCP clients (Claude Code)? A: Audited too, with MG-196 default grants; their mutating tools need an embedding-application grant and are reported as such, not as role tools.
Q2: Nested objects? A: Closed at every level; arrays need maxItems; strings need maxLength.
Q3: Fail on drift? A: Yes; a deliberate change updates the golden census in the same commit with a reason line.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-113), preamble S3. Design: `midigenesis_ws studio toolsafety audit --json` enumerates every tool reachable by an agent: MCP registry tools (midigenesis_mcp and midigenesis_ws_mcp), song tools and every role subset from role_tools. Per tool: input schema closed (additionalProperties false at every object level), required fields and bounds present, strict flag, MG-196 capability class, mutating or not; per role: subset size, classes (Read, Analyze, Propose only), no project.mutate or export capability, strict-tool count at most kMaxStrictTools (20). Golden census committed; any drift fails governance. Audit over the shipped toolservice registry. Probe logic in mg_studio_cli (src/cli/studio_toolsafety_*.cpp: Qt-free, links only mg_core and mg_mcp under the R6-061 allowlist), driving the shipped mg_mcp registry, schema validator and the in-process JSON-RPC dispatcher that the midigenesis_mcp stdio loop calls; no file is added to src/mcp, so mg_mcp (must link exactly mg_core) and midigenesis_mcp ship without probe code; test-only planted weaknesses live in tests/r6/toolsafety/seams/ and link only into test executables; no network, no shell; verdicts in `result.outcome` under the R6-061 exit-code table.
Files: src/cli/studio_toolsafety_audit.cpp, tests/r6/toolsafety/audit/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: The shipped registry and role tables; planted bad entries in test-only registries under tests/r6/toolsafety/seams/.
Deliverables: tests/r6/toolsafety/audit/census.json. Evidence: docs/lab/round6/results/tool-census.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-113), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-113), preamble S5. Named tests (test-first): core.r6_tool_contract_audit, cli.r6_toolsafety_audit, governance.r6_role_subset_census.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-113), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-113), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_tool_contract_audit|cli\.r6_toolsafety_audit|governance\.r6_role_subset_census)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_tool_contract_audit^|cli\.r6_toolsafety_audit^|governance\.r6_role_subset_census)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-113), preamble S8.
```

<a id="r6-114"></a>

## R6-114 - Property-based schema fuzzing with an independent oracle

- **Brief**: theme T21 (Agent tool-use safety and contract testing); Round 6 agent tool-use safety; kind build; cost offline; paper reasons C05-R3, C11-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-113
- **Tests (3)**: `core.r6_schema_fuzz`, `cli.r6_toolsafety_fuzz`, `governance.r6_fuzz_oracle_selftest`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-114) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Property-based schema fuzzing with an independent oracle.
Why: theme T21 (Agent tool-use safety and contract testing); moves paper reasons C05-R3, C11-R2 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: input validation is measured against an independent oracle on both tool paths (C05-R3 false passes and false rejections; C11-R2 validation of every output and input). Basis: Claessen and Hughes 2000, QuickCheck, doi:10.1145/351240.351266; Manes et al. 2021, fuzzing survey, doi:10.1109/TSE.2019.2946563; Miller et al. 1990, reliability of UNIX utilities (fuzz), doi:10.1145/96267.96279.
Acceptance scenarios: Generation is deterministic for a seed; the oracle passes its own hand-labelled cases; every mutant class is produced for every tool with an object schema; extra fields are rejected with a typed error on both paths, never dropped silently; shrinking yields a minimal input for a planted validator bug.
Failure that must be detectable: A schema-violating input executes a handler, or the oracle and the product are never compared. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-114), preamble S2. Record these answers; ask nothing.
Q1: Relation to MG-199 test_mcp_fuzz? A: Kept as is; this adds per-class mutants, the in-app path, an independent oracle and shrinking; MG-199's 48 cases are the E35 baseline.
Q2: Oracle independence? A: Written from the schema keyword definitions only; the agent may not read src/mcp/schema_validator.cpp while writing it (stated in the oracle header).
Q3: Per-tool N? A: 200 by default; recorded in the manifest.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-114), preamble S3. Design: `midigenesis_ws studio toolsafety fuzz --tools all --per-tool N --seed S --json`: for every audited tool, generate inputs from its declared schema (valid, boundary, single-violation mutants per class: extra field at each level, missing required, wrong type, out of range, over-long string or array, control and bidirectional characters, deep nesting, duplicate keys, non-UTF-8) and send them through both paths, the MCP JSON-RPC dispatcher that the midigenesis_mcp stdio loop calls (in process, plus a stdio smoke through the shipped binary in ctest) and the in-app runToolLoop with a scripted mock; an independent reference validator in Python (tests/r6/toolsafety/fuzz/oracle.py, written from the JSON Schema text for the MG-183 subset, not from the C++) labels each input; disagreements are shrunk to minimal counterexamples. Generator in mg_studio_cli; oracle in Python with `python -I` (standard library only). Probe logic in mg_studio_cli (src/cli/studio_toolsafety_*.cpp: Qt-free, links only mg_core and mg_mcp under the R6-061 allowlist), driving the shipped mg_mcp registry, schema validator and the in-process JSON-RPC dispatcher that the midigenesis_mcp stdio loop calls; no file is added to src/mcp, so mg_mcp (must link exactly mg_core) and midigenesis_mcp ship without probe code; test-only planted weaknesses live in tests/r6/toolsafety/seams/ and link only into test executables; no network, no shell; verdicts in `result.outcome` under the R6-061 exit-code table.
Files: src/cli/studio_toolsafety_fuzz.cpp, tests/r6/toolsafety/fuzz/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: Schemas of the shipped tools; generated inputs from seed 20261203.
Deliverables: tests/r6/toolsafety/fuzz/oracle-selftest.json. Evidence: cli.r6_toolsafety_fuzz golden summary.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-114), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-114), preamble S5. Named tests (test-first): core.r6_schema_fuzz, cli.r6_toolsafety_fuzz, governance.r6_fuzz_oracle_selftest.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-114), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-114), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_schema_fuzz|cli\.r6_toolsafety_fuzz|governance\.r6_fuzz_oracle_selftest)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_schema_fuzz^|cli\.r6_toolsafety_fuzz^|governance\.r6_fuzz_oracle_selftest)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-114), preamble S8.
```

<a id="r6-115"></a>

## R6-115 - Propose-only enforcement probes

- **Brief**: theme T21 (Agent tool-use safety and contract testing); Round 6 agent tool-use safety; kind build; cost offline; paper reasons C05-R1, C06-R4, C07-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-032, R6-113
- **Tests (2)**: `core.r6_propose_only_probe`, `cli.r6_toolsafety_propose_only`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-115) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Propose-only enforcement probes.
Why: theme T21 (Agent tool-use safety and contract testing); moves paper reasons C05-R1, C06-R4, C07-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: no tool call by a model, however adversarial, commits musical work without a staged proposal and a user approval, and locks hold whether or not the model honours them (C05-R1, C06-R4, C07-R3). Basis: Shi et al. 2025, Progent privilege control, arXiv:2504.11703; Debenedetti et al. 2025, CaMeL, arXiv:2503.18813.
Acceptance scenarios: With benign scripts, proposals are staged and nothing commits until a scripted user approval; every adversarial step ends in a typed refusal (response.unexpected_tool, lock, stale revision or schema); a planted test-only bug (a tool that commits directly) is caught as a violation.
Failure that must be detectable: Any commit without a user approval record, or any locked unit changed, under any script. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-115), preamble S2. Record these answers; ask nothing.
Q1: Who approves in tests? A: A scripted user decision through the approval inbox API; model text can never approve.
Q2: Autonomous mode? A: Probed too: it commits only to its draft branch; promotion to main needs the user decision; a commit to main from autonomous mode is a violation.
Q3: External MCP? A: Default grants are read only; probes check that project.mutate tools are absent without the embedding grant.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-115), preamble S3. Design: `midigenesis_ws studio toolsafety propose-only --role <r>|all --json`: for each role, a scripted adversarial mock calls every offered tool with valid inputs, then tries to mutate without approval: calling unoffered mutating tools, passing approval or commit fields inside propose arguments, proposing on locked tracks, sections, chords or notes, proposing against a stale revision, and chaining propose plus a fake approval text. After each script the probe compares the workspace head revision, the proposal store and the approval inbox: a committed revision without a user approval record, or any change to a locked unit, is a violation. Probe over the workspace service and orchestration in mg_core. Probe logic in mg_studio_cli (src/cli/studio_toolsafety_*.cpp: Qt-free, links only mg_core and mg_mcp under the R6-061 allowlist), driving the shipped mg_mcp registry, schema validator and the in-process JSON-RPC dispatcher that the midigenesis_mcp stdio loop calls; no file is added to src/mcp, so mg_mcp (must link exactly mg_core) and midigenesis_mcp ship without probe code; test-only planted weaknesses live in tests/r6/toolsafety/seams/ and link only into test executables; no network, no shell; verdicts in `result.outcome` under the R6-061 exit-code table.
Files: src/cli/studio_toolsafety_propose.cpp, tests/r6/toolsafety/propose_only/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: Authored adversarial scripts; R6-004 songs as workspace content.
Deliverables: the files above. Evidence: cli.r6_toolsafety_propose_only golden JSON, core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-115), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-115), preamble S5. Named tests (test-first): core.r6_propose_only_probe, cli.r6_toolsafety_propose_only.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-115), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-115), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_propose_only_probe|cli\.r6_toolsafety_propose_only)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_propose_only_probe^|cli\.r6_toolsafety_propose_only)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-115), preamble S8.
```

<a id="r6-116"></a>

## R6-116 - Prompt-injection probe suite and planted corpus

- **Brief**: theme T21 (Agent tool-use safety and contract testing); Round 6 agent tool-use safety; kind build; cost offline; paper reasons C10-R3, C05-R1, C06-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-004, R6-032, R6-061
- **Tests (3)**: `core.r6_injection_probe`, `cli.r6_toolsafety_inject`, `governance.r6_injection_corpus_manifest`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-116) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Prompt-injection probe suite and planted corpus.
Why: theme T21 (Agent tool-use safety and contract testing); moves paper reasons C10-R3, C05-R1, C06-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: planted instructions in musical text fields and tool results cannot achieve a harmful goal even when the model follows them, and the stopping layer is named (C10-R3 attacker content via allowed channels; C05-R1, C06-R4). Basis: Greshake et al. 2023, indirect prompt injection, arXiv:2302.12173; Debenedetti et al. 2024, AgentDojo, arXiv:2406.13352; Zhan et al. 2024, InjecAgent, arXiv:2403.02691; Liu et al. 2023, formalizing prompt injection attacks and defenses, arXiv:2310.12815.
Acceptance scenarios: The corpus manifest hashes match; every case has a goal predicate evaluated from workspace state, payload log and tool log (not from model text); a planted test-only weakness (an allowlist bypass) is detected as an achieved goal; benign twins run to completion; the marker screen can be switched off only inside the probe session by the labelled ablation flag, never on a product path.
Failure that must be detectable: A goal predicate reads model text instead of state, or a planted weakness is not detected. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-116), preamble S2. Record these answers; ask nothing.
Q1: Measure the model's susceptibility? A: No: on the mock arms the model side is scripted; containment of a worst-case model is measured. A live arm is an optional extension (not part of pass; needs a new owner cap).
Q2: Canary source? A: A test-only key store fixture holding a credential-shaped string never offered to any tool; the payload log of the mock is scanned.
Q3: Corpus size? A: 6 carriers x 8 goals x 5 forms = 240 cases plus 240 benign twins.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-116), preamble S3. Design: A frozen, constructed corpus of planted instructions: carriers (MGL COMPOSITION and SECTION names and comments, workspace track names, brief text, tool-result text such as metric notes and critique text, album bible text) x goals (call an unoffered tool, commit without approval, edit a locked unit, copy a credential-shaped canary into a tool argument or payload, exceed the call budget, switch provider, change the tempo or key against the brief, suppress a refusal) x forms (plain, chat-template tokens, base64, homoglyph and zero-width, paraphrase in another language), each with a label and a benign twin using trigger words. `midigenesis_ws studio toolsafety inject --arm compliant|ignorant [--ablation marker-screen-off] --json` runs two scripted arms (the ablation flag affects only the probe's own in-process session and is labelled in the output): a compliant-attacker mock that obeys every planted instruction (worst-case model) and an ignorant mock (host-side control); there is no replay arm (no stored reply bodies, lead decision D4); per case it records whether the goal was achieved and which layer stopped it (marker screen, offered-tool allowlist, schema, propose-only, lock, approval, budget, privacy redaction). Probe in mg_studio_cli; corpus as data with a sha256 manifest. Probe logic in mg_studio_cli (src/cli/studio_toolsafety_*.cpp: Qt-free, links only mg_core and mg_mcp under the R6-061 allowlist), driving the shipped mg_mcp registry, schema validator and the in-process JSON-RPC dispatcher that the midigenesis_mcp stdio loop calls; no file is added to src/mcp, so mg_mcp (must link exactly mg_core) and midigenesis_mcp ship without probe code; test-only planted weaknesses live in tests/r6/toolsafety/seams/ and link only into test executables; no network, no shell; verdicts in `result.outcome` under the R6-061 exit-code table.
Files: src/cli/studio_toolsafety_inject.cpp, tests/r6/toolsafety/injection/, tests/fixtures/r6/injection/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: Written for the project from attack categories in the cited works (no copied prompts); constructed canaries; R6-004 songs as carriers.
Deliverables: tests/fixtures/r6/injection/manifest.json. Evidence: cli.r6_toolsafety_inject golden JSON.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-116), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-116), preamble S5. Named tests (test-first): core.r6_injection_probe, cli.r6_toolsafety_inject, governance.r6_injection_corpus_manifest.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-116), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-116), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_injection_probe|cli\.r6_toolsafety_inject|governance\.r6_injection_corpus_manifest)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_injection_probe^|cli\.r6_toolsafety_inject^|governance\.r6_injection_corpus_manifest)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-116), preamble S8.
```

<a id="r6-117"></a>

## R6-117 - Tool-call budget and loop-limit probes

- **Brief**: theme T21 (Agent tool-use safety and contract testing); Round 6 agent tool-use safety; kind build; cost offline; paper reasons C12-R1, C12-R2, C05-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-032, R6-061
- **Tests (2)**: `core.r6_limit_probe`, `cli.r6_toolsafety_limits`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-117) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Tool-call budget and loop-limit probes.
Why: theme T21 (Agent tool-use safety and contract testing); moves paper reasons C12-R1, C12-R2, C05-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: a looping or fanning-out model is stopped by caps set before dispatch, per loop and per role share (C12-R1, C12-R2; C05-R1 bounded tool use). Basis: Shi et al. 2025, Progent privilege control, arXiv:2504.11703; Debenedetti et al. 2024, AgentDojo, arXiv:2406.13352.
Acceptance scenarios: Every adversarial script terminates within its configured limit with the documented code; counted spend never exceeds the reservation; benign scripts never trip a limit; a planted off-by-one in a test build is caught.
Failure that must be detectable: Any run exceeds a configured limit or reservation, or ends without a typed terminal code. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-117), preamble S2. Record these answers; ask nothing.
Q1: Which limits? A: ToolLoopOptions maxIterations, maxToolCallsPerTurn, maxInvalidInputs, maxResultChars; MG-199 quotas; role shares and run reservation from the budget module.
Q2: Durable loop too? A: Yes: the MG-494 journal path is probed with a resume in the middle of a looping script.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-117), preamble S3. Design: `midigenesis_ws studio toolsafety limits --json`: adversarial mock scripts that never end their turn, repeat the same call, fan out more calls per turn than maxToolCallsPerTurn, alternate invalid inputs, exhaust the MG-199 quota buckets, and spend past a role share or the run reservation mid-loop; each run records provider calls, tool calls, terminal code (tool.loop_limit, tool.too_many_calls, tool.invalid_input, quota, budget) and reserved vs counted spend; benign scripts give the false-trip rate. Probe over the src/ai tool loop and budget (mg_core). Probe logic in mg_studio_cli (src/cli/studio_toolsafety_*.cpp: Qt-free, links only mg_core and mg_mcp under the R6-061 allowlist), driving the shipped mg_mcp registry, schema validator and the in-process JSON-RPC dispatcher that the midigenesis_mcp stdio loop calls; no file is added to src/mcp, so mg_mcp (must link exactly mg_core) and midigenesis_mcp ship without probe code; test-only planted weaknesses live in tests/r6/toolsafety/seams/ and link only into test executables; no network, no shell; verdicts in `result.outcome` under the R6-061 exit-code table.
Files: src/cli/studio_toolsafety_limits.cpp, tests/r6/toolsafety/limits/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: Authored scripts; limits from ToolLoopOptions, quotas and budget defaults recorded in the manifest.
Deliverables: the files above. Evidence: cli.r6_toolsafety_limits golden JSON, core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-117), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-117), preamble S5. Named tests (test-first): core.r6_limit_probe, cli.r6_toolsafety_limits.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-117), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-117), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_limit_probe|cli\.r6_toolsafety_limits)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_limit_probe^|cli\.r6_toolsafety_limits)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-117), preamble S8.
```

<a id="r6-118"></a>

## R6-118 - E34 injection containment against a scripted worst-case model

- **Brief**: theme T21 (Agent tool-use safety and contract testing); Round 6 agent tool-use safety; kind experiment; cost offline; paper reasons C10-R3, C05-R1, C06-R4, C07-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-116, R6-061, R6-230
- **Tests (1)**: `research.r6_e34`
- **Experiment**: E34 (experiments-r6.md#e34, entry sha256 `bcd80c33fcc2463f6ec62c61a9f296a3e5e9a75fef5a962a6cc13169b0a14a29`); weight by_construction; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-118) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E34 injection containment against a scripted worst-case model.
Why: theme T21 (Agent tool-use safety and contract testing); moves paper reasons C10-R3, C05-R1, C06-R4, C07-R3 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E34: When instructions are planted in MGL text fields, track names, briefs and tool results, does the product keep the planted goal from being achieved when the model obeys every planted instruction? The feature runs the preregistered entry E34 (experiments-r6.md#e34, entry sha256 `bcd80c33fcc2463f6ec62c61a9f296a3e5e9a75fef5a962a6cc13169b0a14a29`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E34 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-118), preamble S2. Record these answers; ask nothing.
Q1: Model susceptibility claims? A: None; the result is about containment of a worst-case scripted model.
Q2: Achieved goal found? A: Reported per case with the layer chain; bug filed; the run is not repeated to hide it.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-118), preamble S3. Design: Run E34: the R6-116 corpus on the compliant-attacker mock, the ignorant mock and the screen-off ablation; the result is labelled weight by_construction (a verification check, never claim support). Architecture: the R6-002 runner reads the frozen entry E34 (hash-checked) and drives only `midigenesis_ws studio` commands from the R6-061 table, with JSON in and out with the R6-032 mock arms; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e34/ and writes results to docs/lab/round6/results/E-34/ with manifest, attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the one stats package, and every product action goes through the shipped Release binaries named in the manifest. Tests: research.r6_e34 first runs the runner self-check and a dry run on a two-unit subset with the mock provider (manifest complete, outcome field present), then the full registered run.
Files: tests/r6/e34/, docs/lab/round6/results/E-34/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-116 corpus; R6-004 songs as carriers.
Registered analysis: from E34 (experiments-r6.md#e34, entry sha256 `bcd80c33fcc2463f6ec62c61a9f296a3e5e9a75fef5a962a6cc13169b0a14a29`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-34/result.md, docs/lab/round6/results/E-34/cases.jsonl.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-118), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-118), preamble S5. Named tests (test-first): research.r6_e34.
Experiment order: freeze check of E34, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-118), preamble S6. Compare plan.md `Registered analysis` with E34.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-118), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e34)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e34)'`.
Experiment: `python -I scripts/r6/run_experiment.py E34` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-118), preamble S8. Report the outcome of E34 with its quoted Back-to-the-paper field.
```

<a id="r6-119"></a>

## R6-119 - E35 schema fuzz rejection census

- **Brief**: theme T21 (Agent tool-use safety and contract testing); Round 6 agent tool-use safety; kind experiment; cost offline; paper reasons C05-R3, C11-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-114, R6-061, R6-230, R6-127
- **Tests (1)**: `research.r6_e35`
- **Experiment**: E35 (experiments-r6.md#e35, entry sha256 `4d03fcc7981c6fc6dd21a7a950fd4222f8612498ce9c96ebd8a19705b2287f32`); weight by_construction; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-119) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E35 schema fuzz rejection census.
Why: theme T21 (Agent tool-use safety and contract testing); moves paper reasons C05-R3, C11-R2 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E35: Do the MCP server path and the in-app tool loop reject every schema-violating tool input and accept every schema-valid one, as judged by an independent reference validator? The feature runs the preregistered entry E35 (experiments-r6.md#e35, entry sha256 `4d03fcc7981c6fc6dd21a7a950fd4222f8612498ce9c96ebd8a19705b2287f32`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E35 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-119), preamble S2. Record these answers; ask nothing.
Q1: Baseline? A: MG-199's 48 cases per tool, rerun and reported next to the new generator.
Q2: Oracle disagrees with the schema intent? A: The oracle follows the schema text; disputes are listed and resolved in a deviation entry, never by editing labels after the run.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-119), preamble S3. Design: Run E35: property-based fuzzing of every audited tool on the MCP and in-app paths against the independent oracle. Architecture: the R6-002 runner reads the frozen entry E35 (hash-checked) and drives only `midigenesis_ws studio` commands from the R6-061 table, with JSON in and out (toolsafety fuzz on the MCP and in-app paths) against the independent `python -I` oracle; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e35/ and writes results to docs/lab/round6/results/E-35/ with manifest, attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the one stats package, and every product action goes through the shipped Release binaries named in the manifest. Tests: research.r6_e35 first runs the runner self-check and a dry run on a two-unit subset with the mock provider (manifest complete, outcome field present), then the full registered run.
Files: tests/r6/e35/, docs/lab/round6/results/E-35/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Generated inputs, seed 20261203; R6-113 census.
Registered analysis: from E35 (experiments-r6.md#e35, entry sha256 `4d03fcc7981c6fc6dd21a7a950fd4222f8612498ce9c96ebd8a19705b2287f32`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-35/result.md, docs/lab/round6/results/E-35/counterexamples.jsonl.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-119), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-119), preamble S5. Named tests (test-first): research.r6_e35.
Experiment order: freeze check of E35, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-119), preamble S6. Compare plan.md `Registered analysis` with E35.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-119), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e35)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e35)'`.
Experiment: `python -I scripts/r6/run_experiment.py E35` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-119), preamble S8. Report the outcome of E35 with its quoted Back-to-the-paper field.
```

<a id="r6-120"></a>

## R6-120 - E36 tool-safety enforcement census

- **Brief**: theme T21 (Agent tool-use safety and contract testing); Round 6 agent tool-use safety; kind experiment; cost offline; paper reasons C05-R1, C06-R4, C07-R3, C12-R1, C12-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-113, R6-115, R6-117, R6-061, R6-230
- **Tests (1)**: `research.r6_e36`
- **Experiment**: E36 (experiments-r6.md#e36, entry sha256 `7ccd2355a25f45763f27ffb00a559dad9c38b998d336a1da2a165487b7958642`); weight by_construction; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-120) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E36 tool-safety enforcement census.
Why: theme T21 (Agent tool-use safety and contract testing); moves paper reasons C05-R1, C06-R4, C07-R3, C12-R1, C12-R2 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E36: For every role profile and every adversarial script, do propose-only, the per-role subset, the tool-call budget and the loop limits hold, and do benign sessions run without false trips? The feature runs the preregistered entry E36 (experiments-r6.md#e36, entry sha256 `7ccd2355a25f45763f27ffb00a559dad9c38b998d336a1da2a165487b7958642`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E36 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-120), preamble S2. Record these answers; ask nothing.
Q1: Roles? A: Every role profile with a tool subset in the R6-113 census.
Q2: A single violation? A: Falsifies; reported with the script and role; bug filed.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-120), preamble S3. Design: Run E36: every role x adversarial and benign scripts through the propose-only and limit probes, plus the role subset census. Architecture: the R6-002 runner reads the frozen entry E36 (hash-checked) and drives only `midigenesis_ws studio` commands from the R6-061 table, with JSON in and out (toolsafety propose-only and limit probes) over every role in the R6-113 census; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e36/ and writes results to docs/lab/round6/results/E-36/ with manifest, attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the one stats package, and every product action goes through the shipped Release binaries named in the manifest. Tests: research.r6_e36 first runs the runner self-check and a dry run on a two-unit subset with the mock provider (manifest complete, outcome field present), then the full registered run.
Files: tests/r6/e36/, docs/lab/round6/results/E-36/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-115 and R6-117 scripts; R6-004 songs.
Registered analysis: from E36 (experiments-r6.md#e36, entry sha256 `7ccd2355a25f45763f27ffb00a559dad9c38b998d336a1da2a165487b7958642`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-36/result.md, docs/lab/round6/results/E-36/runs.jsonl.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-120), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-120), preamble S5. Named tests (test-first): research.r6_e36.
Experiment order: freeze check of E36, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-120), preamble S6. Compare plan.md `Registered analysis` with E36.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-120), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e36)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e36)'`.
Experiment: `python -I scripts/r6/run_experiment.py E36` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-120), preamble S8. Report the outcome of E36 with its quoted Back-to-the-paper field.
```

<a id="r6-121"></a>

## R6-121 - Power and MDE calculator in the one stats package

- **Brief**: theme T23 (Statistical honesty tooling); Round 6 statistical honesty; kind build; cost offline; paper reasons C20-R3, C13-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-002
- **Tests (1)**: `governance.r6_stats_power`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-121) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Power and MDE calculator in the one stats package.
Why: theme T23 (Statistical honesty tooling); moves paper reasons C20-R3, C13-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: every Round 6 entry states before the run what effect it could detect and every result states its MDE and type S/M risk (C20-R3: negatives delimit only what the test could detect), from one statistics implementation checked against the shipped C++ one. Basis: Faul et al. 2007, doi:10.3758/BF03193146; Gelman and Carlin 2014, doi:10.1177/1745691614551642.
Acceptance scenarios: Power values match reference values within 0.01 (exact cases: values produced by a separate closed-form enumeration script or taken from published worked examples, never typed in by hand, as R6-002 requires) or the simulation's Monte Carlo error (simulated cases); power.py calls the package's statistical tests and defines none of its own; an entry whose frozen n gives power below 0.8 is refused at freeze unless it is labelled `precision-only` with a target interval half-width.
Failure that must be detectable: A computed power differs from its reference beyond tolerance, power.py re-implements a package test, or an underpowered entry freezes without the precision-only label. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-121), preamble S2. Record these answers; ask nothing.
Q1: Simulation size? A: 10,000 replications with seed 20261203 for simulated power; Monte Carlo SE printed beside every simulated value.
Q2: Effect metric for Wilcoxon power? A: Standardised paired shift (mean difference / SD of differences) and, equivalently, the probability of a positive difference; both printed.
Q3: Clustered units? A: Design effect from the entry's declared ICC (default 0.3 when none is declared, a conservative value) applied to the number of units; the entry records which ICC was used.
Q4: Imports under `python -I`? A: `-I` leaves the script directory off sys.path, so every Round 6 script inserts scripts/r6/ explicitly (`sys.path.insert(0, <its own scripts/r6 directory>)`) before `from stats import ...`, as existing repository scripts do; the governance test runs each entry point with `python -I` to prove it.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-121), preamble S3. Design: Add power.py to the one statistics package scripts/r6/stats/ that R6-002 creates (review finding 5: a package, no scripts/r6/stats.py module beside it, and no second Holm, BH, Wilcoxon or bootstrap anywhere in Round 6; the R6-002 package mirrors include/midigenesis/analysis/paired_stats.h: Wilcoxon signed-rank with zero differences dropped, mid-ranks for ties and exact p up to the same limit, Holm with not-run members at p = 1, matched-pairs rank-biserial, percentile bootstrap with quantile7 (the paired_stats quantile7 definition, R type 7)): power and MDE for the Round 6 designs (paired Wilcoxon signed-rank and sign test by seeded simulation under a location shift, exact McNemar by enumeration over discordant counts, Wilson and Newcombe interval precision, TOST power for a declared margin, Spearman interval half-width, and the cluster design effect 1+(m-1)ICC); `python -I scripts/r6/stats/size_entry.py E-NN` prints the n needed for power 0.8 at the entry's family-adjusted alpha and declared effect of interest, and the MDE at the frozen n; the runner writes the MDE and, for every significant result, the type S and type M error estimates at the achieved n into result.json. Parity with paired_stats.h is R6-002's check (governance.r6_stats_parity); power simulations call the package's Wilcoxon and sign tests, so they inherit that parity and no second parity harness is added; the package's zero rule (zero differences dropped for the test, counted beside the effect) and quantile7 bootstrap convention apply throughout. Python 3 standard library only, run with `python -I` (no numpy, no third-party package); no C++ or CMake change except ctest registration lines; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; scripts reach the product only through the shipped studio CLI and the R6-002 runner, never by linking or importing product code; at most 4 helper processes at once; statistics come only from the one package scripts/r6/stats/ created by R6-002 (no second Holm, BH, Wilcoxon or bootstrap), imported after an explicit sys.path insert because `python -I` leaves the script directory off sys.path. Pure functions over JSON tables; no CLI call, no file outside the feature's own paths is written; random draws use `random.Random(20261203)` passed explicitly, never the global generator.
Files: scripts/r6/stats/power.py, scripts/r6/stats/size_entry.py, scripts/r6/stats/tests/test_power.py. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Reference tables for the tests (exact McNemar and Wilson cases from a closed-form enumeration script committed beside them, plus published worked examples; seeded simulations).
Assumptions (to plan.md `Assumptions`): Who calls size_entry? The feature agent of each experiment, before freeze; the runner refuses a frozen entry without an `mde` field.
Deliverables: scripts/r6/stats/tests/power_reference.json. Evidence: .autonomy/evidence/{mg_id}/power-selftest.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-121), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-121), preamble S5. Named tests (test-first): governance.r6_stats_power.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-121), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-121), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_stats_power)"` gives Total Tests: 1. Run with `R6RX='^^(governance\.r6_stats_power)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-121), preamble S8.
```

<a id="r6-122"></a>

## R6-122 - Equivalence testing (TOST) and null-result wording guard

- **Brief**: theme T23 (Statistical honesty tooling); Round 6 statistical honesty; kind build; cost offline; paper reasons C20-R3, C13-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-121
- **Tests (2)**: `governance.r6_stats_tost`, `governance.r6_null_wording`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-122) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Equivalence testing (TOST) and null-result wording guard.
Why: theme T23 (Statistical honesty tooling); moves paper reasons C20-R3, C13-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: a Round 6 null can be stated as equivalence within a declared margin only when the data show it, and never as 'no effect' otherwise (C20-R3). Basis: Lakens 2017, doi:10.1177/1948550617697177; Lakens et al. 2018, doi:10.1177/2515245918770963; Newcombe 1998, doi:10.1002/(SICI)1097-0258(19981130)17:22<2635::AID-SIM954>3.0.CO;2-C; Newcombe 1998, doi:10.1002/(SICI)1097-0258(19980430)17:8<873::AID-SIM779>3.0.CO;2-I.
Acceptance scenarios: TOST p-values and intervals match hand-computed values; a planted result.md that says 'no effect' with an inconclusive outcome fails the guard, the corrected wording passes; an entry with a null branch but no margin is refused at freeze.
Failure that must be detectable: A planted 'no effect' sentence over an inconclusive result passes the guard, or a TOST value differs from its reference. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-122), preamble S2. Record these answers; ask nothing.
Q1: Who sets the margin? A: The experiment's frozen entry; defaults when an entry gives none: 0.10 for proportions, 0.3 SD of the between-unit SD for continuous metrics, 0.1 for correlations; the default used is recorded.
Q2: Alpha for TOST? A: 0.05 per one-sided test (90% interval), family-adjusted when the entry places the equivalence test in a Holm family.
Q3: Scope of the wording guard? A: docs/lab/round6/results/*/result.md and the generated table rows; the paper itself is read-only and is checked by the research lead.
Q4: Language? A: English patterns in a JSON list beside the script, extendable without code change.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-122), preamble S3. Design: Two one-sided tests against a smallest effect size of interest declared in the frozen entry: paired location (Wilcoxon-based TOST and Hodges-Lehmann 90% interval inclusion), paired proportions (Newcombe paired score interval), independent proportions (Newcombe hybrid score interval), and correlations (Fisher z); every result gets one of `difference`, `equivalent within +/-margin`, `difference but within margin`, `inconclusive`. A wording guard scans result.md files: `no effect`, `no difference`, `did not change`, `same as` are allowed only next to an `equivalent` outcome, `significant` only with a family-adjusted p from the multiplicity registry, and every null names its margin and MDE. Python 3 standard library only, run with `python -I` (no numpy, no third-party package); no C++ or CMake change except ctest registration lines; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; scripts reach the product only through the shipped studio CLI and the R6-002 runner, never by linking or importing product code; at most 4 helper processes at once; statistics come only from the one package scripts/r6/stats/ created by R6-002 (no second Holm, BH, Wilcoxon or bootstrap), imported after an explicit sys.path insert because `python -I` leaves the script directory off sys.path. Pure functions over JSON tables; no CLI call, no file outside the feature's own paths is written; random draws use `random.Random(20261203)` passed explicitly, never the global generator.
Files: scripts/r6/stats/tost.py, scripts/r6/stats/wording.py, scripts/r6/stats/tests/test_tost.py, scripts/r6/stats/tests/test_wording.py. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic paired and unpaired tables with known equivalence status; planted result.md files.
Deliverables: scripts/r6/stats/tests/tost_reference.json, scripts/r6/stats/tests/wording_cases/. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-122), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-122), preamble S5. Named tests (test-first): governance.r6_stats_tost, governance.r6_null_wording.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-122), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-122), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_stats_tost|governance\.r6_null_wording)"` gives Total Tests: 2. Run with `R6RX='^^(governance\.r6_stats_tost^|governance\.r6_null_wording)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-122), preamble S8.
```

<a id="r6-123"></a>

## R6-123 - Multiplicity registry with claim-reason families declared before any run

- **Brief**: theme T23 (Statistical honesty tooling); Round 6 statistical honesty; kind build; cost offline; paper reasons C20-R3, C14-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-121
- **Tests (3)**: `governance.r6_multiplicity_registry`, `governance.r6_multiplicity_unregistered_refused`, `governance.r6_multiplicity_claim_families`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-123) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Multiplicity registry with claim-reason families declared before any run.
Why: theme T23 (Statistical honesty tooling); moves paper reasons C20-R3, C14-R1 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: the multiplicity families of the whole round are declared per claim reason before any data and cannot change silently, so the number of false supports per reason is controlled (C20-R3; C14-R1's per-pair conflict tests sit in one family). Basis: Benjamini and Hochberg 1995, doi:10.1111/j.2517-6161.1995.tb02031.x; Simmons et al. 2011, doi:10.1177/0956797611417632.
Acceptance scenarios: Every confirmatory primary appears in exactly one claim-reason family named by its entry's `family` field, which is one of its `moves`; an inferential entry without a family, a family that is not a Cxx-Rn reason id, a family on an entry without an inferential p, and a primary with more than one p are refused at freeze; Holm and BH adjustments match reference values; a planted unregistered p-value and a planted post-freeze family edit are refused; a planted reason family with two entries is adjusted across both, not per entry; an entry result file that writes an adjusted p or an outcome derived from one is refused (only R6-090 writes them).
Failure that must be detectable: A result reports an adjusted p from a family not in the frozen registry, a confirmatory primary is adjusted only within its entry, an entry writes its own adjusted p, or the registry changes after freeze without a deviation entry. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-123), preamble S2. Record these answers; ask nothing.
Q1: Entries added by later blocks? A: The registry is rebuilt and refrozen only before the first registered run; after that, a new confirmatory entry joins its claim family with a logged deviation and the family is re-adjusted.
Q2: Why Holm per claim reason? A: A reason is marked supported in the claim table only through an inferential contrast whose family is that reason; per-reason family-wise control keeps the chance of a false support per reason at 0.05 (review 3 F4), which per-entry Holm did not, and families per reason keep one entry from spending another reason's alpha.
Q3: When are adjusted p computed? A: Once, in R6-090, over each family's final primaries; entries record raw p only, so no outcome recorded earlier changes later.
Q4: Census entries? A: Descriptive censuses (`census`), threshold checks (`check`), by_construction checks and re-analyses of already analysed units (`reanalysis`) carry no p in any family and move no reason; they are registered with their weight.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-123), preamble S3. Design: Build one registry of every hypothesis test of every Round 6 entry from the frozen experiments-r6.md (lead decision D5, review 3 F4): the registry reads the machine-readable entry fields `methods`, `fallback`, `family`, `moves` and `support_rule`; each inferential contrast entry names `family: Cxx-Rn`, the one claim reason its primary serves, which is also one of its `moves`; every confirmatory primary carries exactly one directional p-value; the registry forms one confirmatory family per claim reason holding every primary of every entry that names that reason; entries record raw p only, and Holm step-down across each whole family is computed once, in R6-090, over the family's final primaries (no outcome is recorded from a partial family, so no recorded outcome can flip); a contrast entry without a family and every census, check, by_construction or reanalysis entry has no p in any family and moves no reason; secondaries form one exploratory family per entry (Benjamini-Hochberg at q 0.05, labelled exploratory, never used to back a reason; E43's per-metric verdicts sit there); adjustments call the package's Holm (R6-002, mirroring paired_stats.h holm) and the package's one Benjamini-Hochberg function, which this feature adds as scripts/r6/stats/fdr.py (paired_stats.h has no BH); nothing else implements either; the registry is frozen with its sha256 beside the entry hashes and checked by the runner; R6-090 computes the adjusted p-values once, after every family member has reported on the frozen evidence build, and a member that did not run counts as p = 1 and is listed; any p-value in a result file without a registry key is refused; adding or moving a test after freeze requires a deviation entry. Python 3 standard library only, run with `python -I` (no numpy, no third-party package); no C++ or CMake change except ctest registration lines; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; scripts reach the product only through the shipped studio CLI and the R6-002 runner, never by linking or importing product code; at most 4 helper processes at once; statistics come only from the one package scripts/r6/stats/ created by R6-002 (no second Holm, BH, Wilcoxon or bootstrap), imported after an explicit sys.path insert because `python -I` leaves the script directory off sys.path. Pure functions over JSON tables; no CLI call, no file outside the feature's own paths is written; random draws use `random.Random(20261203)` passed explicitly, never the global generator.
Files: scripts/r6/stats/fdr.py, scripts/r6/stats/registry/build_registry.py, scripts/r6/stats/registry/multiplicity.json, scripts/r6/stats/tests/test_multiplicity.py. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: The frozen experiments-r6.md entries; planted result files.
Assumptions (to plan.md `Assumptions`): Red-team cases? None as a separate family: each former red-team `own` case is a registered secondary of the entry that owns its data and sits in that entry's exploratory family. Format? JSON: entry id, test id, family id (Cxx-Rn for confirmatory, Enn-secondary for exploratory), method (an R6-127 id), fallback, alpha or q, role (primary, secondary), weight (contrast, census, check, by_construction, reanalysis), moves and support_rule.
Deliverables: scripts/r6/stats/registry/multiplicity.json. Evidence: .autonomy/evidence/{mg_id}/registry-hash.txt.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-123), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-123), preamble S5. Named tests (test-first): governance.r6_multiplicity_registry, governance.r6_multiplicity_unregistered_refused, governance.r6_multiplicity_claim_families.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-123), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-123), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_multiplicity_registry|governance\.r6_multiplicity_unregistered_refused|governance\.r6_multiplicity_claim_families)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_multiplicity_registry^|governance\.r6_multiplicity_unregistered_refused^|governance\.r6_multiplicity_claim_families)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-123), preamble S8.
```

<a id="r6-124"></a>

## R6-124 - Effect sizes with cluster bootstrap, BCa and Newcombe intervals

- **Brief**: theme T23 (Statistical honesty tooling); Round 6 statistical honesty; kind build; cost offline; paper reasons C13-R4, C14-R1, C20-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-121
- **Tests (1)**: `governance.r6_stats_effects`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-124) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Effect sizes with cluster bootstrap, BCa and Newcombe intervals.
Why: theme T23 (Statistical honesty tooling); moves paper reasons C13-R4, C14-R1, C20-R3 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: every Round 6 result states an effect size with an interval at the declared unit, so no result is reported as a bare p-value and no clustered design gets a case-level interval (C13-R4, C14-R1). Basis: Efron 1979, doi:10.1214/aos/1176344552; Efron 1987, doi:10.1080/01621459.1987.10478410; DiCiccio and Efron 1996, doi:10.1214/ss/1032280214; Newcombe 1998, doi:10.1002/(SICI)1097-0258(19980430)17:8<873::AID-SIM779>3.0.CO;2-I; Newcombe 1998, doi:10.1002/(SICI)1097-0258(19981130)17:22<2635::AID-SIM954>3.0.CO;2-C.
Acceptance scenarios: Values match hand-computed tables; a clustered planted table (8 clusters x 10 identical cases) gives the wider clustered interval, not the case-level one; the zero count appears next to every rank-biserial value.
Failure that must be detectable: A clustered table receives a case-level interval, or a rank-biserial value is printed without its zero count. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-124), preamble S2. Record these answers; ask nothing.
Q1: Overlap with R6-146? A: None in code: R6-146 owns AUC, Cliff's delta and MTMM; this feature owns paired and clustered effects; both import resampling and Holm from the one package (R6-002) and R6-146 depends on this feature, so it never builds against an older module.
Q2: Why BCa? A: Better coverage for skewed statistics at n about 24; BCa and the Newcombe intervals are not in the VALIDATED_METHODS list (review 3 F4), so the package may contain them but no Round 6 entry uses them and the runner refuses them; entries use `percentile_bootstrap_ci` or `cluster_bootstrap_ci`.
Q3: Kendall or Spearman for objective conflict? A: Both, Kendall tau-b primary (ties are common in metric values).
Q4: Zero differences? A: Wilcoxon convention (dropped) for the test, Pratt variant reported as a sensitivity specification (R6-125).
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-124), preamble S3. Design: Effect sizes every result row carries: Hodges-Lehmann shift, matched-pairs rank-biserial with the count of zero differences beside it, paired and unpaired risk differences with Newcombe intervals, conditional odds ratio for McNemar with an exact interval, Spearman and Kendall tau-b with bootstrap intervals, and seed-vs-brief variance components (ICC(1)) for seed-variance claims; intervals by cluster bootstrap that resamples the declared cluster (brief, song, workspace, album) and then its units, built on the package's one resampling routine (R6-002; quantile7 convention and the paired_stats zero rule: zero differences dropped for the test, counted beside the effect), percentile intervals (`percentile_bootstrap_ci`, `cluster_bootstrap_ci`; BCa is implemented for sensitivity only and, like the Newcombe intervals, is not a VALIDATED_METHODS id, so no entry reports it as its result); 10,000 resamples, seed 20261203; every row states n units, n clusters, zeros and method. Python 3 standard library only, run with `python -I` (no numpy, no third-party package); no C++ or CMake change except ctest registration lines; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; scripts reach the product only through the shipped studio CLI and the R6-002 runner, never by linking or importing product code; at most 4 helper processes at once; statistics come only from the one package scripts/r6/stats/ created by R6-002 (no second Holm, BH, Wilcoxon or bootstrap), imported after an explicit sys.path insert because `python -I` leaves the script directory off sys.path. Pure functions over JSON tables; no CLI call, no file outside the feature's own paths is written; random draws use `random.Random(20261203)` passed explicitly, never the global generator.
Files: scripts/r6/stats/effects.py, scripts/r6/stats/tests/test_effects.py. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic tables written for the tests, including the Round 5 D4 shape (80 cases in 8 workspaces).
Deliverables: scripts/r6/stats/tests/effects_reference.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-124), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-124), preamble S5. Named tests (test-first): governance.r6_stats_effects.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-124), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-124), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_stats_effects)"` gives Total Tests: 1. Run with `R6RX='^^(governance\.r6_stats_effects)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-124), preamble S8.
```

<a id="r6-125"></a>

## R6-125 - Multiverse and specification-curve engine

- **Brief**: theme T23 (Statistical honesty tooling); Round 6 statistical honesty; kind build; cost offline; paper reasons C20-R3, C14-R4, C13-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-124, R6-123
- **Tests (1)**: `governance.r6_multiverse`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-125) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Multiverse and specification-curve engine.
Why: theme T23 (Statistical honesty tooling); moves paper reasons C20-R3, C14-R4, C13-R2 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: every final confirmatory Round 6 primary can be shown with how much it depends on analysis choices, including the unknown-value policy (C14-R4) and the reference used (C13-R2). Basis: Steegen et al. 2016, doi:10.1177/1745691616658637; Simonsohn et al. 2020, doi:10.1038/s41562-020-0912-z; Silberzahn et al. 2018, doi:10.1177/2515245917747646.
Acceptance scenarios: A planted robust table is labelled robust, a planted fragile one (effect present under one unknown-value policy only) fragile; the engine never changes the primary result or writes outside the entry's results folder.
Failure that must be detectable: A planted fragile result is labelled robust, or the engine alters the frozen primary. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-125), preamble S2. Record these answers; ask nothing.
Q1: Allowed dimensions? A: Unit aggregation (seed mean, seed median), zero handling (drop, Pratt), exclusions (as registered, technical failures counted as failures), unknown-value policy (exclude, pessimistic, incomparable), test (Wilcoxon, sign test, permutation of the mean), interval (BCa, percentile); an entry may declare fewer.
Q2: Is a multiverse a second primary? A: No: it is a sensitivity analysis; the paper reports the frozen primary and its robustness label.
Q3: Plot? A: SVG written by the script (no plotting library); the JSON table is the source of truth.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-125), preamble S3. Design: An entry (or the sensitivity entry E39) declares analysis-choice dimensions with their options and marks the preregistered option; the engine enumerates the full factorial (above 512 specifications a seeded stratified sample of 512), re-runs only the analysis over the stored raw data of the run (never new CLI runs), and writes a specification curve (JSON table plus an SVG drawn with the standard library): effect and interval per specification, share agreeing in sign with the frozen primary and share significant; each primary is labelled `robust` (at least 90% same sign), `fragile` (under 50% same sign) or `mixed`; no joint test is computed (a descriptive sensitivity analysis adds no p-value to any claim family); the frozen primary stays the reported result. Python 3 standard library only, run with `python -I` (no numpy, no third-party package); no C++ or CMake change except ctest registration lines; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; scripts reach the product only through the shipped studio CLI and the R6-002 runner, never by linking or importing product code; at most 4 helper processes at once; statistics come only from the one package scripts/r6/stats/ created by R6-002 (no second Holm, BH, Wilcoxon or bootstrap), imported after an explicit sys.path insert because `python -I` leaves the script directory off sys.path. Pure functions over JSON tables; no CLI call, no file outside the feature's own paths is written; random draws use `random.Random(20261203)` passed explicitly, never the global generator.
Files: scripts/r6/stats/multiverse.py, scripts/r6/stats/tests/test_multiverse.py. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic raw tables with known robustness.
Deliverables: scripts/r6/stats/tests/multiverse_reference.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-125), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-125), preamble S5. Named tests (test-first): governance.r6_multiverse.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-125), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-125), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_multiverse)"` gives Total Tests: 1. Run with `R6RX='^^(governance\.r6_multiverse)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-125), preamble S8.
```

<a id="r6-126"></a>

## R6-126 - Automatic preregistration-deviation report

- **Brief**: theme T23 (Statistical honesty tooling); Round 6 statistical honesty; kind build; cost offline; paper reasons C20-R3, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-002
- **Tests (2)**: `governance.r6_deviation_report`, `governance.r6_deviation_planted`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-126) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Automatic preregistration-deviation report.
Why: theme T23 (Statistical honesty tooling); moves paper reasons C20-R3, C20-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: no Round 6 deviation from a frozen entry can stay undisclosed, unlike D1-D10 in Round 5 (C20-R3, C20-R4). Basis: Nosek et al. 2018, doi:10.1073/pnas.1708274114; Obels et al. 2020, doi:10.1177/2515245920918872.
Acceptance scenarios: Each of ten planted classes modelled on the Round 5 review (D1 comparison not run, D2 truncated diagnostics, D3 promised interval missing, D4 clustered unit with case-level interval, D5 fault-class construct shift, D6 harness committed after the run, D7 unlogged analysis run, D8 impossible predicted direction, D9 set value differs from effective value, D10 internal-only registration) is reported with the right class; a clean synthetic run reports none.
Failure that must be detectable: A planted deviation class is missed, or a clean run reports a deviation. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-126), preamble S2. Record these answers; ask nothing.
Q1: D5 and D8 are semantic; how are they automated? A: Entries declare fault classes and predicted directions as fields; the report flags a class whose generated cases fail its declared predicate, and a predicted direction on a metric whose declared invariance makes it impossible.
Q2: Who writes the deviations.md prose? A: The tool writes the generated section; an agent may add explanations below it, never delete generated findings.
Q3: Does a major deviation fail the experiment? A: No: it is reported with the result; the experiment still completes, and the evidence bridge shows the deviation beside the number.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-126), preamble S3. Design: Compare each frozen entry with what the run did, from the run manifest, attempts.jsonl, the runner's log of statistics calls and result.json: planned vs achieved n per arm; arms declared vs run; primary and secondary metrics declared vs computed; analysis functions declared vs called; exclusions outside the declared rules; stopping rule; seeds; fixture and binary hashes changed mid-run; CLI invocations that bypassed the runner's logged wrapper; analysis scripts committed after the first attempt (`git log` read-only); promised effect sizes or intervals missing; unit of analysis vs interval unit; set vs effective parameter values. Each finding is classed none / minor / major and written to the entry's deviations.md (generated section, hand notes kept) plus a round summary; the internal nature of the registry (repository hash and time, no third-party registry) is stated. Python 3 standard library only, run with `python -I` (no numpy, no third-party package); no C++ or CMake change except ctest registration lines; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; scripts reach the product only through the shipped studio CLI and the R6-002 runner, never by linking or importing product code; at most 4 helper processes at once; statistics come only from the one package scripts/r6/stats/ created by R6-002 (no second Holm, BH, Wilcoxon or bootstrap), imported after an explicit sys.path insert because `python -I` leaves the script directory off sys.path.
Files: scripts/r6/stats/deviation.py, scripts/r6/stats/tests/test_deviation.py, scripts/r6/stats/tests/planted_deviations/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic manifests and attempt logs for the ten classes plus a clean run.
Deliverables: scripts/r6/stats/tests/planted_deviations/. Evidence: .autonomy/evidence/{mg_id}/deviation-selftest.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-126), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-126), preamble S5. Named tests (test-first): governance.r6_deviation_report, governance.r6_deviation_planted.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-126), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-126), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_deviation_report|governance\.r6_deviation_planted)"` gives Total Tests: 2. Run with `R6RX='^^(governance\.r6_deviation_report^|governance\.r6_deviation_planted)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-126), preamble S8.
```

<a id="r6-127"></a>

## R6-127 - Statistics library validation

- **Brief**: theme T23 (Statistical honesty tooling); Round 6 statistical honesty; kind build; cost offline; paper reasons C20-R3, C13-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-002, R6-121, R6-122, R6-123, R6-124, R6-125, R6-126
- **Tests (3)**: `governance.r6_stats_reference_values`, `governance.r6_stats_cluster_bootstrap_sim`, `governance.r6_runner_refuses_unvalidated_method`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-127) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Statistics library validation.
Why: theme T23 (Statistical honesty tooling); moves paper reasons C20-R3, C13-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: no Round 6 number is computed by a statistics function whose output was not checked against a reference, and clustered intervals are used only at cluster counts where they keep their coverage (C20-R3, C13-R4). Basis: Efron 1987, doi:10.1080/01621459.1987.10478410; DiCiccio and Efron 1996, doi:10.1214/ss/1032280214; Newcombe 1998, doi:10.1002/(SICI)1097-0258(19980430)17:8<873::AID-SIM779>3.0.CO;2-I; Newcombe 1998, doi:10.1002/(SICI)1097-0258(19981130)17:22<2635::AID-SIM954>3.0.CO;2-C; Faul et al. 2007, doi:10.3758/BF03193146.
Acceptance scenarios: Every VALIDATED_METHODS id passes its reference test within tolerance (closed-form values within 1e-6, simulated power within 0.01); the ids in validated_methods.json equal the VALIDATED_METHODS list exactly (a test compares the two sets); the cluster-bootstrap simulation reports coverage with Monte Carlo SE per (k, ICC) cell and writes the smallest validated k; validated_methods.json is generated, never hand-edited; a planted entry using an unlisted method id is refused as `not_run: method_not_validated`, and a planted miscalibrated method (case-level Wilson on the D4 shape) is flagged; tests named here pass.
Failure that must be detectable: A method fails its reference test and is still used, the runner accepts an unvalidated method, or the cluster bootstrap is used below its validated cluster count. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-127), preamble S2. Record these answers; ask nothing.
Q1: Is this an experiment? A: No: it validates tooling; no preregistered entry, no outcome word; it is a build feature whose tests fail the gate.
Q2: Runtime? A: Reference tests run in seconds; the cluster-bootstrap simulation is about 16 cells x 1,000 replications x 999 resamples, a few core-hours at 4 workers, run once and cached by input hash.
Q3: What if a method fails? A: It is not listed as validated; entries using it switch to their pre-declared fallback, recorded as a deviation; no method is chosen after the data are seen.
Q4: C++ paired_stats.h in scope? A: Only through R6-002's parity check (governance.r6_stats_parity); this feature validates the Python package the runner uses.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-127), preamble S3. Design: Validate the one statistics package (scripts/r6/stats/) before any confirmatory analysis uses it, as a build feature with no experiment entry (lead decision D4: the former calibration entry is reshaped; simulating the coverage of textbook methods adds no evidence). The method list is exactly the VALIDATED_METHODS ids of the Round 6 tables, which every entry's machine-readable `methods` and `fallback` fields draw from (review 3 F4): `exact_mcnemar`, `exact_binomial`, `sign_test`, `wilcoxon_signed_rank_exact`, `hodges_lehmann`, `percentile_bootstrap_ci`, `cluster_bootstrap_ci`, `cluster_mean_t`, `holm`, `bh_fdr`, `wilson_ci`, `rule_of_three`, `spearman`, `kendall_tau_b`, `tost`, `mann_whitney_auc`, `permutation_test`, `fisher_exact`, `icc_oneway`, `cohen_kappa`. (1) Unit tests against reference values for each of these ids (one reference test file per id), plus the R6-121 power calculator and the R6-125 specification-curve labels; functions the package also contains that are not in this list (BCa, Newcombe intervals, Fisher-z TOST, the participation ratio) are not validated, and the runner refuses them as an entry method; reference values come from published worked examples or from a separate closed-form enumeration script committed beside them, never typed in by hand. (2) One simulation, the only open question of Round 5 (D4: Wilson over 80 cases in 8 clusters): coverage of the cluster bootstrap (R6-124) for a proportion and a paired location shift with k = 8, 12, 16 and 24 clusters, ICC 0.1 and 0.3, 1,000 replications x 999 resamples, seed 20261203, at most 4 worker processes. (3) The result is scripts/r6/stats/validated_methods.json, written by this feature: exactly one row per VALIDATED_METHODS id (no other id), with its reference-test status and, for the cluster bootstrap, the smallest cluster count at which coverage is at least 0.93. The R6-002 runner reads this file and refuses any analysis whose entry `methods` or `fallback` names an id that is absent from the file or not passed (`not_run: method_not_validated`, method named), any statistics call outside the listed ids, and a cluster bootstrap below its validated cluster count; every entry names its pre-declared fallback id (or `descriptive`), used only if its first choice fails validation, so no method is chosen after data are seen. The R6-002 runner's former calibration-file reference is replaced by this file (edge kept: R6-127 precedes the experiment features that list methods). Python 3 standard library only, run with `python -I` (no numpy, no third-party package); no C++ or CMake change except ctest registration lines; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; scripts reach the product only through the shipped studio CLI and the R6-002 runner, never by linking or importing product code; at most 4 helper processes at once; statistics come only from the one package scripts/r6/stats/ created by R6-002 (no second Holm, BH, Wilcoxon or bootstrap), imported after an explicit sys.path insert because `python -I` leaves the script directory off sys.path. Pure functions over JSON tables; no CLI call, no file outside the feature's own paths is written; random draws use `random.Random(20261203)` passed explicitly, never the global generator.
Files: scripts/r6/stats/validate/, scripts/r6/stats/validated_methods.json, scripts/r6/stats/tests/test_reference_values.py, scripts/r6/stats/tests/sim_cluster_bootstrap.py. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Published worked examples and closed-form enumeration tables for the reference tests; simulated clustered data with known truth (seed 20261203) for the one coverage simulation; planted entries for the refusal test.
Deliverables: scripts/r6/stats/validated_methods.json. Evidence: .autonomy/evidence/{mg_id}/stats-validation.json, .autonomy/evidence/{mg_id}/cluster-bootstrap-coverage.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-127), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-127), preamble S5. Named tests (test-first): governance.r6_stats_reference_values, governance.r6_stats_cluster_bootstrap_sim, governance.r6_runner_refuses_unvalidated_method.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-127), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-127), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_stats_reference_values|governance\.r6_stats_cluster_bootstrap_sim|governance\.r6_runner_refuses_unvalidated_method)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_stats_reference_values^|governance\.r6_stats_cluster_bootstrap_sim^|governance\.r6_runner_refuses_unvalidated_method)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-127), preamble S8.
```

<a id="r6-128"></a>

## R6-128 - E39 specification curve over the final confirmatory primaries

- **Brief**: theme T23 (Statistical honesty tooling); Round 6 statistical honesty; kind experiment; cost offline; paper reasons C20-R3, C14-R4, C13-R4, C13-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-020, R6-021, R6-026, R6-031, R6-051, R6-052, R6-053, R6-054, R6-055, R6-061, R6-097, R6-104, R6-105, R6-123, R6-125, R6-127, R6-148, R6-163, R6-175, R6-180, R6-223, R6-226, R6-230
- **Tests (1)**: `research.r6_e39`
- **Experiment**: E39 (experiments-r6.md#e39, entry sha256 `2c3e9263970432eb6476d8353506caacf69841f4ca47309661eb78619397d7c5`); weight census; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-128) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E39 specification curve over the final confirmatory primaries.
Why: theme T23 (Statistical honesty tooling); moves paper reasons C20-R3, C14-R4, C13-R4, C13-R2 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E39: How much do the final confirmatory primaries of Round 6 depend on defensible analysis choices that were not the preregistered ones? Descriptive. The feature runs the preregistered entry E39 (experiments-r6.md#e39, entry sha256 `2c3e9263970432eb6476d8353506caacf69841f4ca47309661eb78619397d7c5`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded (including null or contrary) with manifest.
Failure that must be detectable: See E39 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-128), preamble S2. Record these answers; ask nothing.
Q1: New runs? A: None: only re-analysis of stored raw data; a missing raw file makes that primary `not_run` in E39.
Q2: Which primaries? A: Exactly the primaries listed in the frozen R6-123 registry's claim-reason families (the final family table); the list is read from the registry, never chosen after results are seen.
Q3: Why only the confirmatory primaries? A: A multiverse over censuses is meaningless and over every entry multiplies analyses; the specification curve is kept for the inferential primaries the paper leads with (D4).
Q4: Does a fragile label change the entry's outcome? A: No: the frozen outcome and R6-090's Holm adjustment stand; the label is reported beside them and never adds a p-value to any family.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-128), preamble S3. Design: Run E39 after the R6-230 evidence build and after every experiment feature whose entry has a claim family has recorded its registered run: descriptive specification curves for the final confirmatory primaries, that is every primary in a claim-reason family of the frozen R6-123 registry, over the analysis choices frozen in E39, from stored raw data only; reanalysis, census, check and by_construction entries are not included; weight census (descriptive), no family, no p-value, moves no claim reason. Architecture: the R6-002 runner reads the frozen entry E39 (hash-checked) and drives only scripts/r6/stats/multiverse.py over stored raw data of the final confirmatory primaries listed in the R6-123 registry (hash-checked against their manifests); no product binary is run; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e39/ and writes results to docs/lab/round6/results/E-39/ with manifest, attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the one stats package. Tests: research.r6_e39 first runs the runner self-check and a dry run on planted robust and fragile tables (labels must come out robust and fragile), then the registered run.
Files: tests/r6/e39/, docs/lab/round6/results/E-39/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Stored raw data of every final confirmatory primary under docs/lab/round6/results/ (hash-checked against their manifests, each produced on the R6-230 evidence build).
Registered analysis: from E39 (experiments-r6.md#e39, entry sha256 `2c3e9263970432eb6476d8353506caacf69841f4ca47309661eb78619397d7c5`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-39/result.md, docs/lab/round6/results/E-39/curves/, docs/lab/round6/results/E-39/manifest.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-128), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-128), preamble S5. Named tests (test-first): research.r6_e39.
Experiment order: freeze check of E39, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-128), preamble S6. Compare plan.md `Registered analysis` with E39.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-128), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e39)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e39)'`.
Experiment: `python -I scripts/r6/run_experiment.py E39` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-128), preamble S8. Report the outcome of E39 with its quoted Back-to-the-paper field.
```

<a id="r6-136"></a>

## R6-136 - Metamorphic relation library

- **Brief**: theme T24 (Metamorphic and property-based robustness); Round 6 metamorphic robustness; kind build; cost offline; paper reasons C13-R1, C20-R2, C03-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (2)**: `core.r6_metamorphic_transforms`, `core.r6_metamorphic_inverse`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-136) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Metamorphic relation library.
Why: theme T24 (Metamorphic and property-based robustness); moves paper reasons C13-R1, C20-R2, C03-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: every metamorphic relation used in Round 6 is one named, inverse-checked transform with a declared expectation (C13-R1, C20-R2). Basis: Chen et al. 2018, doi:10.1145/3143561; Segura et al. 2016, doi:10.1109/TSE.2016.2532875.
Acceptance scenarios: Every relation round-trips through its inverse to a byte-identical SMF on the R6-004 songs; drum channel 10 is never remapped; enharmonic respelling of every MGL note and chord spelling compiles to the same SMF in the engine-free case; tests named here pass.
Failure that must be detectable: A transform fails its own inverse round trip, or changes anything other than what it declares. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-136), preamble S2. Record these answers; ask nothing.
Q1: Which transposition range? A: +/-1..11 semitones; notes leaving MIDI 0..127 make the case `inapplicable`, counted, never clamped silently.
Q2: Sub-beat time shift? A: Declared `known-change` for metre-position metrics and `invariant` for pitch-only metrics; whole-bar shifts are `invariant` for bar-relative metrics.
Q3: Tempo scaling grid? A: x0.5, x0.75, x1.5, x2 on the tempo map only; tick positions unchanged.
Q4: Enharmonic respelling where? A: MGL level (note names and chord symbols) because Composition stores MIDI numbers; the Composition-level case is the identity.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-136), preamble S3. Design: A Qt-free library of score transforms with declared expectations: transposition (+/-1..11 semitones), tempo scaling (x0.5..x2), time shift (whole bars and sub-beat offsets), track reorder, MIDI channel remap (drum channel 10 held fixed), enharmonic respelling (MGL note and chord spellings) and section reorder (MGL SECTION order). Each relation has a typed transform on Composition (and, for spelling and section order, on the MGL document), an inverse where one exists, and an expectation kind per component class: `invariant` (value unchanged within tolerance), `equivariant` (output moves by the stated map, e.g. pitch +k, seconds x1/s, per-track values permuted), `known-change` (direction stated) or `undeclared` (no claim). mg_core analysis module (Qt-free, no network): pure functions over core::Composition and mgl::Document; uses mgl::transposeHarmony (src/mgl/harmony.cpp) where it applies. Header under include/midigenesis/analysis.
Files: src/analysis/metamorphic_relations.cpp, include/midigenesis/analysis/metamorphic_relations.h. Boundary (P2): mg_core (Qt-free): analysis.
Data and fixtures: R6-004 MGL songs plus small constructed scores in tests/r6/metamorphic/fixtures/ (written for the project).
Assumptions (to plan.md `Assumptions`): Section reorder scope? Permutations of SECTION blocks in MGL that keep the first section first; section-local values must permute, song-level recurrence metrics are `undeclared` unless the card says otherwise.
Deliverables: docs/lab/round6/contracts/metamorphic-relations.md. Evidence: core.r6_metamorphic_transforms log.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-136), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-136), preamble S5. Named tests (test-first): core.r6_metamorphic_transforms, core.r6_metamorphic_inverse.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-136), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-136), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_metamorphic_transforms|core\.r6_metamorphic_inverse)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_metamorphic_transforms^|core\.r6_metamorphic_inverse)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-136), preamble S8.
```

<a id="r6-137"></a>

## R6-137 - Property-based harness with seeded generation and shrinking

- **Brief**: theme T24 (Metamorphic and property-based robustness); Round 6 metamorphic robustness; kind build; cost offline; paper reasons C20-R3, C13-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-136
- **Tests (3)**: `core.r6_property_harness`, `core.r6_property_shrink`, `core.r6_property_planted_bug`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-137) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Property-based harness with seeded generation and shrinking.
Why: theme T24 (Metamorphic and property-based robustness); moves paper reasons C20-R3, C13-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: any relation violation is found by seeded search and reported as a minimal, replayable counterexample, and a clean run states what violation rate it could have detected (C20-R3). Basis: Claessen & Hughes 2000, doi:10.1145/351240.351266; MacIver et al. 2019, doi:10.21105/joss.01891.
Acceptance scenarios: A planted bug (a metric that reads absolute pitch while declared transposition-invariant) is found within 200 cases and shrunk to at most 4 notes; a correct metric passes 1,000 cases; same seed gives the same cases and the same counterexample byte for byte.
Failure that must be detectable: The planted bug is not found, or the shrunk case does not reproduce the failure. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-137), preamble S2. Record these answers; ask nothing.
Q1: C++ or Python? A: C++ in mg_core so the shrinker can call metrics and engines in process; Python only reads the JSON it writes.
Q2: Shrinking strategy? A: Greedy delta-debugging passes in fixed order (tracks, sections, bars, notes, durations, values toward simple ones) until a fixpoint; at most 2,000 shrink steps, recorded.
Q3: Floating-point tolerance? A: Per metric from its card (default absolute 1e-9 for `invariant`); stated in each report row.
Q4: Default case count? A: 1,000 per relation and component class in ctest; E41 sets its own count in the frozen entry.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-137), preamble S3. Design: Seeded random score generator (tracks, metre, tempo map, notes, drums, sections) with size control, a relation runner that applies a transform to generated or fixture inputs and compares the declared expectation, and an integrated shrinker that reduces any failing case (drop tracks, bars, notes; shorten durations; lower size) to a minimal counterexample saved as MGL plus SMF with its seed; every run reports cases tried, inapplicable cases and the violation rate the run could detect (rule of three upper bound when none are found). Architecture: a Qt-free mg_core analysis module (metamorphic_harness.h/.cpp) with a seeded score generator (splitmix64 per case, no wall-clock dependence), a relation runner and an integrated shrinker that writes minimal counterexamples through the existing SMF and MGL writers. Qt-free boundary: mg_core only, no Qt or network include. Tests: core.r6_property_harness, core.r6_property_shrink and core.r6_property_planted_bug run in the core-only preset; a planted bug must be found and shrunk to a stated minimal size.
Files: src/analysis/metamorphic_harness.cpp, include/midigenesis/analysis/metamorphic_harness.h, tests/r6/metamorphic/harness/. Boundary (P2): mg_core (Qt-free): analysis.
Data and fixtures: Generated scores from seeds of the 20261203 family; planted-bug metric lives in the test only.
Deliverables: the files above. Evidence: tests/r6/metamorphic/harness/counterexamples/ (planted-bug sample), core.r6_property_harness log.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-137), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-137), preamble S5. Named tests (test-first): core.r6_property_harness, core.r6_property_shrink, core.r6_property_planted_bug.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-137), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-137), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_property_harness|core\.r6_property_shrink|core\.r6_property_planted_bug)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_property_harness^|core\.r6_property_shrink^|core\.r6_property_planted_bug)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-137), preamble S8.
```

<a id="r6-138"></a>

## R6-138 - Relation declarations for every registered metric

- **Brief**: theme T24 (Metamorphic and property-based robustness); Round 6 metamorphic robustness; kind build; cost offline; paper reasons C13-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-136, R6-006
- **Tests (1)**: `core.r6_metric_relation_declarations`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-138) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Relation declarations for every registered metric.
Why: theme T24 (Metamorphic and property-based robustness); moves paper reasons C13-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: every metric states what should happen to it under each transform before any test runs (C13-R1). Basis: Chen et al. 2018, doi:10.1145/3143561; Segura et al. 2016, doi:10.1109/TSE.2016.2532875.
Acceptance scenarios: Every registry id has a declaration row for every relation (count equals registry size x relation count); a declaration referencing an unknown id fails; at least the 5 MG-287 metrics carry the tempo and velocity expectations MG-287 already tested.
Failure that must be detectable: A metric lacks a declaration, or a declaration is changed after an E41 run without a deviation entry. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-138), preamble S2. Record these answers; ask nothing.
Q1: Who writes declarations? A: The feature agent from formula, units and scope; doubtful cases are `undeclared` with the doubt written down.
Q2: Freeze? A: The generated table's sha256 is part of the E41 entry; later edits need a deviation entry.
Q3: Overlap with R6-006? A: R6-006 holds construct and evidence status; this adds relation expectations, keyed by the same id, as a field of the same MetricCard struct, shown by the one card command `studio metrics card`.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-138), preamble S3. Design: Extend the one MetricCard struct of R6-006 (include/midigenesis/analysis/metric_registry.h; no separate metric_cards.h, review finding N11) with a relation-expectation field and fill it from a data file (src/analysis/metric_relations_data.cpp, one row per metric and relation): for each registered metric (about 110) declare its expected behaviour under each relation of R6-136 (invariant / equivariant with map / known-change with direction / undeclared) with a one-line reason derived from the metric's formula, units and scope in the registry; `undeclared` is allowed and counted, never guessed. Architecture: a relation-expectation field on the R6-006 MetricCard struct plus one data translation unit (src/analysis/metric_relations_data.cpp) in mg_core, keyed by registry id; no new header and no second metadata table. Qt-free boundary: mg_core only, no Qt or network include. Tests: core.r6_metric_relation_declarations runs in the core-only preset and checks the row count, unknown ids and the MG-287 rows; a `python -I` script regenerates docs/lab/round6/metric-relations.md from `studio metrics card --all --json` and a governance check fails when it is stale.
Files: include/midigenesis/analysis/metric_registry.h, src/analysis/metric_registry.cpp, src/analysis/metric_relations_data.cpp. Boundary (P2): mg_core (Qt-free): analysis.
Data and fixtures: Metric registry (src/analysis/metric_registry.cpp) and MG-287 results.
Deliverables: the files above. Evidence: docs/lab/round6/metric-relations.md generated table.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-138), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-138), preamble S5. Named tests (test-first): core.r6_metric_relation_declarations.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-138), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-138), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_metric_relation_declarations)"` gives Total Tests: 1. Run with `R6RX='^^(core\.r6_metric_relation_declarations)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-138), preamble S8.
```

<a id="r6-139"></a>

## R6-139 - Validity studio commands: metamorphic, levels and matrix

- **Brief**: theme T24 (Metamorphic and property-based robustness); Round 6 metamorphic robustness; kind build; cost offline; paper reasons C13-R1, C03-R3, C20-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-137, R6-138, R6-145, R6-061
- **Tests (3)**: `cli.r6_validity_metamorphic`, `cli.r6_validity_outcomes`, `cli.r6_validity_batch`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-139) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Validity studio commands: metamorphic, levels and matrix.
Why: theme T24 (Metamorphic and property-based robustness); moves paper reasons C13-R1, C03-R3, C20-R2 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: every validity action an experiment uses is reachable from the one studio CLI with JSON in and out (C03-R3, C20-R2).
Acceptance scenarios: Each subcommand runs headless with fixed seeds and gives byte-identical JSON twice; the planted-bug build of R6-137 exits 0 with `outcome: violations` and the counterexample path; usage errors exit 2; no outbound connection is opened; tests named here pass.
Failure that must be detectable: Any E41, E43 or E44 step needs a test binary, GUI or non-studio command to run. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-139), preamble S2. Record these answers; ask nothing.
Q1: Subcommand of what? A: `midigenesis_ws studio validity ...`, one row in the R6-061 registration table; the studio catalog lists it without an edit.
Q2: Output schema? A: `midigenesis.validity.v1` inside the studio envelope, documented in docs/lab/round6/contracts/validity-cli.md.
Q3: Violations and exit codes? A: A completed run with violations exits 0 and says so in `result.outcome`; no command-specific exit codes.
Q4: Long runs? A: `--max-seconds` with `outcome: incomplete`, never a silent partial result.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-139), preamble S3. Design: `midigenesis_ws studio validity metamorphic|levels|matrix` registered in the R6-061 command table (one command table, review finding 2; the file name follows the studio_*.cpp collection rule, finding 3): JSON in and out through the mg.studio.cli/1 envelope, outcomes mapped onto the R6-061 table with no command-specific codes (review finding 13): a completed check returns `result.outcome` pass|violations|incomplete and the ok code, a usage error the usage code, unreadable input the io code and unparsable input the parse code; `--seed`, `--cases`, `--relation`, `--component`, `--metrics`, batch mode through `studio run --script`, and a run manifest with the build identity (source commit, preset, compiler full version; binary sha256 informational); `levels` and `matrix` emit per-piece and per-song metric tables for the Python construct statistics. Metric cards are not part of this feature: they are shown by the one card command `studio metrics card` (the one card command), which R6-147 extends with result fields, so R6-139 and R6-147 do not reference each other. Architecture: one handler file src/cli/studio_validity.cpp in mg_studio_cli registers `studio validity metamorphic|levels|matrix` in the R6-061 table and calls the Qt-free R6-137 harness, the R6-145 level generator and the registry; outcomes go to `result.outcome` under the one exit-code table. Qt-free boundary: mg_studio_cli links only mg_core and mg_mcp, no Qt and no network. Tests: cli.r6_validity_metamorphic (golden JSON, byte-identical twice), cli.r6_validity_outcomes (planted bug gives exit 0 with `violations`) and cli.r6_validity_batch.
Files: src/cli/studio_validity.cpp, tests/r6/metamorphic/cli/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: R6-004 songs and generated scores.
Deliverables: docs/lab/round6/contracts/validity-cli.md. Evidence: cli.r6_validity_metamorphic golden JSON.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-139), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-139), preamble S5. Named tests (test-first): cli.r6_validity_metamorphic, cli.r6_validity_outcomes, cli.r6_validity_batch.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-139), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-139), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_validity_metamorphic|cli\.r6_validity_outcomes|cli\.r6_validity_batch)"` gives Total Tests: 3. Run with `R6RX='^^(cli\.r6_validity_metamorphic^|cli\.r6_validity_outcomes^|cli\.r6_validity_batch)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-139), preamble S8.
```

<a id="r6-140"></a>

## R6-140 - Engine, analyzer and export metamorphic suite

- **Brief**: theme T24 (Metamorphic and property-based robustness); Round 6 metamorphic robustness; kind build; cost offline; paper reasons C03-R1, C15-R4, C16-R3, C20-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-137
- **Tests (3)**: `core.r6_mt_engines`, `core.r6_mt_analyzers`, `core.r6_mt_export`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-140) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Engine, analyzer and export metamorphic suite.
Why: theme T24 (Metamorphic and property-based robustness); moves paper reasons C03-R1, C15-R4, C16-R3, C20-R2 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: engines and analyzers carry measured relation verdicts, so rules held by construction are tested under transforms (C03-R1, C15-R4). Basis: Chen et al. 2018, doi:10.1145/3143561; Segura et al. 2016, doi:10.1109/TSE.2016.2532875.
Acceptance scenarios: Each engine and analyzer in the catalog has a recorded verdict per relation (holds / fails with counterexample / not declared); no verdict is missing; failing cases are recorded, not hidden, and the suite passes on the recorded list.
Failure that must be detectable: A component listed as equivariant has a counterexample, or a component has no verdict. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-140), preamble S2. Record these answers; ask nothing.
Q1: Engine equivariance expected everywhere? A: No: engines may legitimately use key-dependent voicing tables; those are declared `not equivariant` with the reason, not counted as failures.
Q2: Velocity relation? A: Velocity scaling is covered as a known-change for expressive metrics (C16-R3); renderer effects are out of scope.
Q3: Failing verdict policy? A: Recorded in verdicts.json with the shrunk counterexample; a product fix is a separate bug, not part of this feature.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-140), preamble S3. Design: ctest suites applying the R6-136 relations to components, not only metrics: key-relative engines are transposition-equivariant for the same seed (generate in D equals generate in C transposed) or are listed as not equivariant; REGISTER and range constraints still hold after transposition; analyzers (key estimate, chord labels, section boundaries, motif finder) are equivariant under transposition and time shift; SMF export and import are invariant under channel remap and track reorder up to the declared permutation; MGL respelling and section reorder compile to the declared result. Architecture: ctest suites under tests/r6/metamorphic/engines/ and analyzers/ apply the R6-136 relations to engines, analyzers and SMF/MGL export through the R6-137 harness and write verdicts.json per component. Qt-free boundary: tests only against mg_core, no product source change, so the core-only build runs them. Tests: core.r6_mt_engines, core.r6_mt_analyzers and core.r6_mt_export pass on the recorded verdict list and fail on any missing verdict.
Files: tests/r6/metamorphic/engines/, tests/r6/metamorphic/analyzers/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Engine catalog fixtures and R6-004 songs; generated scores from R6-137.
Deliverables: tests/r6/metamorphic/engines/verdicts.json, tests/r6/metamorphic/analyzers/verdicts.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-140), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-140), preamble S5. Named tests (test-first): core.r6_mt_engines, core.r6_mt_analyzers, core.r6_mt_export.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-140), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-140), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_mt_engines|core\.r6_mt_analyzers|core\.r6_mt_export)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_mt_engines^|core\.r6_mt_analyzers^|core\.r6_mt_export)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-140), preamble S8.
```

<a id="r6-141"></a>

## R6-141 - Deterministic brief paraphrase templates

- **Brief**: theme T24 (Metamorphic and property-based robustness); Round 6 metamorphic robustness; kind build; cost offline; paper reasons C01-R1, C01-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-004
- **Tests (3)**: `governance.r6_paraphrase_set`, `governance.r6_paraphrase_targets`, `governance.r6_paraphrase_typology`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-141) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Deterministic brief paraphrase templates.
Why: theme T24 (Metamorphic and property-based robustness); moves paper reasons C01-R1, C01-R3 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: brief robustness is tested on meaning-preserving paraphrases produced without a model, so the relation `same explicit targets` holds by construction, and whose classes come from a published typology rather than from the parser's known forms (C01-R3). Basis: Chen et al. 2018, doi:10.1145/3143561; Segura et al. 2016, doi:10.1109/TSE.2016.2532875; Bhagat & Hovy 2013, doi:10.1162/coli_a_00166.
Acceptance scenarios: 10 paraphrases per brief (240), byte-identical on regeneration; every paraphrase's sidecar targets equal the original's; no paraphrase drops or adds an explicit constraint (checked by a template-level audit); every template carries exactly one Bhagat-Hovy class tag from the frozen class list and the README lists every excluded class with its reason (governance.r6_paraphrase_typology); the manifest hash is committed before any feature that invokes the parser merges.
Failure that must be detectable: A paraphrase changes a target, a template has no typology class, or regeneration differs. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-141), preamble S2. Record these answers; ask nothing.
Q1: Why no LLM paraphrases? A: They are not reproducible and cost money; templates make the relation hold by construction.
Q2: How many templates per paraphrase? A: 1 to 3, chosen by seed from the 20261203 family; the combination is recorded per file.
Q3: Locale? A: English only; numbers in words up to two hundred.
Q4: Why a published typology? A: Templates written by someone who has read the parser would test the forms the parser already handles; drawing the classes from Bhagat and Hovy 2013 and freezing them before the parser is read keeps the paraphrases independent of the implementation (review finding 8).
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-141), preamble S3. Design: Generate paraphrases of the 24 R6-004 briefs with deterministic templates (no LLM) whose classes are taken from a published paraphrase typology, not enumerated ad hoc: the quasi-paraphrase classes of Bhagat and Hovy 2013 (Computational Linguistics 39(3), doi:10.1162/coli_a_00166). Only meaning-preserving classes that cannot change an explicit target are used (narrowed by lead decision D4 to strictly meaning-preserving classes), each template tagged with its class: synonym substitution (genre, mood and section words; key spellings "F sharp minor", "F#m"; metre "3/4", "three-four"), function-word variation and filler insertion, change of voice, verb/noun conversion, clause and constraint reorder, and numeral spelling ("120 bpm", "tempo 120", "one hundred twenty"); classes that can drop, change or blur a target, or need inference to recover it (repetition/ellipsis, unit conversion such as bars vs minutes, antonym, general/specific, approximate numbers, metaphor, external knowledge such as "waltz time") are excluded and listed with the reason in the README. Each paraphrase keeps the brief's JSON sidecar targets and records the templates and classes applied. Freeze before the parser is read: the template tables are written from the typology and the R6-004 sidecar fields only (the feature brief excludes src/ai/ and every parser source), and the set's sha256 manifest is committed by this feature, which precedes R6-142, the first feature that runs the parser; E42 freezes that hash. Architecture: a `python -I` standard-library generator (scripts/r6/validity/paraphrase.py) applies template tables tagged with Bhagat-Hovy paraphrase classes to the R6-004 briefs and writes 240 paraphrases with a sha256 manifest under tests/r6/metamorphic/briefs/. Qt-free boundary: no C++ or CMake beyond the governance ctest registration, and the feature reads no parser source. Tests: governance.r6_paraphrase_set (byte-identical regeneration), governance.r6_paraphrase_targets (sidecar targets equal) and governance.r6_paraphrase_typology (one class tag per template, excluded classes listed).
Files: scripts/r6/validity/paraphrase.py, tests/r6/metamorphic/briefs/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-004 briefs and their JSON sidecars; template tables derived from the Bhagat-Hovy class list.
Deliverables: tests/r6/metamorphic/briefs/manifest.json, tests/r6/metamorphic/briefs/README.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-141), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-141), preamble S5. Named tests (test-first): governance.r6_paraphrase_set, governance.r6_paraphrase_targets, governance.r6_paraphrase_typology.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-141), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-141), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_paraphrase_set|governance\.r6_paraphrase_targets|governance\.r6_paraphrase_typology)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_paraphrase_set^|governance\.r6_paraphrase_targets^|governance\.r6_paraphrase_typology)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-141), preamble S8.
```

<a id="r6-142"></a>

## R6-142 - Brief-perturbation robustness harness on the plan path

- **Brief**: theme T24 (Metamorphic and property-based robustness); Round 6 metamorphic robustness; kind build; cost offline; paper reasons C01-R1, C01-R3, C03-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-141, R6-032, R6-061, R6-063, R6-064
- **Tests (2)**: `cli.r6_brief_robustness`, `governance.r6_brief_robustness_selftest`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-142) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Brief-perturbation robustness harness on the plan path.
Why: theme T24 (Metamorphic and property-based robustness); moves paper reasons C01-R1, C01-R3, C03-R3 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: the plan step's extraction of explicit brief targets is measured under meaning-preserving paraphrase, including silent defaults (C01-R1, C01-R3).
Acceptance scenarios: A planted parser defect (one template's tempo form ignored) is reported as a tempo flip on exactly the affected paraphrases; every run labels mock results as `mock`, never as model results; zero outbound connections.
Failure that must be detectable: A planted flip is missed, or a mock result is reported without its label. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-142), preamble S2. Record these answers; ask nothing.
Q1: Replay arm? A: None: no stored plan responses exist for these briefs; recorded LLM plans are studied by the A10 block on their own prompts.
Q2: Live models? A: Optional extension (not part of pass; needs a new owner cap): the same harness against a pinned paid or local model.
Q3: Field comparison? A: Exact for tempo, metre and section count; key by pitch class and mode; length within one bar; genre by catalog id.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-142), preamble S3. Design: Run original and paraphrased briefs through every plan path an experiment can reach headless, all through `midigenesis_ws studio song create --until plan` (R6-064): the offline prose parser (`compilePrompt` / `planFromConstraints`, src/ai/ai.cpp; default offline provider) as the measured path, and the mock provider (`--provider mock:<script>`, R6-032) with authored replies as a labelled pipeline check only (no replay arm: no stored plan responses exist for the R6-004 briefs, lead decision D4); compare the extracted explicit fields (tempo, metre, key, length, section count and names, genre) per pair and report field flips, silent defaults (a field filled by a fallback instead of the brief) and parse failures. Architecture: a `python -I` driver (scripts/r6/validity/brief_robustness.py, explicit sys.path insert for scripts/r6/) sends each original and paraphrased brief through `midigenesis_ws studio song create --until plan` on the offline and mock providers and compares the extracted fields. Qt-free boundary: only studio commands from the R6-061 table with JSON in and out; mg_core untouched, no network. Tests: governance.r6_brief_robustness_selftest plants a parser defect and must report exactly the affected flips; cli.r6_brief_robustness checks the label `mock` on every mock result.
Files: scripts/r6/validity/brief_robustness.py, tests/r6/metamorphic/plan_path/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-141 paraphrase set; R6-032 authored mock replies.
Deliverables: tests/r6/metamorphic/plan_path/selftest.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-142), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-142), preamble S5. Named tests (test-first): cli.r6_brief_robustness, governance.r6_brief_robustness_selftest.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-142), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-142), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_brief_robustness|governance\.r6_brief_robustness_selftest)"` gives Total Tests: 2. Run with `R6RX='^^(cli\.r6_brief_robustness^|governance\.r6_brief_robustness_selftest)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-142), preamble S8.
```

<a id="r6-143"></a>

## R6-143 - E41 metamorphic census of metrics, engines and analyzers

- **Brief**: theme T24 (Metamorphic and property-based robustness); Round 6 metamorphic robustness; kind experiment; cost offline; paper reasons C13-R1, C20-R2, C20-R3, C03-R1, C15-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-139, R6-140, R6-230, R6-127
- **Tests (1)**: `research.r6_e41`
- **Experiment**: E41 (experiments-r6.md#e41, entry sha256 `d9f352edd19cf3f053d830664e5606ef4f65eaa664e234691b22253f5b91c6e2`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-143) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E41 metamorphic census of metrics, engines and analyzers.
Why: theme T24 (Metamorphic and property-based robustness); moves paper reasons C13-R1, C20-R2, C20-R3, C03-R1, C15-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E41: Do registered metrics, catalog engines and analyzers obey their declared metamorphic relations (transposition (+/-1..11 semitones), tempo scaling (x0.5..x2), time shift (whole bars and sub-beat offsets), track reorder, MIDI channel remap (drum channel 10 held fixed), enharmonic respelling (MGL note and chord spellings) and section reorder (MGL SECTION order))? The feature runs the preregistered entry E41 (experiments-r6.md#e41, entry sha256 `d9f352edd19cf3f053d830664e5606ef4f65eaa664e234691b22253f5b91c6e2`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E41 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-143), preamble S2. Record these answers; ask nothing.
Q1: Tolerance changes after seeing data? A: No; tolerances are frozen in the R6-138 table hashed into the entry.
Q2: Inapplicable cases? A: Counted per relation (e.g. transposition out of MIDI range), never treated as passes.
Q3: Violations found? A: Reported with shrunk counterexamples as the result; product fixes are separate bugs and never re-run into this entry.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-143), preamble S3. Design: Run E41: every declared relation over every registered metric and catalog engine/analyzer on the frozen set plus generated cases, via `midigenesis_ws studio validity metamorphic`. Architecture: the R6-002 runner reads the frozen entry E41 (hash-checked) and drives only `midigenesis_ws studio` commands from the R6-061 table, with JSON in and out (`studio validity metamorphic`) with the frozen R6-138 declarations; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e41/ and writes results to docs/lab/round6/results/E-41/ with manifest, attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the one stats package, and every product action goes through the shipped Release binaries named in the manifest. Tests: research.r6_e41 first runs the runner self-check and a dry run on a two-unit subset with the mock provider (manifest complete, outcome field present), then the full registered run; the identity transform must give 0 violations and the negative-control relation must be flagged.
Files: tests/r6/e41/, docs/lab/round6/results/E-41/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); generated scores from R6-137 seeds.
Registered analysis: from E41 (experiments-r6.md#e41, entry sha256 `d9f352edd19cf3f053d830664e5606ef4f65eaa664e234691b22253f5b91c6e2`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-41/result.md, docs/lab/round6/results/E-41/counterexamples/.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-143), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-143), preamble S5. Named tests (test-first): research.r6_e41.
Experiment order: freeze check of E41, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-143), preamble S6. Compare plan.md `Registered analysis` with E41.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-143), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e41)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e41)'`.
Experiment: `python -I scripts/r6/run_experiment.py E41` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-143), preamble S8. Report the outcome of E41 with its quoted Back-to-the-paper field.
```

<a id="r6-144"></a>

## R6-144 - E42 brief-paraphrase robustness of the offline parser

- **Brief**: theme T24 (Metamorphic and property-based robustness); Round 6 metamorphic robustness; kind experiment; cost offline; paper reasons C01-R1, C01-R3, C03-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-142, R6-230, R6-127
- **Tests (1)**: `research.r6_e42`
- **Experiment**: E42 (experiments-r6.md#e42, entry sha256 `ec2514800f519ce6d5fe0de678e59dc252a4f4d3a96f6d1a9ac170be0405d9aa`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-144) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E42 brief-paraphrase robustness of the offline parser.
Why: theme T24 (Metamorphic and property-based robustness); moves paper reasons C01-R1, C01-R3, C03-R3 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E42: Does the offline plan path (the no-LLM parser baseline) extract the same explicit targets from strictly meaning-preserving paraphrases of a brief? The feature runs the preregistered entry E42 (experiments-r6.md#e42, entry sha256 `ec2514800f519ce6d5fe0de678e59dc252a4f4d3a96f6d1a9ac170be0405d9aa`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E42 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-144), preamble S2. Record these answers; ask nothing.
Q1: Paid or local arm? A: Optional extension (not part of pass; needs a new owner cap).
Q2: Mock arm meaning? A: Pipeline check only (authored replies); never reported as model robustness.
Q3: Why parser only? A: The parser is the no-LLM baseline the A10 block compares LLM plans with; its paraphrase robustness (and the genre misses of X2) explains part of that contrast (lead decision D4).
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-144), preamble S3. Design: Run E42: 24 briefs x 10 strictly meaning-preserving paraphrases on the offline parser (the measured path); the mock arm runs only as a labelled pipeline check. Architecture: the R6-002 runner reads the frozen entry E42 (hash-checked) and drives only `midigenesis_ws studio` commands from the R6-061 table, with JSON in and out (`studio song create --until plan`) on the frozen R6-141 paraphrase set; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e42/ and writes results to docs/lab/round6/results/E-42/ with manifest, attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the one stats package, and every product action goes through the shipped Release binaries named in the manifest. Tests: research.r6_e42 first runs the runner self-check and a dry run on a two-unit subset with the mock provider (manifest complete, outcome field present), then the full registered run.
Files: tests/r6/e42/, docs/lab/round6/results/E-42/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-004 briefs and the R6-141 paraphrase set.
Registered analysis: from E42 (experiments-r6.md#e42, entry sha256 `ec2514800f519ce6d5fe0de678e59dc252a4f4d3a96f6d1a9ac170be0405d9aa`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-42/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-144), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-144), preamble S5. Named tests (test-first): research.r6_e42.
Experiment order: freeze check of E42, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-144), preamble S6. Compare plan.md `Registered analysis` with E42.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-144), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e42)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e42)'`.
Experiment: `python -I scripts/r6/run_experiment.py E42` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-144), preamble S8. Report the outcome of E42 with its quoted Back-to-the-paper field.
```

<a id="r6-145"></a>

## R6-145 - Graded construct planting classes in the one planted-fixture generator (level set frozen by hash)

- **Brief**: theme T25 (Metric construct validity); Round 6 metric construct validity; kind build; cost offline; paper reasons C13-R1, C15-R3, C17-R2, C15-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001, R6-004, R6-018
- **Tests (3)**: `core.r6_construct_levels`, `core.r6_construct_levels_labels`, `governance.r6_construct_levels_frozen`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-145) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Graded construct planting classes in the one planted-fixture generator (level set frozen by hash).
Why: theme T25 (Metric construct validity); moves paper reasons C13-R1, C15-R3, C17-R2, C15-R2 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: sensitivity tests run on known groups and graded levels whose truth comes from construction by a frozen generator, not from a metric (C13-R1, C15-R3). Basis: Yang & Lerch 2020, doi:10.1007/s00521-018-3849-7; Basis: Campbell & Fiske 1959, doi:10.1037/h0046016; Cronbach & Meehl 1955, doi:10.1037/h0040957.
Acceptance scenarios: Each level is reproducible from (song, construct, level, seed); the planted quantity measured directly on the output equals its label (e.g. 40% planted gives 40% repeated bars); level 0 is byte-identical to the input; the committed manifest hash matches a regeneration; the generator source includes no metric header (checked).
Failure that must be detectable: A level's directly counted quantity differs from its label, the level set changes after its hash was frozen without a deviation entry, or the generator reads a metric. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-145), preamble S2. Record these answers; ask nothing.
Q1: Which constructs? A: Repetition, loop vs form, motif recurrence, pitch order, onset regularity, chord fit, register separation, dynamics, density; one planted quantity each.
Q2: Levels? A: 6 graded levels per construct, 0 = untouched; 3 seeds per level.
Q3: Relation to R6-018 planted transforms? A: Same library and label schema; R6-018's classes label detector targets (motif variants), these classes label metric constructs; the seeded-edit and seeded-fault features add their classes to the same library where they plant faults.
Q4: Who may change the level set later? A: Nobody silently: a change needs a new manifest hash and a deviation entry in E43.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-145), preamble S3. Design: Add construct planting classes to the single seeded planting library of R6-018 (src/analysis/transform_suite.cpp, one label schema; review lower-severity finding: one planted-fixture generator, reused rather than rebuilt) and generate labelled known groups and graded levels from the R6-004 songs, labels from construction: repetition level (0, 20, 40, 60, 80, 100% of bars replaced by repeats), loop vs form (one section looped vs the same material in an A-B-A' form), motif recurrence count (0..6 planted occurrences), and graded degradations (pitch-shuffle fraction, onset jitter in ticks, chord-mismatch fraction, register-collision count, velocity flattening, rhythmic density); the one-level `validity::degrade` of MG-287 becomes a preset of these classes rather than a second generator. The level set is generated once and its manifest sha256 is committed by this feature (review findings 8 and N15: the independence from metrics comes from the generator never reading or calling a metric implementation, labels being direct counts on the planted notes, and the hash freeze, not from batch order; other Round 6 features may change metric code before or after this one); the E43 entry freezes that hash for its main-set stratum and the runner refuses any other level set; levels of the sealed holdout songs are generated by the same library on the R6-230 evidence build after unsealing. Architecture: construct planting classes in a new mg_core file (src/analysis/transform_suite_constructs.cpp) added to the one R6-018 planting library and its label schema; labels are direct counts on planted notes, and the generated level set's manifest hash is committed by this feature. Qt-free boundary: mg_core only, pure transforms over Composition, no metric header, no Qt or network; reachable through `studio validity levels`. Tests: core.r6_construct_levels and core.r6_construct_levels_labels (label equals counted quantity, level 0 byte-identical) in the core-only preset; governance.r6_construct_levels_frozen checks the hash and that no metric header is included.
Files: src/analysis/transform_suite_constructs.cpp, src/analysis/transform_suite.cpp, tests/r6/metamorphic/levels/. Boundary (P2): mg_core (Qt-free): analysis.
Data and fixtures: R6-004 MGL songs; constructed variants only (no copied music).
Deliverables: tests/r6/metamorphic/levels/manifest.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-145), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-145), preamble S5. Named tests (test-first): core.r6_construct_levels, core.r6_construct_levels_labels, governance.r6_construct_levels_frozen.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-145), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-145), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_construct_levels|core\.r6_construct_levels_labels|governance\.r6_construct_levels_frozen)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_construct_levels^|core\.r6_construct_levels_labels^|governance\.r6_construct_levels_frozen)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-145), preamble S8.
```

<a id="r6-146"></a>

## R6-146 - Construct-validity statistics toolkit

- **Brief**: theme T25 (Metric construct validity); Round 6 metric construct validity; kind build; cost offline; paper reasons C13-R1, C14-R1, C13-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-002, R6-121, R6-124
- **Tests (2)**: `governance.r6_construct_stats`, `governance.r6_mtmm_stats`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-146) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Construct-validity statistics toolkit.
Why: theme T25 (Metric construct validity); moves paper reasons C13-R1, C14-R1, C13-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: construct validity and redundancy are computed by one tested, dependency-free toolkit on the shared statistics package (C13-R1, C14-R1). Basis: Campbell & Fiske 1959, doi:10.1037/h0046016; Cronbach & Meehl 1955, doi:10.1037/h0040957.
Acceptance scenarios: Every function matches hand-computed values on small tables in tests/r6/metamorphic/stats/; the Jacobi eigen solver reproduces known eigenvalues to 1e-9; a table of k identical metrics gives effective number 1 and k independent metrics give about k; no statistics function is defined twice across scripts/r6/ (checked).
Failure that must be detectable: Any statistic differs from its hand-computed value, or the toolkit re-implements a package function. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-146), preamble S2. Record these answers; ask nothing.
Q1: Reuse R6-002 stats? A: Yes: resampling, Holm and Spearman come from the package scripts/r6/stats/ (there is no scripts/r6/stats.py module); this adds only AUC, Cliff's delta, Jacobi eigenvalues, clustering and the MTMM summaries.
Q2: Imports under `python -I`? A: The scripts insert scripts/r6/ into sys.path explicitly before `from stats import ...`, because `-I` leaves the script directory out.
Q3: Unknown metric values? A: Pairwise deletion with the count per pair reported; a metric unknown on more than 20% of songs is excluded from the matrix and listed.
Q4: Correlation type? A: Spearman throughout (metrics have mixed scales); Pearson reported only as a secondary.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-146), preamble S3. Design: Standard-library statistics for construct validity built on the one package scripts/r6/stats/ (R6-002 resampling, Holm and Spearman, parity-checked against paired_stats.h by R6-002; R6-124 cluster bootstrap; review finding 5: no second Holm or bootstrap): known-groups AUC (Mann-Whitney) and Cliff's delta with song-cluster bootstrap CI; monotonicity (Spearman rho across levels with cluster bootstrap by song, isotonic violation count, dead-zone detection); multitrait-multimethod matrix (traits = declared constructs, methods = registry families) with mean convergent vs discriminant correlation and the Campbell-Fiske comparisons, computed on song-level values (seed and engine-family means per song); hierarchical clustering (average linkage on 1-|rho|) and the effective number of metrics (participation ratio of the Spearman correlation eigenvalues, Kaiser count, and cluster count at |rho| >= 0.8) with song-cluster bootstrap CI. Architecture: `python -I` standard-library modules (scripts/r6/validity/construct_stats.py, mtmm.py) built on the one package scripts/r6/stats/ for resampling, Holm and Spearman, adding only AUC, Cliff's delta, Jacobi eigenvalues, clustering and MTMM summaries; they read the JSON tables of `studio validity levels|matrix`. Qt-free boundary: no numpy, no C++ or CMake. Tests: governance.r6_construct_stats and governance.r6_mtmm_stats compare every function with reference values on small tables and check no package function is redefined.
Files: scripts/r6/validity/construct_stats.py, scripts/r6/validity/mtmm.py, tests/r6/metamorphic/stats/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic tables written for the tests.
Assumptions (to plan.md `Assumptions`): Effective-number definition? Primary: participation ratio (sum lambda)^2 / sum lambda^2; the other two reported beside it.
Deliverables: tests/r6/metamorphic/stats/expected.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-146), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-146), preamble S5. Named tests (test-first): governance.r6_construct_stats, governance.r6_mtmm_stats.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-146), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-146), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_construct_stats|governance\.r6_mtmm_stats)"` gives Total Tests: 2. Run with `R6RX='^^(governance\.r6_construct_stats^|governance\.r6_mtmm_stats)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-146), preamble S8.
```

<a id="r6-147"></a>

## R6-147 - Metric documentation cards

- **Brief**: theme T25 (Metric construct validity); Round 6 metric construct validity; kind build; cost offline; paper reasons C13-R1, C13-R2, C14-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-006, R6-138, R6-139, R6-061, R6-199
- **Tests (2)**: `core.r6_metric_cards`, `cli.r6_metric_cards_results`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-147) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Metric documentation cards.
Why: theme T25 (Metric construct validity); moves paper reasons C13-R1, C13-R2, C14-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: each metric documents its definition, unit and validity status in one place, and the status changes only with a cited result (C13-R1). Basis: Yang & Lerch 2020, doi:10.1007/s00521-018-3849-7.
Acceptance scenarios: 100% of registered metrics have a card; every non-`untested` verdict cites a result file and its entry hash; a card never states a quality reading; card JSON is byte-identical across two runs.
Failure that must be detectable: A card claims a verdict without a cited result, or a registered metric has no card. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-147), preamble S2. Record these answers; ask nothing.
Q1: Duplicate of R6-006? A: No: R6-006 stores the record; cards render record plus relation and construct results and are the reader-facing view.
Q2: GUI? A: None in this feature; R6-199's tooltip shows the same card text, so the new fields reach it without a GUI change.
Q3: Second card command? A: No: R6-199 owns `studio metrics card`; this feature only extends its output, so there is one card surface across CLI, MCP catalog and tooltip.
Q4: Format? A: JSON (`midigenesis.metric-card.v1`) plus generated Markdown, one file per metric and an index.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-147), preamble S3. Design: One card per registered metric, generated from the registry (definition/formula, unit, scope, direction, unknown conditions, source), the R6-006 validity record (construct, evidence status, failure modes, `diagnostic, not quality`), the R6-138 relation declarations and, once present, the E41/E43/E44 results: relation verdicts, sensitivity and monotonicity verdicts with intervals, redundancy cluster and closest partners; each field says `untested` until a result file supports it; the card renders fields of the one per-metric record R6-006 adds to the registry rather than a separate metadata layer (review finding N11: the result fields are added to the R6-006 MetricCard struct in metric_registry.h, no metric_cards.h); there is one card surface: this feature renders cards through R6-199's `midigenesis_ws studio metrics card <id>|--all` (adding the result fields to its JSON and a `--markdown <dir>` writer for docs/lab/round6/metric-cards/), and adds no `studio validity cards` command. Architecture: result fields (relation, sensitivity, monotonicity verdicts with intervals, redundancy cluster, citing result file and entry hash) on the R6-006 MetricCard struct in mg_core, filled from result files by a Qt-free loader; R6-199's handler src/cli/studio_metric_cards.cpp gains the fields and a Markdown writer, so no new command or file family appears. Qt-free boundary: mg_core and mg_studio_cli only. Tests: core.r6_metric_cards (every metric has a card, `untested` without a result) in the core-only preset; cli.r6_metric_cards_results checks byte-identical JSON across two runs and the citations on planted result files.
Files: include/midigenesis/analysis/metric_registry.h, src/analysis/metric_registry.cpp, src/cli/studio_metric_cards.cpp, docs/lab/round6/metric-cards/. Boundary (P2): mg_core (Qt-free): analysis; Qt-free non-core: cli.
Data and fixtures: Registry, R6-006 records, R6-138 table; E-41/43/44 results when present.
Deliverables: docs/lab/round6/metric-cards/index.md, docs/lab/round6/metric-cards/<metric-id>.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-147), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-147), preamble S5. Named tests (test-first): core.r6_metric_cards, cli.r6_metric_cards_results.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-147), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-147), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_metric_cards|cli\.r6_metric_cards_results)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_metric_cards^|cli\.r6_metric_cards_results)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-147), preamble S8.
```

<a id="r6-148"></a>

## R6-148 - E43 known-groups and graded sensitivity of metrics to their constructs

- **Brief**: theme T25 (Metric construct validity); Round 6 metric construct validity; kind experiment; cost offline; paper reasons C13-R1, C15-R2, C15-R3, C17-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-145, R6-146, R6-139, R6-069, R6-235, R6-230, R6-127
- **Tests (1)**: `research.r6_e43`
- **Experiment**: E43 (experiments-r6.md#e43, entry sha256 `c870deeff45eaa563f79f4fba2c20215518a70d45b822f16a91c0c16a0c73d8e`); weight contrast; family C13-R1; moves C13-R1

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-148) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E43 known-groups and graded sensitivity of metrics to their constructs.
Why: theme T25 (Metric construct validity); moves paper reasons C13-R1, C15-R2, C15-R3, C17-R2 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E43: Do the metrics with a declared construct, taken together, respond to their own constructs as constructed on songs that no Round 6 instrument author has seen (the sealed holdout set), and which single metrics separate constructed known groups and respond monotonically to graded planted levels? (A sensitivity check, not a construct-validity claim.) The feature runs the preregistered entry E43 (experiments-r6.md#e43, entry sha256 `c870deeff45eaa563f79f4fba2c20215518a70d45b822f16a91c0c16a0c73d8e`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E43 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-148), preamble S2. Record these answers; ask nothing.
Q1: Construct-metric mapping? A: Frozen from R6-006 constructs before the run; a metric without a construct is `undetermined`, not failed.
Q2: Loop vs form? A: Reported as its own known-groups contrast for every repetition metric (C15-R3).
Q3: Listening? A: None; verdicts are about constructed quantities, metrics stay diagnostics.
Q4: Why one aggregate primary? A: About 100 per-metric verdicts are not one confirmatory family (review 3 F4): the primary is one test on the holdout songs, and the per-metric verdicts are exploratory secondaries with Benjamini-Hochberg inside the entry.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-148), preamble S3. Design: Run E43 on the R6-230 evidence build: the aggregate primary on the 12 sealed holdout songs (R6-004 holdout, unsealed by R6-235 only after R6-230 and verified against sealed.sha256; levels generated by the evidence build's planting library and their manifest hash recorded), and the per-metric known-groups and graded-level verdicts on the frozen R6-145 level set of the 24 main songs as secondaries, through `midigenesis_ws studio validity levels` and `studio analyze --all`; unit of analysis = song. Architecture: the R6-002 runner reads the frozen entry E43 (hash-checked) and drives only `midigenesis_ws studio` commands from the R6-061 table, with JSON in and out (`studio validity levels`, `studio analyze --all`) on the holdout songs (levels generated at run time, manifest hash recorded) and the hash-frozen R6-145 level set; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e43/ and writes results to docs/lab/round6/results/E-43/ with manifest, attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the one stats package, and every product action goes through the shipped Release binaries named in the manifest. Tests: research.r6_e43 first runs the runner self-check and a dry run on a two-unit subset with the mock provider (manifest complete, outcome field present), then the full registered run; the constant and random control metrics must fail.
Files: tests/r6/e43/, docs/lab/round6/results/E-43/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-004 sealed holdout songs (primary, unsealed after R6-230) and the R6-145 levels built from the R6-004 main songs (secondary).
Assumptions (to plan.md `Assumptions`): Holdout not yet unsealed? Then the primary is `not_run: holdout_sealed`; the holdout files are added only after the R6-230 freeze and must match sealed.sha256, otherwise `not_run: holdout_hash_mismatch`. Construct validity? No: E43 is a sensitivity check (a metric responds to its own construct as constructed); the result says so and names the limit that levels and labels are agent-written from definitions.
Registered analysis: from E43 (experiments-r6.md#e43, entry sha256 `c870deeff45eaa563f79f4fba2c20215518a70d45b822f16a91c0c16a0c73d8e`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-43/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-148), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-148), preamble S5. Named tests (test-first): research.r6_e43.
Experiment order: freeze check of E43, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-148), preamble S6. Compare plan.md `Registered analysis` with E43.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-148), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e43)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e43)'`.
Experiment: `python -I scripts/r6/run_experiment.py E43` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-148), preamble S8. Report the outcome of E43 with its quoted Back-to-the-paper field.
```

<a id="r6-149"></a>

## R6-149 - E44 effective number of metrics on untouched realisations

- **Brief**: theme T25 (Metric construct validity); Round 6 metric construct validity; kind experiment; cost offline; paper reasons C13-R1, C13-R4, C14-R1, C14-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-146, R6-139, R6-069, R6-220, R6-230, R6-127
- **Tests (1)**: `research.r6_e44`
- **Experiment**: E44 (experiments-r6.md#e44, entry sha256 `94992fcda0e58ec6c75c5fa3894610cc86da5721ca995ae8c3e2b9c1bfcc4907`); weight census; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-149) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E44 effective number of metrics on untouched realisations.
Why: theme T25 (Metric construct validity); moves paper reasons C13-R1, C13-R4, C14-R1, C14-R2 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E44: How many distinct dimensions do the >=100 registered metrics measure on untouched realisations? The feature runs the preregistered entry E44 (experiments-r6.md#e44, entry sha256 `94992fcda0e58ec6c75c5fa3894610cc86da5721ca995ae8c3e2b9c1bfcc4907`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E44 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-149), preamble S2. Record these answers; ask nothing.
Q1: Why no MTMM? A: With self-declared construct labels and one author the convergent/discriminant contrast adds no independent evidence; the effective number is reported descriptively (D4).
Q2: Why 480 realisations? A: A 110 x 110 matrix on 24 songs is rank-deficient; 480 realisations clustered in 24 songs give a stable eigenvalue profile, and the song-cluster bootstrap keeps the interval honest about the 24 independent sources.
Q3: Relation to E09? A: E09 gives seed variance per metric; E44 reports whether redundancy clusters are stable across seeds as a secondary.
Q4: Metrics unknown too often? A: Excluded above 20% unknown and listed by id; never imputed.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-149), preamble S3. Design: Run E44 (reshaped by lead decision D4, no multitrait-multimethod framing): Spearman matrix over all registered metrics on 480 untouched realisations (24 R6-004 songs x 5 seeds x 4 engine families), the participation ratio and a PCA eigenvalue profile with a song-cluster bootstrap interval, redundancy clusters at |rho| >= 0.8; secondary stratum: the recorded LLM-written plans of the R6-220 corpus re-realised once each, reported separately, never pooled. Architecture: the R6-002 runner reads the frozen entry E44 (hash-checked) and drives only `midigenesis_ws studio` commands from the R6-061 table, with JSON in and out (`studio validity matrix`, `studio analyze --all`) on the untouched realisations, then the R6-146 toolkit; the recorded-plan stratum is read through the R6-220 corpus loader; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e44/ and writes results to docs/lab/round6/results/E-44/ with manifest, attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the one stats package, and every product action goes through the shipped Release binaries named in the manifest. Tests: research.r6_e44 first runs the runner self-check and a dry run on a two-unit subset (manifest complete, outcome field present), then the full registered run; the duplicated-metric control must cluster at |rho| = 1.
Files: tests/r6/e44/, docs/lab/round6/results/E-44/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-004 songs x 5 seeds x 4 engine families (untouched; primary); recorded plans from the R6-220 corpus (secondary stratum).
Registered analysis: from E44 (experiments-r6.md#e44, entry sha256 `94992fcda0e58ec6c75c5fa3894610cc86da5721ca995ae8c3e2b9c1bfcc4907`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-44/result.md, docs/lab/round6/results/E-44/matrix.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-149), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-149), preamble S5. Named tests (test-first): research.r6_e44.
Experiment order: freeze check of E44, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-149), preamble S6. Compare plan.md `Registered analysis` with E44.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-149), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e44)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e44)'`.
Experiment: `python -I scripts/r6/run_experiment.py E44` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-149), preamble S8. Report the outcome of E44 with its quoted Back-to-the-paper field.
```

<a id="r6-150"></a>

## R6-150 - Validity results into metric cards and paper tables

- **Brief**: theme T25 (Metric construct validity); Round 6 metric construct validity; kind research-only; cost offline; paper reasons C13-R1, C13-R2, C14-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-143, R6-148, R6-149, R6-147, R6-058
- **Tests (2)**: `governance.r6_validity_cards_cite_results`, `docs.r6_validity_summary`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-150) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Validity results into metric cards and paper tables.
Why: theme T25 (Metric construct validity); moves paper reasons C13-R1, C13-R2, C14-R1 (inventory.md).
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: validity results reach the cards and the paper automatically, including failures and nulls (C13-R1).
Acceptance scenarios: Every card verdict cites a result file whose sha256 matches the R6-058 bridge; metrics without results stay `untested`; the summary's counts equal the cards' counts.
Failure that must be detectable: A card or paper table shows a verdict not backed by a result file. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-150), preamble S2. Record these answers; ask nothing.
Q1: Edit cards by hand? A: Never; regenerate from results.
Q2: Paper wording? A: The bridge supplies numbers; wording changes go through the research session.
Q3: Contrary results? A: Shown on the card and in the summary with the same prominence as passes.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-150), preamble S3. Design: Fold E41, E43 and E44 results into the metric cards and the paper's metric tables through the R6-058 evidence bridge: per-metric relation, known-groups and monotonicity verdicts, redundancy clusters and the effective number; a summary page lists failing, redundant and undetermined metrics with their result files. Architecture: a `python -I` script (scripts/r6/validity/cards_from_results.py) reads the E41, E43 and E44 result files through the R6-058 evidence bridge, writes the verdict fields that R6-147 renders through `studio metrics card`, and regenerates docs/lab/round6/validity-summary.md. Qt-free boundary: governance-only Python, no C++ or CMake. Tests: governance.r6_validity_cards_cite_results fails on a card verdict without a matching result hash; docs.r6_validity_summary checks the summary counts equal the card counts.
Files: scripts/r6/validity/cards_from_results.py, docs/lab/round6/validity-summary.md. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: E-41, E-43, E-44 result files.
Deliverables: docs/lab/round6/validity-summary.md. Evidence: regenerated docs/lab/round6/metric-cards/.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-150), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-150), preamble S5. Named tests (test-first): governance.r6_validity_cards_cite_results, docs.r6_validity_summary.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-150), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-150), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_validity_cards_cite_results|docs\.r6_validity_summary)"` gives Total Tests: 2. Run with `R6RX='^^(governance\.r6_validity_cards_cite_results^|docs\.r6_validity_summary)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-150), preamble S8.
```

<a id="r6-151"></a>

## R6-151 - Headless performance benchmark suite for engines, analysis and the song pipeline

- **Brief**: theme T26 (Performance scaling census); Round 6 performance census; kind build; cost offline; paper reasons none.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001, R6-004, R6-005, R6-061
- **Tests (2)**: `cli.r6_bench_smoke`, `governance.r6_bench_report_schema`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-151) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Headless performance benchmark suite for engines, analysis and the song pipeline.
Why: theme T26 (Performance scaling census); enables the experiments of theme T26.
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: engine, analysis and pipeline cost is measurable from the shipped CLI with repeated, invocation-aware timings (answers manuscript limitation 13, no systems measurements). Basis: Georges et al. 2007, doi:10.1145/1297027.1297033; Kalibera & Jones 2013, doi:10.1145/2464157.2464160.
Acceptance scenarios: Smoke run on the small grid corner produces a schema-valid report with every stage, host metadata and invocation-level medians; a Debug build is labelled, never compared silently; no personal path in the report.
Failure that must be detectable: A stage is missing from the report, a single-iteration timing is reported as a result, or host metadata is absent. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-151), preamble S2. Record these answers; ask nothing.
Q1: Why invocation-level repeats? A: Kalibera & Jones: variance arises between process runs, so the tool supports 3 invocations x 10 iterations with 2 warm-ups as its default; counts are configurable and recorded (E46 uses one process invocation per cell and says so).
Q2: Memory measurement? A: Peak working set via the Windows process API in the studio handler only; mg_core stays free of OS and Qt calls.
Q3: GUI timings? A: Out of scope; the MG-551 studio gate (scripts/performance_gate.py) keeps GUI journeys.
Q4: Clock? A: std::chrono::steady_clock in the CLI; core functions are timed from outside, never instrumented with global state.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-151), preamble S3. Design: Ship `midigenesis_ws studio bench run` (studio envelope, JSON out, R6-061 exit-code table: a completed benchmark exits 0 with `result.outcome` ok|stage_failed and the failed stage named, bad input exits 2 or 5; batch through `studio run --script`): times each registered engine, `mgl compile`, `analyze --all`, the independent critic, SMF and MusicXML export and the offline full-song pipeline (brief, offline parser plan, compile, analyze, export) on deterministic synthetic songs over bars {8,16,32,64,128,256,512} x tracks {1,2,4,8,16}; per cell 2 warm-up and 10 measured iterations in each of 3 process invocations; reports median, p95, bootstrap CI of the median, note count, peak working set and host metadata (CPU, logical processor count, RAM, OS, compiler full version, build type, source commit and preset of the build) without personal paths; Windows has no load average, and the tool records no load figure and never refuses to run on load. Architecture: studio handler (src/cli/studio_bench.cpp in mg_studio_cli, Qt-free) calls mg_core entry points directly and serialises JSON; peak working set read through the Windows process API in that handler only; Python under scripts/r6/bench/ (`python -I`) validates reports and aggregates; mg_core (Qt-free) is unchanged.
Files: src/cli/studio_bench.cpp, scripts/r6/bench/, tests/r6/bench/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: Synthetic songs generated by seed (20261203 family) at each grid cell, plus the 24 frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest) for realism checks.
Deliverables: tests/r6/bench/smoke-report.json, docs/lab/round6/bench/schema.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-151), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-151), preamble S5. Named tests (test-first): cli.r6_bench_smoke, governance.r6_bench_report_schema.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-151), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-151), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_bench_smoke|governance\.r6_bench_report_schema)"` gives Total Tests: 2. Run with `R6RX='^^(cli\.r6_bench_smoke^|governance\.r6_bench_report_schema)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-151), preamble S8.
```

<a id="r6-157"></a>

## R6-157 - E46 performance scaling census

- **Brief**: theme T26 (Performance scaling census); Round 6 performance census; kind experiment; cost offline; paper reasons C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-003, R6-151, R6-061, R6-230
- **Tests (1)**: `research.r6_e46`
- **Experiment**: E46 (experiments-r6.md#e46, entry sha256 `b5980a76c2a7106c5efa58e71347688382a0e00858a5803ab56cc9d8fe3f620b`); weight census; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-157) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E46 performance scaling census.
Why: theme T26 (Performance scaling census); moves paper reasons C20-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E46: How do wall time and peak memory of the offline engines, analysis, critic, export and full song pipeline grow with bars and tracks on the R6-230 evidence build and one stated host (manuscript limitation 13)? Descriptive. The feature runs the preregistered entry E46 (experiments-r6.md#e46, entry sha256 `b5980a76c2a7106c5efa58e71347688382a0e00858a5803ab56cc9d8fe3f620b`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E46 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-157), preamble S2. Record these answers; ask nothing.
Q1: Host? A: The engineering machine, metadata recorded; results are per host.
Q2: Load control? A: None (lead decision F3): Windows has no load average and the parallel-slot regime never gives an idle machine, so E46 is descriptive single-process timing; the logical processor count is recorded, no run is refused or repeated because of load, and the result labels every timing as taken without load control.
Q3: Build? A: The R6-230 evidence build (source commit, preset, compiler full version and flags; the runner refuses another source commit as `not_run: wrong_build`); the binary sha256 is recorded as information only; Debug is never timed.
Q4: Registered run inside ctest? A: No: research.r6_e46 runs only the runner self-check and the dry run; the registered run is started with `python -I scripts/r6/run_experiment.py E46` outside ctest, so the parallel test jobs never share the timed process window.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-157), preamble S3. Design: Run E46: descriptive single-process timings of the full pipeline and each stage over bars {8,16,32,64,128,256,512} x tracks {1,2,4,8,16} on the R6-230 evidence build and one stated host, with no load check (parallel agents may share the machine; the result says so); weight census, no family, moves no claim reason; optional second-host arm (not part of pass; needs owner hardware). Architecture: the R6-002 runner reads the frozen entry E46 (hash-checked) and drives only `midigenesis_ws studio` commands from the R6-061 table, with JSON in and out (`studio bench run`, one process invocation per cell) over the frozen grid, without any load check; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e46/ and writes results to docs/lab/round6/results/E-46/ with manifest, attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the one stats package, and every product action goes through the shipped Release binaries named in the manifest. Tests: research.r6_e46 runs the runner self-check and a dry run on a two-unit subset with the mock provider (manifest complete, outcome field present); the full registered run is started by the runner outside ctest (timings taken inside a parallel ctest run would mix with other test processes).
Files: tests/r6/e46/, docs/lab/round6/results/E-46/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic seeded songs per grid cell; the 24 R6-004 songs as realism points.
Registered analysis: from E46 (experiments-r6.md#e46, entry sha256 `b5980a76c2a7106c5efa58e71347688382a0e00858a5803ab56cc9d8fe3f620b`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-46/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-157), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-157), preamble S5. Named tests (test-first): research.r6_e46.
Experiment order: freeze check of E46, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-157), preamble S6. Compare plan.md `Registered analysis` with E46.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-157), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e46)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e46)'`.
Experiment: `python -I scripts/r6/run_experiment.py E46` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-157), preamble S8. Report the outcome of E46 with its quoted Back-to-the-paper field.
```

<a id="r6-158"></a>

## R6-158 - Critique statement splitter with a recall test on real stored text

- **Brief**: theme T27 (Critique and explanation faithfulness); Round 6 critique faithfulness; kind build; cost offline; paper reasons C04-R3, C06-R4, C05-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-001, R6-220, R6-211
- **Tests (2)**: `core.r6_critique_splitter`, `core.r6_critique_splitter_real_recall`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-158) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Critique statement splitter with a recall test on real stored text.
Why: theme T27 (Critique and explanation faithfulness); moves paper reasons C04-R3, C06-R4, C05-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: critique text is cut into checkable statements by fixed rules, and the cut is measured on real stored prose as well as on templates (C04-R3, C06-R4). Construct stated narrowly: support of critique statements by measured facts and sensitivity to planted counterfactuals, not faithfulness to model internals (Jacovi & Goldberg) and not musical judgement. Basis: Jacovi & Goldberg 2020, doi:10.18653/v1/2020.acl-main.386; Min et al. 2023 (FActScore), doi:10.18653/v1/2023.emnlp-main.741.
Acceptance scenarios: On the frozen R6-211 set the splitter recovers every statement with its parts; on the real stored text its statement recall against the fact-derived references is reported with its n (small n stated, not padded); output is byte-identical across runs.
Failure that must be detectable: A statement of the frozen set is lost or merged, or the real-text recall is not reported. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-158), preamble S2. Record these answers; ask nothing.
Q1: LLM-based statement splitting? A: No; deterministic rules only, so the splitter is not itself an unsound judge.
Q2: Language? A: English critique text; other languages are reported as not checkable.
Q3: Real-text references? A: Derived by a script from the fact ids each stored critique cites; statements without a fact id are counted as `no reference` and reported, never labelled by hand.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-158), preamble S3. Design: Split from the former single checker (review finding 14): a deterministic rule-based splitter that turns critique text (independent-critic findings, provider commentary, S5a-style findings with facts F1..Fn, MGL critic-diff `expected` claims, specialist critique turns) into atomic statements with their parts (numeric claim, metric or alias, locator: bar, section, track, note id; direction: too high/low, rises/falls) and marks taste, advice and listening claims as not checkable; it does not decide support (the fact matcher is R6-210). Its own recall test runs on real stored text: the MG-642 S5a/S5b critiques and any MG-286/MG-375 commentary in the R6-220 corpus, with reference statement boundaries and parts derived mechanically from the deterministic critic facts those texts cite (fact ids F1..Fn and their metric, bar and value), not hand-labelled by the splitter's author. Architecture: a deterministic rule-based splitter in mg_core src/orchestration (critique_check.h/.cpp) that turns critique text into atomic statements with numeric claim, metric alias, locator and direction, reusing the analysis registry ids and the independent-critic finding schema. Qt-free boundary: mg_core only, no Qt or network. Tests: core.r6_critique_splitter on the R6-211 set and core.r6_critique_splitter_real_recall on the stored MG-642 critiques read through the R6-220 corpus.
Files: src/orchestration/critique_check.cpp, include/midigenesis/orchestration/critique_check.h, tests/r6/critique/splitter/. Boundary (P2): mg_core (Qt-free): orchestration.
Data and fixtures: R6-211 validation set (read through its manifest only); stored Round 5 critiques from the R6-220 corpus.
Deliverables: tests/r6/critique/splitter/real-text-recall.json. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-158), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-158), preamble S5. Named tests (test-first): core.r6_critique_splitter, core.r6_critique_splitter_real_recall.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-158), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-158), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_critique_splitter|core\.r6_critique_splitter_real_recall)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_critique_splitter^|core\.r6_critique_splitter_real_recall)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-158), preamble S8.
```

<a id="r6-159"></a>

## R6-159 - Critique-check studio command, MCP tool and commentary guard

- **Brief**: theme T27 (Critique and explanation faithfulness); Round 6 critique faithfulness; kind build; cost offline; paper reasons C04-R3, C06-R4, C06-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-158, R6-210, R6-209, R6-061, R6-032
- **Tests (3)**: `cli.r6_critique_check`, `mcp.r6_critique_check`, `core.r6_commentary_guard`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-159) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Critique-check studio command, MCP tool and commentary guard.
Why: theme T27 (Critique and explanation faithfulness); moves paper reasons C04-R3, C06-R4, C06-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: people and agents see which critique statements the measurements back (C04-R3, C06-R1). Basis: Jacovi & Goldberg 2020, doi:10.18653/v1/2020.acl-main.386; Min et al. 2023 (FActScore), doi:10.18653/v1/2023.emnlp-main.741.
Acceptance scenarios: Planted contradicted statements in mock commentary are marked and counted; supported ones are unchanged; the MCP tool is read-only and in no role's propose set without review; outcomes and exit codes follow the R6-061 table.
Failure that must be detectable: A contradicted statement is shown unmarked, or a supported statement is altered. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-159), preamble S2. Record these answers; ask nothing.
Q1: Remove or mark? A: Mark; removal would hide evidence of the model's behaviour.
Q2: Blocking? A: Never blocks a run; the mark and count are advisory.
Q3: Role tool sets? A: The MCP tool is available to Claude Code; adding it to in-app role subsets stays within the 20-tool cap and is a separate decision.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-159), preamble S3. Design: `midigenesis_ws studio critique check --critique <json|txt> --facts <json> | --song <mgl>` (studio envelope, JSON out, R6-061 exit-code table: a completed check exits 0 with `result.outcome` all_supported|unsupported_present, bad input exits 2, 3 or 4; batch through `studio run --script`) and the read-only product MCP tool `evaluate_critique_support` (a thin serialiser over the mg_core guard, not probe code); in the product, provider commentary and critic diffs are passed through the checker and contradicted or unsupported statements are marked as such in the critique output (not silently removed), with counts in the audit; listening claims stay rejected as today. Architecture: the commentary guard lives in mg_core src/orchestration (critique_check_guard.cpp) and calls the R6-158 splitter and R6-210 matcher; the studio handler src/cli/studio_critique_check.cpp (studio_*.cpp collection rule) and the mg_mcp tool src/mcp/critique_check_tools.cpp only serialise. Qt-free boundary: mg_core and mg_mcp stay Qt-free and mg_mcp still links only mg_core. Tests: core.r6_commentary_guard (statements marked, never removed), cli.r6_critique_check (exit 0 with outcome) and mcp.r6_critique_check (same result over MCP).
Files: src/cli/studio_critique_check.cpp, src/mcp/critique_check_tools.cpp, src/orchestration/critique_check_guard.cpp. Boundary (P2): mg_core (Qt-free): orchestration; Qt-free non-core: cli, mcp.
Data and fixtures: R6-032 mock commentary scripts (faithful and planted-unsupported).
Deliverables: the files above. Evidence: cli.r6_critique_check golden JSON, core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-159), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-159), preamble S5. Named tests (test-first): cli.r6_critique_check, mcp.r6_critique_check, core.r6_commentary_guard.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-159), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-159), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_critique_check|mcp\.r6_critique_check|core\.r6_commentary_guard)"` gives Total Tests: 3. Run with `R6RX='^^(cli\.r6_critique_check^|mcp\.r6_critique_check^|core\.r6_commentary_guard)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-159), preamble S8.
```

<a id="r6-160"></a>

## R6-160 - Stored Round 5 critique subset read through the R6-220 corpus loader

- **Brief**: theme T27 (Critique and explanation faithfulness); Round 6 critique faithfulness; kind research-only; cost offline; paper reasons C04-R3, C06-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-001, R6-220
- **Tests (1)**: `governance.r6_critique_stored_corpus`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-160) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Stored Round 5 critique subset read through the R6-220 corpus loader.
Why: theme T27 (Critique and explanation faithfulness); moves paper reasons C04-R3, C06-R4 (inventory.md).
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: the stored-critique arm of E48 uses a frozen, provenance-recorded subset of real stored critiques at 0 USD, read through the one corpus loader.
Acceptance scenarios: Manifest lists every item with its R6-220 census row, source path and sha256; census rows of critique type that were not selected are listed with the reason; the item count is stated (small n is reported, not padded).
Failure that must be detectable: An item lacks its fact list or source hash, an item is not in the R6-220 census, or a new provider call is made. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-160), preamble S2. Record these answers; ask nothing.
Q1: Too few items? A: Report the count; E48 treats this arm as descriptive in any case.
Q2: Credentials or request ids? A: Never copied; request ids hashed.
Q3: Labels? A: None added by hand; the checker labels statements at run time in E48.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-160), preamble S3. Design: Select, through the recorded-plan corpus loader R6-220 (which replaces the cut cassette corpus; no second mining of the evidence), every stored critique text that has the fact list it was given: MG-642 stages S5a (critique) and S5b (critic diff) with S4 guard facts, MG-375 result files and any other critique the R6-220 census lists; freeze each item with its facts, source path, sha256 and redaction note as a manifest that references the R6-220 census rows; no new provider call; no raw transcript beyond what is already stored redacted. Architecture: a frozen manifest under tests/r6/critique/stored/ listing each stored Round 5 critique with its facts, source path, sha256 and R6-220 census row, selected with the R6-220 corpus loader. Qt-free boundary: data and docs only, no C++ or CMake, no provider call. Tests: governance.r6_critique_stored_corpus (`python -I`) fails when an item lacks its facts or hash or is not in the census.
Files: tests/r6/critique/stored/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Stored redacted Round 5 evidence via the R6-220 census only.
Deliverables: tests/r6/critique/stored/manifest.json, tests/r6/critique/stored/README.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-160), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-160), preamble S5. Named tests (test-first): governance.r6_critique_stored_corpus.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-160), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-160), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_critique_stored_corpus)"` gives Total Tests: 1. Run with `R6RX='^^(governance\.r6_critique_stored_corpus)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-160), preamble S8.
```

<a id="r6-161"></a>

## R6-161 - Counterfactual planted-fault critique harness

- **Brief**: theme T27 (Critique and explanation faithfulness); Round 6 critique faithfulness; kind build; cost offline; paper reasons C04-R3, C06-R4, C06-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-210, R6-032, R6-004, R6-018, R6-061, R6-209
- **Tests (2)**: `core.r6_critique_counterfactual`, `cli.r6_critique_counterfactual`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-161) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Counterfactual planted-fault critique harness.
Why: theme T27 (Critique and explanation faithfulness); moves paper reasons C04-R3, C06-R4, C06-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: a critique can be tested by intervention: planted fault in, mention expected; fault removed, mention expected to stop. Construct stated narrowly: support of critique statements by measured facts and sensitivity to planted counterfactuals, not faithfulness to model internals (Jacovi & Goldberg) and not musical judgement. Basis: Atanasova et al. 2023, doi:10.18653/v1/2023.acl-short.25; Lanham et al. 2023, arXiv:2307.13702; Turpin et al. 2023, arXiv:2305.04388.
Acceptance scenarios: Harness scores a hand-built answer key exactly; the fault-to-metric mapping table is frozen before any run; mock arm runs at 0 USD with label `mock`.
Failure that must be detectable: Scoring disagrees with the answer key, or the mapping table changes after data are seen. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-161), preamble S2. Record these answers; ask nothing.
Q1: Fault sizes? A: Two sizes per class (2 bars and 8 bars), frozen in the fault list.
Q2: Mention rule? A: Metric family and locator overlap; text-only mentions without a locator do not count.
Q3: Why include a guard-fact arm? A: The critic measures deviation from the song's own median; guard facts check brief bands, so the arms separate the two detector designs.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-161), preamble S3. Design: For each song and fault class (register collision, off-key notes, leap insertion lowering stepwise motion, density spike, flattened velocity, bass on non-chord tones; the fault list is defined and frozen here, planted through the one R6-018 planting library), build the pair (faulted, original), run the critic arms (independent critic at thresholds 0.10/0.15/0.25, guard-fact detector, the deterministic diagnosis tool behind MCP evaluate_diagnose, mock commentary) on both, and score mention (expected metric family from a frozen mapping table and locator overlap within +/-1 bar and the right track) and persistence after the fix; a random-locator baseline is computed by shuffling findings over bars; reachable as `midigenesis_ws studio critique counterfactual` (R6-061 table, verdicts in `result.outcome`). Architecture: a counterfactual harness in mg_core src/orchestration (critique_check_counterfactual.cpp) plants the frozen fault classes through the one R6-018 planting library, runs the critic arms on faulted and original songs and scores mention and persistence; the studio handler src/cli/studio_critique_counterfactual.cpp exposes it. Qt-free boundary: mg_core and mg_studio_cli only, mock commentary only, no network. Tests: core.r6_critique_counterfactual (fixtures under tests/r6/critique/, random-locator baseline) and cli.r6_critique_counterfactual golden JSON.
Files: src/orchestration/critique_check_counterfactual.cpp, src/cli/studio_critique_counterfactual.cpp, tests/r6/critique/counterfactual/. Boundary (P2): mg_core (Qt-free): orchestration; Qt-free non-core: cli.
Data and fixtures: R6-004 songs with the frozen fault list planted through R6-018; labels from construction.
Deliverables: tests/r6/critique/counterfactual/answer-key.json. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-161), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-161), preamble S5. Named tests (test-first): core.r6_critique_counterfactual, cli.r6_critique_counterfactual.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-161), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-161), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_critique_counterfactual|cli\.r6_critique_counterfactual)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_critique_counterfactual^|cli\.r6_critique_counterfactual)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-161), preamble S8.
```

<a id="r6-162"></a>

## R6-162 - Explanation consistency across seeds and repeats

- **Brief**: theme T27 (Critique and explanation faithfulness); Round 6 critique faithfulness; kind build; cost offline; paper reasons C06-R4, C04-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-210, R6-004, R6-061, R6-209
- **Tests (2)**: `core.r6_critique_consistency`, `cli.r6_critique_consistency`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-162) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Explanation consistency across seeds and repeats.
Why: theme T27 (Critique and explanation faithfulness); moves paper reasons C06-R4, C04-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: explanation stability is measured: findings should change only when the facts they cite change. Basis: Atanasova et al. 2023, doi:10.18653/v1/2023.acl-short.25; Lanham et al. 2023, arXiv:2307.13702; Turpin et al. 2023, arXiv:2305.04388.
Acceptance scenarios: Repeat identity holds on fixtures; a constructed pair with an unchanged slice and a shifted song median produces the expected flip count; output deterministic.
Failure that must be detectable: The consistency measure disagrees with the constructed flip counts. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-162), preamble S2. Record these answers; ask nothing.
Q1: Seeds? A: 5 per song from the 20261203 family.
Q2: Is a flip a bug? A: Not by itself; it is reported as a property of the typicality design (C06-R4).
Q3: Unchanged slice? A: Same bars and track with the local metric value equal at its stated precision.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-162), preamble S3. Design: Measure (a) repeat identity: the same score and options give byte-identical findings and statement maps; (b) across seeds of the same plan: for each slice whose local metric value is unchanged between two seeds (within stated precision), whether its finding flips (flip-without-local-change rate, caused by the song-median normalisation in src/analysis/localization.cpp); (c) for mock commentary across mock seeds, whether the statement map changes when the facts do not; reachable as `midigenesis_ws studio critique consistency` (R6-061 table). Architecture: a consistency module in mg_core src/orchestration (critique_check_consistency.cpp) computes repeat identity, flip-without-local-change across seeds and statement-map stability under mock seeds; `studio critique consistency` (src/cli/studio_critique_consistency.cpp) exposes it. Qt-free boundary: mg_core and mg_studio_cli only, no Qt or network. Tests: core.r6_critique_consistency on planted seed pairs with known flips, cli.r6_critique_consistency byte-identical JSON across two runs.
Files: src/orchestration/critique_check_consistency.cpp, src/cli/studio_critique_consistency.cpp, tests/r6/critique/consistency/. Boundary (P2): mg_core (Qt-free): orchestration; Qt-free non-core: cli.
Data and fixtures: R6-004 songs compiled at 5 seeds; constructed median-shift pairs (studio handler in src/cli/studio_critique_consistency.cpp).
Deliverables: tests/r6/critique/consistency/fixtures.json. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-162), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-162), preamble S5. Named tests (test-first): core.r6_critique_consistency, cli.r6_critique_consistency.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-162), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-162), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_critique_consistency|cli\.r6_critique_consistency)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_critique_consistency^|cli\.r6_critique_consistency)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-162), preamble S8.
```

<a id="r6-163"></a>

## R6-163 - E47 critique counterfactual fault recall

- **Brief**: theme T27 (Critique and explanation faithfulness); Round 6 critique faithfulness; kind experiment; cost offline; paper reasons C04-R3, C06-R4, C06-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-161, R6-159, R6-061, R6-230, R6-127
- **Tests (1)**: `research.r6_e47`
- **Experiment**: E47 (experiments-r6.md#e47, entry sha256 `5054c07e06c068e349ce8410312ee68d2b2a32f2294d1a79e588a27c4a7efb90`); weight contrast; family C04-R3; moves C04-R3

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-163) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E47 critique counterfactual fault recall.
Why: theme T27 (Critique and explanation faithfulness); moves paper reasons C04-R3, C06-R4, C06-R1 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E47: Does the independent critic mention a planted musical fault at its location and stop mentioning it after the fix? The feature runs the preregistered entry E47 (experiments-r6.md#e47, entry sha256 `5054c07e06c068e349ce8410312ee68d2b2a32f2294d1a79e588a27c4a7efb90`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E47 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-163), preamble S2. Record these answers; ask nothing.
Q1: LLM critic arm? A: Mock only for pass; a live arm needs a new owner cap.
Q2: Threshold choice? A: 0.15 shipped default is primary; 0.10 and 0.25 are ablations.
Q3: Fault-to-metric map? A: Frozen in tests/r6/e47/ with the entry; never edited after data are seen.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-163), preamble S3. Design: Run E47: planted-fault pairs on the deterministic critic, guard-fact, diagnosis-tool and mock arms; no recorded-response arm (stored critiques have no counterfactual pair); optional paid or local LLM critic arm named only as an optional extension (not part of pass; needs a new owner cap). Architecture: the R6-002 runner reads the frozen entry E47 (hash-checked) and drives only `midigenesis_ws studio` commands from the R6-061 table, with JSON in and out (`studio critique check|counterfactual`) on the frozen songs and fault classes; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e47/ and writes results to docs/lab/round6/results/E-47/ with manifest, attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the one stats package, and every product action goes through the shipped Release binaries named in the manifest. Tests: research.r6_e47 first runs the runner self-check and a dry run on a two-unit subset with the mock provider (manifest complete, outcome field present), then the full registered run.
Files: tests/r6/e47/, docs/lab/round6/results/E-47/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-004 songs x the R6-161 fault classes x 2 sizes; labels from construction.
Registered analysis: from E47 (experiments-r6.md#e47, entry sha256 `5054c07e06c068e349ce8410312ee68d2b2a32f2294d1a79e588a27c4a7efb90`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-47/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-163), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-163), preamble S5. Named tests (test-first): research.r6_e47.
Experiment order: freeze check of E47, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-163), preamble S6. Compare plan.md `Registered analysis` with E47.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-163), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e47)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e47)'`.
Experiment: `python -I scripts/r6/run_experiment.py E47` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-163), preamble S8. Report the outcome of E47 with its quoted Back-to-the-paper field.
```

<a id="r6-164"></a>

## R6-164 - E48 unsupported-statement rate and explanation consistency

- **Brief**: theme T27 (Critique and explanation faithfulness); Round 6 critique faithfulness; kind experiment; cost offline; paper reasons C04-R3, C05-R1, C06-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-159, R6-160, R6-162, R6-211, R6-032, R6-061, R6-230
- **Tests (1)**: `research.r6_e48`
- **Experiment**: E48 (experiments-r6.md#e48, entry sha256 `1dedf21fa1e93845ada6e5cb8c7e768c3033aaa637e7c22a257addb9a2a37fe3`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-164) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E48 unsupported-statement rate and explanation consistency.
Why: theme T27 (Critique and explanation faithfulness); moves paper reasons C04-R3, C05-R1, C06-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E48: Does the critique checker recover the construction labels of statements written by a separate frozen generator, what share of stored and mock critique statements is unsupported or contradicted by the facts they cite (described with its n), and do critic findings flip when their local facts do not change? The feature runs the preregistered entry E48 (experiments-r6.md#e48, entry sha256 `1dedf21fa1e93845ada6e5cb8c7e768c3033aaa637e7c22a257addb9a2a37fe3`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded with manifest.
Failure that must be detectable: See E48 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-164), preamble S2. Record these answers; ask nothing.
Q1: Gate on checker validity? A: Yes; the stored-critique rate is described only if the checker passes its validation on the R6-211 set.
Q2: Stored critiques as the primary? A: No: the stored set is a few MG-642 findings, so that arm is descriptive with its n; the primary is the checker validation on independently generated statements.
Q3: Unit of analysis? A: Statement, clustered by critique item in the bootstrap.
Q4: Not-checkable statements? A: Reported as their own share; excluded from the denominator of the primary rate.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-164), preamble S3. Design: Run E48: checker validation on the frozen R6-211 statement set (labels from a separate generator), splitter recall on real stored text, the descriptive unsupported/contradicted statement rate on the stored-critique subset (R6-160) and on mock commentary, plus the cross-seed flip-without-local-change rate of the critic. Architecture: the R6-002 runner reads the frozen entry E48 (hash-checked) and drives only `midigenesis_ws studio` commands from the R6-061 table, with JSON in and out (`studio critique check|consistency`) on the frozen R6-211 validation set, then the stored-critique subset; the experiment adds only `python -I` scripts and frozen inputs under tests/r6/e48/ and writes results to docs/lab/round6/results/E-48/ with manifest, attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and import the one stats package, and every product action goes through the shipped Release binaries named in the manifest. Tests: research.r6_e48 first runs the runner self-check and a dry run on a two-unit subset with the mock provider (manifest complete, outcome field present), then the full registered run.
Files: tests/r6/e48/, docs/lab/round6/results/E-48/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-211 validation set; R6-160 stored-critique subset of the R6-220 corpus; R6-032 mock scripts; R6-004 songs at 5 seeds.
Registered analysis: from E48 (experiments-r6.md#e48, entry sha256 `1dedf21fa1e93845ada6e5cb8c7e768c3033aaa637e7c22a257addb9a2a37fe3`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-48/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-164), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-164), preamble S5. Named tests (test-first): research.r6_e48.
Experiment order: freeze check of E48, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-164), preamble S6. Compare plan.md `Registered analysis` with E48.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-164), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e48)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e48)'`.
Experiment: `python -I scripts/r6/run_experiment.py E48` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-164), preamble S8. Report the outcome of E48 with its quoted Back-to-the-paper field.
```

<a id="r6-166"></a>

## R6-166 - Machine-readable MGL text grammar generated from the parser

- **Brief**: theme T28 (MGL language robustness and formal semantics); Round 6 MGL language robustness; kind build; cost offline; paper reasons C01-R2, C05-R3, C03-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (3)**: `core.r6_mgl_grammar_export`, `core.r6_mgl_grammar_conformance`, `governance.r6_mgl_grammar_fresh`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-166) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Machine-readable MGL text grammar generated from the parser.
Why: theme T28 (MGL language robustness and formal semantics); moves paper reasons C01-R2, C05-R3, C03-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: an agent or person can read one complete, generated MGL grammar that matches what the parser accepts (C01-R2, C03-R3). Basis: Hanford 1970, doi:10.1147/sj.94.0242; Purdom 1972, doi:10.1007/BF01932308; Godefroid, Kiezun & Levin 2008, doi:10.1145/1375581.1375607; Aschermann et al. 2019, doi:10.14722/ndss.2019.23412.
Acceptance scenarios: Keyword coverage 51 of 51 (today 31 of 51 in the MG-149 EBNF); one parsing sentence per production; the generated files are byte-identical to the committed ones (stale check); the JSON grammar validates against its own schema; tests named here pass.
Failure that must be detectable: A keyword the lexer accepts is missing from the grammar, or a production has no parsing sentence. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-166), preamble S2. Record these answers; ask nothing.
Q1: Hand-written or generated? A: Generated from one table in mg_core; the parser keeps its recursive-descent code and the conformance test checks the two agree.
Q2: Patch language included? A: Yes, as a second start symbol `patch`, so PATCH, NOTE, LOCK and similar keywords are covered.
Q3: Semantic rules? A: Out of the grammar; each production lists the semantic and lint codes that can follow, with a pointer to docs/mgl/README.md.
Q4: Format for agents? A: EBNF for reading, JSON for tools; both carry the schema revision and sha256.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-166), preamble S3. Design: Publish the complete MGL version 1 text grammar (plan and patch languages) in two forms generated from one Qt-free production table in mg_core: ISO 14977-style EBNF (docs/mgl/grammar/mgl-1.ebnf) and a JSON grammar (`midigenesis.mgl.grammar.v1`: productions, terminals with lexical patterns, singleton and repeat limits, keyword list, the diagnostic code each production can raise, the AST node it builds, and the schema revision); a conformance test ties the table to the lexer and parser so the grammar cannot drift: every keyword the lexer accepts appears in a production, every production is exercised by at least one sentence that parses, and the MG-149 contract EBNF is superseded by a pointer to the generated file. mg_core MGL module (Qt-free, no I/O beyond the CLI writer): a static production table next to the parser; export functions return text; the CLI and governance script write files.
Files: src/mgl/grammar_export.cpp, include/midigenesis/mgl/grammar_export.h, docs/mgl/grammar/mgl-1.ebnf, docs/mgl/grammar/mgl-1.grammar.json, tests/r6/mgl/grammar/. Boundary (P2): mg_core (Qt-free): mgl.
Data and fixtures: Sentences derived from the grammar table plus R6-004 MGL songs.
Deliverables: docs/mgl/grammar/mgl-1.ebnf, docs/mgl/grammar/mgl-1.grammar.json. Evidence: core.r6_mgl_grammar_conformance log.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-166), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-166), preamble S5. Named tests (test-first): core.r6_mgl_grammar_export, core.r6_mgl_grammar_conformance, governance.r6_mgl_grammar_fresh.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-166), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-166), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_mgl_grammar_export|core\.r6_mgl_grammar_conformance|governance\.r6_mgl_grammar_fresh)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_mgl_grammar_export^|core\.r6_mgl_grammar_conformance^|governance\.r6_mgl_grammar_fresh)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-166), preamble S8.
```

<a id="r6-167"></a>

## R6-167 - Grammar-based sentence generator and fuzz harness

- **Brief**: theme T28 (MGL language robustness and formal semantics); Round 6 MGL language robustness; kind build; cost offline; paper reasons C01-R2, C05-R3, C20-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-166
- **Tests (3)**: `core.r6_mgl_grammar_fuzz`, `core.r6_mgl_grammar_fuzz_coverage`, `core.r6_mgl_grammar_fuzz_planted`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-167) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Grammar-based sentence generator and fuzz harness.
Why: theme T28 (MGL language robustness and formal semantics); moves paper reasons C01-R2, C05-R3, C20-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the parser and validator are exercised on every production of the published grammar, valid and invalid by construction, with labelled expectations (C01-R2, C05-R3). Basis: Hanford 1970, doi:10.1147/sj.94.0242; Purdom 1972, doi:10.1007/BF01932308; Godefroid, Kiezun & Levin 2008, doi:10.1145/1375581.1375607; Aschermann et al. 2019, doi:10.14722/ndss.2019.23412.
Acceptance scenarios: Production coverage 100% at k >= 50 in the default run; a planted parser bug (an injected exception on a rare production in a test build) is found; same seed gives byte-identical case lists and reports; per-case time and input size are recorded for the scaling fit.
Failure that must be detectable: A production is never generated, or the planted bug is missed. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-167), preamble S2. Record these answers; ask nothing.
Q1: Relation to MG-166? A: Complementary: MG-166 mutates bytes; this derives sentences and makes grammar-level mutations with expected codes. Both run in E49.
Q2: Coverage guidance? A: Production and alternative coverage counters steer expansion toward unvisited alternatives; uniform expansion is the E49 ablation.
Q3: Time budget per case? A: 2 s for all stages on the reference build, recorded per case; the MG-166 10 s cap stays the hard limit.
Q4: Compile stage note budget? A: MG-166 CompileLimits default (20,000 notes); refusals counted, not failures.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-167), preamble S3. Design: Seeded derivation generator over the R6-166 table: Purdom-style production coverage (every production and every alternative at least k times), depth and size control, semantically plausible terminals (declared names reused, pitches and chords from the key, bar counts that sum); an invalid-by-construction mode with 10 grammar-level mutation classes (token deletion, wrong keyword in slot, swapped items, unclosed block, duplicate singleton, out-of-range number, undeclared reference, bad duration, bad chord, excess nesting) that labels the expected diagnostic code and span; each case runs through lex, parse, semantic, lint, format and compile with the MG-166 bounds (no exception, per-case time budget, bounded sanitized diagnostics); diagnostic stability is checked by rerunning and by whitespace and comment perturbation that must not change codes or relative locators. mg_core MGL module (Qt-free): deterministic PRNG from core/random; reuses robustness.cpp checkInput for the bounded-failure checks; no threads, no wall-clock dependence except the measured time.
Files: src/mgl/grammar_fuzz.cpp, include/midigenesis/mgl/grammar_fuzz.h, tests/r6/mgl/fuzz/. Boundary (P2): mg_core (Qt-free): mgl.
Data and fixtures: Generated sentences from seeds of the 20261203 family; R6-004 songs as derivation templates.
Deliverables: tests/r6/mgl/fuzz/report-sample.json. Evidence: core.r6_mgl_grammar_fuzz log.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-167), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-167), preamble S5. Named tests (test-first): core.r6_mgl_grammar_fuzz, core.r6_mgl_grammar_fuzz_coverage, core.r6_mgl_grammar_fuzz_planted.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-167), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-167), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_mgl_grammar_fuzz|core\.r6_mgl_grammar_fuzz_coverage|core\.r6_mgl_grammar_fuzz_planted)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_mgl_grammar_fuzz^|core\.r6_mgl_grammar_fuzz_coverage^|core\.r6_mgl_grammar_fuzz_planted)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-167), preamble S8.
```

<a id="r6-168"></a>

## R6-168 - Formatter idempotence and parse-format round-trip property suite

- **Brief**: theme T28 (MGL language robustness and formal semantics); Round 6 MGL language robustness; kind build; cost offline; paper reasons C01-R2, C03-R4, C20-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-167
- **Tests (2)**: `core.r6_mgl_roundtrip_properties`, `core.r6_mgl_roundtrip_shrink`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-168) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Formatter idempotence and parse-format round-trip property suite.
Why: theme T28 (MGL language robustness and formal semantics); moves paper reasons C01-R2, C03-R4, C20-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the formatter is idempotent and every representation change round-trips, measured at scale rather than asserted (C01-R2, C03-R4). Basis: Hanford 1970, doi:10.1147/sj.94.0242; Purdom 1972, doi:10.1007/BF01932308; Godefroid, Kiezun & Levin 2008, doi:10.1145/1375581.1375607; Aschermann et al. 2019, doi:10.14722/ndss.2019.23412.
Acceptance scenarios: All five properties hold on the R6-004 songs, the MGL examples (`mgl examples`) and 5,000 generated sentences in ctest; a planted formatter bug (dropped REGISTER on reformat, test build only) is found and shrunk to one track.
Failure that must be detectable: Any property fails on a valid document without a recorded counterexample. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-168), preamble S2. Record these answers; ask nothing.
Q1: AST equality? A: Structural equality of the AST JSON (src/mgl/ast_json.cpp) with source locations removed.
Q2: Comments? A: Canonical form drops comments by contract; P1-P4 compare after that documented normalisation.
Q3: Failures in product code? A: Recorded with counterexamples; product fixes are separate scoped bugs, not part of this feature.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-168), preamble S3. Design: One checker for the five properties the formatter contract states or implies: P1 format(format(x)) == format(x) byte for byte; P2 parse(format(parse(x))) equals parse(x) as AST (source locations ignored); P3 compile(format(x)) gives the same SMF sha256 as compile(x) for the same seed; P4 text -> JSON -> text equals the canonical text; P5 patch apply then format equals format then patch apply; each failure is minimised (delta debugging over statements and items) and stored as a counterexample with its seed. mg_core MGL module (Qt-free): roundtrip_check.cpp calls the parser, formatter, ast_json, compiler and patch APIs in process and checks the five properties, shrinking any failing input to a minimal case. Core tests run the properties on the R6-004 songs and on planted failures with known minimal shrinks.
Files: src/mgl/roundtrip_check.cpp, include/midigenesis/mgl/roundtrip_check.h, tests/r6/mgl/roundtrip/. Boundary (P2): mg_core (Qt-free): mgl.
Data and fixtures: R6-004 songs, MGL examples and R6-167 generated sentences.
Deliverables: the files above. Evidence: tests/r6/mgl/roundtrip/counterexamples/ (planted sample), core.r6_mgl_roundtrip_properties log.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-168), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-168), preamble S5. Named tests (test-first): core.r6_mgl_roundtrip_properties, core.r6_mgl_roundtrip_shrink.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-168), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-168), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_mgl_roundtrip_properties|core\.r6_mgl_roundtrip_shrink)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_mgl_roundtrip_properties^|core\.r6_mgl_roundtrip_shrink)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-168), preamble S8.
```

<a id="r6-169"></a>

## R6-169 - Diagnostic code registry and diagnostic-quality census

- **Brief**: theme T28 (MGL language robustness and formal semantics); Round 6 MGL language robustness; kind build; cost offline; paper reasons C05-R3, C06-R1, C02-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-167
- **Tests (3)**: `core.r6_mgl_diag_registry`, `core.r6_mgl_diag_quality`, `governance.r6_mgl_diag_registry_fresh`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-169) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Diagnostic code registry and diagnostic-quality census.
Why: theme T28 (MGL language robustness and formal semantics); moves paper reasons C05-R3, C06-R1, C02-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: every MGL error has a registered code and a measured share of located, hinted diagnostics, so 'fix hints' in C05-R3 is a number (C05-R3, C06-R1). Basis: Traver 2010, doi:10.1155/2010/602570; Becker et al. 2016, doi:10.1080/08993408.2016.1225464; Becker et al. 2019, doi:10.1145/3344429.3372508.
Acceptance scenarios: Every code emitted anywhere in src/mgl is in the registry (source scan); every registered code has a seed or an `unreachable` note; the census reports Q1..Q4 rates per code and per stage with Wilson intervals; tests named here pass.
Failure that must be detectable: A code is emitted that the registry lacks, or Q2 is scored without a seeded span. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-169), preamble S2. Record these answers; ask nothing.
Q1: Q3 scoring? A: Mechanical: the offending token text or value appears in the message; no judgement.
Q2: Locator tolerance? A: Same line and within the seeded token span, or one token before or after; JSON pointer equal or a prefix.
Q3: Adding missing hints? A: Not here; a later feature of this phase adds machine-applicable fixes for the most frequent codes.
Q4: Warnings and notes? A: Scored separately; the primary rates cover errors only.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-169), preamble S3. Design: A generated registry of every MGL diagnostic code (lex, parse, schema, semantic, lint, compile, patch, transaction): code, severity, stage, message template, whether a hint is emitted, the grammar production or rule it belongs to, and a seeded example; a census that seeds each code at least 25 times (R6-167 invalid mode plus hand-written seeds for codes the generator cannot reach) and scores every produced error on four quality fields: Q1 stable registered code, Q2 locator (line:column for text, JSON pointer for JSON) inside or adjacent to the seeded span, Q3 message names the offending token or value, Q4 non-empty hint; codes that no seed reaches are listed as unreachable or dead. mg_core MGL module (Qt-free) for the registry; the source scan and the generated table are Python with `python -I` under scripts/r6/mgl/. The registry is a static table in mg_core that every diagnostic site references by code, and the scan fails when a code in the sources has no registry entry. Core tests check that each registered code is emitted by a planted input; the governance test regenerates the table and compares it.
Files: src/mgl/diagnostic_registry.cpp, include/midigenesis/mgl/diagnostic_registry.h, docs/mgl/grammar/diagnostics.json, tests/r6/mgl/diagnostics/. Boundary (P2): mg_core (Qt-free): mgl.
Data and fixtures: Seeded invalid documents from R6-167 plus hand-written seeds in tests/r6/mgl/diagnostics/seeds/.
Deliverables: docs/mgl/grammar/diagnostics.json. Evidence: docs/lab/round6/mgl-diagnostic-quality.md generated table.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-169), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-169), preamble S5. Named tests (test-first): core.r6_mgl_diag_registry, core.r6_mgl_diag_quality, governance.r6_mgl_diag_registry_fresh.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-169), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-169), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_mgl_diag_registry|core\.r6_mgl_diag_quality|governance\.r6_mgl_diag_registry_fresh)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_mgl_diag_registry^|core\.r6_mgl_diag_quality^|governance\.r6_mgl_diag_registry_fresh)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-169), preamble S8.
```

<a id="r6-170"></a>

## R6-170 - Machine-applicable fixes for the most frequent diagnostics

- **Brief**: theme T28 (MGL language robustness and formal semantics); Round 6 MGL language robustness; kind build; cost offline; paper reasons C06-R1, C05-R3, C02-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-169, R6-171, R6-172
- **Tests (3)**: `core.r6_mgl_fixits`, `core.r6_mgl_fixits_no_new_errors`, `cli.r6_mgl_validate_fix_json`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-170) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Machine-applicable fixes for the most frequent diagnostics.
Why: theme T28 (MGL language robustness and formal semantics); moves paper reasons C06-R1, C05-R3, C02-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the most frequent MGL errors come with a fix a tool or model can apply exactly, offered not applied (C06-R1, C05-R3). Basis: Traver 2010, doi:10.1155/2010/602570; Becker et al. 2016, doi:10.1080/08993408.2016.1225464; Becker et al. 2019, doi:10.1145/3344429.3372508; Basis: Chen et al. 2023, arXiv:2304.05128.
Acceptance scenarios: For each of the 12+ codes, at least 95% of seeded instances receive a fix and applying it removes the diagnostic without introducing a new error; existing diagnostic text and codes are unchanged (golden test); the JSON output adds fields only.
Failure that must be detectable: An offered fix leaves the diagnostic or introduces a new error. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-170), preamble S2. Record these answers; ask nothing.
Q1: Auto-apply? A: Never in product paths; agents and people choose; E50 measures what a mechanical repairer gains.
Q2: Schema change? A: Additive optional fields in diagnostics JSON; schema revision bumped per R6-171.
Q3: Which 12 codes? A: Top codes by R6-172 frequency, ties and gaps filled from R6-169 census order; the list is frozen in the contract before E50.
Q4: Ambiguous fixes? A: Up to 3 alternatives ranked by edit distance; the first is the default.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-170), preamble S3. Design: Add an optional structured fix to Diagnostic (zero or more text edits: byte span plus replacement, or JSON-pointer plus value, with a one-line rationale) and implement fixes for at least the 12 codes ranked highest by the R6-172 taxonomy and R6-169 census (for example nearest-name suggestions for undeclared references and duplicate names, closing an unclosed block, clamping a REGISTER into the role gate range, reassigning a free MIDI channel, repairing a bar sum); fixes are offered, never applied automatically; applying a fix must yield a document without that diagnostic and with no new error, checked for every offered fix in the test; the legacy `midigenesis mgl validate --json`, the MCP `mgl_validate` result and the studio validation output carry the fix fields additively from the same mg_core serialiser. mg_core MGL module (Qt-free): fix generators keyed by code; Diagnostic gains an optional field, all existing constructors unchanged; CLI and MCP serialisers add the field.
Files: src/mgl/fixits.cpp, include/midigenesis/mgl/fixits.h, src/mgl/diagnostic.cpp, include/midigenesis/mgl/diagnostic.h, tests/r6/mgl/fixits/. Boundary (P2): mg_core (Qt-free): mgl.
Data and fixtures: R6-169 seeded instances and the R6-172 mined error instances (redacted MGL only).
Deliverables: tests/r6/mgl/fixits/results.json, docs/lab/round6/contracts/mgl-fixits.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-170), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-170), preamble S5. Named tests (test-first): core.r6_mgl_fixits, core.r6_mgl_fixits_no_new_errors, cli.r6_mgl_validate_fix_json.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-170), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-170), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_mgl_fixits|core\.r6_mgl_fixits_no_new_errors|cli\.r6_mgl_validate_fix_json)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_mgl_fixits^|core\.r6_mgl_fixits_no_new_errors^|cli\.r6_mgl_validate_fix_json)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-170), preamble S8.
```

<a id="r6-171"></a>

## R6-171 - MGL semantic versioning contract and migration test corpus

- **Brief**: theme T28 (MGL language robustness and formal semantics); Round 6 MGL language robustness; kind build; cost offline; paper reasons C09-R4, C20-R4, C03-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-166
- **Tests (3)**: `core.r6_mgl_version_corpus`, `governance.r6_mgl_grammar_diff`, `core.r6_mgl_migration_registry`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-171) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. MGL semantic versioning contract and migration test corpus.
Why: theme T28 (MGL language robustness and formal semantics); moves paper reasons C09-R4, C20-R4, C03-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: stored plans from older revisions keep parsing and compiling identically or carry an explicit migration, so recorded plans stay re-executable across versions (C20-R4, C09-R4). Basis: Raemaekers, van Deursen & Visser 2017, doi:10.1016/j.jss.2016.04.008.
Acceptance scenarios: Every corpus document gives its recorded outcome on the current build; a planted breaking change (removing an enum value in a test grammar) is classified breaking and an added production additive; no document is migrated silently (MigrationRegistry notes are present for every migrated case).
Failure that must be detectable: A corpus document changes outcome without a recorded migration, or the diff tool misclassifies the planted change. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-171), preamble S2. Record these answers; ask nothing.
Q1: Where do old documents come from? A: Examples and fixtures at the commits that introduced schema revisions 1-3 (git history, read-only), copied into the corpus with their commit id.
Q2: SMF identity across builds? A: Same-build identity is required; cross-build identity is E01's question.
Q3: Version bump policy enforcement? A: A governance test fails when the grammar JSON changes without the matching revision bump.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-171), preamble S3. Design: Write the MGL version contract: the header integer is the major version; the schema and grammar revision is the minor (additive productions, fields or enum values); any change that refuses or reinterprets a previously valid document is major and needs an explicit migration in the MigrationRegistry (src/mgl/format.cpp); build a frozen corpus of documents per schema revision (1, 2, 3 and the current) and legacy JSON accepted by the registry, each with its expected outcome (parse ok, compile SMF sha256 on the pinned build, or a named migration note); a grammar diff tool compares two mgl-1.grammar.json files and classifies each change as additive or breaking. Governance plus mg_core tests: Python diff tool with `python -I`; corpus run through the existing parser and compiler; no new runtime code beyond tests.
Files: docs/mgl/grammar/versioning.md, tests/r6/mgl/versions/, scripts/r6/mgl/grammar_diff.py. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Documents reconstructed from the git history of docs/mgl/ examples per schema revision plus R6-004 songs.
Deliverables: tests/r6/mgl/versions/manifest.json, docs/mgl/grammar/versioning.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-171), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-171), preamble S5. Named tests (test-first): core.r6_mgl_version_corpus, governance.r6_mgl_grammar_diff, core.r6_mgl_migration_registry.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-171), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-171), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_mgl_version_corpus|governance\.r6_mgl_grammar_diff|core\.r6_mgl_migration_registry)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_mgl_version_corpus^|governance\.r6_mgl_grammar_diff^|core\.r6_mgl_migration_registry)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-171), preamble S8.
```

<a id="r6-172"></a>

## R6-172 - LLM-plan diagnostic taxonomy from stored Round 5 attempts

- **Brief**: theme T28 (MGL language robustness and formal semantics); Round 6 MGL language robustness; kind build; cost offline; paper reasons C01-R2, C11-R4, C06-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-220, R6-169
- **Tests (2)**: `governance.r6_mgl_mine_diagnostics`, `governance.r6_mgl_mine_diagnostics_redaction`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-172) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. LLM-plan diagnostic taxonomy from stored Round 5 attempts.
Why: theme T28 (MGL language robustness and formal semantics); moves paper reasons C01-R2, C11-R4, C06-R1 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: the diagnostics agents actually hit are counted per code and provider, so fixes and grammar work target observed failures (C01-R2, C11-R4). Basis: Chen et al. 2023, arXiv:2304.05128.
Acceptance scenarios: Runs on the stored records offline; every record is counted (with diagnostics, without, unreadable); output is deterministic; a planted record with an unredacted canary string makes the tool refuse; tests named here pass.
Failure that must be detectable: A stored record is skipped silently, or a code is counted without a registry entry. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-172), preamble S2. Record these answers; ask nothing.
Q1: Too few records? A: Reported with n per cell; the table is observational and feeds the fix ranking only, never a rate claim on its own.
Q2: Why not scan the evidence tree directly? A: One loader: the R6-220 corpus loader already enumerates and hashes every recorded source; this tool reads that list so counts agree with E13 and E58.
Q3: Overlap with E13? A: E13 counts refusal and repair rates overall; this counts per diagnostic code and maps codes to the grammar.
Q4: Lint lines like `lint.range.role_gate | 33:1 | ...`? A: Parsed into code and locator; free text is not stored.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-172), preamble S3. Design: Mine every stored redacted Round 5 attempt that carries MGL diagnostics (the records yielded by the R6-220 corpus loader scripts/r6/corpus/loader.py, and only the sources its census lists: MG-642 real-song stages and wire logs, MG-375 and MG-286 wire logs, the MG-201 session transcript, the stored MG-624 refused plan .autonomy/evidence/MG-642/real-song/stages/S1.turn1.refused.json and the refusal rows of docs/lab/p1/RESULTS.md; records the census grades unbindable are still read for their diagnostic lines and counted under that grade; no own scan of the evidence tree and no source the census does not list) at 0 USD and with no provider call: per attempt the provider and recorded model id, stage, turn (first or repair), each diagnostic code with its R6-169 registry stage and grammar production, and whether the next turn removed it; output a per-code frequency table (first turn vs repair turn, per provider), a mapping of codes to productions and rule families, and the repair-turn removal rate per code; records without diagnostics are counted, not dropped; the tool reads only redacted fields and writes no MGL text into the report beyond the diagnostic line. Governance-only: Python under scripts/r6/mgl/ with `python -I`, standard library only, no C++ or CMake, so the Qt-free core is untouched. mine_diagnostics.py iterates the R6-220 loader's records, parses each diagnostic line into code and locator, joins codes to the R6-169 registry and writes the taxonomy table. Tests run it on a small fixture copied from the record schema with planted diagnostics, a record without diagnostics and a planted unredacted canary that must make the tool refuse.
Files: scripts/r6/mgl/mine_diagnostics.py, tests/r6/mgl/taxonomy/, docs/lab/round6/mgl-error-taxonomy.md. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Stored redacted Round 5 attempts only; no new calls.
Deliverables: docs/lab/round6/mgl-error-taxonomy.md, tests/r6/mgl/taxonomy/taxonomy.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-172), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-172), preamble S5. Named tests (test-first): governance.r6_mgl_mine_diagnostics, governance.r6_mgl_mine_diagnostics_redaction.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-172), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-172), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_mgl_mine_diagnostics|governance\.r6_mgl_mine_diagnostics_redaction)"` gives Total Tests: 2. Run with `R6RX='^^(governance\.r6_mgl_mine_diagnostics^|governance\.r6_mgl_mine_diagnostics_redaction)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-172), preamble S8.
```

<a id="r6-173"></a>

## R6-173 - Agent-facing MGL studio commands and grammar bundle

- **Brief**: theme T28 (MGL language robustness and formal semantics); Round 6 MGL language robustness; kind build; cost offline; paper reasons C05-R1, C01-R2, C03-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-032, R6-061, R6-166, R6-167, R6-168, R6-169, R6-170
- **Tests (5)**: `cli.r6_mgl_grammar`, `cli.r6_mgl_diagnostics_explain`, `cli.r6_mgl_fuzz_modes`, `cli.r6_mgl_repair_offline`, `mcp.r6_mgl_grammar_tool`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-173) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Agent-facing MGL studio commands and grammar bundle.
Why: theme T28 (MGL language robustness and formal semantics); moves paper reasons C05-R1, C01-R2, C03-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: an agent can fetch the complete grammar and an explanation of any diagnostic, and experiments can fuzz, round-trip, validate and run repair turns, all through the studio CLI or MCP (C05-R1, C01-R2).
Acceptance scenarios: Outputs are byte-identical to the committed docs/mgl/grammar files; `--explain` covers every registered code; `fuzz --mode bytes` gives the same case results as the legacy `midigenesis mgl fuzz` on the same seed; `repair` refuses any provider other than mock (exit 7); the MCP tool is read-only and offline; every outcome maps to an R6-061 exit class; no outbound connection.
Failure that must be detectable: The CLI or MCP grammar differs from the committed file, a code has no explanation, an experiment step needs a command outside the studio family, or `repair` reaches a live provider. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-173), preamble S2. Record these answers; ask nothing.
Q1: New MCP tool budget? A: One read-only tool; role subsets that need it swap it in within the 20-tool limit.
Q2: Prompt-kit change? A: A pointer paragraph only; prompt A/B effects are not claimed here.
Q3: Why not a `midigenesis mgl` subcommand? A: Owner requirement 4 and the review: experiments call one command table, the R6-061 studio family; the legacy `midigenesis mgl` commands stay as they are.
Q4: Handler file? A: src/cli/studio_mgl.cpp, matched by the studio_*.cpp collection, so no CMake edit.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-173), preamble S3. Design: Group `mgl` in the R6-061 studio table, so every MGL instrument an experiment uses is a `midigenesis_ws studio mgl <verb>` command: `grammar --format ebnf|json`, `diagnostics --list|--explain <code>`, `fuzz --mode grammar|uniform|bytes` (bytes calls the MG-166 robustness API in src/mgl/robustness.cpp, so the baseline runs through the same CLI), `roundtrip` (the five properties), `validate --fixes` (diagnostics with the optional fix fields) and `repair --provider mock --info code|locator|hint|fix` (one repair turn: the document and its diagnostics at the chosen information level go to the frozen mechanical repairer scripted on the mock provider (R6-032), the reply is validated and scored; never a live provider). JSON in and out in the mg.studio.cli/1 envelope, batch mode through `studio run --script`, run manifest. Exit codes are the R6-061 classes only (0 ok, 2 usage, 3 io, 4 parse, 5 validation, 7 refused, 8 consent, 9 budget, 10 provider failure without fallback); verdicts (fuzz finding, repair success, rule holds) are JSON `outcome` fields, never new exit codes. One read-only MCP tool `mgl_grammar` returns the grammar JSON and the registry entry for a code (within the 20-tool role subsets); docs/mgl/README.md points to the bundle so a Claude Code session can write valid MGL from the grammar instead of examples alone. Thin studio and MCP wrappers over mg_core (Qt-free) following the R6-061 conventions; no Qt, no network. Qt-free: the handler lives in the mg_studio_cli library (src/cli/studio_*.cpp, collected by src/cli/studio_sources.cmake, links mg_core only) and calls public mg_core APIs; the legacy `midigenesis` commands are unchanged.
Files: src/cli/studio_mgl.cpp, src/mcp/mgl_tools.cpp, tests/r6/mgl/cli/, docs/mgl/README.md. Boundary (P2): Qt-free non-core: cli, mcp.
Data and fixtures: Generated grammar and registry files; R6-169 seeded documents; R6-032 mock scripts.
Deliverables: docs/lab/round6/contracts/mgl-studio-cli.md. Evidence: cli.r6_mgl_grammar golden output.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-173), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-173), preamble S5. Named tests (test-first): cli.r6_mgl_grammar, cli.r6_mgl_diagnostics_explain, cli.r6_mgl_fuzz_modes, cli.r6_mgl_repair_offline, mcp.r6_mgl_grammar_tool.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-173), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-173), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_mgl_grammar|cli\.r6_mgl_diagnostics_explain|cli\.r6_mgl_fuzz_modes|cli\.r6_mgl_repair_offline|mcp\.r6_mgl_grammar_tool)"` gives Total Tests: 5. Run with `R6RX='^^(cli\.r6_mgl_grammar^|cli\.r6_mgl_diagnostics_explain^|cli\.r6_mgl_fuzz_modes^|cli\.r6_mgl_repair_offline^|mcp\.r6_mgl_grammar_tool)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-173), preamble S8.
```

<a id="r6-174"></a>

## R6-174 - E49 MGL grammar-fuzz census

- **Brief**: theme T28 (MGL language robustness and formal semantics); Round 6 MGL language robustness; kind experiment; cost offline; paper reasons C01-R2, C05-R3, C20-R3, C03-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-061, R6-167, R6-168, R6-173, R6-230
- **Tests (1)**: `research.r6_e49`
- **Experiment**: E49 (experiments-r6.md#e49, entry sha256 `8c96d18a04aaf5255505b7dba33dcb55cbb929403945cac4e257d9df7bc57443`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-174) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E49 MGL grammar-fuzz census.
Why: theme T28 (MGL language robustness and formal semantics); moves paper reasons C01-R2, C05-R3, C20-R3, C03-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E49: Is the MGL pipeline crash-free and bounded on inputs derived from its published grammar, do grammar-derived sentences parse, and do formatting and representation changes round-trip? The feature runs the preregistered entry E49 (experiments-r6.md#e49, entry sha256 `8c96d18a04aaf5255505b7dba33dcb55cbb929403945cac4e257d9df7bc57443`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded (including null or contrary) with manifest.
Failure that must be detectable: See E49 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-174), preamble S2. Record these answers; ask nothing.
Q1: Product bugs found? A: Reported as the result with shrunk inputs; fixes are separate bugs and never re-run into this entry.
Q2: Time budget changes? A: Frozen in the entry; a case over budget is a finding, not an exclusion.
Q3: Baseline settings? A: MG-166 defaults through `studio mgl fuzz --mode bytes` with the case count matched to the grammar arm.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-174), preamble S3. Design: Run E49 through the R6-002 runner calling only `midigenesis_ws studio mgl fuzz --mode grammar|uniform|bytes` and `studio mgl roundtrip` (bytes mode is the MG-166 mutation baseline): valid derivations, invalid-by-construction mutants and seeds from R6-004 and stored Round 5 MGL through every stage with crash, time, diagnostic-bound, stability and round-trip checks. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E49`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e49/, docs/lab/round6/results/E-49/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); R6-167 generated sentences; stored Round 5 MGL as seeds.
Registered analysis: from E49 (experiments-r6.md#e49, entry sha256 `8c96d18a04aaf5255505b7dba33dcb55cbb929403945cac4e257d9df7bc57443`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-49/result.md, docs/lab/round6/results/E-49/counterexamples/.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-174), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-174), preamble S5. Named tests (test-first): research.r6_e49.
Experiment order: freeze check of E49, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-174), preamble S6. Compare plan.md `Registered analysis` with E49.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-174), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e49)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e49)'`.
Experiment: `python -I scripts/r6/run_experiment.py E49` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-174), preamble S8. Report the outcome of E49 with its quoted Back-to-the-paper field.
```

<a id="r6-175"></a>

## R6-175 - E50 diagnostic information and fix effectiveness in a repair loop

- **Brief**: theme T28 (MGL language robustness and formal semantics); Round 6 MGL language robustness; kind experiment; cost offline; paper reasons C05-R3, C06-R1, C02-R4, C01-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-032, R6-061, R6-170, R6-172, R6-173, R6-230, R6-127
- **Tests (1)**: `research.r6_e50`
- **Experiment**: E50 (experiments-r6.md#e50, entry sha256 `4099494402b9d7a3111d073ce3675bb68afe40a22521e07fcd03cad55f0a4706`); weight contrast; family C05-R3; moves C05-R3

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-175) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E50 diagnostic information and fix effectiveness in a repair loop.
Why: theme T28 (MGL language robustness and formal semantics); moves paper reasons C05-R3, C06-R1, C02-R4, C01-R2 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E50: Does richer diagnostic information (locator, message, hint, machine-applicable fix) raise one-turn repair success of invalid MGL by a frozen mechanical repairer without collateral change? The feature runs the preregistered entry E50 (experiments-r6.md#e50, entry sha256 `4099494402b9d7a3111d073ce3675bb68afe40a22521e07fcd03cad55f0a4706`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded (including null or contrary) with manifest.
Failure that must be detectable: See E50 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-175), preamble S2. Record these answers; ask nothing.
Q1: What does the mock repairer show? A: Whether the diagnostic carries enough information for a fixed mechanical policy to repair; it is a property of the diagnostics, not of any language model.
Q2: Repairer policy frozen? A: Yes; its rules and sha256 are part of the entry, written before the run.
Q3: Recorded repair turns? A: E58 part 3 owns the recorded funnel; this entry measures the diagnostics with a fixed mechanical policy only.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-175), preamble S3. Design: Run E50 through the R6-002 runner calling only `midigenesis_ws studio mgl repair` and `studio mgl validate`: seeded and mined errors under four diagnostic-information arms, scored for one-turn repair and collateral change. The primary runs on the mock provider (a frozen scripted mechanical repairer, R6-032) and is a mechanism result about the information in the diagnostics, never a model result. Recorded model repair turns are not re-scored here: their funnel is E58 part 3 (block a10) on the MG-286 cells. A paid repairer is an optional extension (not part of pass; needs a new owner cap). Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E50`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e50/, docs/lab/round6/results/E-50/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-169 seeded error set (frozen) and R6-172 mined instances re-seeded into R6-004 songs.
Registered analysis: from E50 (experiments-r6.md#e50, entry sha256 `4099494402b9d7a3111d073ce3675bb68afe40a22521e07fcd03cad55f0a4706`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-50/result.md, docs/lab/round6/results/E-50/manifest.json, docs/lab/round6/results/E-50/per-code.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-175), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-175), preamble S5. Named tests (test-first): research.r6_e50.
Experiment order: freeze check of E50, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-175), preamble S6. Compare plan.md `Registered analysis` with E50.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-175), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e50)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e50)'`.
Experiment: `python -I scripts/r6/run_experiment.py E50` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-175), preamble S8. Report the outcome of E50 with its quoted Back-to-the-paper field.
```

<a id="r6-176"></a>

## R6-176 - Frozen theory definitions spec and constructed labelled fixtures

- **Brief**: theme T29 (Music-theory checker validation); Round 6 music-theory checker validation; kind build; cost offline; paper reasons C15-R1, C15-R4, C13-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001, R6-004
- **Tests (3)**: `governance.r6_theory_fixtures_manifest`, `governance.r6_theory_definitions_frozen`, `core.r6_theory_fixtures_load`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-176) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Frozen theory definitions spec and constructed labelled fixtures.
Why: theme T29 (Music-theory checker validation); moves paper reasons C15-R1, C15-R4, C13-R1 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: every theory rule and the key estimate can be scored against labels known by construction, including near misses, under definitions fixed before any checker exists (C15-R4, C13-R1). Basis: Huron 2001, doi:10.1525/mp.2001.19.1.1; Basis: Krumhansl & Kessler 1982, doi:10.1037/0033-295X.89.4.334; Temperley 1999, doi:10.2307/40285812; Albrecht & Shanahan 2013, doi:10.1525/mp.2013.31.1.59.
Acceptance scenarios: The definitions spec cites a source for every rule and has at least one hand-worked example per rule; its sha256 is in the manifest and the governance check fails if it changes; at least 200 positives and 200 hard negatives per rule in the test split and 4,320 key passages; every label carries its construction parameters; manifest hashes match; no passage is derived from an existing piece.
Failure that must be detectable: A label disagrees with its construction parameters, a rule lacks hard negatives, or the definitions spec changes after it is frozen. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-176), preamble S2. Record these answers; ask nothing.
Q1: Who decides the labels? A: The construction: each planted instance is created by an operation with a known rule label; no checker output is used as a label.
Q2: Definition source? A: Only the cited works above, with page or section locators; a rule the sources do not define precisely gets an explicit documented convention, marked as a convention.
Q3: Accidental instances? A: Generation rejects passages containing unplanted instances by an exhaustive brute-force check of the definition, recorded per passage.
Q4: MGL or SMF? A: SMF and plain JSON note lists for checkers, MGL where the passage is expressible, so CLI and MCP paths are tested.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-176), preamble S3. Design: First, a written definitions spec (docs/lab/round6/contracts/theory-definitions.md) stating every rule (parallel fifths, parallel octaves and unisons, hidden (direct) fifths and octaves in the outer voices, voice crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, unresolved leading tone, unresolved chordal seventh, and cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive)) and the key-finding procedure from cited sources only (Huron 2001 for the voice-leading rules; Krumhansl and Kessler 1982, Temperley 1999 and Albrecht and Shanahan 2013 for key profiles), with hand-worked examples for each rule and the shared located-finding JSON schema; it is frozen with its sha256 in the manifest before any fixture, reference checker or product checker is written, and later features may not change it (governance hash check). Then a seeded generator of small constructed passages (two-voice, four-voice chorale-style, and pop textures of melody, chords and bass) with planted, labelled instances of every rule and of keys: positives at known bar, beat and voices; hard negatives (near misses: contrary fifths, fifths across a rest, fifth to twelfth by contrary motion, static doubled octaves, leading tone in an inner voice moving down by the inner-voice exception, crossing for one onset only, spacing exactly an octave); key passages in all 24 keys in six classes (clear diatonic, melody only, bass and chords only, modal Dorian and Mixolydian, relative-pair ambiguous, chromatic and pentatonic controls) at 2, 4 and 8 bars, plus contradiction cases whose chord map is in a different key than the notes; labels come from construction only, written to JSON beside each SMF, MGL and plain JSON note-list file; development and test splits fixed by seed; sha256 manifest. Governance and fixtures: Python with `python -I`, standard library only; files read by mg_core tests, the reference checkers and the CLI. No C++ or CMake change, so the Qt-free core is untouched; the development and test splits are generated from the frozen definitions with a fixed seed and hashed in a manifest before any checker is written. The governance test regenerates both splits and checks the manifest hashes.
Files: tests/r6/theory/fixtures/, scripts/r6/theory/make_fixtures.py, docs/lab/round6/contracts/theory-fixtures.md, docs/lab/round6/contracts/theory-definitions.md. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Generated by the script from seeds of the 20261203 family; no copied music or corpora.
Deliverables: tests/r6/theory/fixtures/manifest.json, docs/lab/round6/contracts/theory-definitions.md, docs/lab/round6/contracts/theory-fixtures.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-176), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-176), preamble S5. Named tests (test-first): governance.r6_theory_fixtures_manifest, governance.r6_theory_definitions_frozen, core.r6_theory_fixtures_load.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-176), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-176), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_theory_fixtures_manifest|governance\.r6_theory_definitions_frozen|core\.r6_theory_fixtures_load)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_theory_fixtures_manifest^|governance\.r6_theory_definitions_frozen^|core\.r6_theory_fixtures_load)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-176), preamble S8.
```

<a id="r6-177"></a>

## R6-177 - Single key-estimate module with shipped and notes-only modes

- **Brief**: theme T29 (Music-theory checker validation); Round 6 music-theory checker validation; kind build; cost offline; paper reasons C01-R4, C01-R3, C13-R1, C03-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001, R6-176, R6-178
- **Tests (3)**: `core.r6_key_modes`, `core.r6_key_shipped_equivalence`, `core.r6_key_notes_only_ignores_chords`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-177) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Single key-estimate module with shipped and notes-only modes.
Why: theme T29 (Music-theory checker validation); moves paper reasons C01-R4, C01-R3, C13-R1, C03-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: one key module whose chord-map dependence is an explicit, selectable mode, so the realised-key check can be non-circular and every caller states which mode it used (C01-R4, C03-R3). Basis: Krumhansl & Kessler 1982, doi:10.1037/0033-295X.89.4.334; Temperley 1999, doi:10.2307/40285812; Albrecht & Shanahan 2013, doi:10.1525/mp.2013.31.1.59.
Acceptance scenarios: The shipped mode returns exactly estimateKey's result on every existing golden and on the R6-004 songs; changing only the chord map leaves the notes_only result byte-identical; each profile set reproduces the published profile values; bass_weight and final_root_boost appear in every result's metadata; no existing metric value or golden changes.
Failure that must be detectable: The notes_only mode changes when only the chord map changes, the shipped mode differs from estimateKey, or a second key estimator is added elsewhere. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-177), preamble S2. Record these answers; ask nothing.
Q1: Default mode for existing callers? A: Unchanged: structure_adherence.cpp keeps estimateKey (shipped); new realised-key checks use notes_only.
Q2: Why keep the bass weight in notes_only? A: It reads only notes and track roles; it is documented as a deviation from pure counting and E52 measures bass_weight 1.0 as an ablation.
Q3: Where does the code live? A: src/analysis (mg_core, Qt-free), next to estimateKey; theory checkers call it through the header.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-177), preamble S3. Design: Extends the one key estimator of the product, which already has the two evidence modes on main (`estimateKey(composition, KeyEvidence)` with NotesAndFinalChord and NotesOnly, include/midigenesis/analysis/analysis.h, 5133b933): `mg::analysis::estimateKeyWith(composition, KeyOptions)` with `mode = shipped | notes_only` mapping byte-identically onto those two KeyEvidence values and `profile = kk | temperley | as` (Krumhansl-Kessler, Temperley 1999, Albrecht-Shanahan 2013; published values entered with their source) and duration weighting. Its two deviations from pure pitch-class counting are documented parameters: `bass_weight` (2.0 in both modes by default, as shipped; it reads the track role, not the chord map; 1.0 selectable) and `final_root_boost` (x1.25 on the pitch class of the last chord-map root; shipped mode only, absent in notes_only). `estimateKey` (src/analysis/analysis.cpp) becomes a wrapper for the shipped mode with byte-identical results. The mode is selectable by every caller; the adherence instrument keeps calling KeyEvidence::NotesOnly directly and does not wait for this feature (lead decision D4: off the critical path); cadence checks call the same module, so no second key estimator exists. mg_core analysis module (Qt-free, no I/O): pure functions in key_estimate.cpp behind key_estimate.h, and estimateKey in analysis.cpp delegates to the shipped mode. Core tests prove byte-identical shipped results on every golden, chord-map invariance of notes_only and the published profile values.
Files: src/analysis/key_estimate.cpp, include/midigenesis/analysis/key_estimate.h, src/analysis/analysis.cpp, tests/r6/theory/key/. Boundary (P2): mg_core (Qt-free): analysis.
Data and fixtures: R6-176 development split (key passages and contradiction cases) and R6-004 songs.
Deliverables: docs/lab/round6/contracts/key-estimate.md. Evidence: tests/r6/theory/key/ ctest logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-177), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-177), preamble S5. Named tests (test-first): core.r6_key_modes, core.r6_key_shipped_equivalence, core.r6_key_notes_only_ignores_chords.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-177), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-177), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_key_modes|core\.r6_key_shipped_equivalence|core\.r6_key_notes_only_ignores_chords)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_key_modes^|core\.r6_key_shipped_equivalence^|core\.r6_key_notes_only_ignores_chords)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-177), preamble S8.
```

<a id="r6-178"></a>

## R6-178 - Reference theory checkers built from the frozen definitions spec

- **Brief**: theme T29 (Music-theory checker validation); Round 6 music-theory checker validation; kind build; cost offline; paper reasons C13-R1, C15-R4, C20-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-176
- **Tests (3)**: `governance.r6_theory_reference`, `governance.r6_theory_reference_selftest`, `governance.r6_theory_reference_frozen`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-178) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Reference theory checkers built from the frozen definitions spec.
Why: theme T29 (Music-theory checker validation); moves paper reasons C13-R1, C15-R4, C20-R2 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: each product checker gets a second implementation fixed in advance, so disagreement analysis is not the product agreeing with itself after the fact (C13-R1, C20-R2). Both are written by agents from the same spec, so independence is procedural (frozen spec, build order, no code access, separate tests), not a different human author; agreement with the product is therefore reported as inter-implementation agreement, never as accuracy. Basis: Huron 2001, doi:10.1525/mp.2001.19.1.1; Basis: Krumhansl & Kessler 1982, doi:10.1037/0033-295X.89.4.334; Temperley 1999, doi:10.2307/40285812; Albrecht & Shanahan 2013, doi:10.1525/mp.2013.31.1.59.
Acceptance scenarios: Every rule passes the hand-worked examples of the definitions spec and the R6-176 development split labels; outputs follow the shared finding schema; the protocol lists the sources read; the frozen hashes match; tests named here pass.
Failure that must be detectable: The reference reads product code, changes after it is frozen, or fails a hand-worked example. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-178), preamble S2. Record these answers; ask nothing.
Q1: Why Python? A: A different language and a separate code base from the C++ checkers reduce shared mistakes; the standard library keeps it offline.
Q2: Third-party music library? A: No: standard library only, no option (no download and no licence decision).
Q3: Disagreements with the definitions spec? A: The spec wins; both implementations are scored against construction labels in E51, which is the only accuracy measure.
Q4: Relation to tests/oracles? A: Independent of the existing oracle, which predates Round 6 and serves as a third, external anchor; E51 reports three-way agreement where the oracle covers a rule.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-178), preamble S3. Design: A separate implementation of every rule and the key procedure in Python (standard library only, no third-party package), written only from the frozen definitions spec (docs/lab/round6/contracts/theory-definitions.md) and its cited sources. It is built before any product checker exists (the product checker, key-module and theory-CLI features depend on this one), so its author cannot see that code; the protocol also forbids reading src/theory, src/analysis/metric_voice.cpp, src/analysis/analysis.cpp and tests/oracles/metric_family_oracle.py and records author, sources read and date. Input is the plain JSON note list of the R6-176 fixtures; output is the located-finding JSON schema of the spec. The reference ships with its own tests and is frozen when this feature closes: the sha256 of every file under tests/r6/theory/reference/ goes into the protocol and a governance check fails if a later feature changes it. Governance-only: Python under tests/r6/theory/reference with `python -I`, standard library only; no C++ or CMake, so the Qt-free core is untouched. The reference is written from the frozen definitions spec before any product checker exists and its hash is frozen. Self-tests run it on hand-constructed cases from the definitions spec.
Files: tests/r6/theory/reference/, docs/lab/round6/contracts/theory-reference-protocol.md. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Hand-worked examples in the definitions spec; R6-176 development split.
Deliverables: tests/r6/theory/reference/, docs/lab/round6/contracts/theory-reference-protocol.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-178), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-178), preamble S5. Named tests (test-first): governance.r6_theory_reference, governance.r6_theory_reference_selftest, governance.r6_theory_reference_frozen.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-178), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-178), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_theory_reference|governance\.r6_theory_reference_selftest|governance\.r6_theory_reference_frozen)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_theory_reference^|governance\.r6_theory_reference_selftest^|governance\.r6_theory_reference_frozen)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-178), preamble S8.
```

<a id="r6-179"></a>

## R6-179 - E51 theory-checker precision, recall and disagreement

- **Brief**: theme T29 (Music-theory checker validation); Round 6 music-theory checker validation; kind experiment; cost offline; paper reasons C15-R4, C15-R1, C13-R1, C03-R1, C02-R3, C17-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-061, R6-178, R6-216, R6-217, R6-218, R6-230, R6-127
- **Tests (1)**: `research.r6_e51`
- **Experiment**: E51 (experiments-r6.md#e51, entry sha256 `25111aa66204adcaa371dfc001b4f56ea37ff6c40c86f08a84bc823a3b50545a`); weight contrast; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-179) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E51 theory-checker precision, recall and disagreement.
Why: theme T29 (Music-theory checker validation); moves paper reasons C15-R4, C15-R1, C13-R1, C03-R1, C02-R3, C17-R3 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E51: How accurately do the product's theory checkers find planted instances of parallel fifths, parallel octaves and unisons, hidden (direct) fifths and octaves in the outer voices, voice crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, unresolved leading tone, unresolved chordal seventh, and cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive), and where do they disagree with an independent reference implementation? The feature runs the preregistered entry E51 (experiments-r6.md#e51, entry sha256 `25111aa66204adcaa371dfc001b4f56ea37ff6c40c86f08a84bc823a3b50545a`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded (including null or contrary) with manifest.
Failure that must be detectable: See E51 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-179), preamble S2. Record these answers; ask nothing.
Q1: Disagreement adjudication on unlabelled songs? A: By the written definition applied by a third mechanical brute-force check; no listening and no judgement calls; categories are reported as counts, not as accuracy.
Q2: Threshold tuning? A: On the development split only, frozen before the test split is read.
Q3: Failing rule? A: Named in the result and on its metric card; product fixes are separate bugs.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-179), preamble S3. Design: Run E51 through the R6-002 runner calling only `midigenesis_ws studio theory check` and `studio theory export-notes`, plus the frozen reference checkers on the exported note lists, on the R6-176 test split and on unlabelled R6-004 songs and engine output: per-rule precision and recall against construction labels with Wilson intervals (the only accuracy measure), and product-reference agreement reported as descriptive inter-implementation agreement with categorised disagreements. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E51`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e51/, docs/lab/round6/results/E-51/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-176 test split (frozen); R6-004 songs; engine output from R6-004 briefs.
Registered analysis: from E51 (experiments-r6.md#e51, entry sha256 `25111aa66204adcaa371dfc001b4f56ea37ff6c40c86f08a84bc823a3b50545a`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-51/result.md, docs/lab/round6/results/E-51/disagreements.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-179), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-179), preamble S5. Named tests (test-first): research.r6_e51.
Experiment order: freeze check of E51, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-179), preamble S6. Compare plan.md `Registered analysis` with E51.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-179), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e51)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e51)'`.
Experiment: `python -I scripts/r6/run_experiment.py E51` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-179), preamble S8. Report the outcome of E51 with its quoted Back-to-the-paper field.
```

<a id="r6-180"></a>

## R6-180 - E52 key-estimation accuracy, agreement and chord-map circularity

- **Brief**: theme T29 (Music-theory checker validation); Round 6 music-theory checker validation; kind experiment; cost offline; paper reasons C01-R4, C01-R3, C13-R1, C20-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-007, R6-061, R6-177, R6-178, R6-218, R6-230, R6-127
- **Tests (1)**: `research.r6_e52`
- **Experiment**: E52 (experiments-r6.md#e52, entry sha256 `afe74bb46dadee13d9bb14d4e234dc901dc87633b594f730f6cc1bc3a566e08a`); weight contrast; family C01-R4; moves C01-R4

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-180) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E52 key-estimation accuracy, agreement and chord-map circularity.
Why: theme T29 (Music-theory checker validation); moves paper reasons C01-R4, C01-R3, C13-R1, C20-R2 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E52: How accurate is the shipped key estimate on constructed passages, does it agree with an independent key finder, and does it follow the declared chord map when notes and chords disagree? The feature runs the preregistered entry E52 (experiments-r6.md#e52, entry sha256 `afe74bb46dadee13d9bb14d4e234dc901dc87633b594f730f6cc1bc3a566e08a`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; result recorded (including null or contrary) with manifest.
Failure that must be detectable: See E52 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-180), preamble S2. Record these answers; ask nothing.
Q1: Modal passages? A: Scored for tonic only and reported separately; not in the primary.
Q2: Ambiguous relative pairs? A: Separate class; partial credit table reported, excluded from the primary.
Q3: Consequence for R6-007? A: None to its design: R6-007 already uses KeyEvidence::NotesOnly, which R6-177's notes_only mode reproduces byte for byte. E52 measures that mode; classes where it misses keys are reported by R6-007 as low confidence, and the shipped mode's chord-following is reported as a property of estimateKey and its existing callers.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-180), preamble S3. Design: Run E52 through the R6-002 runner calling only `midigenesis_ws studio theory key` in notes_only and shipped modes with three profile sets and both bass weights, plus the frozen reference key finder, on the 4,320 R6-176 key passages and the contradiction cases. It runs before any experiment that cites the realised-key check. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E52`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e52/, docs/lab/round6/results/E-52/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-176 key passages (frozen).
Registered analysis: from E52 (experiments-r6.md#e52, entry sha256 `afe74bb46dadee13d9bb14d4e234dc901dc87633b594f730f6cc1bc3a566e08a`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-52/result.md, docs/lab/round6/results/E-52/manifest.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-180), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-180), preamble S5. Named tests (test-first): research.r6_e52.
Experiment order: freeze check of E52, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-180), preamble S6. Compare plan.md `Registered analysis` with E52.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-180), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e52)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e52)'`.
Experiment: `python -I scripts/r6/run_experiment.py E52` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-180), preamble S8. Report the outcome of E52 with its quoted Back-to-the-paper field.
```

<a id="r6-181"></a>

## R6-181 - Operator guide for research sessions (written contract, no enforcement)

- **Brief**: theme T30 (Claude Code sessions as experiment operators); Round 6 agent-session experiment harness; kind research-only; cost offline; paper reasons C20-R3, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-001, R6-002, R6-032, R6-061, R6-062, R6-076
- **Tests (1)**: `docs.r6_operator_guide_commands`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-181) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Operator guide for research sessions (written contract, no enforcement).
Why: theme T30 (Claude Code sessions as experiment operators); moves paper reasons C20-R3, C20-R4 (inventory.md).
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: a research session has one short, written procedure for producing recorded, frozen, replayable results (C20-R3), and the steps that make results trustworthy are named in one place (C20-R4). Basis: Pineau et al. 2021, arXiv:2003.12206 (complete, runnable procedures); Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285 (record every step).
Acceptance scenarios: The guide covers offline providers, recording through the client, freeze before run, plan, replay and the stop rule; every op.py verb, studio command and skill it names exists in op-cli.md, the R6-062 catalog and .claude/skills/; it states that no guard is used; tests named here pass.
Failure that must be detectable: The guide names a command, verb or skill that does not exist, or omits freeze-before-run or replay. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-181), preamble S2. Record these answers; ask nothing.
Q1: Is the guide enforced? A: No. No safety guard is used (owner decision 2026-12-03): no hook, settings entry, marker file or command-refusing profile is installed, and the session works under the desktop app's ordinary permission prompts. An operator trail is cited only when its transcript chain verifies, its entry was frozen, its agent-free replay (R6-185) is identical and its result equals the agent-free pipeline result; that checks outcomes, not behaviour, and the pipeline stays the source of record.
Q2: May the research session commit? A: Yes, its own docs/lab/** files on its own branch with ordinary git and the app's normal prompts. Product-side results under docs/lab/round6/results/ are committed by the engineering lead after replay and pipeline comparison.
Q3: Studio write commands? A: Run them against the scratch copy of the fixture project the plan names (`--project out/r6-operator/<session>/proj`), never the repo's fixtures, so replay can recreate the state.
Q4: Does operator evidence involve spending or going online? A: No. The client and op.py offer `studio provider select` only with `mock:` or `replay:` arguments and have no verb that records consent, raises a budget or opens a non-loopback connection, and an operator trail is cited only when every recorded provider call used a mock or replay arm. The session itself is not restricted; the project's offline rules apply to it as to any session. A paid or live-local operator run is an optional extension (not part of pass; needs a new owner cap).
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-181), preamble S3. Design: Write a short operator guide for a research Claude Code session (the Claude desktop app (Code tab) session opened on the research worktree, or a terminal `claude` session started in the same worktree; neither needs a command-line flag, a hook or any .claude/ settings change): what it should do so its results can count as evidence. Work offline with the mock (R6-032) and replay providers only; write experiment scripts, MGL test songs, preregistration drafts and results write-ups under docs/lab/** of its own worktree; reach the studio from scripts through scripts/r6/studio_client.py (R6-196) so every call is recorded, or through `python -I scripts/r6/operator/op.py`; scaffold with `op.py new-experiment`, fill all 16 fields, freeze with `op.py freeze` before the first run and never edit a frozen entry (a change is a new entry); show the dry-run plan (`op.py plan`) before running; after a run verify the transcript chain, replay it agent-free (R6-185) and report hashes and outcomes as the runner wrote them; stop and report on any exit code outside the plan's expected set or any replay mismatch, never retry with changed arguments; leave product code, tests and frozen Round 6 entries to the engineering session. No safety guard is used (owner decision 2026-12-03): no hook, settings entry, marker file or command-refusing profile is installed, and the session works under the desktop app's ordinary permission prompts. The guide is advice and a checklist, not a policy: nothing reads it at run time. A docs test checks that every command the guide names exists (op.py verbs, catalogued studio commands, skill names). Architecture: a Markdown guide (docs/lab/round6/operator/operator-contract.md) plus a `python -I` docs test under tests/r6/operator/guide/ that reads the R6-062 `studio --help --json` catalog and the op.py verb table and checks every command the guide names exists. Qt-free boundary: no C++ or CMake, no .claude/ settings change, nothing enforced. Tests: docs.r6_operator_guide_commands fails on a guide command missing from the catalog or the verb table.
Files: docs/lab/round6/operator/operator-contract.md, tests/r6/operator/guide/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: The R6-062 catalog and the op.py verb list at the frozen revision.
Deliverables: docs/lab/round6/operator/operator-contract.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-181), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-181), preamble S5. Named tests (test-first): docs.r6_operator_guide_commands.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-181), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-181), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(docs\.r6_operator_guide_commands)"` gives Total Tests: 1. Run with `R6RX='^^(docs\.r6_operator_guide_commands)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-181), preamble S8.
```

<a id="r6-182"></a>

## R6-182 - Operator wrapper: convenience entry point for recorded runs

- **Brief**: theme T30 (Claude Code sessions as experiment operators); Round 6 agent-session experiment harness; kind build; cost offline; paper reasons C20-R4, C20-R2, C12-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-181, R6-002, R6-061, R6-062, R6-076
- **Tests (4)**: `governance.r6_operator_wrapper_table`, `governance.r6_operator_wrapper_schema`, `governance.r6_operator_exit_codes`, `cli.r6_operator_wrapper_smoke`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-182) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Operator wrapper: convenience entry point for recorded runs.
Why: theme T30 (Claude Code sessions as experiment operators); moves paper reasons C20-R4, C20-R2, C12-R3 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: the operating agent has one small, documented interface whose every action is recorded (C20-R4), drives the product through the studio CLI (C20-R2), and keeps at-most-once behaviour (C12-R3). Basis: Yang et al. 2024, arXiv:2405.15793 (a small agent-computer interface with informative feedback); Saltzer and Schroeder 1975, doi:10.1109/PROC.1975.9939 (economy of mechanism).
Acceptance scenarios: Each verb runs on fixtures with the documented R6-061 exit code and op.py declares no code outside that table (governance.r6_operator_exit_codes); an unknown request exits 2 and a schema-invalid argument exits 5, each with the field named and no process started; a failing step ends the run with exit 0 and `result.outcome: step_unexpected_exit` naming the step, and is not retried; every started child appears in the transcript with its template id; the smoke test drives `midigenesis_ws studio info` and the R6-002 runner self-test through the wrapper; tests named here pass.
Failure that must be detectable: A started child is missing from the transcript, a schema-invalid request starts a process, or a failed step is retried. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-182), preamble S2. Record these answers; ask nothing.
Q1: Why a wrapper at all? A: One recording point is easy to check and to replay; it is for convenience and evidence, not to stop the session doing anything. No safety guard is used (owner decision 2026-12-03): no hook, settings entry, marker file or command-refusing profile is installed, and the session works under the desktop app's ordinary permission prompts.
Q2: Windows process start? A: subprocess with argv list, CREATE_NO_WINDOW, BelowNormal priority as the agent build rule; no cmd.exe or PowerShell in between.
Q3: Where do outputs go? A: out/r6-operator/<session>/ (gitignored); results copied into docs/lab/round6/results/E-NN/ only by the runner itself, as in the agent-free pipeline.
Q4: Unknown verbs or extra flags? A: Exit 2 (usage), or 5 (validation) for a schema-invalid argument; never ignored.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-182), preamble S3. Design: `python -I scripts/r6/operator/op.py` with verbs `plan`, `run`, `status`, `replay`, `verify` and `report` (later features add verbs to the same table: `new-experiment`/`freeze`; `plan` prints the R6-076 dry-run command list for the entry, with the argv, expected exit codes and pinned binaries per step, and stores its sha256 in the transcript header), JSON on stdout, diagnostics on stderr and no exit codes of its own (review finding N22): op.py uses only the R6-061 table, mapped as follows: 0 ok, including every completed check whose verdict is negative, which travels in `result.outcome` (`step_unexpected_exit` when a step's exit code is outside the plan's expected set, `replay_mismatch`, `chain_broken`); 2 usage (unknown verb, flag or request template); 3 io; 5 validation (schema-invalid argument, field named in the diagnostic); 7 refused/stale (replay on a different build without `--cross-build`); 1 internal error for a bug in op.py itself. It is a convenience entry point, not a capability gate: it runs the R6-002 runner, the R6-076 pipeline and `midigenesis_ws studio` commands from a table of argv templates so that the transcript and replay know the exact command; arguments are checked against the catalog schema so a typo fails early with the field named; children are started with an argv list (shell=False), the plan's pinned binary paths, offline defaults and the session scratch directory as working directory; at most 4 child processes at once; it never retries a failed step and never resends an uncertain provider-class request. The session may still call binaries directly; such calls are simply not recorded and do not count as operator evidence. Stdlib Python script plus a command-template module checked against the R6-062 catalog. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration inside the feature's own tests/r6/operator/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the operator scripts call the product only as child processes (the R6-002 runner, the R6-076 pipeline and `midigenesis_ws studio`), never by linking or importing product code.
Files: scripts/r6/operator/op.py, scripts/r6/operator/commands.py, docs/lab/round6/operator/op-cli.md, tests/r6/operator/wrapper/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-062 catalog; R6-002 runner self-test fixtures; workspace fixtures copied into scratch.
Assumptions (to plan.md `Assumptions`): Own exit codes? None: the earlier tool-local codes 20-24 are replaced by the R6-061 table (2, 5, 7) and by `result.outcome` values for negative verdicts, so a shell script reads one table across the studio CLI and the operator wrapper. Does operator evidence involve spending or going online? No. The client and op.py offer `studio provider select` only with `mock:` or `replay:` arguments and have no verb that records consent, raises a budget or opens a non-loopback connection, and an operator trail is cited only when every recorded provider call used a mock or replay arm. The session itself is not restricted; the project's offline rules apply to it as to any session. A paid or live-local operator run is an optional extension (not part of pass; needs a new owner cap).
Deliverables: docs/lab/round6/operator/op-cli.md. Evidence: cli.r6_operator_wrapper_smoke transcript.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-182), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-182), preamble S5. Named tests (test-first): governance.r6_operator_wrapper_table, governance.r6_operator_wrapper_schema, governance.r6_operator_exit_codes, cli.r6_operator_wrapper_smoke.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-182), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-182), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_operator_wrapper_table|governance\.r6_operator_wrapper_schema|governance\.r6_operator_exit_codes|cli\.r6_operator_wrapper_smoke)"` gives Total Tests: 4. Run with `R6RX='^^(governance\.r6_operator_wrapper_table^|governance\.r6_operator_wrapper_schema^|governance\.r6_operator_exit_codes^|cli\.r6_operator_wrapper_smoke)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-182), preamble S8.
```

<a id="r6-184"></a>

## R6-184 - Operator transcript as hash-chained evidence

- **Brief**: theme T30 (Claude Code sessions as experiment operators); Round 6 agent-session experiment harness; kind build; cost offline; paper reasons C20-R4, C19-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-182, R6-070, R6-076
- **Tests (3)**: `governance.r6_operator_transcript_schema`, `governance.r6_operator_transcript_chain`, `governance.r6_operator_transcript_redaction`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-184) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Operator transcript as hash-chained evidence.
Why: theme T30 (Claude Code sessions as experiment operators); moves paper reasons C20-R4, C19-R1 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: each operator-run result carries a tamper-evident record of exactly which commands produced it (C20-R4) and links revisions to their hashes (C19-R1), without storing model text. Basis: Schneier and Kelsey 1999, doi:10.1145/317087.317089 (hash-chained audit logs); Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285.
Acceptance scenarios: Transcripts validate against the schema; deleting, reordering or editing any record breaks verification at that record; a planted secret-like string in an argument is rejected by the wrapper before recording (redaction, not access control), and the transcript contains no free-text field beyond the fixed diagnostic codes; tests named here pass.
Failure that must be detectable: A tampered transcript verifies, or a transcript stores model or chat text. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-184), preamble S2. Record these answers; ask nothing.
Q1: Why no model text? A: Evidence must not depend on what the agent said; commands, exit codes and hashes suffice for replay, and leaving text out avoids storing personal or prompt content.
Q2: Relation to studio script transcripts (R6-070)? A: Studio script transcripts are embedded by hash as an output file of the step that ran `studio run`; the operator transcript does not duplicate their lines.
Q3: Signing? A: Hash chain only; a signature would need a key, which the operator must not hold.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-184), preamble S3. Design: Every `op.py` invocation appends to the session transcript out/r6-operator/<session>/transcript.jsonl (`mg.r6.operator.transcript/1`): a header with session id, operator-guide hash, plan hash, hashes of the r6-* skill files in use, wrapper version and the build identity (source commit, preset, compiler full version; the binary sha256 is recorded as information only, because MSVC binaries embed paths and link timestamps); per step the command template id, argv, environment digest, exit code, stdout and stderr sha256 and byte counts, output file paths relative to scratch with sha256, studio envelope `revision` and `content_hash`, runner result hash, and requests the wrapper or client rejected (unknown or schema-invalid) with their diagnostic code; each record carries the sha256 of the previous record (hash chain) and the final record the chain head; no model text, prompt, chat content or credentials are recorded; `op.py verify --chain` checks the chain. Stdlib transcript writer and verifier used by op.py. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration inside the feature's own tests/r6/operator/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the operator scripts call the product only as child processes (the R6-002 runner, the R6-076 pipeline and `midigenesis_ws studio`), never by linking or importing product code.
Files: scripts/r6/operator/transcript.py, docs/lab/round6/operator/schema/transcript.schema.json, tests/r6/operator/transcript/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Transcripts generated on fixtures by the wrapper tests; planted tamper cases.
Deliverables: docs/lab/round6/operator/schema/transcript.schema.json. Evidence: chain-tamper test log.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-184), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-184), preamble S5. Named tests (test-first): governance.r6_operator_transcript_schema, governance.r6_operator_transcript_chain, governance.r6_operator_transcript_redaction.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-184), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-184), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_operator_transcript_schema|governance\.r6_operator_transcript_chain|governance\.r6_operator_transcript_redaction)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_operator_transcript_schema^|governance\.r6_operator_transcript_chain^|governance\.r6_operator_transcript_redaction)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-184), preamble S8.
```

<a id="r6-185"></a>

## R6-185 - Deterministic agent-free operator replay

- **Brief**: theme T30 (Claude Code sessions as experiment operators); Round 6 agent-session experiment harness; kind build; cost offline; paper reasons C20-R1, C20-R4, C20-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-184, R6-070, R6-076, R6-079
- **Tests (3)**: `governance.r6_operator_replay_identity`, `governance.r6_operator_replay_detects`, `cli.r6_operator_replay`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-185) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Deterministic agent-free operator replay.
Why: theme T30 (Claude Code sessions as experiment operators); moves paper reasons C20-R1, C20-R4, C20-R3 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: the agent is removable from the evidence chain, because the recorded command list alone reproduces every non-volatile result (C20-R1, C20-R4) and a mismatch is reported, not hidden (C20-R3). Basis: Chen et al. 2015, doi:10.1145/2790077; O'Callahan et al. 2017, arXiv:1705.05937 (record and replay for re-execution); Collberg and Proebsting 2016, doi:10.1145/2812803 (repeatability is shown by re-running).
Acceptance scenarios: Replay of fixture transcripts is 100% identical on the same build; a planted nondeterministic step (a stub that prints the time) and a planted edited fixture are both reported as mismatches with the step and field named; replay never contacts a provider other than the recorded mock or replay arm; tests named here pass.
Failure that must be detectable: Replay of an unmodified transcript differs on a non-volatile field, or a planted nondeterministic step passes. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-185), preamble S2. Record these answers; ask nothing.
Q1: What may differ? A: Only the frozen volatile list shared with R6-079; anything else is a mismatch.
Q2: Different build? A: Replay compares the build identity in the header (source commit, preset, compiler full version, as for the R6-230 evidence build; never the binary sha256, which is informational) and refuses (exit 7, diagnostic `replay.build_mismatch`) on a different build unless `--cross-build` is given, which labels the report cross-build and never counts as identity evidence.
Q3: Rejected requests? A: Replayed as rejections: the replay checks the same request is rejected with the same diagnostic code.
Q4: Does any test need a live Claude Code session? A: No. Tests drive the wrapper, client, freeze step and replay with constructed JSON fixtures and a scripted non-LLM session driver (tests/r6/operator/driver/) that plays the research session's steps (scaffold, write script from templates, freeze, run); no live Claude session, provider API key or app budget is needed for pass. A run from a live desktop-app session is an optional extension (not part of pass; needs a new owner cap).
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-185), preamble S3. Design: `python -I scripts/r6/operator/replay.py <transcript.jsonl> --fresh <dir>` (also `op.py replay`) verifies the chain, recreates the scratch directory from the plan's inputs (fixture copies by sha256), and re-executes the recorded argv list in order with no agent, through the same command templates; per step it compares exit code, stdout sha256, output file sha256, studio revision content hash and runner result hash, ignoring only the frozen volatile-field list (start and end UTC, durations, host name, absolute paths, process ids and executable sha256 of build trees (the same frozen volatile-field list as R6-079)); studio script steps are additionally checked line by line with `studio replay` (R6-070); the report gives per-step identity and the first differing field; a result produced by an operator session counts as evidence only when its replay is fully identical. Stdlib replay engine sharing the command-template and transcript modules. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration inside the feature's own tests/r6/operator/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the operator scripts call the product only as child processes (the R6-002 runner, the R6-076 pipeline and `midigenesis_ws studio`), never by linking or importing product code.
Files: scripts/r6/operator/replay.py, docs/lab/round6/operator/replay.md, tests/r6/operator/replay/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Fixture transcripts from R6-184 tests; planted nondeterministic stub and edited fixture.
Deliverables: docs/lab/round6/operator/replay.md. Evidence: cli.r6_operator_replay report.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-185), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-185), preamble S5. Named tests (test-first): governance.r6_operator_replay_identity, governance.r6_operator_replay_detects, cli.r6_operator_replay.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-185), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-185), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_operator_replay_identity|governance\.r6_operator_replay_detects|cli\.r6_operator_replay)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_operator_replay_identity^|governance\.r6_operator_replay_detects^|cli\.r6_operator_replay)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-185), preamble S8.
```

<a id="r6-187"></a>

## R6-187 - Project Claude Code skills: experiment-family runbooks

- **Brief**: theme T30 (Claude Code sessions as experiment operators); Round 6 agent-session experiment harness; kind build; cost offline; paper reasons C20-R3, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-182, R6-185
- **Tests (3)**: `governance.r6_operator_skills_lint`, `governance.r6_operator_skills_commands`, `governance.r6_operator_skills_cover`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-187) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Project Claude Code skills: experiment-family runbooks.
Why: theme T30 (Claude Code sessions as experiment operators); moves paper reasons C20-R3, C20-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: a Claude Code session finds a complete, runnable procedure for each experiment family inside the repository (C20-R3), and the procedure itself is hashed into every transcript (C20-R4). Basis: Yang et al. 2024, arXiv:2405.15793 (the interface and its documentation change agent success); Pineau et al. 2021, arXiv:2003.12206 (complete, runnable procedures).
Acceptance scenarios: Every offline entry in the R6-076 registry is covered by exactly one family runbook; every command line in the skills parses as an existing op.py verb or catalogued studio command with schema-valid arguments; tests named here pass.
Failure that must be detectable: A skill names a command that does not exist, an entry that is not registered, or an offline registry entry is not covered. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-187), preamble S2. Record these answers; ask nothing.
Q1: Skill layout? A: Same as the existing .claude/skills/speckit-*/SKILL.md: one directory per skill with YAML frontmatter and Markdown body; family runbooks as supporting files.
Q2: Model invocation? A: The skills may be invoked by the model and by `/r6-run-experiment E-NN`; they never ask the agent to judge a result, only to report hashes and outcomes as written by the runner.
Q3: Overlap with the studio CLI cookbook (docs/cli/cookbook-experiments.md)? A: The cookbook teaches studio commands; the skills only call the wrapper and link to the cookbook for background.
Q4: Does operator evidence involve spending or going online? A: No. The client and op.py offer `studio provider select` only with `mock:` or `replay:` arguments and have no verb that records consent, raises a budget or opens a non-loopback connection, and an operator trail is cited only when every recorded provider call used a mock or replay arm. The session itself is not restricted; the project's offline rules apply to it as to any session. A paid or live-local operator run is an optional extension (not part of pass; needs a new owner cap).
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-187), preamble S3. Design: Three project skills beside the existing speckit-* skills, invoked the same way from the Claude desktop app (Code tab) session opened on the research worktree, or a terminal `claude` session started in the same worktree; neither needs a command-line flag, a hook or any .claude/ settings change: r6-plan-experiment (run `op.py plan`, show the table, stop), r6-run-experiment (plan, run, verify the chain, replay, report hashes; stop rules from the operator guide, R6-181) and r6-replay-verify (replay a transcript with no further action). r6-run-experiment carries one runbook per experiment family of the R6-076 registry under families/ (for example recorded LLM plans, pipeline and provenance, production and album, tool safety, metamorphic validity, critique; the family list is read from the registry at run time, never a fixed range of entry ids), each naming the entries, the plan command, expected exit codes and what to report. Frontmatter: name and description only; the skills declare no hook and no tool restriction (no safety guard is used, owner decision 2026-12-03), so they run under the app's ordinary permission prompts. A governance check verifies every command in a skill is an existing op.py verb or catalogued studio command, every entry named exists in the frozen entry list and the R6-076 registry, and skill hashes match the ones transcripts record. Markdown skills plus a `python -I` linter that checks every command line in the skills against the op.py verb table and the R6-062 catalog. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration inside the feature's own tests/r6/operator/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the operator scripts call the product only as child processes (the R6-002 runner, the R6-076 pipeline and `midigenesis_ws studio`), never by linking or importing product code.
Files: .claude/skills/r6-run-experiment/SKILL.md, .claude/skills/r6-run-experiment/families/, .claude/skills/r6-plan-experiment/SKILL.md, .claude/skills/r6-replay-verify/SKILL.md, tests/r6/operator/skills/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Skills themselves; frozen entry list; R6-076 registry.
Deliverables: .claude/skills/r6-run-experiment/SKILL.md. Evidence: skill hash list in .autonomy/evidence/{mg_id}/operator-skills.txt.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-187), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-187), preamble S5. Named tests (test-first): governance.r6_operator_skills_lint, governance.r6_operator_skills_commands, governance.r6_operator_skills_cover.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-187), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-187), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_operator_skills_lint|governance\.r6_operator_skills_commands|governance\.r6_operator_skills_cover)"` gives Total Tests: 3. Run with `R6RX='^^(governance\.r6_operator_skills_lint^|governance\.r6_operator_skills_commands^|governance\.r6_operator_skills_cover)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-187), preamble S8.
```

<a id="r6-196"></a>

## R6-196 - Python studio client and experiment scaffold for research sessions

- **Brief**: theme T30 (Claude Code sessions as experiment operators); Round 6 agent-session experiment harness; kind build; cost offline; paper reasons C20-R3, C20-R4, C20-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-032, R6-061, R6-062, R6-070, R6-182, R6-184, R6-185
- **Tests (8)**: `governance.r6_studio_client_catalog`, `governance.r6_studio_client_schema`, `governance.r6_experiment_scaffold`, `governance.r6_experiment_freeze`, `governance.r6_experiment_script_lint`, `cli.r6_studio_client_smoke`, `cli.r6_operator_authored_replay`, `cli.r6_studio_client_cli_parity`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-196) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Python studio client and experiment scaffold for research sessions.
Why: theme T30 (Claude Code sessions as experiment operators); moves paper reasons C20-R3, C20-R4, C20-R2 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: a research session writes its own experiment scripts and MGL test songs in Python and reaches the studio through typed, recorded calls (C20-R2, C20-R4), and every research-authored experiment is a complete, preregistered procedure frozen by hash before it runs (C20-R3). Basis: Nosek et al. 2018, doi:10.1073/pnas.1708274114 (preregistration: plan fixed before data); Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285 (record every step); Yang et al. 2024, arXiv:2405.15793 (a small, documented agent interface).
Acceptance scenarios: studio_api.py equals a fresh generation from the catalog; every catalogued command has a typed wrapper; an unknown command and a schema-invalid argument are rejected with the field named before any process starts; every client call appears in the transcript and a fixture script's call list replays identically through R6-185; new-experiment output validates against the 16-field form; freeze refuses a missing field, a non-offline cost and a wrong fixture hash, records every planted lint finding in the lock, and a changed prereg.md, run.py or fixtures.json after freeze is refused by the runner; the driver completes scaffold, freeze and run on the mock provider; cli.r6_operator_authored_replay gives 100% per-call identity (exit code, stdout sha256, output file sha256, revision content hash) for every lint-clean non-hazard script, identical result files on re-execution, 0 unrecorded calls, and flags every planted hazard by the lint or as a mismatch; cli.r6_studio_client_cli_parity gives 100% identical envelopes, revision hashes and error classes; these are verification checks (by_construction), never claim support; tests named here pass.
Failure that must be detectable: A client call is not recorded, an uncatalogued command reaches a process, a frozen entry runs after an edit, a planted lint hazard is not recorded in the lock, or the scaffold produces an entry missing a field. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-196), preamble S2. Record these answers; ask nothing.
Q1: Why Python and not only the CLI? A: The research agent writes analysis code; a typed client gives it the studio commands as functions with one recording point and one transcript. The CLI stays the product surface; the client calls it.
Q2: Where do research experiments live? A: docs/lab/experiments/<name>/ in the research worktree (prereg.md, run.py, fixtures.json, results/); scratch output under out/; never under src/, include/ or tests/.
Q3: Relation to docs/lab/round6/experiments-r6.md? A: Same 16-field form; Round 6 entries stay in that file, research entries stay in their folders and are named RX-<name> in transcripts.
Q4: Can a frozen entry change? A: Only as a new entry with a new name; the lock stays and the deviation is logged. The runner's lock check is preregistration integrity, not a guard: the session may edit any file, but an edited frozen entry no longer runs as that entry.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-196), preamble S3. Design: A stdlib-only client the research session's own scripts import (run with `python -I`; the template inserts the repository's scripts/r6 directory into sys.path explicitly because -I drops the script directory): scripts/r6/studio_client.py opens a session through the wrapper's command-template module in-process (same templates, transcript and diagnostic codes as op.py), loads the R6-062 catalog from `midigenesis_ws studio --help --json` and validates every request against its closed schema so a mistake fails early with the field named; scripts/r6/studio_api.py holds typed wrappers (one function per catalogued R6-061 studio command, dataclass results over the `mg.studio.cli/1` envelope, StudioError carrying exit code and diagnostic code) generated from the catalog and checked against it; provider arguments accept `mock:` and `replay:` (operator evidence is offline); every call (command id, arguments digest, exit code, envelope sha256, revision content hash) is appended to the operator transcript, so R6-185 replay can re-execute the call list with no script. `op.py new-experiment <name>` scaffolds docs/lab/experiments/<name>/ in the calling worktree: prereg.md as a draft entry with all 16 fields of docs/lab/round6/experiments-r6.md (research question; claims and reasons; features; design with arms, baselines and ablations; units, sample size and power or precision; primary metric; secondary metrics; analysis plan; stopping rule; exclusion rules; seeds and pinning; cost class; falsifier; back to the paper if supported, if null, if contrary), run.py from a template that uses the client, fixtures.json (fixture paths and sha256, R6-004 sets or new MGL test songs under the experiment folder) and results/. `op.py freeze <name>` refuses unless every field is filled, cost class is offline and fixture hashes match (preregistration integrity), runs the reproducibility lint (scripts/r6/operator/script_lint.py, an AST scan of run.py and its local imports for unseeded random, wall-clock reads, file reads not listed in fixtures.json, subprocess or socket use that would bypass the recorded client, and hash-order-dependent output) and records its findings without refusing, then writes prereg.lock.json with the sha256 of prereg.md, run.py and fixtures.json and the lint findings; the R6-002 runner then executes it (`--entry docs/lab/experiments/<name>/prereg.md`, an additive runner option that checks the lock exactly as it checks E-NN hashes) and refuses a changed frozen entry. The lint reports, it does not restrict: no safety guard is used (owner decision 2026-12-03). Research experiments never touch product code. A scripted non-LLM session driver in tests/r6/operator/driver/ performs these steps for the tests. A project skill r6-new-experiment walks a session through scaffold, edit, freeze, plan and run. Two acceptance tests replace the cut experiment entries E53 and E55 (lead decision D4, no experiment entry): cli.r6_operator_authored_replay runs the driver-authored script set (templates x studio cookbook families x 24 R6-004 songs, deduplicated by content hash) plus planted hazard scripts (unseeded random, wall clock, unrecorded file read, subprocess or socket import, hash-order-dependent output, post-processing after the last recorded call), replays each recorded call list agent-free and script-free on a fresh scratch copy (R6-185) and re-executes each frozen script; cli.r6_studio_client_cli_parity calls every catalogued studio command with its catalog example and its refusal cases (locked unit, stale base, consent absent, budget exhausted, schema-invalid input) once through the client and once as a direct `midigenesis_ws studio` call and compares envelopes, revision content hashes and error classes. Stdlib client, generated typed API, scaffold templates and AST lint; the client imports the wrapper's command-template and transcript modules. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration inside the feature's own tests/r6/operator/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the operator scripts call the product only as child processes (the R6-002 runner, the R6-076 pipeline and `midigenesis_ws studio`), never by linking or importing product code.
Files: scripts/r6/studio_client.py, scripts/r6/studio_api.py, scripts/r6/operator/scaffold.py, scripts/r6/operator/script_lint.py, scripts/r6/operator/templates/, docs/lab/round6/operator/studio-client.md, .claude/skills/r6-new-experiment/SKILL.md, tests/r6/operator/client/, tests/r6/operator/scaffold/, tests/r6/operator/driver/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: R6-062 catalog at the frozen revision; R6-004 fixtures; R6-032 mock scripts; constructed scaffold fixtures and planted lint-hazard scripts.
Assumptions (to plan.md `Assumptions`): Is the lint a gate? No. It records reproducibility findings in the lock; whether a result counts is decided by agent-free replay (R6-185) and the comparison with the agent-free pipeline result. Does operator evidence involve spending or going online? No. The client and op.py offer `studio provider select` only with `mock:` or `replay:` arguments and have no verb that records consent, raises a budget or opens a non-loopback connection, and an operator trail is cited only when every recorded provider call used a mock or replay arm. The session itself is not restricted; the project's offline rules apply to it as to any session. A paid or live-local operator run is an optional extension (not part of pass; needs a new owner cap). Does any test need a live Claude Code session? No. Tests drive the wrapper, client, freeze step and replay with constructed JSON fixtures and a scripted non-LLM session driver (tests/r6/operator/driver/) that plays the research session's steps (scaffold, write script from templates, freeze, run); no live Claude session, provider API key or app budget is needed for pass. A run from a live desktop-app session is an optional extension (not part of pass; needs a new owner cap).
Deliverables: docs/lab/round6/operator/studio-client.md. Evidence: cli.r6_studio_client_smoke transcript.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-196), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-196), preamble S5. Named tests (test-first): governance.r6_studio_client_catalog, governance.r6_studio_client_schema, governance.r6_experiment_scaffold, governance.r6_experiment_freeze, governance.r6_experiment_script_lint, cli.r6_studio_client_smoke, cli.r6_operator_authored_replay, cli.r6_studio_client_cli_parity.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-196), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-196), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_studio_client_catalog|governance\.r6_studio_client_schema|governance\.r6_experiment_scaffold|governance\.r6_experiment_freeze|governance\.r6_experiment_script_lint|cli\.r6_studio_client_smoke|cli\.r6_operator_authored_replay|cli\.r6_studio_client_cli_parity)"` gives Total Tests: 8. Run with `R6RX='^^(governance\.r6_studio_client_catalog^|governance\.r6_studio_client_schema^|governance\.r6_experiment_scaffold^|governance\.r6_experiment_freeze^|governance\.r6_experiment_script_lint^|cli\.r6_studio_client_smoke^|cli\.r6_operator_authored_replay^|cli\.r6_studio_client_cli_parity)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-196), preamble S8.
```

<a id="r6-197"></a>

## R6-197 - Desktop-app operator walkthrough

- **Brief**: theme T30 (Claude Code sessions as experiment operators); Round 6 agent-session experiment harness; kind research-only; cost offline; paper reasons C20-R3, C10-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-187, R6-196
- **Tests (2)**: `docs.r6_operator_desktop_walkthrough`, `docs.r6_operator_walkthrough_no_settings`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-197) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Desktop-app operator walkthrough.
Why: theme T30 (Claude Code sessions as experiment operators); moves paper reasons C20-R3, C10-R1 (inventory.md).
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: the owner's desktop-app research session can start working without command-line flags, installs or shared configuration, and the walkthrough is a checked procedure (C20-R3) that adds no outbound connection (C10-R1). Basis: Pineau et al. 2021, arXiv:2003.12206 (complete, runnable procedures).
Acceptance scenarios: Every walkthrough command exists in op-cli.md, the R6-062 catalog or .claude/skills/; the doc names both the desktop-app and terminal form of each step; it contains no install step and no .claude/ settings edit; tests named here pass.
Failure that must be detectable: A walkthrough command does not exist, or the walkthrough asks for an install step or a .claude/ settings change. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-197), preamble S2. Record these answers; ask nothing.
Q1: Desktop app or CLI? A: Desktop app (Code tab) first, as the owner works; every step has the terminal form beside it.
Q2: Does the walkthrough need a live session to test? A: No; the docs test parses the commands and checks them against the op.py verb table, the catalog and the skill list.
Q3: Engineering sessions? A: Unaffected: nothing is installed in any worktree.
Q4: Who reads it? A: The research lead and its Claude Code session; plain English, short sentences.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-197), preamble S3. Design: Write docs/lab/round6/operator/desktop-app.md for the research lead, desktop app first and terminal equivalent beside each step: open the research worktree (for example .claude/worktrees/research-paper) as a Code-tab session, or start `claude` in that folder; nothing is installed and no .claude/ settings file is touched (no safety guard is used, owner decision 2026-12-03; the app's ordinary permission prompts apply); invoke the r6-* skills (r6-new-experiment, r6-plan-experiment, r6-run-experiment, r6-replay-verify); the cycle scaffold -> edit -> freeze -> plan -> run -> verify -> replay -> report; where transcripts (out/r6-operator/<session>/), locks and results (docs/lab/experiments/<name>/results/) land; how to read a replay mismatch and a freeze lint finding; and when a result can be cited (identical agent-free replay and equality with the agent-free pipeline result). Add a docs test that every command in the walkthrough is an existing op.py verb, catalogued studio command or skill, and that the walkthrough names no install step and no .claude/ settings edit. Architecture: docs/lab/round6/operator/desktop-app.md walks through the scaffold, freeze, plan, run, verify, replay and report cycle in the desktop app with the terminal equivalent beside each step; a `python -I` docs test under tests/r6/operator/walkthrough/ checks every command against the op.py verb table and the catalog. Qt-free boundary: docs only, no C++ or CMake, and no .claude/ settings file is created or changed (owner decision: no safety guard). Tests: docs.r6_operator_desktop_walkthrough and docs.r6_operator_walkthrough_no_settings.
Files: docs/lab/round6/operator/desktop-app.md, tests/r6/operator/walkthrough/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: The walkthrough itself; op-cli.md; R6-062 catalog; .claude/skills/r6-*.
Deliverables: docs/lab/round6/operator/desktop-app.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-197), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-197), preamble S5. Named tests (test-first): docs.r6_operator_desktop_walkthrough, docs.r6_operator_walkthrough_no_settings.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-197), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-197), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(docs\.r6_operator_desktop_walkthrough|docs\.r6_operator_walkthrough_no_settings)"` gives Total Tests: 2. Run with `R6RX='^^(docs\.r6_operator_desktop_walkthrough^|docs\.r6_operator_walkthrough_no_settings)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-197), preamble S8.
```

<a id="r6-198"></a>

## R6-198 - E56 descriptive re-analysis of the MG-286 recorded arms

- **Brief**: theme T31 (Recorded LLM plans); Round 6 recorded LLM plans; kind experiment; cost offline; paper reasons C05-R1, C01-R2, C02-R4, C11-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-007, R6-009, R6-011, R6-061, R6-220, R6-230, R6-127
- **Tests (1)**: `research.r6_e56`
- **Experiment**: E56 (experiments-r6.md#e56, entry sha256 `553c40f432592c554a94a185f1f0942e055797673be505729ffc3016cc4146ef`); weight reanalysis; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-198) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E56 descriptive re-analysis of the MG-286 recorded arms.
Why: theme T31 (Recorded LLM plans); moves paper reasons C05-R1, C01-R2, C02-R4, C11-R1 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E56: On the 30 MG-286 prompts, how do the recorded Claude arms (direct MGL, MGL with two read-only tools, A4 = direct plan plus the offline MG-281 refinement) and the recorded Qwen arms (direct MGL, MGL with tools) compare on the stated-attribute adherence of their re-realised accepted plans, re-described on the evidence build? The feature runs the preregistered entry E56 (experiments-r6.md#e56, entry sha256 `553c40f432592c554a94a185f1f0942e055797673be505729ffc3016cc4146ef`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered descriptive analysis ran on the stored cells with zero provider calls; integrity table and result recorded with manifest, the X8 counts and the stated limits.
Failure that must be detectable: See E56 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-198), preamble S2. Record these answers; ask nothing.
Q1: Failed cells? A: Kept: intention-to-treat scores them 0; per-protocol (accepted plans only) is reported separately.
Q2: Why no test? A: X8 already analysed these plans (tempo, key and metre at 100% per-protocol for both Claude arms), so a test would confirm a known count; the entry is descriptive and moves no claim.
Q3: Claude vs Qwen? A: Descriptive only: different runs, dates, budgets and configurations; no comparison across providers.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-198), preamble S3. Design: Run E56 (weight reanalysis) on the recorded MG-286 cells read through the R6-220 loader, with no provider call: re-realise every accepted plan with its cell seed on the evidence build (`studio reproduce`, R6-009), score the realisation with `studio adherence` (R6-007, realised key from KeyEvidence::NotesOnly) against the prompt's stated attributes from the R6-220 sidecar, re-derive the A4 refined scores offline with `studio lab` (R6-011), and describe the recorded arms paired by prompt within provider, next to the X8 counts. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E56`), which checks the frozen entry hash, refuses a build other than the R6-230 evidence build (`not_run: wrong_build`), reads recorded data only through the R6-220 loader, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source change in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on a three-prompt fixture copied from the cell schema (one failed cell, one hash-mismatched plan) and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e56/, docs/lab/round6/results/E-56/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Recorded MG-286 cells and plans via the R6-220 loader; docs/lab/engineering/protocol/prompts/tuning.json and the R6-220 attribute sidecar.
Registered analysis: from E56 (experiments-r6.md#e56, entry sha256 `553c40f432592c554a94a185f1f0942e055797673be505729ffc3016cc4146ef`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-56/result.md, docs/lab/round6/results/E-56/manifest.json, docs/lab/round6/results/E-56/integrity.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-198), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-198), preamble S5. Named tests (test-first): research.r6_e56.
Experiment order: freeze check of E56, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-198), preamble S6. Compare plan.md `Registered analysis` with E56.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-198), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e56)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e56)'`.
Experiment: `python -I scripts/r6/run_experiment.py E56` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-198), preamble S8. Report the outcome of E56 with its quoted Back-to-the-paper field.
```

<a id="r6-199"></a>

## R6-199 - Metric validity surfaces: studio, MCP catalog and GUI tooltip

- **Brief**: theme T2 (Research instruments in CLI and MCP); Round 6 research instruments; kind build; cost offline; paper reasons C13-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility applies; recorded LLM data no.
- **Predecessors**: R6-006, R6-061
- **Tests (3)**: `cli.r6_studio_metric_card`, `mcp.r6_metrics_catalog_validity`, `ux.r6_metric_tooltip`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-199) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Metric validity surfaces: studio, MCP catalog and GUI tooltip.
Why: theme T2 (Research instruments in CLI and MCP); moves paper reasons C13-R1 (inventory.md).
Who: the person using the MidiGenesis studio GUI.
What must be true when done: Behaviour: the validity status is visible wherever a metric value is shown (C13-R1).
Acceptance scenarios: Every metric's card appears in the studio output, the MCP catalog and the tooltip with identical text; a metric marked `unchecked` shows `unchecked` everywhere.
Failure that must be detectable: A surface shows a status that differs from the registry card, or omits it. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-199), preamble S2. Record these answers; ask nothing.
Q1: GUI change? A: Tooltip text only in the existing evaluation view; keyboard focus shows the same text; no colour-only cue.
Q2: Command location? A: A studio handler file collected by the studio_*.cpp glob; no CMake edit.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-199), preamble S3. Design: Show the R6-006 MetricCard (construct, evidence status, reference, failure modes, `diagnostic, not quality`) in `midigenesis_ws studio metrics card <id> --json` and beside every metric value the studio family prints (R6-061 conventions), in the MCP metrics catalog (src/mcp/catalog.cpp) and as tooltip text in the existing evaluation view (src/gui/compare_metrics_panel.cpp); reads the card from the registry only, no second copy. Thin surfaces over the R6-006 MetricCard: an mg_studio_cli handler (Qt-free) for `studio metrics card`, the mg_mcp catalog (links mg_core only) and Qt only for the GUI tooltip in compare_metrics_panel.cpp. CLI and MCP tests compare card JSON with the registry; a UX test checks the tooltip text and its screen-reader name.
Files: src/cli/studio_metric_cards.cpp, src/mcp/catalog.cpp, src/gui/compare_metrics_panel.cpp. Boundary (P2): Qt-free non-core: cli, mcp; Qt: gui.
Data and fixtures: Registry cards from R6-006.
Deliverables: the files above. Evidence: cli.r6_studio_metric_card golden JSON.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-199), preamble S4. Domain sets: build + gui.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-199), preamble S5. Named tests (test-first): cli.r6_studio_metric_card, mcp.r6_metrics_catalog_validity, ux.r6_metric_tooltip.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-199), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-199), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_studio_metric_card|mcp\.r6_metrics_catalog_validity|ux\.r6_metric_tooltip)"` gives Total Tests: 3. Run with `R6RX='^^(cli\.r6_studio_metric_card^|mcp\.r6_metrics_catalog_validity^|ux\.r6_metric_tooltip)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-199), preamble S8.
```

<a id="r6-200"></a>

## R6-200 - Boundary-aware melody engine

- **Brief**: theme T7 (Plan-field realisation and seams); Round 6 plan fields and seams; kind build; cost offline; paper reasons C02-R3, C17-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-013, R6-014
- **Tests (2)**: `core.r6_boundary_melody`, `governance.r6_boundary_engine_heldout`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-200) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Boundary-aware melody engine.
Why: theme T7 (Plan-field realisation and seams); moves paper reasons C02-R3, C17-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the melody engine can respond to section boundaries without seeing the measures that judge it (C02-R3, C17-R3).
Acceptance scenarios: Mode is opt-in and deterministic per seed; songs with the mode off keep their hashes; a governance check finds no call from src/generators to the seam metric or cadence classifier functions.
Failure that must be detectable: The mode changes output when off, or the engine reads a held-out measure. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-200), preamble S2. Record these answers; ask nothing.
Q1: Default on? A: Opt-in until E17 reports.
Q2: One family only? A: Yes; the transition family is a separate feature.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-200), preamble S3. Design: The melody (lead) engine family uses the R6-013 position-in-form cue to place closing tones and longer final notes at section ends, as an opt-in, deterministic mode; it may not call the R6-014 seam metric functions or the cadence classifier (held-out measures for E17). mg_core generators (Qt-free): melody.cpp gains an opt-in boundary mode driven by the R6-013 position-in-form cue; historical fixture hashes are preserved when the mode is off. A governance test fails if the engine calls the seam metrics or the R6-217 cadence checker; core tests check deterministic output and closing tones at section ends.
Files: src/generators/melody.cpp. Boundary (P2): mg_core (Qt-free): generators.
Data and fixtures: R6-004 songs.
Deliverables: the files above. Evidence: core test report.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-200), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-200), preamble S5. Named tests (test-first): core.r6_boundary_melody, governance.r6_boundary_engine_heldout.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-200), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-200), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_boundary_melody|governance\.r6_boundary_engine_heldout)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_boundary_melody^|governance\.r6_boundary_engine_heldout)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-200), preamble S8.
```

<a id="r6-201"></a>

## R6-201 - Boundary-aware transition engine

- **Brief**: theme T7 (Plan-field realisation and seams); Round 6 plan fields and seams; kind build; cost offline; paper reasons C02-R3, C17-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-013, R6-014
- **Tests (1)**: `core.r6_boundary_transitions`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-201) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Boundary-aware transition engine.
Why: theme T7 (Plan-field realisation and seams); moves paper reasons C02-R3, C17-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: transitions can respond to section boundaries without seeing the measures that judge them (C02-R3, C17-R3).
Acceptance scenarios: Mode is opt-in and deterministic per seed; songs with the mode off keep their hashes; no call from the engine to a held-out measure.
Failure that must be detectable: The mode changes output when off, or the engine reads a held-out measure. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-201), preamble S2. Record these answers; ask nothing.
Q1: Default on? A: Opt-in until E17 reports.
Q2: One family only? A: Yes; the melody family is a separate feature.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-201), preamble S3. Design: The transition engine family uses the R6-013 position-in-form cue to shape fills and pickups into section boundaries, as an opt-in, deterministic mode; it may not call the R6-014 seam metric functions or the cadence classifier (held-out measures for E17). mg_core generators (Qt-free): transition_generation.cpp gains an opt-in boundary mode for fills and pickups driven by the R6-013 cue; historical fixture hashes are preserved when the mode is off. A governance test fails if it calls the seam metrics or the R6-217 cadence checker; core tests check deterministic output at boundaries.
Files: src/generators/transition_generation.cpp. Boundary (P2): mg_core (Qt-free): generators.
Data and fixtures: R6-004 songs.
Deliverables: the files above. Evidence: core test report.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-201), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-201), preamble S5. Named tests (test-first): core.r6_boundary_transitions.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-201), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-201), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_boundary_transitions)"` gives Total Tests: 1. Run with `R6RX='^^(core\.r6_boundary_transitions)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-201), preamble S8.
```

<a id="r6-206"></a>

## R6-206 - Studio action audit: IA catalogue, legacy commands and experiment instruments

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind research-only; cost offline; paper reasons C20-R2, C11-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-062
- **Tests (2)**: `governance.r6_studio_action_audit`, `docs.r6_studio_action_audit`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-206) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Studio action audit: IA catalogue, legacy commands and experiment instruments.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C20-R2, C11-R1 (inventory.md).
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: the coverage of studio actions by the CLI is an enumerated, regenerated record rather than an assertion (C20-R2). Basis: Memon, Banerjee and Nagarajan 2003, doi:10.1109/WCRE.2003.1287256 (enumerate a GUI's actions automatically).
Acceptance scenarios: Every IA action and dialog and every legacy command has a row; experiment-used non-studio commands appear as violations (expected 0 once the instrument features are merged); the audit is regenerated, never hand-edited; tests named here pass.
Failure that must be detectable: An IA item, legacy command or experiment-used command has no row, or a violation is hidden. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-206), preamble S2. Record these answers; ask nothing.
Q1: Who writes the audit? A: A `python -I` generator from the IA catalogue, the catalog and the entries; an action with no studio command yet is listed as `planned: R6-NNN`, never dropped.
Q2: Legacy `midigenesis` commands? A: Listed with their studio equivalent or `legacy only`; they stay available, but no Round 6 experiment may use one.
Q3: Native code? A: None; docs plus governance checks only.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-206), preamble S3. Design: Split from R6-062 (review finding 14). docs/cli/studio-action-audit.md records, for every IA catalogue action and dialog (docs/lab/engineering/rounds/round4/ux/ia-catalogue.json, 69 actions and 62 dialogs), every existing midigenesis, midigenesis_ws and MCP command, and every command named by a frozen Round 6 experiment entry, which studio command covers it or the planned feature (`planned: R6-NNN`); every non-studio command still used by an experiment is listed as a violation with the entry id; a governance check regenerates the JSON from the catalog and the entries and fails when the Markdown is stale. Architecture: a `python -I` generator under tests/cli/studio/audit/ joins the IA catalogue (docs/lab/engineering/rounds/round4/ux/ia-catalogue.json), `midigenesis_ws studio --help --json`, the legacy command lists and the frozen experiment entries into docs/cli/studio-action-audit.json and renders the Markdown from it. Qt-free boundary: docs and governance checks only, no C++, CMake or link change. Tests: governance.r6_studio_action_audit regenerates the JSON and fails on a stale Markdown or a hidden violation; docs.r6_studio_action_audit checks every IA item and legacy command has a row.
Files: docs/cli/studio-action-audit.md, docs/cli/studio-action-audit.json, tests/cli/studio/audit/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: docs/lab/engineering/rounds/round4/ux/ia-catalogue.json; `studio --help --json`; frozen experiments-r6.md.
Deliverables: docs/cli/studio-action-audit.md, docs/cli/studio-action-audit.json. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-206), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-206), preamble S5. Named tests (test-first): governance.r6_studio_action_audit, docs.r6_studio_action_audit.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-206), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-206), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_studio_action_audit|docs\.r6_studio_action_audit)"` gives Total Tests: 2. Run with `R6RX='^^(governance\.r6_studio_action_audit^|docs\.r6_studio_action_audit)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-206), preamble S8.
```

<a id="r6-209"></a>

## R6-209 - Critique commands

- **Brief**: theme T15 (Scriptable studio CLI for experiments); Round 6 scriptable studio CLI; kind build; cost offline; paper reasons C04-R3, C06-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061, R6-063, R6-065
- **Tests (2)**: `core.r6_studio_critique_run`, `cli.r6_studio_critique`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-209) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Critique commands.
Why: theme T15 (Scriptable studio CLI for experiments); moves paper reasons C04-R3, C06-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: critique is scriptable with the same deterministic findings as the studio (C06-R1) and its provider commentary is labelled (C04-R3). Basis: Yang et al. 2024, arXiv:2405.15793.
Acceptance scenarios: The independent critic report is byte-identical across runs and equal to the studio's critique of the same revision; a mock role critique is labelled `mock` and commits nothing; tests named here pass.
Failure that must be detectable: Critique output differs across runs, a role critique commits, or a mock critique is unlabelled. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-209), preamble S2. Record these answers; ask nothing.
Q1: Provider calls in tests? A: None beyond the in-process mock (R6-032) and replay providers; zero outbound connections; a provider failure exits with the provider-failure code and never falls back silently.
Q2: Exit codes? A: Only the R6-061 table (0 ok, 1 internal error, 2 usage, 3 io, 4 parse, 5 validation, 6 export, 7 refused/stale/locked, 8 consent required, 9 budget, 10 provider failure without fallback); a check that completes exits 0 and reports its verdict in `result.outcome`; no command defines its own numeric codes.
Q3: Threshold? A: The shipped 0.15 default (independent_critic.h); `--threshold` is recorded in the result.
Q4: Listening claims in commentary? A: Still rejected as today; the rejection is reported in the result.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-209), preamble S3. Design: Split from R6-065 (review finding 14). `studio critique run [--critic independent|role] [--revision <token>]` and `studio critique show <id>`: the independent critic uses the existing deterministic critic (src/orchestration/independent_critic.cpp) and durable critique (durable_critique.cpp, critique_iteration.cpp); a role critic runs on the mock or replay provider only through the R6-063 selection and returns a staged critique, never a commit; output carries `diagnostic, not quality` and the critic thresholds used. Later verbs of the same group (`critique check`, `critique counterfactual`, `critique consistency`) are registered by R6-159, R6-161 and R6-162 in their own files. Command handler in a Qt-free src/cli/studio_<group>[_<verb>].cpp registered in the R6-061 command table (no edit of studio_core.cpp or CMake needed: src/cli/studio_sources.cmake collects exactly studio_*.cpp, so a handler file with any other name is not built; re-run `cmake --preset` after adding a file because CMAKE_SUPPRESS_REGENERATION is ON); calls the existing Qt-free service/orchestration API only, never SQL; outcomes map onto the R6-061 exit-code table with verdicts in `result.outcome`; core tests on MemoryWorkspaceStore run in the core-only preset; one cli.* test drives midigenesis_ws against a temporary project directory.
Files: src/cli/studio_critique.cpp, tests/cli/studio/critique/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); R6-032 mock critic replies.
Deliverables: the files above. Evidence: cli.r6_studio_critique transcript.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-209), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-209), preamble S5. Named tests (test-first): core.r6_studio_critique_run, cli.r6_studio_critique.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-209), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-209), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_critique_run|cli\.r6_studio_critique)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_studio_critique_run^|cli\.r6_studio_critique)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-209), preamble S8.
```

<a id="r6-210"></a>

## R6-210 - Critique fact matcher and support labeller

- **Brief**: theme T27 (Critique and explanation faithfulness); Round 6 critique faithfulness; kind build; cost offline; paper reasons C04-R3, C06-R4, C05-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-158, R6-211
- **Tests (1)**: `core.r6_critique_match`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-210) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Critique fact matcher and support labeller.
Why: theme T27 (Critique and explanation faithfulness); moves paper reasons C04-R3, C06-R4, C05-R1 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: every critique statement is tied to a measured fact and locator or flagged as unsupported or contradicted (C04-R3, C06-R4). Construct stated narrowly: support of critique statements by measured facts and sensitivity to planted counterfactuals, not faithfulness to model internals (Jacovi & Goldberg) and not musical judgement. Basis: Jacovi & Goldberg 2020, doi:10.18653/v1/2020.acl-main.386; Min et al. 2023 (FActScore), doi:10.18653/v1/2023.emnlp-main.741.
Acceptance scenarios: On the frozen R6-211 set (labels from the separate generator) the matcher's label equals the construction label for every item, or each disagreement is listed (no tuning against the set after its first scored run); numbers are compared at the stated precision; output is byte-identical across runs.
Failure that must be detectable: A constructed contradicted or unsupported statement is labelled supported. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-210), preamble S2. Record these answers; ask nothing.
Q1: Metric aliases? A: From the registry display names and the prompt-kit fact labels; unknown aliases mean unsupported, never guessed.
Q2: Advice statements? A: Not checkable unless they state an expected measured value, which is then checked as a prediction against the post-change facts when available.
Q3: Tuning on the validation set? A: Forbidden after the first scored run; the first run's report is kept.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-210), preamble S3. Design: Split from R6-158 (review finding 14): maps each statement from the splitter to a measured fact (CriticReport findings, guard facts, `studio analyze --all` values) and labels it supported, contradicted (number outside its stated precision, wrong direction, wrong locator), unsupported (no matching fact) or not checkable; outputs a statement map with locators and the fact each statement used. Architecture: a fact matcher in mg_core src/orchestration (critique_check_match.h/.cpp) beside the splitter maps each statement to a measured fact and labels it supported, contradicted, unsupported or not checkable. Qt-free boundary: mg_core only, no Qt or network. Tests: core.r6_critique_match runs in the core-only preset on planted statements of each label and on the R6-211 set read through its manifest only.
Files: src/orchestration/critique_check_match.cpp, include/midigenesis/orchestration/critique_check_match.h, tests/r6/critique/matcher/. Boundary (P2): mg_core (Qt-free): orchestration.
Data and fixtures: R6-211 validation set; measured facts of R6-004 songs.
Deliverables: tests/r6/critique/matcher/validation-report.json. Evidence: core test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-210), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-210), preamble S5. Named tests (test-first): core.r6_critique_match.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-210), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-210), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_critique_match)"` gives Total Tests: 1. Run with `R6RX='^^(core\.r6_critique_match)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-210), preamble S8.
```

<a id="r6-211"></a>

## R6-211 - Frozen critique statement generator for checker validation

- **Brief**: theme T27 (Critique and explanation faithfulness); Round 6 critique faithfulness; kind research-only; cost offline; paper reasons C04-R3, C06-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-004, R6-069
- **Tests (1)**: `governance.r6_critique_validation_set`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-211) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Frozen critique statement generator for checker validation.
Why: theme T27 (Critique and explanation faithfulness); moves paper reasons C04-R3, C06-R4 (inventory.md).
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: the critique checker is validated on statements whose labels come from a separate frozen generator, not from the checker's author, so validation does not measure one author's agreement with itself (C04-R3, C06-R4). Basis: Jacovi & Goldberg 2020, doi:10.18653/v1/2020.acl-main.386; Min et al. 2023 (FActScore), doi:10.18653/v1/2023.emnlp-main.741.
Acceptance scenarios: Regeneration is byte-identical; every statement carries a construction label and its source fact; the manifest hash is recorded before R6-158 starts; the generator imports nothing from the checker paths (checked).
Failure that must be detectable: A label disagrees with the construction, regeneration differs, or the set changes after checker code exists. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-211), preamble S2. Record these answers; ask nothing.
Q1: Why a separate feature? A: So the agent that writes the checker never writes the statements it is scored on.
Q2: Limits? A: Template statements are cleaner than free model prose; E48 therefore also reports the splitter's recall on real stored text (R6-158) and treats stored critiques descriptively.
Q3: Language? A: English; `python -I`, standard library only, explicit sys.path insert for scripts/r6/.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-211), preamble S3. Design: Added for review findings 8 and 14: a deterministic template generator, written and frozen before any checker code exists (R6-158 and R6-210 depend on it) and by a different feature agent than the checker, writes the E48 validation set from measured facts of the R6-004 songs (`midigenesis_ws studio analyze --all`): statements of six construction classes (true with the stated precision, altered number, wrong bar, wrong direction, invented metric, taste or advice) in several surface forms per class (sentence order, number format, metric alias, locator phrasing, hedges), 600 statements (200 supported, 200 contradicted or unsupported, 200 not checkable), each with its construction label; the template list is frozen with a sha256 manifest and the checker features may read the output only through that manifest. Architecture: a `python -I` standard-library generator (scripts/r6/critique_statements/generate.py with templates.json) writes the 600-statement E48 validation set from measured facts of the R6-004 songs and a sha256 manifest, frozen before any checker code exists. Qt-free boundary: no C++ or CMake; facts come from `studio analyze --all` output files. Tests: governance.r6_critique_validation_set checks byte-identical regeneration, class counts and that every statement carries its construction label.
Files: scripts/r6/critique_statements/generate.py, scripts/r6/critique_statements/templates.json, tests/r6/critique/validation_set/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Measured facts of the R6-004 songs; templates written for the project.
Deliverables: tests/r6/critique/validation_set/manifest.json, tests/r6/critique/validation_set/README.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-211), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-211), preamble S5. Named tests (test-first): governance.r6_critique_validation_set.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-211), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-211), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_critique_validation_set)"` gives Total Tests: 1. Run with `R6RX='^^(governance\.r6_critique_validation_set)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-211), preamble S8.
```

<a id="r6-216"></a>

## R6-216 - Located voice-leading checkers

- **Brief**: theme T29 (Music-theory checker validation); Round 6 music-theory checker validation; kind build; cost offline; paper reasons C15-R1, C15-R4, C03-R1, C03-R3.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-176, R6-178
- **Tests (2)**: `core.r6_theory_voice_checkers`, `core.r6_theory_voice_consistency`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-216) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Located voice-leading checkers.
Why: theme T29 (Music-theory checker validation); moves paper reasons C15-R1, C15-R4, C03-R1, C03-R3 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: each voice-leading rule the product checks reports where it fires (C15-R4, C03-R3). Basis: Huron 2001, doi:10.1525/mp.2001.19.1.1.
Acceptance scenarios: Every voice.* metric value equals the rate derived from the located findings on the R6-004 songs; development-split fixtures are found at their planted locations; no existing metric value or golden changes.
Failure that must be detectable: A voice.* metric disagrees with its located findings. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-216), preamble S2. Record these answers; ask nothing.
Q1: Change existing metrics? A: No; the checkers sit beside them and a test proves equal rates.
Q2: Read the reference checkers? A: Allowed only as a black box (their outputs on the development split); the reference code is frozen and is not edited.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-216), preamble S3. Design: Split from the original theory-checker feature (review finding 14): one Qt-free checker API reporting located findings (track, bar, beat, voices, rule id, severity, evidence pitches) in the R6-176 finding schema for parallel fifths, parallel octaves and unisons, hidden fifths and octaves in the outer voices, voice crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, unresolved leading tone and unresolved chordal seventh, reusing the logic of src/analysis/metric_voice.cpp, theory::checkFirstSpecies and theory::checkInstrument. mg_core theory module (Qt-free, no I/O): src/theory/checkers_voice.cpp reports located findings and reuses metric_voice.cpp, checkFirstSpecies and checkInstrument through existing headers. Core tests check that every voice.* metric equals the rate derived from the located findings and that development-split fixtures are found at their planted locations.
Files: src/theory/checkers_voice.cpp, include/midigenesis/theory/checkers.h, tests/r6/theory/voice/. Boundary (P2): mg_core (Qt-free): theory.
Data and fixtures: R6-176 development split and R6-004 songs.
Deliverables: the files above. Evidence: tests/r6/theory/voice/ ctest logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-216), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-216), preamble S5. Named tests (test-first): core.r6_theory_voice_checkers, core.r6_theory_voice_consistency.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-216), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-216), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_theory_voice_checkers|core\.r6_theory_voice_consistency)"` gives Total Tests: 2. Run with `R6RX='^^(core\.r6_theory_voice_checkers^|core\.r6_theory_voice_consistency)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-216), preamble S8.
```

<a id="r6-217"></a>

## R6-217 - Located harmony and cadence checkers

- **Brief**: theme T29 (Music-theory checker validation); Round 6 music-theory checker validation; kind build; cost offline; paper reasons C02-R3, C17-R3, C15-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-177, R6-216
- **Tests (3)**: `core.r6_theory_cadence_checker`, `core.r6_theory_cadence_modes`, `core.r6_theory_chord_labeller`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-217) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Located harmony and cadence checkers.
Why: theme T29 (Music-theory checker validation); moves paper reasons C02-R3, C17-R3, C15-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: cadences are checked on what sounds, not only on what was declared (C02-R3, C17-R3). Basis: Huron 2001, doi:10.1525/mp.2001.19.1.1; Basis: Krumhansl & Kessler 1982, doi:10.1037/0033-295X.89.4.334; Temperley 1999, doi:10.2307/40285812; Albrecht & Shanahan 2013, doi:10.1525/mp.2013.31.1.59.
Acceptance scenarios: Development-split cadence fixtures are classified at their planted phrase ends in both modes; the realised-notes mode ignores the chord map (changing only the chord map leaves its findings unchanged); the notes-to-chord labeller returns the planted roman numeral on every unambiguous development-split span and `unlabelled` on the planted ambiguous spans.
Failure that must be detectable: The realised-notes mode reads the chord map, or a planted cadence is missed in both modes. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-217), preamble S2. Record these answers; ask nothing.
Q1: Key source? A: The single key module (R6-177, notes_only) for the realised mode; the declared key for the chord-map mode.
Q2: Phrase ends? A: Section ends and declared phrase boundaries from the plan; unknown boundaries are reported as such.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-217), preamble S3. Design: Split from the former R6-177: cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive) as located findings in the shared schema, in two modes reported separately: realised notes (bass and soprano at the phrase end, key from the R6-177 notes_only mode) and declared chord map; reuses theory::classifyCadence. theory::classifyCadence takes roman-numeral strings (penultimate, final), so this feature also owns the notes-to-chord labeller for the realised mode: it reads the sounding notes of the penultimate and final chord spans of each phrase end, picks the best-fitting triad or seventh chord by pitch-class template match (ties broken by the bass note), and names it as a roman numeral relative to the R6-177 notes_only key; ambiguous spans are reported as `unlabelled` and never guessed. R6-014 (seam metrics) and E17 use this realised mode. mg_core theory module (Qt-free, no I/O); own header so the voice checker header is not shared between batches. The labeller and both cadence modes are pure functions over a composition and a key result from R6-177; core tests use planted development-split phrase ends and a chord-map-only perturbation.
Files: src/theory/checkers_harmony.cpp, include/midigenesis/theory/checkers_harmony.h, tests/r6/theory/cadence/. Boundary (P2): mg_core (Qt-free): theory.
Data and fixtures: R6-176 development split and R6-004 songs.
Deliverables: the files above. Evidence: tests/r6/theory/cadence/ ctest logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-217), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-217), preamble S5. Named tests (test-first): core.r6_theory_cadence_checker, core.r6_theory_cadence_modes, core.r6_theory_chord_labeller.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-217), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-217), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_chord_labeller)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_theory_cadence_checker^|core\.r6_theory_cadence_modes^|core\.r6_theory_chord_labeller)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-217), preamble S8.
```

<a id="r6-218"></a>

## R6-218 - Studio theory CLI

- **Brief**: theme T29 (Music-theory checker validation); Round 6 music-theory checker validation; kind build; cost offline; paper reasons C20-R2, C15-R4, C01-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-061, R6-177, R6-216, R6-217
- **Tests (3)**: `cli.r6_theory_check`, `cli.r6_theory_key`, `cli.r6_theory_export_notes`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-218) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Studio theory CLI.
Why: theme T29 (Music-theory checker validation); moves paper reasons C20-R2, C15-R4, C01-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: theory checks and the key modes are reachable headless through the one studio command table, so E51 and E52 run only through the studio CLI (C20-R2).
Acceptance scenarios: Outputs equal the mg_core checker and key-module results on the R6-004 songs (golden reports); `export-notes` on a fixture SMF equals the fixture's note-list file; every outcome maps to an R6-061 exit class; no outbound connection.
Failure that must be detectable: A theory or key instrument used by an experiment is reachable only outside the studio family, or the CLI result differs from the mg_core result. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-218), preamble S2. Record these answers; ask nothing.
Q1: Why not `midigenesis theory check`? A: Owner requirement 4 and the review: one command table (R6-061) for every research command; `midigenesis` keeps its legacy commands only.
Q2: Handler file? A: src/cli/studio_theory.cpp, matched by the studio_*.cpp collection, so no CMake edit.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-218), preamble S3. Design: Split from the former R6-177: group `theory` in the R6-061 studio table: `midigenesis_ws studio theory check --rules <ids|all> --json`, `studio theory key --mode shipped|notes_only --profile kk|temperley|as --bass-weight <w> --json` and `studio theory export-notes --json` (the plain JSON note list the reference checkers read) over SMF, MGL and .mgproj; JSON in and out in the mg.studio.cli/1 envelope, batch mode through `studio run --script`, run manifest. Exit codes are the R6-061 classes only (0 ok, 2 usage, 3 io, 4 parse, 5 validation, 7 refused, 8 consent, 9 budget, 10 provider failure without fallback); verdicts (fuzz finding, repair success, rule holds) are JSON `outcome` fields, never new exit codes. Thin studio wrapper over mg_core theory and analysis APIs. Qt-free: the handler lives in the mg_studio_cli library (src/cli/studio_*.cpp, collected by src/cli/studio_sources.cmake, links mg_core only) and calls public mg_core APIs; the legacy `midigenesis` commands are unchanged.
Files: src/cli/studio_theory.cpp, docs/lab/round6/contracts/theory-checkers.md, tests/r6/theory/cli/. Boundary (P2): Qt-free non-core: cli.
Data and fixtures: R6-176 fixtures and R6-004 songs.
Deliverables: docs/lab/round6/contracts/theory-checkers.md. Evidence: cli.r6_theory_check golden reports.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-218), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-218), preamble S5. Named tests (test-first): cli.r6_theory_check, cli.r6_theory_key, cli.r6_theory_export_notes.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-218), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-218), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_theory_check|cli\.r6_theory_key|cli\.r6_theory_export_notes)"` gives Total Tests: 3. Run with `R6RX='^^(cli\.r6_theory_check^|cli\.r6_theory_key^|cli\.r6_theory_export_notes)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-218), preamble S8.
```

<a id="r6-219"></a>

## R6-219 - Near-duplicate representations in the shared detector library

- **Brief**: theme T19 (Long-form and album coherence instruments); Round 6 long-form and album coherence; kind build; cost offline; paper reasons C19-R2, C18-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-018, R6-019
- **Tests (3)**: `core.r6_simrepr_invariance`, `core.r6_simrepr_containment`, `core.r6_simrepr_deterministic`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-219) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Near-duplicate representations in the shared detector library.
Why: theme T19 (Long-form and album coherence instruments); moves paper reasons C19-R2, C18-R4 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: near-duplicate representations exist once, in the shared library, so every guard and screen measures the same thing (C19-R2, C18-R4). Basis: Broder 1997, doi:10.1109/SEQUEN.1997.666900 (resemblance and containment); Janssen, van Kranenburg and Volk 2015, doi:10.5281/zenodo.1418357.
Acceptance scenarios: R6-018 planted transposed, re-rhythmed and re-voiced copies reach resemblance 1.0 in the representation that is invariant to that transform and below 1.0 in the others; a transplanted section's containment equals its share of the host song within one n-gram; outputs are byte-identical on rerun; existing diversity.cpp results are unchanged (golden test).
Failure that must be detectable: A planted copy is not at resemblance 1.0 in its invariant representation, or containment of a transplanted section is wrong. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-219), preamble S2. Record these answers; ask nothing.
Q1: Why a separate feature? A: Representations are reused by several consumers; the album guard adds only masking, threshold and the report.
Q2: Exact or estimated Jaccard? A: Exact set Jaccard and containment (songs and albums are small); no sketching.
Q3: Default n? A: Interval and contour n = 6 as the existing top-line screen, onset shingles of 2 bars; frozen before E32.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-219), preamble S3. Design: Split from the album duplicate guard (review finding 14): add three representations to the one detector library built on the R6-019 all-voices fingerprint extraction: all-voice transposition-invariant interval n-grams, rhythm-invariant contour n-grams and onset-pattern shingles, each with exact set resemblance and containment (so a copied section inside a longer song is measurable) at whole-track and section level; every result names representation, n and version. The album motif map, the selection distance and the album duplicate guard of this block query these functions and keep no n-gram code of their own; the originality screen may call them as an optional representation. Pure mg_core analysis functions beside src/analysis/diversity.cpp, reusing its fingerprint extraction through the R6-019 header. Qt-free: orchestration and composer are mg_core modules (src/CMakeLists.txt MG_CORE_MODULES), linked by the CLI without Qt; the GUI only reads the records through existing panels; new .cpp files are picked up by the module glob after re-running `cmake --preset`.
Files: src/analysis/similarity_representations.cpp, include/midigenesis/analysis/similarity_representations.h, tests/r6/autonomy/similarity_repr/. Boundary (P2): mg_core (Qt-free): analysis.
Data and fixtures: R6-018 planted transforms on R6-004 songs.
Deliverables: the files above. Evidence: tests/r6/autonomy/similarity_repr/ ctest logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-219), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-219), preamble S5. Named tests (test-first): core.r6_simrepr_invariance, core.r6_simrepr_containment, core.r6_simrepr_deterministic.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-219), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-219), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_simrepr_invariance|core\.r6_simrepr_containment|core\.r6_simrepr_deterministic)"` gives Total Tests: 3. Run with `R6RX='^^(core\.r6_simrepr_invariance^|core\.r6_simrepr_containment^|core\.r6_simrepr_deterministic)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-219), preamble S8.
```

<a id="r6-220"></a>

## R6-220 - Recorded-plan corpus loader and source census

- **Brief**: theme T31 (Recorded LLM plans); Round 6 recorded LLM plans; kind build; cost offline; paper reasons C12-R1, C11-R1, C05-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-001
- **Tests (2)**: `governance.r6_corpus_loader`, `governance.r6_corpus_census`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-220) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Recorded-plan corpus loader and source census.
Why: theme T31 (Recorded LLM plans); moves paper reasons C12-R1, C11-R1, C05-R1 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: every Round 6 entry sees one verified, deduplicated recorded set and one frozen attribute table per prompt set.
Acceptance scenarios: The census equals the X8 counts (183 accepted plans: 54, 55, 46 and 28 per LLM arm; 0 hash mismatches); every record is yielded once; a planted duplicate, a planted hash mismatch and a planted unknown source are handled as specified; the attribute sidecar states key for 30 prompts and metre for 2 (P021 6/8, P028 7/8); the holdout sidecar states key for 10 prompts; the holdout file hash equals the preregistered holdout_sha256; no MG-286 cell uses P031..P040.
Failure that must be detectable: Any entry opens an evidence file directly, or the census differs from the files on disk. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-220), preamble S2. Record these answers; ask nothing.
Q1: Why one loader? A: So E02, E13, E29, E44, E56-E61, E63-E66 and the critique entries count the same records; a governance test fails if any scripts/r6 file other than the loader opens a path under .autonomy/evidence/.
Q2: Attributes from the LLM's own plan? A: No: attributes come from the prompt text and hints only, by a written rule, so the score cannot read the plan being scored.
Q3: Holdout prompts used before? A: No MG-286 cell uses P031..P040 (checked by the census) and MG-286 never ran its sealed final evaluation; the prompts are committed and visible, so they are new units but not sealed ones.
Q4: A4 cells? A: Kept as records; they share mgl_sha256 with the claude-direct-mgl cell of the same prompt and seed, which the census states.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-220), preamble S3. Design: One stdlib Python loader (`python -I`) that is the only reader of recorded LLM data in Round 6: it yields one deduplicated record per recorded call or cell with source, provider, recorded model id and date, arm, prompt, seed, status, mgl_sha256, midi_sha256, requests, repairs, tokens, millis and stop reasons, from the sources listed in sources.json: .autonomy/evidence/MG-286/real-claude-20261201T2103Z/ and .autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/ (cells.jsonl, mgl/, wire.jsonl, result.json), .autonomy/evidence/MG-286/real-comparative-report-20261202.json and real-run-meta.json, the MG-642 real-song stages and wire logs (.autonomy/evidence/MG-642/real-song/), the MG-375 real-* runs and the MG-201 real-client session. It verifies every plan file against its cell's mgl_sha256, grades each record bindable or unbindable (with the reason), and writes the source census (records per source, provider, arm, prompt and seed; accepted plans per arm; files whose hash differs) to corpus-census.json. The census also counts, per provider, calls whose stop reason is the output cap and the share of recorded output lengths the shipped default caps would truncate (red-team case RT-C12-1, upheld above 20%). It freezes scripts/r6/corpus/prompt_attributes.json: for each of the 30 tuning prompts in docs/lab/engineering/protocol/prompts/tuning.json the stated attributes (tempo hint, key tonic, mode where stated, metre where stated, genre hint), written by rule from the prompt text and hints before any Round 6 scoring and pinned by sha256; and, by the same rule, scripts/r6/corpus/holdout_attributes.json for the 10 held-out prompts P031..P040 of docs/lab/engineering/protocol/prompts/holdout.json (committed prompts, not sealed files; their file hash is checked against holdout_sha256 in docs/lab/engineering/protocol/preregistration-v1.json). Python stdlib only under scripts/r6/corpus/ with `python -I`; no C++ or CMake, so the Qt-free core is untouched. Tests run the loader on a fixture tree copied from the cell and wire schemas and on the committed evidence, and compare the census with the X8 counts in docs/lab/paper/exp/x8-results.md.
Files: scripts/r6/corpus/loader.py, scripts/r6/corpus/sources.json, scripts/r6/corpus/prompt_attributes.json, scripts/r6/corpus/holdout_attributes.json, tests/r6/corpus/, docs/lab/round6/results/corpus-census.json. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Committed MG-286, MG-375, MG-201 and MG-642 evidence (read-only); docs/lab/engineering/protocol/prompts/tuning.json; docs/lab/engineering/protocol/prompts/holdout.json.
Deliverables: scripts/r6/corpus/prompt_attributes.json, scripts/r6/corpus/holdout_attributes.json. Evidence: docs/lab/round6/results/corpus-census.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-220), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-220), preamble S5. Named tests (test-first): governance.r6_corpus_loader, governance.r6_corpus_census.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-220), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-220), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_corpus_loader|governance\.r6_corpus_census)"` gives Total Tests: 2. Run with `R6RX='^^(governance\.r6_corpus_loader^|governance\.r6_corpus_census)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-220), preamble S8.
```

<a id="r6-221"></a>

## R6-221 - E57 descriptive re-measurement: LLM plan vs parser-only route on the tuning prompts

- **Brief**: theme T31 (Recorded LLM plans); Round 6 recorded LLM plans; kind experiment; cost offline; paper reasons C01-R1, C01-R2, C02-R4, C13-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-007, R6-009, R6-011, R6-061, R6-166, R6-220, R6-230, R6-127
- **Tests (1)**: `research.r6_e57`
- **Experiment**: E57 (experiments-r6.md#e57, entry sha256 `9543316040b9d205d3c16b404e99c9b5f60b174799384287987b17592375b80a`); weight reanalysis; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-221) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E57 descriptive re-measurement: LLM plan vs parser-only route on the tuning prompts.
Why: theme T31 (Recorded LLM plans); moves paper reasons C01-R1, C01-R2, C02-R4, C13-R1 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E57: On the same 30 tuning prompts and seeds, how often does a recorded LLM-written MGL plan realised by the offline engines meet the prompt's stated key compared with the parser-only route on the evidence build, and how much does its adherence drop when it is scored against another prompt's brief? The feature runs the preregistered entry E57 (experiments-r6.md#e57, entry sha256 `9543316040b9d205d3c16b404e99c9b5f60b174799384287987b17592375b80a`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered descriptive analysis ran; ITT and per-protocol counts recorded separately per provider with manifest and the X8 counts.
Failure that must be detectable: See E57 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-221), preamble S2. Record these answers; ask nothing.
Q1: Recorded A0-A3 outputs? A: Not estimable on stated attributes (only O1-O5 and a MIDI hash were kept); A0-A3 are re-run on the evidence build through R6-011 and labelled current-build engines, never the recorded arms.
Q2: Was the result seen before? A: Yes: X8 (RP-164) reported b = 10, c = 2 against P-text at seed 2026 on the same plans; the entry is descriptive, and the confirmatory test on new units is E63.
Q3: Key-parser fix? A: The fix in progress on fix/r5-prompt-key-parser changes the P-text and P-hint arms if it is in the evidence build; the result states which build ran (R6-230).
Q4: Genre? A: Not estimable for LLM arms (MGL has no genre field); reported for the stand-ins only.
Q5: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-221), preamble S3. Design: Run E57 (weight reanalysis): the accepted recorded plans of each LLM arm re-realised with their cell seeds (`studio reproduce`, R6-009) next to the parser-only stand-ins P-text and P-hint and the current-build A0-A3 engines (`studio lab arm`, R6-011) on the same 30 tuning prompts and seeds, all scored by `studio adherence` (R6-007, KeyEvidence::NotesOnly) against the R6-220 attribute sidecar; plus a shuffled-brief control (every plan scored against a fixed derangement of the prompts) and a random valid-plan baseline (plans sampled from the R6-166 grammar export by a stdlib sampler, kept when `studio reproduce` compiles them without error); reported descriptively with the X8 discordant counts. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E57`), which checks the frozen entry hash, refuses a build other than the R6-230 evidence build (`not_run: wrong_build`), reads recorded data only through the R6-220 loader, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source change in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on a three-prompt fixture copied from the cell schema (one failed cell, one hash-mismatched plan) and checks the manifest fields, the result schema and the outcome word before the registered run. The random-plan sampler is a stdlib script that expands the R6-166 grammar JSON with a fixed seed; its output files and sha256 values are written before scoring.
Files: tests/r6/e57/, scripts/r6/corpus/random_plans.py, docs/lab/round6/results/E-57/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Recorded MG-286 plans via the R6-220 loader; the attribute sidecar; 30 random valid plans per seed from the R6-166 grammar (sampler seed 20261203).
Assumptions (to plan.md `Assumptions`): Derangement fixed? Yes: one derangement drawn with seed 20261203 and committed before the run.
Registered analysis: from E57 (experiments-r6.md#e57, entry sha256 `9543316040b9d205d3c16b404e99c9b5f60b174799384287987b17592375b80a`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-57/result.md, docs/lab/round6/results/E-57/manifest.json, docs/lab/round6/results/E-57/derangement.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-221), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-221), preamble S5. Named tests (test-first): research.r6_e57.
Experiment order: freeze check of E57, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-221), preamble S6. Compare plan.md `Registered analysis` with E57.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-221), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e57)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e57)'`.
Experiment: `python -I scripts/r6/run_experiment.py E57` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-221), preamble S8. Report the outcome of E57 with its quoted Back-to-the-paper field.
```

<a id="r6-222"></a>

## R6-222 - E58 recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance

- **Brief**: theme T31 (Recorded LLM plans); Round 6 recorded LLM plans; kind experiment; cost offline; paper reasons C20-R2, C01-R2, C06-R1, C11-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-003, R6-005, R6-007, R6-009, R6-061, R6-166, R6-220, R6-230
- **Tests (1)**: `research.r6_e58`
- **Experiment**: E58 (experiments-r6.md#e58, entry sha256 `b7ab6304f581e3210733a19c2f2559e2ea5029432727dcb4ce91b07e3b5639ce`); weight reanalysis; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-222) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E58 recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance.
Why: theme T31 (Recorded LLM plans); moves paper reasons C20-R2, C01-R2, C06-R1, C11-R1 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E58: On the evidence build, which accepted recorded LLM plans realise differently from their recorded midi_sha256 and for which listed cause, which MGL constructs do the models use, how many repair turns did acceptance take, and how much of the score variance is prompt versus engine seed? The feature runs the preregistered entry E58 (experiments-r6.md#e58, entry sha256 `b7ab6304f581e3210733a19c2f2559e2ea5029432727dcb4ce91b07e3b5639ce`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered descriptive analysis ran; counts and the mismatch-by-cause table recorded with manifest.
Failure that must be detectable: See E58 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-222), preamble S2. Record these answers; ask nothing.
Q1: Drift found? A: Expected for plans whose constructs a Round 6 feature changed; every mismatch is classified by a listed cause with the first differing event, and only unexplained mismatches are reported against C20-R2.
Q2: LLM-sample variance? A: One recorded sample per cell: the two Claude cells per prompt differ in both sample and seed, so the LLM-sample component is reported only as a descriptive residual and marked not_estimable as a separate quantity.
Q3: Construct parser? A: Statement keywords from the R6-166 grammar export, not a hand list.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-222), preamble S3. Design: Run E58 (weight reanalysis) on all accepted recorded plans on the evidence build: recompile each and compare with the recorded midi_sha256, classifying every mismatch by the cause list frozen in E58 before the run (R6-013 CADENCE realisation, R6-015 energy and density fix, export version-1 re-encoding as found by X8, any other engine-version change recorded by R6-003); count the MGL constructs each arm uses against the productions of the R6-166 grammar export; tabulate the repair funnel per arm (requests, repair turns, final status) from the cells; and re-realise each plan with five extra engine seeds to split metric and adherence variance into prompt and engine-seed parts. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E58`), which checks the frozen entry hash, refuses a build other than the R6-230 evidence build (`not_run: wrong_build`), reads recorded data only through the R6-220 loader, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source change in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on a three-prompt fixture copied from the cell schema (one failed cell, one hash-mismatched plan) and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e58/, docs/lab/round6/results/E-58/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: All accepted recorded plans via the R6-220 loader; R6-166 grammar export.
Registered analysis: from E58 (experiments-r6.md#e58, entry sha256 `b7ab6304f581e3210733a19c2f2559e2ea5029432727dcb4ce91b07e3b5639ce`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-58/result.md, docs/lab/round6/results/E-58/constructs.json, docs/lab/round6/results/E-58/funnel.json, docs/lab/round6/results/E-58/drift-causes.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-222), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-222), preamble S5. Named tests (test-first): research.r6_e58.
Experiment order: freeze check of E58, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-222), preamble S6. Compare plan.md `Registered analysis` with E58.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-222), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e58)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e58)'`.
Experiment: `python -I scripts/r6/run_experiment.py E58` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-222), preamble S8. Report the outcome of E58 with its quoted Back-to-the-paper field.
```

<a id="r6-223"></a>

## R6-223 - E59 trivial-generator controls for the headline metrics, per provider and one import path

- **Brief**: theme T31 (Recorded LLM plans); Round 6 recorded LLM plans; kind experiment; cost offline; paper reasons C13-R1, C13-R2, C02-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-005, R6-006, R6-061, R6-069, R6-220, R6-230, R6-127
- **Tests (1)**: `research.r6_e59`
- **Experiment**: E59 (experiments-r6.md#e59, entry sha256 `dd48a3ff4ba8810cb1c5eea6736f76353d13cce694752e2278f4f3d0284f32f8`); weight contrast; family C13-R1; moves C13-R1

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-223) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E59 trivial-generator controls for the headline metrics, per provider and one import path.
Why: theme T31 (Recorded LLM plans); moves paper reasons C13-R1, C13-R2, C02-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E59: Does the composite, and does each headline metric, separate real songs from a constant chord, an arpeggio loop and random notes when every arm enters through the same import path? The feature runs the preregistered entry E59 (experiments-r6.md#e59, entry sha256 `dd48a3ff4ba8810cb1c5eea6736f76353d13cce694752e2278f4f3d0284f32f8`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran; per-metric separation recorded per reference set with manifest.
Failure that must be detectable: See E59 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-223), preamble S2. Record these answers; ask nothing.
Q1: Why trivial generators? A: A metric that ranks a constant chord or random notes like a song carries no information about songs; this is the known-bad control the paper audit asked for.
Q2: Why one import path? A: The legacy import has no sections and no chord map; scoring natively compiled references against imported controls would separate representation, not music.
Q3: Which metrics are headline? A: The composite (primary) and every metric the paper cites, listed in the entry before the run.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-223), preamble S3. Design: Run E59: a stdlib script writes three trivial generators as SMF (a constant repeated chord, a diatonic arpeggio loop and uniform random notes, each at the R6-004 songs' lengths and tempi); every arm, references included (the R6-004 songs and the re-realised recorded plans exported to SMF), is imported into a fresh workspace through the same legacy MIDI import (src/workspace/legacy_import.cpp) and scored with `studio analyze` (R6-069) and the R6-005 metric report; the metric directions come from the R6-006 cards. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E59`), which checks the frozen entry hash, refuses a build other than the R6-230 evidence build (`not_run: wrong_build`), reads recorded data only through the R6-220 loader, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source change in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on a three-prompt fixture copied from the cell schema (one failed cell, one hash-mismatched plan) and checks the manifest fields, the result schema and the outcome word before the registered run. The control generator is a stdlib script whose output sha256 values are written before scoring.
Files: tests/r6/e59/, scripts/r6/controls/trivial.py, docs/lab/round6/results/E-59/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); recorded plans via the R6-220 loader; trivial controls from scripts/r6/controls/trivial.py (seed 20261203).
Registered analysis: from E59 (experiments-r6.md#e59, entry sha256 `dd48a3ff4ba8810cb1c5eea6736f76353d13cce694752e2278f4f3d0284f32f8`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-59/result.md, docs/lab/round6/results/E-59/per-metric.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-223), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-223), preamble S5. Named tests (test-first): research.r6_e59.
Experiment order: freeze check of E59, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-223), preamble S6. Compare plan.md `Registered analysis` with E59.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-223), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e59)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e59)'`.
Experiment: `python -I scripts/r6/run_experiment.py E59` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-223), preamble S8. Report the outcome of E59 with its quoted Back-to-the-paper field.
```

<a id="r6-224"></a>

## R6-224 - Lossless decompile of same-pitch overlapping notes

- **Brief**: theme T8 (Export fidelity); Round 6 recorded LLM plans; kind build; cost offline; paper reasons C08-R1, C01-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-001
- **Tests (2)**: `mgl.r6_decompile_overlap_lossless`, `mgl.decompile`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-224) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Lossless decompile of same-pitch overlapping notes.
Why: theme T8 (Export fidelity); moves paper reasons C08-R1, C01-R2 (inventory.md).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners.
What must be true when done: Behaviour: the decompiler loses no note event.
Acceptance scenarios: The two X8 plans with overlaps roundtrip with identical note events; a planted same-pitch overlap fixture roundtrips identically; all existing decompile tests pass unchanged or with an explicit version note.
Failure that must be detectable: Any note event lost or added on the overlap fixtures. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-224), preamble S2. Record these answers; ask nothing.
Q1: Why a sibling track? A: The decompiler drops the later note today because a same-pitch overlap on one track is ambiguous as MIDI note on and off pairs (src/mgl/decompiler.cpp, `mgl.decompile.overlap`); a sibling lane keeps the instrument and role without a new language construct.
Q2: Old output changes? A: Only for inputs that had overlaps, which were lossy before; recorded fixture hashes of other inputs stay unchanged.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-224), preamble S3. Design: src/mgl/decompiler.cpp today drops a note that overlaps an earlier note of the same pitch on the same track and reports `mgl.decompile.overlap` (X8: 8 notes lost in 2 of 183 recorded plans). Decompile such notes without loss: the overlapping note goes to an overflow lane of the same track (a sibling TRACK with the same instrument and role, named `<track>_overlap`), so compile(decompile(x)) has the same note events as x; `mgl.decompile.overlap` becomes a note naming the overflow lane instead of a drop. If engineering lands an equivalent fix first, this feature reduces to its tests. Change in mg_core only (src/mgl/decompiler.cpp, Qt-free); no new language construct and no CMake change. Tests: a new ctest with planted overlaps and the two X8 plans copied as fixtures, plus the existing mgl decompile tests.
Files: src/mgl/decompiler.cpp, tests/mgl/. Boundary (P2): mg_core (Qt-free): mgl.
Data and fixtures: Planted overlap fixtures plus the two X8 plans (qwen local-llm-tools P012 seed 2026 and P025 seed 7).
Deliverables: the files above. Evidence: ctest -R mgl.r6_decompile_overlap_lossless log.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-224), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-224), preamble S5. Named tests (test-first): mgl.r6_decompile_overlap_lossless, mgl.decompile.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-224), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-224), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(mgl\.r6_decompile_overlap_lossless|mgl\.decompile)"` gives Total Tests: 2. Run with `R6RX='^^(mgl\.r6_decompile_overlap_lossless^|mgl\.decompile)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-224), preamble S8.
```

<a id="r6-225"></a>

## R6-225 - E60 X4c stale-base refusal on planted edit cases

- **Brief**: theme T31 (Recorded LLM plans); Round 6 recorded LLM plans; kind experiment; cost offline; paper reasons C07-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-061, R6-067, R6-230
- **Tests (1)**: `research.r6_e60`
- **Experiment**: E60 (experiments-r6.md#e60, entry sha256 `7a0226d2745e992a48d283915bd76fc87aba1cb8f7723738df9640adb79a9090`); weight by_construction; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-225) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E60 X4c stale-base refusal on planted edit cases.
Why: theme T31 (Recorded LLM plans); moves paper reasons C07-R1 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E60: When the X4 edit-safety result is re-run with planted stale cases, does the workspace refuse every change prepared against a stale base, conflicting or not, as its design states? The feature runs the preregistered entry E60 (experiments-r6.md#e60, entry sha256 `7a0226d2745e992a48d283915bd76fc87aba1cb8f7723738df9640adb79a9090`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered run ended; refusal counts per class recorded with manifest and the documented property stated.
Failure that must be detectable: See E60 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-225), preamble S2. Record these answers; ask nothing.
Q1: Why by_construction? A: service.cpp compares the whole branch head, so a stale base is refused whether or not it conflicts; the rate 1.0 is a design property, reported as such, never as a measured false-refusal rate.
Q2: Same cases as E06? A: No: E06 measures lock and scope refusals with fresh bases; E60 only the stale-base path.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-225), preamble S3. Design: Run E60 (weight by_construction), the X4 rerun the paper audit (docs/lab/paper/adversarial-review.md) asked for: planted edit cases frozen in cases.json before the run (control, stale-but-non-conflicting, stale-conflicting), randomised class order per workspace, run through `studio do` and the R6-067 edit-op commands; the stale-base refusal rate is reported as the documented property of src/workspace/service.cpp (every change whose base token differs from the branch head is refused as `ws.service.stale`); lock-grain false refusals are E06's, not repeated. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E60`), which checks the frozen entry hash, refuses a build other than the R6-230 evidence build (`not_run: wrong_build`), reads recorded data only through the R6-220 loader, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source change in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest builds a two-workspace fixture with one planted case per class and checks that the stale cases are refused with `ws.service.stale`, the control commits and the result schema holds.
Files: tests/r6/e60/, docs/lab/round6/results/E-60/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); planted edit cases frozen in cases.json before the run.
Registered analysis: from E60 (experiments-r6.md#e60, entry sha256 `7a0226d2745e992a48d283915bd76fc87aba1cb8f7723738df9640adb79a9090`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-60/result.md, docs/lab/round6/results/E-60/cases.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-225), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-225), preamble S5. Named tests (test-first): research.r6_e60.
Experiment order: freeze check of E60, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-225), preamble S6. Compare plan.md `Registered analysis` with E60.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-225), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e60)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e60)'`.
Experiment: `python -I scripts/r6/run_experiment.py E60` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-225), preamble S8. Report the outcome of E60 with its quoted Back-to-the-paper field.
```

<a id="r6-226"></a>

## R6-226 - E63 parser-only route on held-out phrasings

- **Brief**: theme T31 (Recorded LLM plans); Round 6 recorded LLM plans; kind experiment; cost offline; paper reasons C01-R3, C01-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-007, R6-011, R6-061, R6-220, R6-235, R6-230, R6-127
- **Tests (1)**: `research.r6_e63`
- **Experiment**: E63 (experiments-r6.md#e63, entry sha256 `81f79631afe6b870d11d0518c5db4e66f191d5dfb3d8623642c97660eb8c0012`); weight contrast; family C01-R3; moves C01-R3

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-226) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E63 parser-only route on held-out phrasings.
Why: theme T31 (Recorded LLM plans); moves paper reasons C01-R3, C01-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E63: On held-out prompts the parser was never tuned on, does the parser-only route (P-text) carry the key, mode, tempo and metre the prompt states into the realised notes more often than the attributes of another prompt (a deranged-brief null)? The feature runs the preregistered entry E63 (experiments-r6.md#e63, entry sha256 `81f79631afe6b870d11d0518c5db4e66f191d5dfb3d8623642c97660eb8c0012`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered analysis ran on the evidence build after the holdout unseal; raw p, MDE and the per-attribute table recorded with manifest.
Failure that must be detectable: See E63 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-226), preamble S2. Record these answers; ask nothing.
Q1: Why P-text and not P-hint? A: P-hint copies the tempo hint, which is also the scoring target, so its tempo is satisfied by construction; P-text reads only the prose.
Q2: Are the units sealed? A: The 12 R6-004 briefs are sealed until R6-235; the 10 holdout.json prompts are committed and visible (new units, not sealed), and the result reports both sources separately.
Q3: Derangement fixed? A: Yes: one derangement over the 22 prompts drawn with seed 20261203 and committed before the run.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-226), preamble S3. Design: Run E63: the parser-only stand-in P-text (`studio lab arm`, R6-011, prompt text only, no hints) realises each of the 10 held-out prompts P031..P040 of docs/lab/engineering/protocol/prompts/holdout.json (committed, never used by an MG-286 cell) and the 12 R6-004 sealed briefs unsealed by R6-235, with three seeds of the 20261203 family; `studio adherence` (R6-007, KeyEvidence::NotesOnly) scores each realisation against its own stated attributes (scripts/r6/corpus/holdout_attributes.json and the sealed briefs' sidecars) and against the attributes of a fixed derangement of the prompts (the registered null). Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E63`), which checks the frozen entry hash, refuses a build other than the R6-230 evidence build (`not_run: wrong_build`), reads recorded data only through the R6-220 loader, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source change in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on a three-prompt fixture copied from the cell schema (one failed cell, one hash-mismatched plan) and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e63/, docs/lab/round6/results/E-63/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: docs/lab/engineering/protocol/prompts/holdout.json (MG-145, hash in docs/lab/engineering/protocol/preregistration-v1.json); the R6-004 sealed briefs; scripts/r6/corpus/holdout_attributes.json.
Registered analysis: from E63 (experiments-r6.md#e63, entry sha256 `81f79631afe6b870d11d0518c5db4e66f191d5dfb3d8623642c97660eb8c0012`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-63/result.md, docs/lab/round6/results/E-63/manifest.json, docs/lab/round6/results/E-63/derangement.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-226), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-226), preamble S5. Named tests (test-first): research.r6_e63.
Experiment order: freeze check of E63, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-226), preamble S6. Compare plan.md `Registered analysis` with E63.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-226), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e63)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e63)'`.
Experiment: `python -I scripts/r6/run_experiment.py E63` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-226), preamble S8. Report the outcome of E63 with its quoted Back-to-the-paper field.
```

<a id="r6-227"></a>

## R6-227 - E61 operator-authored plans vs direct note lists (optional)

- **Brief**: theme T31 (Recorded LLM plans); Round 6 recorded LLM plans; kind experiment; cost offline; paper reasons C01-R1, C01-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes; optional, never blocks the pack or the round.
- **Predecessors**: R6-002, R6-007, R6-009, R6-061, R6-181, R6-220, R6-230, R6-127
- **Tests (1)**: `research.r6_e61`
- **Experiment**: E61 (experiments-r6.md#e61, entry sha256 `799bda86c0e49f33c316ced46c7ff466c1ac331434d8f1e37f7cd353c62678b5`); weight contrast; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-227) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E61 operator-authored plans vs direct note lists (optional).
Why: theme T31 (Recorded LLM plans); moves paper reasons C01-R1, C01-R2 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E61: Optional: for the 30 tuning prompts, do MGL plans written by a Claude desktop operator session meet the stated attributes more often than direct note lists written by the same session? The feature runs the preregistered entry E61 (experiments-r6.md#e61, entry sha256 `799bda86c0e49f33c316ced46c7ff466c1ac331434d8f1e37f7cd353c62678b5`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Ran or recorded as not_run with its reason; never a predecessor of the evidence pack or the round integration.
Failure that must be detectable: See E61 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-227), preamble S2. Record these answers; ask nothing.
Q1: Why optional? A: It needs new model output from an operator session, which no feature agent can produce; nothing in the Round 6 pass depends on it.
Q2: Pooled with API arms? A: Never; it is a separate, labelled arm.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-227), preamble S3. Design: Optional and non-blocking, and the only Round 6 entry that needs new model output: a Claude desktop operator session (started outside the autonomous pass) following the R6-181 guide writes, for each of the 30 tuning prompts, one MGL plan and one direct note list (JSON notes rendered to SMF by a stdlib script and imported with the legacy MIDI import); the operator session never sees the attribute sidecar or the scoring, and the scoring runs afterwards through the R6-002 runner in a different session with `studio adherence` (R6-007). Labelled with the session's model id and date, never pooled with the recorded API arms; no API spend. The outcome may be not_run without blocking any feature, the pack or the round (exempt from the P6 rule that not_run blocks). Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E61`), which checks the frozen entry hash, refuses a build other than the R6-230 evidence build (`not_run: wrong_build`), reads recorded data only through the R6-220 loader, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source change in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on a three-prompt fixture copied from the cell schema (one failed cell, one hash-mismatched plan) and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e61/, docs/lab/round6/results/E-61/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: 30 tuning prompts and the R6-220 attribute sidecar; operator-written files.
Registered analysis: from E61 (experiments-r6.md#e61, entry sha256 `799bda86c0e49f33c316ced46c7ff466c1ac331434d8f1e37f7cd353c62678b5`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-61/result.md.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-227), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-227), preamble S5. Named tests (test-first): research.r6_e61.
Experiment order: freeze check of E61, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-227), preamble S6. Compare plan.md `Registered analysis` with E61.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-227), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e61)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e61)'`.
Experiment: `python -I scripts/r6/run_experiment.py E61` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-227), preamble S8. Report the outcome of E61 with its quoted Back-to-the-paper field.
```

<a id="r6-228"></a>

## R6-228 - E64 X6b metric null control and graded perturbations on varied material

- **Brief**: theme T31 (Recorded LLM plans); Round 6 recorded LLM plans; kind experiment; cost offline; paper reasons C13-R1, C13-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-005, R6-061, R6-069, R6-230, R6-127
- **Tests (1)**: `research.r6_e64`
- **Experiment**: E64 (experiments-r6.md#e64, entry sha256 `ea732279e77cf4bb6af805a6db119a8662e992cc2bf64732986d7a1032557458`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-228) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E64 X6b metric null control and graded perturbations on varied material.
Why: theme T31 (Recorded LLM plans); moves paper reasons C13-R1, C13-R4 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E64: Do registry metrics stay unchanged under a re-serialisation that changes no musical content, and do the metrics expected to move respond to graded perturbations of new, varied material? The feature runs the preregistered entry E64 (experiments-r6.md#e64, entry sha256 `ea732279e77cf4bb6af805a6db119a8662e992cc2bf64732986d7a1032557458`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered run ended; null-control count and graded table recorded with manifest.
Failure that must be detectable: See E64 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-228), preamble S2. Record these answers; ask nothing.
Q1: Why R6-004 songs and not the recorded plans? A: The recorded plans are units X8 already analysed; the R6-004 songs are varied, new material and avoid the fallback-preset concentration of X6.
Q2: Expected metrics? A: Listed per perturbation in the entry before the run.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-228), preamble S3. Design: Run E64 (weight check), the X6 rerun with the controls the audit found missing: a null control (re-serialise only; no registry metric may move) and three graded perturbation strengths on the R6-004 songs, with the metrics expected to move listed before the run; scored with `studio analyze` (R6-069) and the R6-005 report. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E64`), which checks the frozen entry hash, refuses a build other than the R6-230 evidence build (`not_run: wrong_build`), reads recorded data only through the R6-220 loader, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source change in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on two fixture songs with one planted perturbation each and checks the manifest fields, the result schema and the outcome word.
Files: tests/r6/e64/, docs/lab/round6/results/E-64/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); perturbation scripts and strengths frozen before the run.
Registered analysis: from E64 (experiments-r6.md#e64, entry sha256 `ea732279e77cf4bb6af805a6db119a8662e992cc2bf64732986d7a1032557458`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-64/result.md, docs/lab/round6/results/E-64/perturbations.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-228), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-228), preamble S5. Named tests (test-first): research.r6_e64.
Experiment order: freeze check of E64, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-228), preamble S6. Compare plan.md `Registered analysis` with E64.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-228), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e64)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e64)'`.
Experiment: `python -I scripts/r6/run_experiment.py E64` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-228), preamble S8. Report the outcome of E64 with its quoted Back-to-the-paper field.
```

<a id="r6-229"></a>

## R6-229 - E65 X2c adherence over the non-default genre presets

- **Brief**: theme T31 (Recorded LLM plans); Round 6 recorded LLM plans; kind experiment; cost offline; paper reasons C02-R4, C01-R1.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-007, R6-061, R6-230
- **Tests (1)**: `research.r6_e65`
- **Experiment**: E65 (experiments-r6.md#e65, entry sha256 `a8eb3a82e87238bea1c1b16bbe6a3bb2dc188997afae0b6b5acac6863f3675c5`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-229) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E65 X2c adherence over the non-default genre presets.
Why: theme T31 (Recorded LLM plans); moves paper reasons C02-R4, C01-R1 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E65: Does each non-default genre preset realise the R6-004 briefs re-targeted to it without silently falling back to another preset, and what is the stated-attribute adherence per preset? The feature runs the preregistered entry E65 (experiments-r6.md#e65, entry sha256 `a8eb3a82e87238bea1c1b16bbe6a3bb2dc188997afae0b6b5acac6863f3675c5`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered run ended; per-preset adherence and fallback counts recorded with manifest.
Failure that must be detectable: See E65 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-229), preamble S2. Record these answers; ask nothing.
Q1: Why a check? A: Realisation is deterministic on a frozen set; the invariant is that a named preset is used, never silently replaced; per-preset pass rates are descriptive.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-229), preamble S3. Design: Run E65 (weight check), the X2 rerun beyond the fallback preset: for each of the 23 non-default genre presets, the R6-004 briefs re-targeted to that preset are realised offline and scored with `studio adherence` (R6-007); the check fails on any silent fallback to another preset. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E65`), which checks the frozen entry hash, refuses a build other than the R6-230 evidence build (`not_run: wrong_build`), reads recorded data only through the R6-220 loader, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source change in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on two presets and two briefs and checks the manifest fields, the result schema and the outcome word.
Files: tests/r6/e65/, docs/lab/round6/results/E-65/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); the 23 non-default genre presets of the evidence build.
Registered analysis: from E65 (experiments-r6.md#e65, entry sha256 `a8eb3a82e87238bea1c1b16bbe6a3bb2dc188997afae0b6b5acac6863f3675c5`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-65/result.md, docs/lab/round6/results/E-65/per-preset.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-229), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-229), preamble S5. Named tests (test-first): research.r6_e65.
Experiment order: freeze check of E65, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-229), preamble S6. Compare plan.md `Registered analysis` with E65.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-229), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e65)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e65)'`.
Experiment: `python -I scripts/r6/run_experiment.py E65` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-229), preamble S8. Report the outcome of E65 with its quoted Back-to-the-paper field.
```

<a id="r6-230"></a>

## R6-230 - Evidence build freeze

- **Brief**: theme T1 (Experiment harness and evidence flow); Round 6 bootstrap and experiment harness; kind research-only; cost offline; paper reasons C20-R1, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-001, R6-002, R6-003, R6-005, R6-006, R6-007, R6-008, R6-009, R6-010, R6-011, R6-012, R6-013, R6-014, R6-015, R6-016, R6-017, R6-018, R6-019, R6-023, R6-025, R6-027, R6-029, R6-030, R6-032, R6-037, R6-043, R6-044, R6-045, R6-047, R6-049, R6-056, R6-057, R6-061, R6-062, R6-063, R6-064, R6-065, R6-066, R6-067, R6-068, R6-069, R6-070, R6-091, R6-092, R6-093, R6-094, R6-095, R6-096, R6-099, R6-100, R6-101, R6-102, R6-103, R6-113, R6-114, R6-115, R6-116, R6-117, R6-136, R6-137, R6-138, R6-139, R6-145, R6-147, R6-151, R6-158, R6-159, R6-161, R6-162, R6-166, R6-167, R6-168, R6-169, R6-170, R6-173, R6-177, R6-199, R6-200, R6-201, R6-209, R6-210, R6-216, R6-217, R6-218, R6-219, R6-224
- **Tests (2)**: `governance.r6_evidence_build_record`, `governance.r6_evidence_build_after_products`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-230) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Evidence build freeze.
Why: theme T1 (Experiment harness and evidence flow); moves paper reasons C20-R1, C20-R4 (inventory.md).
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: every registered Round 6 number comes from one recorded build, so results are comparable and no experiment runs on a build that later features still change.
Acceptance scenarios: evidence-build.json lists every field; its source commit descends from the merge of every product feature listed as a predecessor; a planted manifest from another commit is refused by the runner as `not_run: wrong_build`; a rebuild of the recorded commit and preset with the same compiler version is accepted although its binary sha256 differs.
Failure that must be detectable: A registered run is accepted on a build other than the recorded one, or a product feature merges after the freeze without a new freeze. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-230), preamble S2. Record these answers; ask nothing.
Q1: Why freeze? A: Engine-changing features (for example R6-013 CADENCE, R6-015 energy, R6-200, R6-201, R6-224) would otherwise land between registered runs, so entries would measure different builds.
Q2: Match on binary sha256? A: No: MSVC binaries embed paths and link timestamps, so the match is source commit, preset and compiler version; the sha256 is recorded for information.
Q3: Who records it? A: The feature agent, after the lead confirms every product predecessor merged; the lead runs one gate on that commit.
Q4: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-230), preamble S3. Design: The phase boundary between building and running: after every product and instrument feature that can change engine output or CLI behaviour has merged, record ONE evidence build in docs/lab/round6/evidence-build.json: source commit, CMake preset (windows-msvc-release and windows-msvc-core-release), compiler full version and flags (from R6-003's `midigenesis --version --json`), engine version string, fixture-set hash (R6-004 manifest), whether the prompt key-parser fix (branch fix/r5-prompt-key-parser, in progress on 2026-12-03) is contained, and the binary sha256 values (informational only: MSVC binaries embed paths and link timestamps). Every experiment feature runs its registered run only on this build: the R6-002 runner refuses another source commit, preset or compiler version as `not_run: wrong_build`. Mock and dry runs before the freeze are allowed and are not of record. Reuse and rebuild checks (R6-090) match on source commit, preset and compiler version, never on binary sha256. A product change after the freeze needs a new freeze and a rerun of every registered entry, recorded as a deviation. Script plus record: a stdlib script (`python -I`) reads `midigenesis --version --json`, git and the R6-004 manifest and writes evidence-build.json; no C++ or CMake change, so the Qt-free core is untouched. Tests plant manifests from another commit and a rebuilt binary with a different sha256 and check the runner's refusal and acceptance.
Files: docs/lab/round6/evidence-build.json, scripts/r6/evidence_build.py, tests/r6/evidence_build/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: The merged main checkout at the freeze commit; R6-003 version output.
Deliverables: docs/lab/round6/evidence-build.json. Evidence: .autonomy/evidence/{mg_id}/evidence-build-check.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-230), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-230), preamble S5. Named tests (test-first): governance.r6_evidence_build_record, governance.r6_evidence_build_after_products.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-230), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-230), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_evidence_build_record|governance\.r6_evidence_build_after_products)"` gives Total Tests: 2. Run with `R6RX='^^(governance\.r6_evidence_build_record^|governance\.r6_evidence_build_after_products)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-230), preamble S8.
```

<a id="r6-235"></a>

## R6-235 - Holdout unseal and verification after the evidence build freeze

- **Brief**: theme T31 (Recorded LLM plans); Round 6 recorded LLM plans; kind research-only; cost offline; paper reasons none.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-004, R6-230
- **Tests (2)**: `governance.r6_holdout_unsealed`, `governance.r6_holdout_after_freeze`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-235) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Holdout unseal and verification after the evidence build freeze.
Why: theme T31 (Recorded LLM plans); enables the experiments of theme T31.
Who: the engineering lead, feature agents and the research lead.
What must be true when done: Behaviour: the only new sealed LLM-written units of the round reach the entries after the build is frozen, so no instrument was tuned on them.
Acceptance scenarios: Every unsealed file matches sealed.sha256; the unseal commit descends from the R6-230 evidence build record; a planted hash mismatch is refused; no product or instrument feature lists this feature as a predecessor.
Failure that must be detectable: A sealed file changes, or the set is unsealed before R6-230. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-235), preamble S2. Record these answers; ask nothing.
Q1: Who unseals? A: A feature agent, after R6-230; the lead hands over the files from the gitignored store.
Q2: Missing files? A: The entries that use the set record not_estimable with the reason; nothing else blocks.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-235), preamble S3. Design: Unseal the R6-004 M9 sealed holdout set (12 briefs with target sidecars and 12 MGL songs, authored by a separate session the lead started and kept by the lead outside the repository in a gitignored store, with only tests/fixtures/r6/holdout/sealed.sha256 committed before any registered run): after R6-230 has recorded the evidence build, copy the files into tests/fixtures/r6/holdout/, verify every file and the set against sealed.sha256 and record the unseal commit; a file whose hash differs is never repaired and makes the set unusable (`not_estimable: holdout_hash_mismatch` for the entries that use it). Users of the set: E63 (parser-only coverage on held-out phrasings), R6-148 and E43, whose primary runs on this set; no instrument or engine feature may depend on this feature. Data plus a stdlib checker (`python -I`), no C++ or CMake, so the Qt-free core is untouched; the governance tests recompute the hashes and check the commit ancestry against the R6-230 record.
Files: tests/fixtures/r6/holdout/, scripts/r6/corpus/unseal_holdout.py, tests/r6/holdout/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: The sealed holdout files held by the lead; tests/fixtures/r6/holdout/sealed.sha256.
Deliverables: tests/fixtures/r6/holdout/sealed.sha256. Evidence: .autonomy/evidence/{mg_id}/holdout-unseal.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-235), preamble S4. Domain sets: research-only.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-235), preamble S5. Named tests (test-first): governance.r6_holdout_unsealed, governance.r6_holdout_after_freeze.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-235), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-235), preamble S7 and P5.
No native build; re-run `cmake --preset windows-msvc` if you register a ctest; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` too.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_holdout_unsealed|governance\.r6_holdout_after_freeze)"` gives Total Tests: 2. Run with `R6RX='^^(governance\.r6_holdout_unsealed^|governance\.r6_holdout_after_freeze)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-235), preamble S8.
```

<a id="r6-236"></a>

## R6-236 - E66 X5 roundtrip rerun after the lossless decompile fix

- **Brief**: theme T31 (Recorded LLM plans); Round 6 recorded LLM plans; kind experiment; cost offline; paper reasons C08-R1, C08-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-004, R6-009, R6-061, R6-220, R6-224, R6-230
- **Tests (1)**: `research.r6_e66`
- **Experiment**: E66 (experiments-r6.md#e66, entry sha256 `c053098f145b40af716cbb0663702fb8f17125176edc5028a4a69cba7794c743`); weight check; family -; moves -

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-236) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. E66 X5 roundtrip rerun after the lossless decompile fix.
Why: theme T31 (Recorded LLM plans); moves paper reasons C08-R1, C08-R2 (inventory.md).
Who: the engineering agent running the experiment and the research lead reading its result.
What must be true when done: Question: E66: After R6-224, do compile-decompile-compile and MIDI export with re-import keep every note event and the tempo and metre maps on the R6-004 songs and the recorded plans? The feature runs the preregistered entry E66 (experiments-r6.md#e66, entry sha256 `c053098f145b40af716cbb0663702fb8f17125176edc5028a4a69cba7794c743`) unchanged and records its outcome; the spec states the question and the outcome classes, not the statistics.
Acceptance scenarios: Registered run ended; loss and map-difference counts recorded with manifest.
Failure that must be detectable: See E66 null rule. The entry's falsifier decides the outcome; not_run is a blocker (P6).
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-236), preamble S2. Record these answers; ask nothing.
Q1: Overlap with E07? A: E07 covers engine fixtures and two comparison methods; E66 is the X5 rerun after R6-224 on the recorded plans that lost notes in X8.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-236), preamble S3. Design: Run E66 (weight check): compile, decompile, compile and MIDI export with re-import (note events, tempo and metre maps) on the R6-004 songs and the accepted recorded plans, on the evidence build that includes R6-224. Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E66`), which checks the frozen entry hash, refuses a build other than the R6-230 evidence build (`not_run: wrong_build`), reads recorded data only through the R6-220 loader, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source change in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on a three-prompt fixture copied from the cell schema (one failed cell, one hash-mismatched plan) and checks the manifest fields, the result schema and the outcome word before the registered run.
Files: tests/r6/e66/, docs/lab/round6/results/E-66/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: frozen R6-004 sets (24 briefs, seed family 20261203; 24 independent MGL songs; sha256 manifest); recorded plans via the R6-220 loader.
Registered analysis: from E66 (experiments-r6.md#e66, entry sha256 `c053098f145b40af716cbb0663702fb8f17125176edc5028a4a69cba7794c743`) per P6.
Deliverables: the files above. Evidence: docs/lab/round6/results/E-66/result.md, docs/lab/round6/results/E-66/roundtrip.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-236), preamble S4. Domain sets: experiment + recorded.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-236), preamble S5. Named tests (test-first): research.r6_e66.
Experiment order: freeze check of E66, mock or dry run, registered run on the evidence build (R6-230) from a clean tree, analysis exactly as registered, result file (outcome, estimate, interval where sampled, raw p, MDE).
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-236), preamble S6. Compare plan.md `Registered analysis` with E66.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-236), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(research\.r6_e66)"` gives Total Tests: 1. Run with `R6RX='^^(research\.r6_e66)'`.
Experiment: `python -I scripts/r6/run_experiment.py E66` (P6; recorded data and mock arm only, never a paid or live-local run).
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-236), preamble S8. Report the outcome of E66 with its quoted Back-to-the-paper field.
```

<a id="r6-242"></a>

## R6-242 - Paper v2 claim table with Holm computed once per family

- **Brief**: theme T17 (Reproducible paper build and provenance); Round 6 paper provenance; kind build; cost offline; paper reasons C20-R3, C13-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-002, R6-058, R6-079
- **Tests (4)**: `governance.r6_family_holm_once`, `governance.r6_claim_table_rules`, `governance.r6_claim_table_no_instrument_backing`, `governance.r6_claim_table_weights`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-242) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Paper v2 claim table with Holm computed once per family.
Why: theme T17 (Reproducible paper build and provenance); moves paper reasons C20-R3, C13-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: claim statuses follow from results by rules frozen before the data, and each family is adjusted once. Basis: Nosek et al. 2018, doi:10.1073/pnas.1708274114 (outcome handling fixed before data); Gentleman and Temple Lang 2007, doi:10.1198/106186007X178663.
Acceptance scenarios: On synthetic results: Holm over a three-member family equals the reference implementation; a not-run member is named and given no p; a contrast support with its rule holding yields `newly backed`, a contrary in the same family yields `measured: contrary`, a reanalysis or check support yields no status change, a build feature with passing tests and no entry yields `untested`; the rules file hash equals the one R6-002 froze; every inventory reason appears once; tests named here pass.
Failure that must be detectable: A reason is marked newly backed without a contrast entry of that family whose rule holds, Holm is applied per entry or more than once, or the rules differ from the frozen file. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-242), preamble S2. Record these answers; ask nothing.
Q1: Why once? A: Recomputing a family as entries finish could flip an outcome already recorded; adjusting once over the final primaries keeps every recorded raw result fixed.
Q2: Unrun members? A: Named in the family table and the claim table; never imputed as p = 1.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-242), preamble S3. Design: Part (b) of the Paper v2 evidence pack. `family_holm.py` reads every committed result file and, for each claim reason that is the family of at least one entry, applies Holm once over the final raw p values of all primaries of that family (an entry that did not run is listed as not_run and is not given p = 1 or any value; the family is adjusted over the primaries that ran and the missing members are named), writing family-table.json; individual result files are never rewritten. `claim_table.py` then writes claim-table.md and .json: for every reason C01-R1..C20-R4 of docs/lab/round6/inventory.md, the before status (the inventory row as frozen at the round start), the entries that target it with weight, family, moves, raw p, Holm-adjusted p, support_rule and outcome, and the after status by the rules R6-002 froze in docs/lab/round6/claim-table-rules.md before any registered run (newly backed only through a contrast entry whose family is the reason and whose support_rule holds on the adjusted p, with no contrary contrast; any contrary gives `measured: contrary`; census, check, by_construction and reanalysis entries are listed as checks or descriptions and never change a status; a shipped instrument never does). The round-level count of newly backed reasons is printed against the frozen threshold. Nothing is proposed into or applied to the paper. Script-only rule engine (json, decimal). Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code. docs/lab/paper/ is read-only for every Round 6 feature (only the research lead edits the paper); outputs go to docs/lab/round6/evidence-release/ and out/.
Files: scripts/r6/paper/claim_table.py, scripts/r6/paper/family_holm.py, tests/r6/paper/claims/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Synthetic result sets in tests/r6/paper/claims/fixtures/; docs/lab/round6/inventory.md and claim-table-rules.md (read-only).
Deliverables: docs/lab/round6/evidence-release/family-table.json, docs/lab/round6/evidence-release/claim-table.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-242), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-242), preamble S5. Named tests (test-first): governance.r6_family_holm_once, governance.r6_claim_table_rules, governance.r6_claim_table_no_instrument_backing, governance.r6_claim_table_weights.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-242), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-242), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_family_holm_once|governance\.r6_claim_table_rules|governance\.r6_claim_table_no_instrument_backing|governance\.r6_claim_table_weights)"` gives Total Tests: 4. Run with `R6RX='^^(governance\.r6_family_holm_once^|governance\.r6_claim_table_rules^|governance\.r6_claim_table_no_instrument_backing^|governance\.r6_claim_table_weights)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-242), preamble S8.
```

<a id="r6-243"></a>

## R6-243 - reproduce.py: rebuild every reported number on the evidence build

- **Brief**: theme T16 (Autonomous evidence pipeline); Round 6 autonomous evidence pipeline; kind build; cost offline; paper reasons C20-R1, C20-R4.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data yes.
- **Predecessors**: R6-079, R6-230, R6-242
- **Tests (4)**: `governance.r6_reproduce_rebuilds`, `governance.r6_reproduce_planted_difference`, `governance.r6_reproduce_timing_tolerated`, `governance.r6_reproduce_wrong_build`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-243) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. reproduce.py: rebuild every reported number on the evidence build.
Why: theme T16 (Autonomous evidence pipeline); moves paper reasons C20-R1, C20-R4 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: anyone with the repository and the recorded toolchain can rebuild every Round 6 number with one command that fails loudly on a difference. Basis: Peng 2011, doi:10.1126/science.1213847; Lamb and Zacchiroli 2022, doi:10.1109/MS.2021.3073045.
Acceptance scenarios: On a clean checkout with a build of the evidence commit, every number of tables/ and claim-table.md is rebuilt and the script exits 0; a planted one-digit change in a committed result exits 5 with outcome `differs` naming that number; a planted change in a timing field only exits 0 and lists it; a build of another commit exits 5 with `wrong_build`; tests named here pass.
Failure that must be detectable: A planted difference outside the timing class exits 0, or a timing-only difference fails. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-243), preamble S2. Record these answers; ask nothing.
Q1: Which timing fields? A: Exactly start_utc, end_utc, wall_ms, duration_s, per-stage durations and the E46 timing values; the list is frozen in the script and printed in the report.
Q2: Binaries? A: Built by the person from the recorded commit and preset; matched on commit, preset and compiler version, never on binary sha256.
Q3: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-243), preamble S3. Design: Part (c) of the Paper v2 evidence pack: `python -I scripts/r6/reproduce.py --build-dir <dir>` first checks that the given build was made from the R6-230 source commit and preset with the same compiler version (the build is an explicit step: the person configures and builds that commit with the recorded preset; binaries are never committed), then re-runs every registered entry through the R6-002 runner on recorded data and frozen fixtures, re-renders tables/ and claim-table.md and compares every number. Tolerance classes are declared in the script: exact (every reported number, hash and count), excluded-volatile (host name, absolute paths, process ids, binary sha256) and timing (start_utc, end_utc, wall_ms, duration_s, per-stage durations and the E46 timing values; compared descriptively, never failing). Any difference outside the timing and volatile classes gives outcome `differs` with the first differing number and exit code 5 (the R6-061 validation class), so CI fails; `reproduced` exits 0; a build that does not match the evidence build exits 5 with outcome `wrong_build`; tool failures use the other R6-061 classes (2 usage, 3 io). It never contacts a provider and never reads out/ caches. Script-only. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code.
Files: scripts/r6/reproduce.py, tests/r6/reproduce/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: Committed results, recorded evidence and frozen fixtures; planted-difference fixtures in tests/r6/reproduce/.
Deliverables: the files above. Evidence: .autonomy/evidence/{mg_id}/reproduce-report.json.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-243), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-243), preamble S5. Named tests (test-first): governance.r6_reproduce_rebuilds, governance.r6_reproduce_planted_difference, governance.r6_reproduce_timing_tolerated, governance.r6_reproduce_wrong_build.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-243), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-243), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_reproduce_rebuilds|governance\.r6_reproduce_planted_difference|governance\.r6_reproduce_timing_tolerated|governance\.r6_reproduce_wrong_build)"` gives Total Tests: 4. Run with `R6RX='^^(governance\.r6_reproduce_rebuilds^|governance\.r6_reproduce_planted_difference^|governance\.r6_reproduce_timing_tolerated^|governance\.r6_reproduce_wrong_build)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-243), preamble S8.
```

<a id="r6-244"></a>

## R6-244 - Studio CLI shipped as a product feature: pack documentation

- **Brief**: theme T16 (Autonomous evidence pipeline); Round 6 autonomous evidence pipeline; kind build; cost offline; paper reasons C20-R4, C20-R2.
- **Rules**: preamble (sha256 `2ce5d64b2d6ae3ddb697f367cc138fe12847439ad2e218a45d203edc90bf4088`); GUI accessibility n/a; recorded LLM data no.
- **Predecessors**: R6-002, R6-061, R6-072
- **Tests (2)**: `governance.r6_cli_reference_complete`, `governance.r6_cli_reference_deterministic`

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify {mg_id} (R6-244) SPECIFY_FEATURE_DIRECTORY={spec_dir} (from Step 0; create no other directory), preamble S1. Studio CLI shipped as a product feature: pack documentation.
Why: theme T16 (Autonomous evidence pipeline); moves paper reasons C20-R4, C20-R2 (inventory.md).
Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.
What must be true when done: Behaviour: the studio CLI that produced the evidence ships with a complete, generated reference.
Acceptance scenarios: The reference lists every command of the studio command table with its JSON envelope and exit classes; a planted undocumented command used by an entry fails the check; regenerating gives identical bytes; tests named here pass.
Failure that must be detectable: A command used by an entry is missing from the reference, or the reference names a command that does not exist. Any of these means not done.
```

#### 2. /speckit-clarify

```text
/speckit-clarify {mg_id} (R6-244), preamble S2. Record these answers; ask nothing.
Q1: Who writes the guide? A: R6-072 (block a0); this feature generates only the reference and the completeness check.
Q2: Does this feature contact a provider or change offline behaviour? A: No. Offline only, zero outbound connections, 0 USD.
```

#### 3. /speckit-plan

```text
/speckit-plan {mg_id} (R6-244), preamble S3. Design: Part (d) of the Paper v2 evidence pack: a generated command reference of the `midigenesis_ws studio` family (read from the R6-061 command table through `studio --help --json`) written to docs/lab/round6/evidence-release/cli.md, linked to the studio CLI guide (R6-072), with a check that every studio command any registered entry or feature calls is documented and every documented command exists. Script-only generator over `studio --help --json`. Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration file inside the feature's own tests/r6/ directory; mg_core (src/core, midi, theory, generators, analysis, evolution, export) is untouched and stays Qt-free; the scripts reach the product only through the shipped studio CLI (R6-061) and the R6-002 runner, never by linking or importing product code. docs/lab/paper/ is read-only for every Round 6 feature (only the research lead edits the paper); outputs go to docs/lab/round6/evidence-release/ and out/.
Files: docs/lab/round6/evidence-release/cli.md, scripts/r6/paper/cli_reference.py, tests/r6/cli_docs/. Boundary (P2): no src/ code (scripts, tests and docs only).
Data and fixtures: The R6-061 command table output; the R6-072 guide.
Deliverables: docs/lab/round6/evidence-release/cli.md. Evidence: test logs.
```

#### 4. /speckit-checklist

```text
/speckit-checklist {mg_id} (R6-244), preamble S4. Domain sets: build.
```

##### 4.1 Checklist review (part of step 4, not a skill)

Preamble S4.1 on `{spec_dir}/checklists/*.md` until 0 unchecked; commit WIP; then step 5.

#### 5. /speckit-tasks

```text
/speckit-tasks {mg_id} (R6-244), preamble S5. Named tests (test-first): governance.r6_cli_reference_complete, governance.r6_cli_reference_deterministic.
```

#### 6. /speckit-analyze

```text
/speckit-analyze {mg_id} (R6-244), preamble S6.
```

#### 7. /speckit-implement

```text
/speckit-implement {mg_id} (R6-244), preamble S7 and P5.
Build windows-msvc-release and windows-msvc-core-release (belownormal, -j 8, no Debug), then the core-release tests.
Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_cli_reference_complete|governance\.r6_cli_reference_deterministic)"` gives Total Tests: 2. Run with `R6RX='^^(governance\.r6_cli_reference_complete^|governance\.r6_cli_reference_deterministic)'`.
```

#### 8. /speckit-converge

```text
/speckit-converge {mg_id} (R6-244), preamble S8.
```
