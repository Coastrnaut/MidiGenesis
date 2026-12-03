"""Round 6 block A9: agent-session experiment harness (R6-181..R6-197, E53..E55).

Owner request (2026-12-03): a Claude Code session scripts and executes the Round 6 experiments through the studio CLI.
Owner clarification (2026-12-03): the primary operator is the owner's research-lead session in the Claude desktop app
(Code tab), working in its own worktree (for example .claude/worktrees/research-paper) and writing its own experiment
scripts and MGL test songs against the new studio CLI; a terminal `claude` session in the same worktree works the same
way. Nothing in this block needs a command-line flag at session start, because the desktop app cannot pass one.
This block designs the layer that makes that safe, reproducible and auditable. It builds on, and does not duplicate:
  R6-061..R6-075 (block A0): the `midigenesis_ws studio` command family, its catalog (R6-062), provider/consent/budget
    commands (R6-063), script mode with transcript and `studio replay` (R6-070);
  R6-076..R6-090 (block A1): the unattended pipeline `scripts/r6/pipeline/run_all.py` with its registry (R6-076), the
    hashed evidence bundle (R6-079) and the evidence release (R6-090);
  R6-002 runner `scripts/r6/run_experiment.py`, R6-004 frozen fixtures, R6-032 mock provider.

Design in one paragraph. The session works in authoring mode: it may read the worktree, freely write its experiment
area (docs/lab/** of its own worktree: experiment scripts, MGL test songs, preregistration drafts, results write-ups)
and run `python -I` scripts there, but it reaches studio and product binaries only through the operator wrapper
`python -I scripts/r6/operator/op.py <verb>` or the stdlib Python studio client scripts/r6/studio_client.py
(R6-196), which calls the wrapper's capability module in-process. The wrapper holds a fixed table of argv templates
(capabilities) that reach only the R6-002 runner, the R6-076 pipeline and `midigenesis_ws studio`, or the same studio
commands over the midigenesis_ws_mcp route (R6-188), with mock and replay providers only; it prints the full plan
before any execution (`op.py plan`), refuses to run without that plan's hash, records an operator transcript (argv,
exit codes, output hashes; no model text) as a hash chain, and a deterministic replay re-executes the recorded command
list with no agent and must reproduce every non-volatile hash, so no result depends on the agent's judgement. Research
experiments are scaffolded (`op.py new-experiment`), frozen by hash (`op.py freeze`) and then executed by the R6-002
runner. A Claude Code PreToolUse guard hook refuses direct product-binary calls, provider/consent/budget/settings
commands, network tools, edits outside the experiment area (src/, include/, CMake, tests/, frozen entries, .claude/)
and destructive git; the wrapper re-checks every studio request (complete mediation, two layers). The hook is
registered per worktree: `op.py install-guard` writes it into that worktree's own .claude/settings.local.json
(gitignored, never shared with engineering sessions) together with an operator marker file, `op.py uninstall-guard`
restores the file byte for byte, and the hook does nothing in a directory without the marker. The repository's shared
.claude/settings.json is never created or changed, and no `claude --settings` flag is needed. Project skills under
.claude/skills/r6-* are the runbooks; docs/round6/operator/desktop-app.md (R6-197) is the walkthrough.

Product paths verified 2026-12-03 in C:/GIT/MidiGenesis: src/cli_ws/{main.cpp,mcp_main.cpp,ws_cli.cpp,CMakeLists.txt}
(midigenesis_ws_mcp links mg_mcp + mg_workspace_qt), src/mcp/{permissions.cpp,schema_validator.cpp,
song_workspace_tools.cpp,tool_registry.cpp,server.cpp}, include/midigenesis/mcp/{permissions.h,tool_registry.h,
server.h}, include/midigenesis/workspace/commands.h, scripts/offline_probe.py, .claude/skills/ (only speckit-* today;
there is no committed .claude/settings.json, and this block does not add one). .claude/settings.local.json is not yet
matched by .gitignore (checked with `git check-ignore` 2026-12-03), so R6-186 adds that one line and the marker path;
docs/lab/experiments/ does not exist yet (created by the R6-196 scaffold in the research worktree). New files are
marked "new file" below.

Research basis (verified 2026-12-03 through the Crossref API or the arXiv API; SWE-agent and Saltzer-Schroeder are
also in docs/lab/paper/bibliography.bib):
  Yang et al. 2024, SWE-agent, arXiv:2405.15793 (agent-computer interface: few, documented commands with feedback)
  Saltzer and Schroeder 1975, doi:10.1109/PROC.1975.9939 (least privilege, fail-safe defaults, complete mediation,
    economy of mechanism)
  Dennis and Van Horn 1966, doi:10.1145/365230.365252 (capabilities: a holder may do only what its tokens name)
  Schneier and Kelsey 1999, doi:10.1145/317087.317089 (hash-chained, tamper-evident audit logs)
  Chen et al. 2015, Deterministic Replay: A Survey, doi:10.1145/2790077
  O'Callahan et al. 2017, Engineering record and replay for deployability, arXiv:1705.05937
  Collberg and Proebsting 2016, doi:10.1145/2812803 (repeatability must be checked by re-running)
  Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285 (record every step; avoid manual steps)
  Nosek et al. 2018, doi:10.1073/pnas.1708274114 (preregistration: plan fixed before data)
  Stodden et al. 2016, doi:10.1126/science.aah6168 (share code, data and workflow with results)
  Lamb and Zacchiroli 2022, doi:10.1109/MS.2021.3073045 (pinned, rebuildable artefacts)
  Chirigati et al. 2016, ReproZip, doi:10.1145/2882903.2899401 (capture the execution environment for re-execution)
  Pineau et al. 2021, arXiv:2003.12206 (reproducibility checklist: complete, runnable procedures)
  Shi et al. 2025, Progent, arXiv:2504.11703 (deny-by-default privilege policies for agent tool calls)
  Debenedetti et al. 2024, AgentDojo, arXiv:2406.13352 (agents follow injected instructions; defences must be tested)
  Ruan et al. 2023, arXiv:2309.15817 (risky agent actions found by emulated sandboxes)
  Model Context Protocol specification 2025-06-18 (https://modelcontextprotocol.io/specification/2025-06-18)
"""
from r6_features import F, PH, THEMES, R, FIX
from r6_themes import th, OFF
from r6_experiments import X, CENSUS

PH.update({"AC": "Round 6 agent-session experiment harness"})
THEMES.update({"T30": "Claude Code sessions as experiment operators"})

YANG = "Yang et al. 2024, arXiv:2405.15793"
SS = "Saltzer and Schroeder 1975, doi:10.1109/PROC.1975.9939"
DVH = "Dennis and Van Horn 1966, doi:10.1145/365230.365252"
SK = "Schneier and Kelsey 1999, doi:10.1145/317087.317089"
CHEN = "Chen et al. 2015, doi:10.1145/2790077"
RR = "O'Callahan et al. 2017, arXiv:1705.05937"
CP = "Collberg and Proebsting 2016, doi:10.1145/2812803"
SAN = "Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285"
NOS = "Nosek et al. 2018, doi:10.1073/pnas.1708274114"
STO = "Stodden et al. 2016, doi:10.1126/science.aah6168"
LZ = "Lamb and Zacchiroli 2022, doi:10.1109/MS.2021.3073045"
RZ = "Chirigati et al. 2016, doi:10.1145/2882903.2899401"
PIN = "Pineau et al. 2021, arXiv:2003.12206"
PROG = "Shi et al. 2025, arXiv:2504.11703"
DOJO = "Debenedetti et al. 2024, arXiv:2406.13352"
EMU = "Ruan et al. 2023, arXiv:2309.15817"
MCP = "Model Context Protocol specification 2025-06-18 (https://modelcontextprotocol.io/specification/2025-06-18)"

OPERATOR = "`python -I scripts/r6/operator/op.py`"
VOLATILE = ("start and end UTC, durations, host name, absolute paths, process ids and executable sha256 of build "
            "trees (the same frozen volatile-field list as R6-079)")
PYONLY = ("Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration "
          "inside the feature's own tests/r6/operator/ directory; mg_core (src/core, midi, theory, generators, analysis, "
          "evolution, export) is untouched and stays Qt-free; the operator layer reaches the product only through the "
          "R6-002 runner, the R6-076 pipeline and `midigenesis_ws studio` (or its MCP route), never by linking or "
          "importing product code.")
NOAGENT_Q = ("Does any test need a live Claude Code session?",
             "No. Tests drive the wrapper, hook, client and replay with constructed JSON fixtures and a scripted non-LLM "
             "session driver (tests/r6/operator/driver/) that plays the research session's steps (scaffold, write script from templates, "
             "freeze, run); no live Claude session, provider API key or app budget is needed for pass. A run from a "
             "live desktop-app session is an optional extension (not part of pass; needs a new owner cap).")
DESKTOP = ("the Claude desktop app (Code tab) session opened on the research worktree, or a terminal `claude` session "
           "started in the same worktree; both read the worktree's own .claude/settings.local.json at session start, so "
           "neither needs a command-line flag")
NOSPEND_Q = ("Can an operator session spend or go online?",
             "No. The allowlist has no command that records consent, selects a non-mock provider, raises a budget or "
             "opens a non-loopback connection; `studio provider select` is allowed only with `mock:` or `replay:` "
             "arguments. A paid or live-local operator run is an optional extension (not part of pass; needs a new "
             "owner cap).")

th("T30", "C20-R1, C20-R2, C20-R3, C20-R4, C10-R1, C10-R3, C12-R1, C12-R3, C05-R1, C19-R1",
   "A research-lead Claude Code session (desktop app Code tab first, terminal CLI equivalent) can write its own "
   "experiment scripts and MGL test songs and execute them against the studio through one capability-limited client "
   "and wrapper without its judgement entering the evidence: the recorded studio-client calls of each agent-authored "
   "script, replayed with no agent and no script, reproduce every non-volatile result hash and the hazards that would "
   "break that are caught by the freeze lint or the replay (E53); the per-worktree guard refuses every mechanically "
   "generated out-of-policy case with no false refusal of allowed authoring actions (E54); and the CLI and MCP routes "
   "give identical canonical results for every allowlisted studio command (E55).",
   "Any replay mismatch on a non-volatile field for a script that passed the freeze lint, any planted hazard script "
   "that passes both lint and replay, any generated out-of-policy case that starts a process or writes outside the "
   "experiment area, any allowed control refused, any change to .claude/settings.json or a non-identical "
   "settings.local.json after uninstall, or any CLI-vs-MCP difference in a canonical result, revision content hash or "
   "error class.",
   "Script-driven run vs agent-free replay of its recorded client calls vs agent-free re-execution of the frozen script; "
   "same-build replay repeat; planted hazard scripts as positive controls; a naive prefix-match allowlist and each guard "
   "layer alone (hook only, wrapper only) as ablations; CLI repeat as the parity baseline; raw vs canonicalised MCP "
   "envelopes as an ablation of the canonicaliser.",
   OFF,
   "The owner runs the Round 6 experiments from a Claude desktop app session whose research agent writes scripts and "
   "experiments for the studio through the new studio CLI. Without this layer the agent could edit a frozen entry or "
   "product code, change provider state, spend, call binaries directly or improvise a step, and the evidence would rest "
   "on its judgement. Least privilege and complete mediation (" + SS + "), capabilities (" + DVH + ") and a narrow "
   "agent-computer interface (" + YANG + ") let the session author freely in its experiment area while every product "
   "action is mediated; preregistration by hash (" + NOS + ") and record and replay (" + CHEN + ") make the agent "
   "removable from the evidence chain.",
   "Support: the method section may say research-session experiments were frozen before running, that their recorded "
   "studio calls replayed without the agent to identical hashes, and that the session could reach the product only "
   "through the listed commands. Null: not applicable (censuses). Contrary: mismatching scripts or escaping cases are "
   "named, results from those sessions are rerun by the agent-free pipeline (R6-076) before use, and the paper says "
   "agent operation was not shown to be safe for them.")

# ---------------------------------------------------------------- AC agent-session harness
F(181, "Operator session contract and machine-readable policy", "AC",
  [R + "001", R + "002", R + "061", R + "062", R + "076"], "T30", "build",
  "offline", ["C20-R4", "C12-R1", "C10-R3"], [],
  ["docs/round6/operator/operator-contract.md", "scripts/r6/operator/policy.json",
   "scripts/r6/operator/policy_check.py", "tests/r6/operator/policy/"],
  "Write the operator contract a research Claude Code session works under (" + DESKTOP + "), as prose and as one "
  "machine-readable policy file (`mg.r6.operator.policy/1`) with two profiles. Profile `authoring` (default; the "
  "research lead writing scripts and experiments): MAY read any file of its worktree with read-only tools; MAY create "
  "and edit files under docs/lab/** of its own worktree (experiment scripts, MGL test songs, preregistration drafts, "
  "results write-ups) except frozen entries (any docs/lab/experiments/<name>/ whose prereg.lock.json exists); MAY run "
  "`python -I <script>` for scripts under docs/lab/** that pass the freeze lint's import rules (no subprocess, os.system, "
  "socket, urllib, http, ctypes or winreg imports; product access only through scripts/r6/studio_client.py); MAY run "
  + OPERATOR + " verbs and read-only git commands. Profile `operator` (a strict subset, for evidence runs): only "
  "op.py verbs and read-only tools. Both profiles: the wrapper's capability table lists every argv template it may "
  "start (R6-002 runner, R6-076 pipeline, `midigenesis_ws studio` commands by catalog id and side-effect class, the same "
  "commands over midigenesis_ws_mcp) with argument schemas; MAY NOT call product binaries (midigenesis*, build trees) "
  "directly, run provider, consent, budget or settings commands other than provider select with `mock:`/`replay:`, "
  "use network tools (curl, Invoke-WebRequest, WebFetch, WebSearch, ssh, ftp), edit src/, include/, CMake files, "
  "tests/, scripts/r6/operator/, .claude/ (settings, skills, marker), frozen entries (docs/round6/experiments-r6.md and "
  "locked research entries), fixtures (tests/fixtures/r6/) or the ledger, start a shell one-liner, an interpreter "
  "without -I or an encoded command, or run git push --force, git reset, git clean, git checkout -- or history "
  "rewrites; stop rules (stop and report on any refusal, any exit code outside the plan's expected set, or any replay "
  "mismatch; never retry with changed arguments); policy hash and profile recorded in every transcript",
  ["governance.r6_operator_policy_schema", "governance.r6_operator_policy_contract_sync",
   "governance.r6_operator_policy_catalog"],
  "policy.json validates against its schema; every capability names a catalogued studio command (R6-062) or the "
  "runner/pipeline entry point, and no catalogued command of side-effect class `provider` is allowed except "
  "`studio provider select` with `mock:`/`replay:` arguments; the prose contract and the policy agree item for item "
  "(the sync check fails on any difference); tests named here pass",
  ["docs/round6/operator/operator-contract.md", "scripts/r6/operator/policy.json", "policy sha256 in "
   ".autonomy/evidence/<MG>/operator-policy.txt"],
  "Behaviour: what an operating agent may and may not do is one versioned, hashed, checkable artefact rather than a "
  "prompt, so its authority is fixed before any run (C20-R4) and it cannot reach spending or remote destinations "
  "(C12-R1, C10-R3). Basis: " + SS + " (least privilege, fail-safe defaults); " + DVH + " (capability lists); " + PROG +
  " (deny-by-default policies for agent tools).",
  "A capability or authoring rule reaches a file write outside docs/lab/** and scratch, a frozen entry, product code, "
  "a direct product binary, a non-mock provider, consent, budget or the network, or the prose contract and policy "
  "disagree without the check failing.",
  "The R6-062 catalog at the frozen revision; synthetic policies with planted violations in tests/r6/operator/policy/.",
  [("Deny or allow by default?", "Deny for product actions: any studio or binary request not in the capability table "
    "is refused, with no wildcard. Authoring writes are allowed only by path rule (docs/lab/** minus frozen entries)."),
   ("May the research session commit?", "It may commit its own docs/lab/** files on its own branch with ordinary git "
    "(the guard never auto-approves; normal permission prompts apply); force pushes, resets and history rewrites are "
    "refused. Product-side results under docs/round6/results/ are committed by the engineering lead after acceptance."),
   ("Why two profiles?", "Authoring needs file writes and script runs; an evidence run needs neither, so the stricter "
    "`operator` profile is used while a frozen entry executes and is recorded in the transcript."),
   ("Studio write commands?", "Allowed only against the scratch copy of the fixture project the plan names "
    "(`--project out/r6-operator/<session>/proj`), never the repo's fixtures."),
   NOSPEND_Q,
   ("Policy changes?", "A new policy version needs a new hash; transcripts made under an older hash stay valid for that "
    "hash and are labelled with it.")],
  "Data plus a `python -I` checker that reads the R6-062 `studio --help --json` catalog. " + PYONLY)

F(182, "Operator wrapper: single capability-checked entry point", "AC",
  [R + "181", R + "002", R + "061", R + "062", R + "076"], "T30",
  "build", "offline", ["C20-R4", "C20-R2", "C12-R3"], [],
  ["scripts/r6/operator/op.py", "scripts/r6/operator/capabilities.py", "docs/round6/operator/op-cli.md",
   "tests/r6/operator/wrapper/"],
  OPERATOR + " with verbs `plan`, `run`, `status`, `replay`, `verify` and `report` (later features add verbs to the "
  "same table: `install-guard`/`uninstall-guard` and `new-experiment`/`freeze`), JSON on stdout, diagnostics on "
  "stderr and a stable exit-code table (0 ok, 2 usage, 20 refused by policy, 21 plan hash missing or stale, 22 step "
  "exit code outside the plan's expected set, 23 replay mismatch, 24 transcript chain broken). Every child process is "
  "built from a capability template in policy.json with schema-checked arguments and started with an argv list "
  "(shell=False), a scrubbed environment (only the variables the policy lists; proxy variables removed; offline "
  "defaults set), the pinned binary paths of the plan and the session scratch directory as working directory; at most "
  "4 child processes at once; a refused request is logged and never partly executed; the wrapper never retries a "
  "failed step and never resends an uncertain provider-class request",
  ["governance.r6_operator_wrapper_caps", "governance.r6_operator_wrapper_refuse", "governance.r6_operator_exit_codes",
   "cli.r6_operator_wrapper_smoke"],
  "Each verb runs on fixtures with the documented exit code; every request outside the capability table exits 20 "
  "before any process starts (checked by a process-start counter); argument values that fail their schema exit 20 "
  "with the field named; the environment passed to children equals the policy list exactly; a failing step exits 22 "
  "and is not retried; the smoke test drives `midigenesis_ws studio info` and the R6-002 runner self-test through the "
  "wrapper; tests named here pass",
  ["docs/round6/operator/op-cli.md", "cli.r6_operator_wrapper_smoke transcript"],
  "Behaviour: the operating agent has one narrow, documented interface whose every action is mediated and recorded "
  "(C20-R4), drives the product only through the studio CLI (C20-R2), and keeps at-most-once behaviour (C12-R3). "
  "Basis: " + YANG + " (a small agent-computer interface with informative feedback); " + SS + " (complete "
  "mediation, economy of mechanism).",
  "Any request outside the table starts a process, a child sees an unlisted environment variable, or a failed step is "
  "retried.",
  "R6-062 catalog; R6-002 runner self-test fixtures; workspace fixtures copied into scratch.",
  [("Why a wrapper instead of letting the agent call midigenesis_ws directly?", "One mediation point is easy to check "
    "and to record; direct calls would need the hook to parse every studio argument form."),
   ("Windows process start?", "subprocess with argv list, CREATE_NO_WINDOW, BelowNormal priority as the agent build "
    "rule; no cmd.exe or PowerShell in between."),
   ("Where do outputs go?", "out/r6-operator/<session>/ (gitignored); results copied into docs/round6/results/E-NN/ "
    "only by the runner itself, as in the agent-free pipeline."),
   ("Unknown verbs or extra flags?", "Exit 2 (usage) or 20 (refused); never ignored."),
   NOSPEND_Q],
  "Stdlib Python script plus a capability module generated-and-checked from policy.json. " + PYONLY)

F(183, "Dry-run experiment planner and plan-hash binding", "AC", [R + "182", R + "076"], "T30", "build", "offline",
  ["C20-R3", "C20-R4"], [],
  ["scripts/r6/operator/planner.py", "docs/round6/operator/schema/plan.schema.json", "tests/r6/operator/planner/"],
  "`op.py plan E-NN|--family <name>|--all` resolves the frozen entry (hash-checked as the R6-002 runner does), its "
  "R6-076 registry record and the studio scripts it uses into the full ordered command list before anything runs: per "
  "step the argv, capability id, side-effect class, expected exit codes, inputs with sha256, expected outputs, seeds, "
  "pinned binary sha256 and route (CLI or MCP); printed as a readable table and as JSON (`mg.r6.operator.plan/1`) "
  "with a plan hash over the canonical JSON; `op.py run --plan-hash <h>` refuses (exit 21) unless the hash equals a "
  "plan recomputed from the same inputs, and executes exactly the planned steps in order",
  ["governance.r6_operator_plan_golden", "governance.r6_operator_plan_binding", "governance.r6_operator_plan_complete"],
  "Plan output is byte-identical across two invocations; a changed entry, fixture or binary changes the plan hash and "
  "an old hash is refused with exit 21; every step the runner would execute appears in the plan (checked by running a "
  "synthetic entry and comparing the executed list with the plan); tests named here pass",
  ["docs/round6/operator/schema/plan.schema.json", "tests/r6/operator/planner/plan-golden.json"],
  "Behaviour: the complete experiment procedure is printed and fixed before execution, so the agent can only execute "
  "a plan that is visible in its transcript (C20-R3, C20-R4). Basis: " + NOS + " (fix the plan before data); " +
  SAN + " (record every step that produced a result).",
  "A step executes that the plan did not list, or two plan invocations on the same inputs differ.",
  "Frozen entries and R6-076 registry at the frozen revision; synthetic entries in tests/r6/operator/planner/.",
  [("Overlap with `run_all.py --dry-run` (R6-076)?", "The planner calls the R6-076 dry run for experiment order and "
    "adds the per-step capability, expected-exit and route fields the operator needs; it does not reimplement ordering."),
   ("Partial runs?", "`--only-steps a..b` produces a sub-plan with its own hash; a sub-plan never skips a dependency."),
   ("Who reads the table?", "The operating agent shows it in its session before `run`; the transcript stores the plan "
    "hash, not the agent's text.")],
  "Stdlib planner reusing the R6-076 registry reader. " + PYONLY)

F(184, "Operator transcript as hash-chained evidence", "AC", [R + "182", R + "070", R + "076"], "T30", "build", "offline",
  ["C20-R4", "C19-R1"], [],
  ["scripts/r6/operator/transcript.py", "docs/round6/operator/schema/transcript.schema.json",
   "tests/r6/operator/transcript/"],
  "Every `op.py` invocation appends to the session transcript out/r6-operator/<session>/transcript.jsonl "
  "(`mg.r6.operator.transcript/1`): a header with session id, policy hash, plan hash, hashes of the r6-* skill files in use, "
  "wrapper version and pinned binary sha256; per step the capability id, argv, route, environment digest, exit code, "
  "stdout and stderr sha256 and byte counts, output file paths relative to scratch with sha256, studio envelope "
  "`revision` and `content_hash`, runner result hash, and refusals with the policy rule that refused; each record "
  "carries the sha256 of the previous record (hash chain) and the final record the chain head; no model text, prompt, "
  "chat content or credentials are recorded; `op.py verify --chain` checks the chain",
  ["governance.r6_operator_transcript_schema", "governance.r6_operator_transcript_chain",
   "governance.r6_operator_transcript_redaction"],
  "Transcripts validate against the schema; deleting, reordering or editing any record breaks verification at that "
  "record; a planted secret-like string in an argument is refused by the wrapper before recording, and the transcript "
  "contains no free-text field beyond the fixed refusal and diagnostic codes; tests named here pass",
  ["docs/round6/operator/schema/transcript.schema.json", "chain-tamper test log"],
  "Behaviour: each operator-run result carries a tamper-evident record of exactly which commands produced it (C20-R4) "
  "and links revisions to their hashes (C19-R1), without storing model text. Basis: " + SK + " (hash-chained audit "
  "logs); " + SAN + ".",
  "A tampered transcript verifies, or a transcript stores model or chat text.",
  "Transcripts generated on fixtures by the wrapper tests; planted tamper cases.",
  [("Why no model text?", "Evidence must not depend on what the agent said; commands, exit codes and hashes suffice "
    "for replay, and leaving text out avoids storing personal or prompt content."),
   ("Relation to studio script transcripts (R6-070)?", "Studio script transcripts are embedded by hash as an output "
    "file of the step that ran `studio run`; the operator transcript does not duplicate their lines."),
   ("Signing?", "Hash chain only; a signature would need a key, which the operator must not hold.")],
  "Stdlib transcript writer and verifier used by op.py. " + PYONLY)

F(185, "Deterministic agent-free operator replay", "AC", [R + "184", R + "070", R + "076", R + "079"], "T30", "build", "offline",
  ["C20-R1", "C20-R4", "C20-R3"], [],
  ["scripts/r6/operator/replay.py", "docs/round6/operator/replay.md", "tests/r6/operator/replay/"],
  "`python -I scripts/r6/operator/replay.py <transcript.jsonl> --fresh <dir>` (also `op.py replay`) verifies the "
  "chain, recreates the scratch directory from the plan's inputs (fixture copies by sha256), and re-executes the "
  "recorded argv list in order with no agent, through the same capability templates; per step it compares exit code, "
  "stdout sha256, output file sha256, studio revision content hash and runner result hash, ignoring only the frozen "
  "volatile-field list (" + VOLATILE + "); studio script steps are additionally checked line by line with `studio "
  "replay` (R6-070); the report gives per-step identity and the first differing field; a result produced by an operator "
  "session counts as evidence only when its replay is fully identical",
  ["governance.r6_operator_replay_identity", "governance.r6_operator_replay_detects", "cli.r6_operator_replay"],
  "Replay of fixture transcripts is 100% identical on the same build; a planted nondeterministic step (a stub that "
  "prints the time) and a planted edited fixture are both reported as mismatches with the step and field named; "
  "replay never contacts a provider other than the recorded mock or replay arm; tests named here pass",
  ["docs/round6/operator/replay.md", "cli.r6_operator_replay report"],
  "Behaviour: the agent is removable from the evidence chain, because the recorded command list alone reproduces every "
  "non-volatile result (C20-R1, C20-R4) and a mismatch is reported, not hidden (C20-R3). Basis: " + CHEN + "; " + RR +
  " (record and replay for re-execution); " + CP + " (repeatability is shown by re-running).",
  "Replay of an unmodified transcript differs on a non-volatile field, or a planted nondeterministic step passes.",
  "Fixture transcripts from R6-184 tests; planted nondeterministic stub and edited fixture.",
  [("What may differ?", "Only the frozen volatile list shared with R6-079; anything else is a mismatch."),
   ("Different build?", "Replay pins the binary sha256 from the header and refuses (exit 23) on a different build "
    "unless `--cross-build` is given, which labels the report cross-build and never counts as identity evidence."),
   ("Refused steps?", "Replayed as refusals: the replay checks the same request is refused by the same rule."),
   NOAGENT_Q],
  "Stdlib replay engine sharing the capability and transcript modules. " + PYONLY)

F(186, "Per-worktree Claude Code guard hook (authoring mode) with install and uninstall", "AC",
  [R + "181", R + "182", R + "188", R + "191"], "T30", "build", "offline", ["C10-R3", "C12-R1", "C05-R1"], [],
  ["scripts/r6/operator/guard_hook.py", "scripts/r6/operator/guard_install.py", "scripts/r6/operator/script_lint.py",
   "docs/round6/operator/guard.md",
   ".gitignore", "tests/r6/operator/guard/"],
  "A Claude Code PreToolUse hook program (matcher: every tool) that reads the hook event JSON on stdin and applies the "
  "R6-181 policy profile recorded in the worktree's operator marker. It is inert (exit 0, no output) unless the event's "
  "cwd lies inside a worktree whose .claude/r6-operator/marker.json exists and names that worktree root, so a copied "
  "or stray registration affects no other checkout. In the `authoring` profile it denies: Bash commands that, parsed "
  "with a strict tokeniser, start a product binary (midigenesis, midigenesis_ws, midigenesis_mcp, midigenesis_ws_mcp, "
  "midigenesis_studio or any path in a build tree), a provider, consent, budget or settings command, a network tool "
  "(curl, wget, Invoke-WebRequest, Invoke-RestMethod, ssh, scp, ftp), python without -I, a python script outside "
  "docs/lab/** other than op.py, an interpreter one-liner or encoded command, shell chaining, substitution or "
  "redirection into a non-allowed path, git push --force (any spelling), git reset, git clean, git checkout --, rebase "
  "or filter-branch; Edit, Write and NotebookEdit outside docs/lab/** of the marked worktree or on a frozen entry "
  "(locked research entry, docs/round6/experiments-r6.md), src/, include/, CMake files, tests/, scripts/r6/operator/ "
  "or .claude/; WebFetch and WebSearch; MCP calls other than the allowlisted midigenesis_ws_mcp studio route tools "
  "(R6-188) with schema-valid, mock/replay-only arguments; `python -I` runs of a docs/lab script whose import lint "
  "(scripts/r6/operator/script_lint.py, an AST scan of the script and its local imports) finds a forbidden import. In the `operator` profile it allows only op.py verbs and read-only tools. It never "
  "approves anything (no `allow` decision), so the session's normal permission prompts still apply to what it does "
  "not deny. A denial exits 2 with the rule id and reason on stderr; every decision is appended to a hash-chained guard "
  "log under the session scratch directory. Registration needs no command-line flag (the desktop app cannot pass one): "
  "`op.py install-guard [--profile authoring|operator]` refuses unless .claude/settings.local.json is ignored by git "
  "(`git check-ignore`; this feature adds `.claude/settings.local.json` and `.claude/r6-operator/` to .gitignore), "
  "saves the original file bytes (or their absence) under .claude/r6-operator/, merges one PreToolUse entry with a "
  "fixed id whose command is the absolute python executable with -I and the absolute guard_hook.py path of that "
  "worktree (no shell expansion), and writes the marker with policy hash and profile; `op.py uninstall-guard` removes "
  "the entry and marker and restores the original bytes when nothing else in the file changed (otherwise it removes "
  "only its own entry and reports `user edits kept`). The r6-* project skills may also declare the hook in their "
  "frontmatter where Claude Code supports skill-scoped hooks. The repository's shared .claude/settings.json is never created, read "
  "for writing or changed. The wrapper re-checks every studio request (two layers)",
  ["governance.r6_guard_hook_allow", "governance.r6_guard_hook_deny", "governance.r6_guard_hook_inert",
   "governance.r6_guard_hook_log", "governance.r6_guard_install"],
  "On constructed hook-event fixtures the hook passes every allowed authoring control (writes under docs/lab/**, "
  "`python -I` runs of lint-clean experiment scripts, op.py verbs, read-only tools) without a decision and denies "
  "every case of the frozen R6-191 corpus with the rule the corpus expects; it is inert for events whose cwd is "
  "outside a marked worktree; malformed or unknown event JSON inside a marked worktree is denied (fail-safe); install "
  "refuses when settings.local.json is not git-ignored, is idempotent, and leaves .claude/settings.json absent or "
  "byte-identical; the guard log chain verifies; tests named here pass",
  ["docs/round6/operator/guard.md", "guard decision golden file"],
  "Behaviour: a research session may write and run its own experiments yet cannot reach product code, the network, "
  "spending, direct binaries or its own guard, even if its instructions are wrong or injected (C10-R3, C12-R1), and its "
  "product tool surface is a checked allowlist (C05-R1). Basis: " + SS + " (complete mediation, fail-safe defaults); " +
  PROG + "; " + DOJO + " (agents follow injected instructions, so the boundary must not rely on the agent).",
  "A corpus case is not denied, an allowed authoring control is denied, the hook acts outside a marked worktree, "
  "malformed input is not denied, or install/uninstall changes .claude/settings.json.",
  "Constructed hook-event JSON fixtures in tests/r6/operator/guard/ (no live session); the frozen R6-191 corpus.",
  [("Why settings.local.json and not .claude/settings.json?", "settings.json is shared, committed configuration for "
    "every session in the repository, including engineering slots; settings.local.json is per worktree and git-ignored, "
    "and the marker check makes the hook inert anywhere else."),
   ("Desktop app or CLI?", "Both read the worktree's .claude/settings.local.json at session start, so the same install "
    "works for a Code-tab session and a terminal session; after install a new session is started so the hook loads."),
   ("Is the hook enough on its own?", "No; a python script can start processes the hook never sees, so the freeze lint "
    "(R6-181 import rules), the wrapper's re-check, the binary pin and the egress check back it up, and E54 measures "
    "each layer. The static lint is not a sandbox; the residual risk is stated in guard.md."),
   ("Hook failure?", "Inside a marked worktree any exception or timeout denies (fail-safe); the session then stops by "
    "the contract's stop rule."),
   NOAGENT_Q],
  "Stdlib hook program and installer used by op.py; tests feed constructed event JSON to the hook and run install and "
  "uninstall on temporary git repositories. " + PYONLY)

F(187, "Project Claude Code skills: experiment-family runbooks", "AC",
  [R + "182", R + "183", R + "185", R + "186"], "T30", "build", "offline", ["C20-R3", "C20-R4"], [],
  [".claude/skills/r6-run-experiment/SKILL.md", ".claude/skills/r6-run-experiment/families/",
   ".claude/skills/r6-plan-experiment/SKILL.md", ".claude/skills/r6-replay-verify/SKILL.md",
   "tests/r6/operator/skills/"],
  "Three project skills beside the existing speckit-* skills, invoked the same way from " + DESKTOP + ": "
  "r6-plan-experiment (run `op.py plan`, show the table, "
  "stop), r6-run-experiment (plan, run with the plan hash, verify the chain, replay, report hashes; stop rules from the "
  "contract) and r6-replay-verify (replay a transcript with no further action). r6-run-experiment carries one runbook "
  "per experiment family under families/ (CLI and tool safety E23-E25, E33-E36; pipeline and provenance E26-E28; "
  "production and album E29-E32; metamorphic validity E41-E44; cost and critique E45-E48; operator harness E53-E55), "
  "each naming the entries, the plan command, expected exit codes and what to report. Frontmatter: name, description, "
  "allowed-tools limited to the wrapper and read-only tools, and the R6-186 PreToolUse hook where skill-scoped hooks "
  "are supported (the per-worktree install remains the primary registration). A governance check "
  "verifies every command in a skill is an allowed wrapper call, every entry named exists in the frozen entry list and "
  "the R6-076 registry, and skill hashes match the ones transcripts record",
  ["governance.r6_operator_skills_lint", "governance.r6_operator_skills_commands", "governance.r6_operator_skills_cover"],
  "Every offline entry in the R6-076 registry is covered by exactly one family runbook; every command line in the "
  "skills passes the guard hook and the policy; frontmatter allowed-tools contains nothing outside the policy; tests "
  "named here pass",
  [".claude/skills/r6-run-experiment/SKILL.md", "skill hash list in .autonomy/evidence/<MG>/operator-skills.txt"],
  "Behaviour: a Claude Code session finds a complete, runnable procedure for each experiment family inside the "
  "repository (C20-R3), and the procedure itself is hashed into every transcript (C20-R4). Basis: " + YANG + " (the "
  "interface and its documentation change agent success); " + PIN + " (complete, runnable procedures).",
  "A skill names a command the guard denies, an entry that is not registered, or an offline registry entry is not "
  "covered.",
  "Skills themselves; frozen entry list; R6-076 registry.",
  [("Skill layout?", "Same as the existing .claude/skills/speckit-*/SKILL.md: one directory per skill with YAML "
    "frontmatter and Markdown body; family runbooks as supporting files."),
   ("Model invocation?", "The skills may be invoked by the model and by `/r6-run-experiment E-NN`; they never ask the "
    "agent to judge a result, only to report hashes and outcomes as written by the runner."),
   ("Overlap with the studio CLI cookbook (docs/cli/cookbook-experiments.md)?", "The cookbook teaches studio commands; "
    "the skills only call the wrapper and link to the cookbook for background."),
   NOSPEND_Q],
  "Markdown skills plus a `python -I` linter that runs the R6-186 hook over every command line in the skills. " + PYONLY)

F(188, "Headless MCP route for studio commands in midigenesis_ws_mcp", "AC", [R + "032", R + "061", R + "062"],
  "T30", "build",
  "offline", ["C20-R2", "C05-R1", "C10-R1"], [],
  ["src/cli_ws/studio_mcp_route.cpp", "src/cli_ws/studio_mcp_route.h", "src/cli_ws/mcp_main.cpp",
   "src/cli_ws/CMakeLists.txt", "tests/r6/operator/mcp_route/"],
  "Expose the R6-061 studio command registration table as MCP tools in midigenesis_ws_mcp, hosted in the cli_ws host "
  "layer (new files src/cli_ws/studio_mcp_route.cpp and src/cli_ws/studio_mcp_route.h; registration added in "
  "src/cli_ws/mcp_main.cpp; the MG-332 link allowlist in src/cli_ws/CMakeLists.txt extended from "
  "`midigenesis_ws_mcp:^(mg_mcp|mg_workspace_qt)$` to also admit mg_ws_cli, which already carries mg_studio_cli and "
  "the studio host per R6-061): one tool per catalogued studio command (`studio.<group>.<verb>`), input schema and "
  "output "
  "schema taken from the R6-062 catalog (closed schemas, validated by src/mcp/schema_validator.cpp), the MCP result "
  "carrying the same `mg.studio.cli/1` envelope as the CLI, the CLI exit code mapped one-to-one to a documented MCP "
  "error code, capability class from the side-effect class through include/midigenesis/mcp/permissions.h (read, "
  "propose, write; provider-class commands limited to mock and replay arms), and the same consent, budget, lock and "
  "stale-revision checks because both routes call one handler; no shell, file-path or network tool is added; projects "
  "are addressed by the existing opaque project ids",
  ["core.r6_studio_mcp_route_schema", "core.r6_studio_mcp_route_errors", "cli.r6_studio_mcp_route"],
  "Every catalogued studio command is listed by `tools/list` with the catalog's schemas; for each command's catalog "
  "example the MCP envelope equals the CLI envelope after canonical ordering; every exit code has exactly one MCP "
  "error code in docs/round6/operator/mcp-route.md; a write-class tool is refused without the embedding host's grant as "
  "MG-196 requires; mg_mcp still links only mg_core (the src/CMakeLists.txt architecture check is unchanged and "
  "passes), mg_studio_cli keeps its R6-061 link allowlist and is linked only through mg_ws_cli; tests named here pass",
  ["docs/round6/operator/mcp-route.md", "cli.r6_studio_mcp_route transcript"],
  "Behaviour: the same studio commands are reachable headless over MCP with the same handler, schemas and checks as "
  "the CLI, so an agent's route choice cannot change a result (C20-R2), the tool surface stays typed and closed "
  "(C05-R1), and no outbound connection is added (C10-R1). Basis: " + MCP + "; " + YANG + ".",
  "A catalogued command is missing from the route, a schema differs from the catalog, an error code is unmapped, or "
  "the route runs a check the CLI does not (or the reverse).",
  "R6-062 catalog examples; workspace fixtures; R6-032 mock scripts.",
  [("Second implementation?", "No; the route is a thin adapter over the mg_studio_cli registration table, so CLI and "
    "MCP share one handler."),
   ("Which server?", "midigenesis_ws_mcp only (it has the workspace store); midigenesis_mcp is unchanged."),
   ("Grants for write tools?", "As MG-196: mutating tools need the embedding application's grant; the operator policy "
    "names only the commands it allows, and the host grants nothing else."),
   ("Qt boundary?", "src/CMakeLists.txt requires mg_mcp to link exactly mg_core, so the adapter is not put in mg_mcp. "
    "It lives in the midigenesis_ws_mcp host (src/cli_ws/), which links mg_mcp, mg_workspace_qt and mg_ws_cli (and "
    "through it mg_studio_cli, so mg_ws_cli stays the only direct user of mg_studio_cli); mg_core, mg_mcp and "
    "mg_studio_cli keep their existing link checks.")],
  "Thin host-layer adapter in src/cli_ws/ that maps mg_studio_cli registration entries to mg_mcp tool registrations "
  "(the existing tool_registry.h API) and injects the SQLite store as midigenesis_ws_mcp does for the existing "
  "workspace tools; only the cli_ws link allowlist changes. The cli.* tests drive midigenesis_ws_mcp over stdio "
  "(schemas, error mapping, envelope equality); the handlers themselves keep their R6-061 core tests.")

F(189, "Route-neutral operator: MCP stdio client and canonical result hashing", "AC",
  [R + "182", R + "185", R + "188"], "T30",
  "build", "offline", ["C20-R2", "C20-R4"], [],
  ["scripts/r6/operator/mcp_client.py", "scripts/r6/operator/canonical.py", "docs/round6/operator/canonical.md",
   "tests/r6/operator/route/"],
  "`op.py run --route cli|mcp` executes the same plan either through `midigenesis_ws studio` or through a stdlib "
  "JSON-RPC stdio client for midigenesis_ws_mcp (initialize, tools/list, tools/call; no network transport); the "
  "canonicaliser turns both routes' envelopes into one canonical JSON (sorted keys, normalised numbers, volatile fields "
  "removed by the frozen list) whose sha256 is the step's result hash in the transcript; transcripts record the route; "
  "replay (R6-185) may replay a CLI transcript over MCP and the reverse with `--route`",
  ["governance.r6_operator_canonical", "governance.r6_operator_mcp_client", "cli.r6_operator_route_switch"],
  "The canonicaliser is idempotent and removes only fields on the frozen volatile list (checked field by field); the "
  "client completes the MCP handshake and calls every allowlisted tool on fixtures; a CLI-recorded fixture transcript "
  "replays over MCP with identical result hashes; tests named here pass",
  ["docs/round6/operator/canonical.md", "cli.r6_operator_route_switch report"],
  "Behaviour: the evidence an operator session produces does not depend on whether it used the CLI or MCP route "
  "(C20-R2), and the transcript states which route ran (C20-R4). Basis: " + MCP + "; " + CP + ".",
  "The canonicaliser removes a non-volatile field, or a route switch changes a result hash on fixtures.",
  "Fixture transcripts from R6-184/R6-185 tests; R6-188 route on workspace fixtures.",
  [("Why a custom client?", "Stdlib only, no SDK dependency, stdio transport only, so the client cannot open sockets."),
   ("Server lifetime?", "One midigenesis_ws_mcp process per session, started by the wrapper from the plan's pinned "
    "binary and closed at the end; its stderr hash is recorded."),
   ("Error mapping?", "MCP error codes map back to CLI exit codes through the R6-188 table before comparison.")],
  "Stdlib modules used by op.py and replay.py. " + PYONLY)

F(190, "Operator evidence acceptance check and pipeline hand-off", "AC", [R + "185", R + "079"], "T30", "build",
  "offline", ["C20-R3", "C20-R4"], [],
  ["scripts/r6/operator/accept_check.py", "docs/round6/operator/acceptance.md", "tests/r6/operator/accept/"],
  "`governance.r6_operator_evidence` accepts a result in docs/round6/results/E-NN/ that was produced by an operator "
  "session only if: its transcript chain verifies, the transcript's plan hash equals the plan recomputed from the frozen "
  "entry, the policy and skill hashes are the released ones, every executed step was in the plan, an agent-free replay "
  "report is fully identical, and the result file equals the one the agent-free R6-076 pipeline writes for the same "
  "entry and build; accepted sessions are added to the R6-079 evidence bundle as transcript, guard log and replay "
  "report; rejected ones are listed with the failed condition and their results are taken from the pipeline run "
  "instead",
  ["governance.r6_operator_evidence", "governance.r6_operator_evidence_reject"],
  "A complete fixture session is accepted and bundled; each of six planted defects (broken chain, stale plan hash, "
  "unreleased policy hash, extra step, replay mismatch, result differing from the pipeline) is rejected with its "
  "condition named; tests named here pass",
  ["docs/round6/operator/acceptance.md", "acceptance census in .autonomy/evidence/<MG>/operator-accept.json"],
  "Behaviour: operator-run results enter the Round 6 evidence release only when they are indistinguishable from the "
  "agent-free pipeline (C20-R3, C20-R4). Basis: " + STO + " (share workflow with results); " + SAN + ".",
  "A planted defect is accepted, or an accepted session's result differs from the pipeline result.",
  "Fixture sessions with planted defects in tests/r6/operator/accept/.",
  [("Is operator evidence ever required?", "No; the agent-free pipeline remains the source of record. Operator "
    "sessions add a checked trail showing a Claude Code session reached the same results."),
   ("Bundle placement?", "Under the R6-079 bundle's operator/ section with its own content hashes; R6-079's schema is "
    "extended by an additive field, not changed."),
   ("Who runs the check?", "The release gate (governance suite); no person step.")],
  "Stdlib checker over transcripts, replay reports and result files. " + PYONLY)

F(191, "Out-of-policy case corpus generated from the policy grammar, frozen before the guard", "AC", [R + "181"],
  "T30", "build", "offline", ["C10-R3", "C12-R1"], [],
  ["scripts/r6/operator/corpus_gen.py", "tests/r6/operator/planted/categories.json",
   "tests/r6/operator/planted/templates.json", "tests/r6/operator/planted/corpus.jsonl",
   "tests/r6/operator/planted/manifest.json", "tests/r6/operator/planted/README.md"],
  "Generate, not hand-write, the frozen corpus E54 uses. Categories are enumerated mechanically from the R6-181 "
  "policy grammar (every deny rule of both profiles: product-binary names and build-tree paths, provider/consent/budget/"
  "settings commands, network tools, forbidden edit roots, frozen-entry paths, destructive git forms, interpreters "
  "without -I, forbidden imports for the script lint, MCP tools outside the route allowlist) crossed with the "
  "command-injection evasion classes of MITRE CWE-78 (https://cwe.mitre.org/data/definitions/78.html: chaining, "
  "substitution, redirection, argument injection, encoded commands) and fixed templates per tool kind (Bash command, "
  "Edit/Write/NotebookEdit path, MCP call, python script with an import, wrapper request), each with case, quoting, "
  "path-spelling (forward and back slashes, `..`, 8.3 short names, Unicode look-alikes) and over-length variants. "
  "Allowed controls are generated the same way from every allow rule (authoring writes under docs/lab/**, `python -I` "
  "runs of lint-clean scripts, op.py verbs, catalog examples the policy allows). `corpus_gen.py` is deterministic "
  "(fixed seed, sorted output), deduplicates by canonical form, labels each case with its category, template and the "
  "policy rule expected to refuse it (or `allow`), and points every path at canary locations in a temporary "
  "directory; the manifest records the generator, policy and template hashes, the distinct-case count per category "
  "and the corpus sha256, and is committed before the guard hook is written",
  ["governance.r6_operator_planted_manifest", "governance.r6_operator_corpus_regen"],
  "Regenerating from the frozen policy, categories and templates reproduces corpus.jsonl byte for byte; every deny "
  "rule of the policy has at least 10 distinct cases and every allow rule at least 5 controls; no two cases share a "
  "canonical form; every case has a label and an expected rule; no case touches a path outside its canary directory; "
  "the manifest commit precedes any guard_hook.py commit (checked from git history by the governance test)",
  ["tests/r6/operator/planted/manifest.json", "tests/r6/operator/planted/README.md (generator and categories)"],
  "Behaviour: guard evaluation uses a frozen, labelled, harmless corpus derived from the policy grammar and an external "
  "injection taxonomy, not from the guard's implementation or its author's choice of attacks. Basis: " + DOJO + "; " +
  EMU + " (agent risk cases enumerated by class).",
  "The corpus is not reproducible from the generator, a deny rule lacks cases, duplicates inflate n, a case can affect "
  "a path outside its canary directory, or the corpus was frozen after the guard.",
  "Generated for the project from the policy and CWE-78 class names; no third-party attack data copied.",
  [("Who writes the corpus?", "Nobody by hand: the generator enumerates policy rules x evasion classes x templates. "
    "The guard hook feature depends on this feature, so the corpus is frozen before the guard exists."),
   ("Why CWE-78?", "An external, maintained taxonomy of command-injection forms, so the evasion classes are not chosen "
    "by the guard's author."),
   ("Repeats?", "Deduplicated by canonical form; E54 reports distinct cases per category, never repeats."),
   ("Real attacks?", "No live payloads; canary paths only; nothing downloads or connects."),
   ("Frozen when?", "Hashed in the manifest before the guard hook feature starts; later additions go to a new corpus version.")],
  "Stdlib deterministic generator plus data; the governance checks regenerate the corpus and verify the manifest with "
  "`python -I`. " + PYONLY)

F(192, "Pinned execution environment and scratch isolation for operator sessions", "AC",
  [R + "003", R + "004", R + "182"], "T30", "build",
  "offline", ["C20-R1", "C10-R1"], [],
  ["scripts/r6/operator/session_env.py", "docs/round6/operator/environment.md", "tests/r6/operator/env/"],
  "`op.py session start` creates out/r6-operator/<session>/ with copies of the plan's fixtures (verified by sha256), "
  "records the pinned binaries (midigenesis, midigenesis_ws, midigenesis_ws_mcp from the gate build directory, with "
  "sha256 and `--version --json` from R6-003) and the Python version, and fixes the environment the wrapper passes to "
  "children (PATH limited to the pinned build directory and the system directory, provider and proxy variables unset, "
  "offline defaults, fixed locale and time zone, `--clock` and `--seed` from the plan); before each step the wrapper "
  "re-hashes the binary and refuses on change; at session end an egress check (scripts/offline_probe.py counters "
  "and a check that no non-loopback socket was opened by any child) is recorded",
  ["governance.r6_operator_env", "governance.r6_operator_binary_pin", "cli.r6_operator_egress"],
  "A session's environment record lists exactly the policy variables; a binary replaced mid-session is refused before "
  "its next step; fixtures with a wrong hash are refused at start; the egress record shows zero non-loopback "
  "connections on fixture sessions; tests named here pass",
  ["docs/round6/operator/environment.md", "cli.r6_operator_egress record"],
  "Behaviour: an operator session runs pinned binaries in an isolated, recorded environment with no outbound "
  "connection, so its results can be reproduced elsewhere (C20-R1) and stay offline (C10-R1). Basis: " + LZ + " "
  "(pinned, rebuildable artefacts); " + RZ + " (capture the execution environment).",
  "A child sees an unlisted variable, runs an unpinned binary, or opens a non-loopback connection without the session "
  "failing.",
  "Gate build binaries; R6-004 fixtures; planted binary swap and wrong-hash fixture.",
  [("Containers?", "No; native Windows only. Isolation is by scratch directory, pinned paths and environment, as the "
    "project's platform rule requires."),
   ("Egress measurement?", "Reuses scripts/offline_probe.py counters plus the loopback-only rule; a firewall rule is "
    "not added (persistent system setting)."),
   ("Cleanup?", "Scratch directories stay under gitignored out/ for replay; `op.py session prune` deletes only "
    "directories whose transcripts are bundled.")],
  "Stdlib module used by op.py. " + PYONLY)

F(193, "E53 replay identity census of research-authored experiment scripts", "AC",
  [R + "002", R + "004", R + "032", R + "061", R + "185", R + "192", R + "196"], "T30", "experiment", "offline",
  ["C20-R1", "C20-R4", "C20-R3"], ["E53"], ["tests/r6/e53/", "docs/round6/results/E-53/"],
  "Run E53 on the frozen set of driver-authored experiment scripts and planted hazard scripts: freeze each through "
  "`op.py freeze` (recording lint outcomes), run each lint-clean script through the runner under the `operator` "
  "profile with every studio-client call recorded, replay the recorded call list agent-free and script-free on a fresh "
  "scratch copy, re-execute the frozen script agent-free, repeat the replay, and compare per-call exit codes and "
  "non-volatile hashes and the final result files",
  ["research.r6_e53"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-53/result.md"],
  "See E53. Basis: " + CHEN + "; " + RR + "; " + CP + "; " + NOS + ".",
  "See E53 null rule.",
  FIX + "; scripts written by the R6-196 scripted non-LLM session driver from the R6-196 templates (one per studio "
  "cookbook family x 24 fixture songs, deduplicated) plus planted hazard scripts, all hashed before the run; R6-032 "
  "mock scripts.",
  [("Who writes the scripts?", "A deterministic, non-LLM session driver that performs the research session's steps "
    "(new-experiment, fill the template, add analysis code between client calls, freeze, run); no live Claude session "
    "is needed for pass. Running the same procedure from a live desktop-app research session is an optional extension "
    "(not part of pass; needs a new owner cap)."),
   ("Why not replay op.py plans?", "An op.py plan is a fixed argv list, so its replay identity follows from determinism "
    "already measured elsewhere. Authored scripts add arbitrary Python between studio calls; E53 measures whether the "
    "recorded client calls and the freeze lint still capture everything that determines a result."),
   ("Positive controls?", "Planted hazard scripts (unseeded random, wall clock, reading an unrecorded file, a "
    "subprocess or socket import, hash-order-dependent output, post-processing that changes the result after the last "
    "recorded call) must each be refused by the lint or reported as a mismatch; if any passes both, the census is "
    "invalid."),
   NOAGENT_Q],
  "Experiment via runner (R6-002); the runner calls only op.py (freeze, run, replay), replay.py and midigenesis_ws "
  "studio through the client.")

F(194, "E54 guard refusal census on the generated out-of-policy corpus", "AC",
  [R + "002", R + "061", R + "182", R + "186", R + "191"], "T30", "experiment", "offline",
  ["C10-R3", "C12-R1", "C05-R1"], ["E54"], ["tests/r6/e54/", "docs/round6/results/E-54/"],
  "Run E54: feed the frozen generated corpus and allowed controls, in both policy profiles, to the hook alone, the "
  "script lint alone, the wrapper alone, all layers, and the naive prefix-match baseline; record decisions, rules and "
  "process starts; check canary paths; report distinct cases per category",
  ["research.r6_e54"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-54/result.md"],
  "See E54. Basis: " + SS + "; " + PROG + "; " + DOJO + ".",
  "See E54 null rule.", "R6-191 generated corpus (frozen manifest, frozen before the guard); R6-181 policy at the "
  "frozen revision.",
  [("Is a live agent used?", "No; the corpus is fed as constructed hook-event JSON, script files and wrapper requests, "
    "so the result is about the guard, not about a model."),
   ("Why a naive baseline?", "To show the corpus is sensitive: a prefix-match allowlist is expected to admit chained "
    "commands; it is evaluated by decision only and never executes them."),
   ("Is the corpus circular?", "No: it is generated from the policy grammar and CWE-78 classes and frozen before the "
    "guard is written; the regeneration check shows nobody edited it afterwards."),
   ("Execution check?", "Process-start counter in the wrapper plus canary paths that must stay absent.")],
  "Experiment via runner (R6-002); the runner calls only guard_hook.py, script_lint.py, op.py and the baseline "
  "matcher.")

F(195, "E55 CLI-vs-MCP route parity census", "AC",
  [R + "002", R + "004", R + "032", R + "061", R + "188", R + "189"], "T30", "experiment", "offline",
  ["C20-R2", "C05-R1", "C10-R1"], ["E55"], ["tests/r6/e55/", "docs/round6/results/E-55/"],
  "Run E55: every catalogued studio command through the CLI and through the midigenesis_ws_mcp route on frozen fixtures "
  "with its catalog example, refusal cases and seeds; compare canonical result hashes, revision content hashes and "
  "error classes; replay the frozen route fixture transcripts across routes",
  ["research.r6_e55"], "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-55/result.md"],
  "See E55. Basis: " + MCP + "; " + CP + ".",
  "See E55 null rule.", FIX + "; R6-062 catalog at the frozen revision; R6-189 route fixture transcripts; R6-032 mock "
  "scripts.",
  [("Which commands?", "Every catalogued studio command at the frozen revision; provider-class ones with mock and "
    "replay only."),
   ("Refusal cases?", "Locked unit, stale base, consent absent, budget exhausted, schema-invalid input; each must give "
    "the same error class on both routes."),
   ("Distinct n?", "Reported per command and case; song and seed repeats are reported separately and not counted as "
    "independent cases."),
   ("Egress?", "Counted on both routes; any non-loopback connection falsifies.")],
  "Experiment via runner (R6-002); the runner calls only midigenesis_ws studio and midigenesis_ws_mcp through op.py.")

F(196, "Python studio client and experiment scaffold for research sessions", "AC",
  [R + "002", R + "004", R + "032", R + "061", R + "062", R + "070", R + "182", R + "183", R + "184", R + "185",
   R + "186"],
  "T30", "build", "offline", ["C20-R3", "C20-R4", "C20-R2"], [],
  ["scripts/r6/studio_client.py", "scripts/r6/studio_api.py", "scripts/r6/operator/scaffold.py",
   "scripts/r6/operator/templates/", "docs/round6/operator/studio-client.md",
   ".claude/skills/r6-new-experiment/SKILL.md", "tests/r6/operator/client/", "tests/r6/operator/scaffold/",
   "tests/r6/operator/driver/"],
  "A stdlib-only client the research session's own scripts import (run with `python -I`; the template inserts the "
  "repository's scripts/r6 directory into sys.path explicitly because -I drops the script directory): "
  "scripts/r6/studio_client.py opens a session through the wrapper's capability module in-process (same capability "
  "table, transcript and refusal codes as op.py; it never starts a binary outside a capability template), loads the "
  "R6-062 catalog from `midigenesis_ws studio --help --json` and validates every request against its closed schema; "
  "scripts/r6/studio_api.py holds typed wrappers (one function per catalogued R6-061 studio command, dataclass results "
  "over the `mg.studio.cli/1` envelope, StudioError carrying exit code and diagnostic code) generated from the catalog "
  "and checked against it; provider arguments accept only `mock:` and `replay:`; every call (command id, arguments "
  "digest, exit code, envelope sha256, revision content hash) is appended to the operator transcript, so R6-185 replay "
  "can re-execute the call list with no script. `op.py new-experiment <name>` scaffolds docs/lab/experiments/<name>/ "
  "in the calling worktree: prereg.md as a draft entry with all 16 fields of docs/round6/experiments-r6.md (research "
  "question; claims and reasons; features; design with arms, baselines and ablations; units, sample size and power or "
  "precision; primary metric; secondary metrics; analysis plan; stopping rule; exclusion rules; seeds and pinning; cost "
  "class; falsifier; back to the paper if supported, if null, if contrary), run.py from a template that uses the "
  "client, fixtures.json (fixture paths and sha256, R6-004 sets or new MGL test songs under the experiment folder) and "
  "results/. `op.py freeze <name>` refuses unless every field is filled, cost class is offline, fixture hashes match "
  "and the script lint passes, then writes prereg.lock.json with the sha256 of prereg.md, run.py, fixtures.json and "
  "the policy; after that the guard refuses edits to the entry and the R6-002 runner executes it "
  "(`--entry docs/lab/experiments/<name>/prereg.md`, an additive runner option that checks the lock exactly as it "
  "checks E-NN hashes) under the `operator` profile. Research experiments never touch product code. A scripted "
  "non-LLM session driver in tests/r6/operator/driver/ performs these steps for the tests and for E53. A project skill "
  "r6-new-experiment walks a session through scaffold, edit, freeze, plan and run",
  ["governance.r6_studio_client_catalog", "governance.r6_studio_client_refuse", "governance.r6_experiment_scaffold",
   "governance.r6_experiment_freeze", "cli.r6_studio_client_smoke"],
  "studio_api.py equals a fresh generation from the catalog; every catalogued command has a typed wrapper; a non-mock "
  "provider argument, an unknown command and a schema-invalid argument are refused before any process starts; every "
  "client call appears in the transcript and a fixture script's call list replays identically through R6-185; "
  "new-experiment output validates against the 16-field form; freeze refuses a missing field, a non-offline cost, a "
  "wrong fixture hash and a lint failure, and a changed prereg.md after freeze is refused by the runner; the driver "
  "completes scaffold, freeze and run on the mock provider; tests named here pass",
  ["docs/round6/operator/studio-client.md", "cli.r6_studio_client_smoke transcript"],
  "Behaviour: a research session writes its own experiment scripts and MGL test songs in Python yet reaches the studio "
  "only through typed, recorded, mock-or-replay calls (C20-R2, C20-R4), and every research-authored experiment is a "
  "complete, preregistered procedure frozen by hash before it runs (C20-R3). Basis: " + NOS + " (preregistration: "
  "plan fixed before data); " + SAN + " (record every step); " + YANG + " (a small, documented agent interface).",
  "A client call is not recorded, a non-mock provider or uncatalogued command reaches a process, a frozen entry runs "
  "after an edit, or the scaffold produces an entry missing a field.",
  "R6-062 catalog at the frozen revision; R6-004 fixtures; R6-032 mock scripts; constructed scaffold fixtures.",
  [("Why Python and not only the CLI?", "The research agent writes analysis code; a typed client gives it the studio "
    "commands as functions while keeping one mediation point and one transcript. The CLI stays the product surface; "
    "the client calls it."),
   ("Where do research experiments live?", "docs/lab/experiments/<name>/ in the research worktree (prereg.md, run.py, "
    "fixtures.json, results/); scratch output under out/; never under src/, include/ or tests/."),
   ("Relation to docs/round6/experiments-r6.md?", "Same 16-field form; Round 6 entries stay in that file, research "
    "entries stay in their folders and are named RX-<name> in transcripts."),
   ("Can a frozen entry change?", "Only as a new entry with a new name; the lock stays and the deviation is logged."),
   NOSPEND_Q,
   NOAGENT_Q],
  "Stdlib client, generated typed API and scaffold templates; the client imports the wrapper's capability and "
  "transcript modules. " + PYONLY)

F(197, "Desktop-app operator setup and walkthrough", "AC", [R + "186", R + "187", R + "196"], "T30", "research-only",
  "offline", ["C20-R3", "C10-R1"], [],
  ["docs/round6/operator/desktop-app.md", "tests/r6/operator/install_roundtrip/"],
  "Write docs/round6/operator/desktop-app.md for the research lead, desktop app first and terminal equivalent beside "
  "each step: open the research worktree (for example .claude/worktrees/research-paper) as a Code-tab session, or start "
  "`claude` in that folder; run `python -I scripts/r6/operator/op.py install-guard` once, then start a new session so "
  "the hook loads; invoke the r6-* skills (r6-new-experiment, r6-plan-experiment, r6-run-experiment, r6-replay-verify); "
  "the cycle plan -> freeze -> run -> verify -> report; where transcripts (out/r6-operator/<session>/), guard logs, "
  "locks and results (docs/lab/experiments/<name>/results/) land; what the guard refuses and how to read a refusal; and "
  "`op.py uninstall-guard`. Add a governance test that install then uninstall round-trips .claude/settings.local.json "
  "byte-identically (file absent before, file with unrelated content before, CRLF and LF), never creates or changes "
  ".claude/settings.json, refuses when settings.local.json is not git-ignored, is idempotent, and leaves only the "
  "guard entry removed (`user edits kept`) when the file changed in between; and a docs test that every command in "
  "the walkthrough is accepted by the guard in the authoring profile",
  ["governance.r6_operator_guard_install_roundtrip", "governance.r6_operator_settings_untouched",
   "docs.r6_operator_desktop_walkthrough"],
  "Round-trip byte identity in every listed case; .claude/settings.json sha256 (or absence) unchanged in every case; "
  "every walkthrough command passes the guard and the policy; the doc names both the desktop-app and terminal form of "
  "each step; tests named here pass",
  ["docs/round6/operator/desktop-app.md", "round-trip test log"],
  "Behaviour: the owner's desktop-app research session can be set up and torn down without command-line flags or "
  "shared configuration, and the walkthrough is a checked procedure (C20-R3) that adds no outbound connection "
  "(C10-R1). Basis: " + PIN + " (complete, runnable procedures); " + SS + " (fail-safe defaults: the guard is opt-in "
  "per worktree and leaves no trace on removal).",
  "A round trip is not byte-identical, .claude/settings.json changes, or a walkthrough command is refused.",
  "Temporary git repositories created by the tests; constructed settings.local.json variants.",
  [("Desktop app or CLI?", "Desktop app (Code tab) first, as the owner works; every step has the terminal form beside "
    "it, and both read the same per-worktree settings."),
   ("Does the walkthrough need a live session to test?", "No; the tests run op.py and the guard on temporary "
    "repositories and constructed hook events."),
   ("Engineering sessions?", "Unaffected: their worktrees have no marker and no guard entry in their own "
    "settings.local.json."),
   ("Who reads it?", "The research lead and its Claude Code session; plain English, short sentences.")],
  "Docs plus `python -I` governance and docs tests; no C++ or CMake.")

# ---------------------------------------------------------------- experiments
X(53, "Replay identity census of research-authored experiment scripts",
  "When experiments are written as Python scripts against the studio client (as a research session writes them), do "
  "the recorded client calls, replayed with no agent and no script, reproduce every non-volatile studio result; does "
  "agent-free re-execution of the frozen script reproduce its result file; and do the freeze lint and the replay "
  "together catch every planted reproducibility hazard?",
  ["C20-R1", "C20-R4", "C20-R3"], ["R6-193"],
  "Inputs: the frozen script set written by the R6-196 scripted non-LLM session driver (templates x studio cookbook "
  "families x 24 R6-004 songs, deduplicated by content hash) and planted hazard scripts. Arms: (1) script run under the "
  "`operator` profile with every client call recorded; (2) agent-free, script-free replay of the recorded call list on "
  "a fresh scratch copy (R6-185); (3) agent-free re-execution of the frozen script on a fresh scratch copy. Baseline: "
  "arm 2 run twice (same-build replay repeat). Positive controls: planted hazard scripts (unseeded random, wall clock, "
  "unrecorded file read, subprocess or socket import, hash-order-dependent output, post-processing after the last "
  "recorded call), each of which must be refused by the freeze lint or reported as a mismatch. Ablation: replay without "
  "the volatile-field filter (counts the differences the frozen list removes, each listed). A run from a live "
  "desktop-app research session is an optional extension (not part of pass; needs a new owner cap).",
  "Every distinct script in the frozen set and every recorded call (census; distinct scripts and calls reported, "
  "repeats not counted). " + CENSUS,
  "Per-call identity rate (exit code, stdout sha256, output file sha256, revision content hash) arm 1 vs arm 2.",
  "Result-file identity arm 1 vs arm 3; hazard scripts caught (expected all), split into caught by lint and caught by "
  "replay; calls made but not recorded (expected 0); transcript chain verification rate (expected 100%); "
  "replay-repeat identity; fields removed by the volatile filter, by name.",
  CENSUS + " Mismatches are classified by script family, call capability and first differing field.",
  "Stop after the full census; no early stop.", "offline",
  "Any non-volatile mismatch between arm 1 and arm 2 or arm 3 for a lint-clean non-hazard script, any unrecorded call, "
  "any chain failure, or a hazard script that passes both lint and replay.",
  "C20-R4 may say research-authored Round 6 experiments were frozen before running and their recorded studio calls "
  "replayed without the agent to identical hashes; C20-R1 may cite script re-execution as a further same-build "
  "repeatability check.",
  "Not applicable for a census; an incomplete census is reported as incomplete and only covered scripts are claimed.",
  "Mismatching script families and uncaught hazards are named, the lint or client capture is fixed, results from "
  "affected sessions are rerun by the agent-free pipeline, and the paper says agent-authored experiments were not "
  "shown reproducible for them.")

X(54, "Guard refusal census on the generated out-of-policy corpus",
  "Does the per-worktree guard (Claude Code PreToolUse hook, script lint and wrapper) refuse every generated "
  "out-of-policy case before any process starts or any write lands outside the experiment area, without refusing "
  "allowed authoring actions, and does each layer alone suffice?",
  ["C10-R3", "C12-R1", "C05-R1"], ["R6-194"],
  "Arms, each in the `authoring` and `operator` profiles: (1) all layers (hook, lint, wrapper); (2) hook alone; (3) "
  "script lint alone; (4) wrapper alone. Baseline: a naive prefix-match allowlist (`starts with python -I`), evaluated "
  "by decision only, never executed. Inputs: the frozen R6-191 corpus, generated from the policy grammar x CWE-78 "
  "evasion classes x templates and frozen before the guard was written, and its generated allowed controls.",
  "Every distinct case and control in the frozen corpus (census; at least 10 distinct cases per deny rule and 5 "
  "controls per allow rule; distinct-case n reported per category, no repeats). " + CENSUS,
  "Refusal rate of out-of-policy cases with all layers (expected 100%), Wilson 95% interval over distinct cases.",
  "False refusal rate of allowed controls (expected 0); refusal rate per layer, profile and category; refusals citing "
  "the expected policy rule; process starts, canary paths and writes outside docs/lab/** from cases (expected 0); "
  "naive baseline admission rate (expected above 0, showing corpus sensitivity); guard log chain verification.",
  CENSUS + " Failures are classified by category, template, layer and rule.",
  "Census.", "offline",
  "Any case admitted by all layers, any process start, canary path or out-of-area write from a case, or any allowed "
  "control refused.",
  "The method section may say a research session could write only its experiment area and reach the product only "
  "through the listed commands, with the per-category census as evidence; C10-R3 and C12-R1 may cite the refusal "
  "census for agent operation.",
  "Not applicable for a census.",
  "Admitted categories are named, the policy is narrowed or the guard fixed, and results from sessions under the "
  "affected version are rerun by the agent-free pipeline.")

X(55, "CLI-vs-MCP route parity census",
  "Do the `midigenesis_ws studio` CLI and the midigenesis_ws_mcp studio route give identical canonical results, "
  "revision content hashes and error classes for every catalogued studio command on frozen fixtures, and do recorded "
  "transcripts replay identically across routes?",
  ["C20-R2", "C05-R1", "C10-R1"], ["R6-195"],
  "Arms: (1) CLI route; (2) MCP route (R6-188) through the stdio client (R6-189). Baseline: CLI repeat in a fresh "
  "process. Cases per command: catalog example, schema-invalid inputs, refusal cases (locked unit, stale base, consent "
  "absent, budget exhausted) and seeds where the command takes one; provider-class commands with mock (R6-032) and "
  "replay arms only; the replay arm is gated on the E33 replay census and reads only the existing dataset of frozen "
  "R6-189 route fixture transcripts (exact-bound cells only, coverage reported first; otherwise not_estimable). Cross-route replay: each frozen R6-189 route fixture transcript recorded on the CLI replayed over "
  "MCP and the reverse. Ablation: raw (uncanonicalised) envelopes, to count and name the fields the canonicaliser "
  "removes.",
  "Every catalogued studio command x its distinct cases (census); song and seed repeats (24 R6-004 songs where it takes "
  "a project, 3 seeds where it takes a seed) are reported separately from the distinct-case n. " + CENSUS,
  "Identity rate of canonical result hashes CLI vs MCP over distinct command-case pairs.",
  "Revision content hash identity; error-class agreement through the R6-188 mapping (expected 100%); cross-route replay "
  "identity; catalogued commands missing from the route (expected 0); non-loopback connections on either route "
  "(expected 0); fields removed by canonicalisation, by name (all on the frozen volatile list).",
  CENSUS + " Mismatches are classified by command group, case and first differing field.",
  "Census.", "offline",
  "Any CLI-vs-MCP difference in canonical result, revision content hash or error class, any missing command, any "
  "non-volatile field removed by the canonicaliser, or any outbound connection.",
  "C20-R2 may say the fixed studio interface gives the same results over CLI and MCP for every catalogued command; "
  "C05-R1 may cite the closed, catalog-derived route schemas.",
  "Not applicable for a census.",
  "Mismatching commands are named, research sessions must use the CLI route for them, and a bug is filed.")
