"""Round 6 block A9: agent-session experiment harness (R6-181..R6-197 without R6-186, R6-191, R6-194; E53, E55).

Owner request (2026-12-03): a Claude Code session scripts and executes the Round 6 experiments through the studio CLI.
Owner clarification (2026-12-03): the primary operator is the owner's research-lead session in the Claude desktop app
(Code tab), working in its own worktree (for example .claude/worktrees/research-paper) and writing its own experiment
scripts and MGL test songs against the new studio CLI; a terminal `claude` session in the same worktree works the same
way. Nothing in this block needs a command-line flag at session start, because the desktop app cannot pass one.
Owner decision (2026-12-03): the desktop-app session needs no safety guard. No hook, settings entry, marker file or
command-refusing policy profile is installed; the session works under the desktop app's ordinary permission prompts,
and nothing is written into .claude/ settings. Former guard features R6-186 (hook and install), R6-191 (out-of-policy
corpus) and R6-194 (E54 refusal census) are removed; their ids stay unused.
This block designs the layer that makes such a session's results reproducible and auditable without restricting it.
It builds on, and does not duplicate:
  R6-061..R6-075 (block A0): the `midigenesis_ws studio` command family, its catalog (R6-062), provider/consent/budget
    commands (R6-063), script mode with transcript and `studio replay` (R6-070);
  R6-076..R6-090 (block A1): the unattended pipeline `scripts/r6/pipeline/run_all.py` with its registry (R6-076), the
    hashed evidence bundle (R6-079) and the evidence release (R6-090);
  R6-002 runner `scripts/r6/run_experiment.py`, R6-004 frozen fixtures, R6-032 mock provider.

Design in one paragraph. The session works normally: it reads and writes its worktree, writes experiment scripts, MGL
test songs, preregistration drafts and results write-ups under docs/lab/**, and runs `python -I` scripts, with the
desktop app's ordinary permission prompts. What makes its results count as evidence is recording, freezing and
replay, not refusal. Its scripts reach the studio through the stdlib Python studio client scripts/r6/studio_client.py
(R6-196), which records every studio call (command id, arguments digest, exit code, envelope and revision hashes) into
a hash-chained transcript (R6-184); `python -I scripts/r6/operator/op.py <verb>` (R6-182) is a convenience entry point
for the same steps (plan, run, replay, verify, new-experiment, freeze). The dry-run planner prints the full command list
and its hash before a run (R6-183); experiments are scaffolded (`op.py new-experiment`) and frozen by hash
(`op.py freeze`), after which the R6-002 runner refuses a changed frozen entry (preregistration integrity); an
agent-free replay re-executes the recorded calls and must reproduce every non-volatile hash (R6-185), and only a fully
identical replay lets a result enter the evidence release (R6-190), so no result depends on the agent's judgement.
The same studio commands are reachable over the midigenesis_ws_mcp route (R6-188, R6-189). A short written operator
guide (R6-181) says what a research session should do; nothing enforces it. Project skills under .claude/skills/r6-*
are the runbooks; docs/round6/operator/desktop-app.md (R6-197) is the walkthrough.

Product paths verified 2026-12-03 in C:/GIT/MidiGenesis: src/cli_ws/{main.cpp,mcp_main.cpp,ws_cli.cpp,CMakeLists.txt}
(midigenesis_ws_mcp links mg_mcp + mg_workspace_qt), src/mcp/{permissions.cpp,schema_validator.cpp,
song_workspace_tools.cpp,tool_registry.cpp,server.cpp}, include/midigenesis/mcp/{permissions.h,tool_registry.h,
server.h}, include/midigenesis/workspace/commands.h, scripts/offline_probe.py, .claude/skills/ (only speckit-* today;
there is no committed .claude/settings.json, and this block does not add one or change any .claude/ settings file);
docs/lab/experiments/ does not exist yet (created by the R6-196 scaffold in the research worktree). New files are
marked "new file" below.

Research basis (verified 2026-12-03 through the Crossref API or the arXiv API; SWE-agent and Saltzer-Schroeder are
also in docs/lab/paper/bibliography.bib):
  Yang et al. 2024, SWE-agent, arXiv:2405.15793 (agent-computer interface: few, documented commands with feedback)
  Saltzer and Schroeder 1975, doi:10.1109/PROC.1975.9939 (economy of mechanism)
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
  Model Context Protocol specification 2025-06-18 (https://modelcontextprotocol.io/specification/2025-06-18)
"""
from r6_features import F, PH, THEMES, R, FIX
from r6_themes import th, OFF
from r6_experiments import X, CENSUS

PH.update({"AC": "Round 6 agent-session experiment harness"})
THEMES.update({"T30": "Claude Code sessions as experiment operators"})

YANG = "Yang et al. 2024, arXiv:2405.15793"
SS = "Saltzer and Schroeder 1975, doi:10.1109/PROC.1975.9939"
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
MCP = "Model Context Protocol specification 2025-06-18 (https://modelcontextprotocol.io/specification/2025-06-18)"

OPERATOR = "`python -I scripts/r6/operator/op.py`"
VOLATILE = ("start and end UTC, durations, host name, absolute paths, process ids and executable sha256 of build "
            "trees (the same frozen volatile-field list as R6-079)")
PYONLY = ("Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration "
          "inside the feature's own tests/r6/operator/ directory; mg_core (src/core, midi, theory, generators, analysis, "
          "evolution, export) is untouched and stays Qt-free; the operator scripts call the product only as child "
          "processes (the R6-002 runner, the R6-076 pipeline and `midigenesis_ws studio` or its MCP route), never by "
          "linking or importing product code.")
NOAGENT_Q = ("Does any test need a live Claude Code session?",
             "No. Tests drive the wrapper, client, freeze step and replay with constructed JSON fixtures and a scripted "
             "non-LLM session driver (tests/r6/operator/driver/) that plays the research session's steps (scaffold, "
             "write script from templates, freeze, run); no live Claude session, provider API key or app budget is "
             "needed for pass. A run from a live desktop-app session is an optional extension (not part of pass; needs a "
             "new owner cap).")
DESKTOP = ("the Claude desktop app (Code tab) session opened on the research worktree, or a terminal `claude` session "
           "started in the same worktree; neither needs a command-line flag, a hook or any .claude/ settings change")
NOGUARD = ("No safety guard is used (owner decision 2026-12-03): no hook, settings entry, marker file or "
           "command-refusing profile is installed, and the session works under the desktop app's ordinary permission "
           "prompts.")
NOSPEND_Q = ("Does operator evidence involve spending or going online?",
             "No. The client and op.py offer `studio provider select` only with `mock:` or `replay:` arguments and have "
             "no verb that records consent, raises a budget or opens a non-loopback connection, and the operator evidence "
             "acceptance check accepts a session only when every recorded provider call used a mock or replay arm. The session itself is not "
             "restricted; the project's offline rules apply to it as to any session. A paid or live-local operator "
             "run is an optional extension (not part of pass; needs a new owner cap).")

th("T30", "C20-R1, C20-R2, C20-R3, C20-R4, C10-R1, C12-R3, C05-R1, C19-R1",
   "A research-lead Claude Code session (desktop app Code tab first, terminal CLI equivalent) can write its own "
   "experiment scripts and MGL test songs and execute them against the studio through a recording client without its "
   "judgement entering the evidence: the recorded studio-client calls of each agent-authored script, replayed with no "
   "agent and no script, reproduce every non-volatile result hash, and the hazards that would break that are caught by "
   "the freeze lint or the replay (E53); and the CLI and MCP routes give identical canonical results for every "
   "catalogued studio command (E55). The session is not restricted by a guard (owner decision 2026-12-03); evidence "
   "trust comes from recording, freezing and agent-free replay.",
   "Any replay mismatch on a non-volatile field for a script that passed the freeze lint, any planted hazard script "
   "that passes both lint and replay, any studio call made through the client that is missing from the transcript, or "
   "any CLI-vs-MCP difference in a canonical result, revision content hash or error class.",
   "Script-driven run vs agent-free replay of its recorded client calls vs agent-free re-execution of the frozen script; "
   "same-build replay repeat; planted hazard scripts as positive controls; CLI repeat as the parity baseline; raw vs "
   "canonicalised MCP envelopes as an ablation of the canonicaliser.",
   OFF,
   "The owner runs the Round 6 experiments from a Claude desktop app session whose research agent writes scripts and "
   "experiments for the studio through the new studio CLI. The session is not restricted, so the evidence must not rest "
   "on what it did between steps: preregistration by hash (" + NOS + ") fixes each experiment before data, a "
   "hash-chained transcript (" + SK + ") records every studio call, record and replay (" + CHEN + ") make the agent "
   "removable from the evidence chain, and a narrow, documented client interface (" + YANG + ") keeps those calls few "
   "and checkable.",
   "Support: the method section may say research-session experiments were frozen before running and that their "
   "recorded studio calls replayed without the agent to identical hashes. Null: not applicable (censuses). Contrary: "
   "mismatching scripts are named, results from those sessions are rerun by the agent-free pipeline (R6-076) before "
   "use, and the paper says agent-authored experiments were not shown reproducible for them.")

# ---------------------------------------------------------------- AC agent-session harness
F(181, "Operator guide for research sessions (written contract, no enforcement)", "AC",
  [R + "001", R + "002", R + "032", R + "061", R + "062", R + "076"], "T30", "research-only",
  "offline", ["C20-R3", "C20-R4"], [],
  ["docs/round6/operator/operator-contract.md", "tests/r6/operator/guide/"],
  "Write a short operator guide for a research Claude Code session (" + DESKTOP + "): what it should do so its results "
  "can count as evidence. Work offline with the mock (R6-032) and replay providers only; write experiment scripts, MGL "
  "test songs, preregistration drafts and results write-ups under docs/lab/** of its own worktree; reach the studio from "
  "scripts through scripts/r6/studio_client.py (R6-196) so every call is recorded, or through " + OPERATOR + "; "
  "scaffold with `op.py new-experiment`, fill all 16 fields, freeze with `op.py freeze` before the first run and never "
  "edit a frozen entry (a change is a new entry); show the dry-run plan (R6-183) before running; after a run verify the "
  "transcript chain, replay it agent-free (R6-185) and report hashes and outcomes as the runner wrote them; stop and "
  "report on any exit code outside the plan's expected set or any replay mismatch, never retry with changed "
  "arguments; leave product code, tests and frozen Round 6 entries to the engineering session. " + NOGUARD + " The "
  "guide is advice and a checklist, not a policy: nothing reads it at run time. A docs test checks that every command "
  "the guide names exists (op.py verbs, catalogued studio commands, skill names)",
  ["docs.r6_operator_guide_commands"],
  "The guide covers offline providers, recording through the client, freeze before run, plan, replay and the stop "
  "rule; every op.py verb, studio command and skill it names exists in op-cli.md, the R6-062 catalog and "
  ".claude/skills/; it states that no guard is used; tests named here pass",
  ["docs/round6/operator/operator-contract.md"],
  "Behaviour: a research session has one short, written procedure for producing recorded, frozen, replayable results "
  "(C20-R3), and the steps that make results trustworthy are named in one place (C20-R4). Basis: " + PIN + " "
  "(complete, runnable procedures); " + SAN + " (record every step).",
  "The guide names a command, verb or skill that does not exist, or omits freeze-before-run or replay.",
  "The R6-062 catalog and the op.py verb list at the frozen revision.",
  [("Is the guide enforced?", "No. " + NOGUARD + " Results count as evidence only through R6-190 acceptance "
    "(transcript, frozen entry, identical agent-free replay), which checks outcomes, not behaviour."),
   ("May the research session commit?", "Yes, its own docs/lab/** files on its own branch with ordinary git and the "
    "app's normal prompts. Product-side results under docs/round6/results/ are committed by the engineering lead after "
    "acceptance."),
   ("Studio write commands?", "Run them against the scratch copy of the fixture project the plan names "
    "(`--project out/r6-operator/<session>/proj`), never the repo's fixtures, so replay can recreate the state."),
   NOSPEND_Q],
  "Architecture: a Markdown guide (docs/round6/operator/operator-contract.md) plus a `python -I` docs test under "
  "tests/r6/operator/guide/ that reads the R6-062 `studio --help --json` catalog and the op.py verb table and "
  "checks every command the guide names exists. Qt-free boundary: no C++ or CMake, no .claude/ settings change, "
  "nothing enforced. Tests: docs.r6_operator_guide_commands fails on a guide command missing from the catalog or "
  "the verb table.")

F(182, "Operator wrapper: convenience entry point for recorded runs", "AC",
  [R + "181", R + "002", R + "061", R + "062", R + "076"], "T30",
  "build", "offline", ["C20-R4", "C20-R2", "C12-R3"], [],
  ["scripts/r6/operator/op.py", "scripts/r6/operator/commands.py", "docs/round6/operator/op-cli.md",
   "tests/r6/operator/wrapper/"],
  OPERATOR + " with verbs `plan`, `run`, `status`, `replay`, `verify` and `report` (later features add verbs to the "
  "same table: `new-experiment`/`freeze` and `session start`), JSON on stdout, diagnostics on stderr and no exit "
  "codes of its own (review finding N22): op.py uses only the R6-061 table, mapped as follows: 0 ok, including every "
  "completed check whose verdict is negative, which travels in `result.outcome` (`step_unexpected_exit` when a step's "
  "exit code is outside the plan's expected set, `replay_mismatch`, `chain_broken`); 2 usage (unknown verb, flag or "
  "request template); 3 io; 5 validation (schema-invalid argument, field named in the diagnostic); 7 refused/stale "
  "(plan hash missing or stale, replay on a different build without `--cross-build`); 1 internal error for a bug in "
  "op.py itself. It is a convenience entry "
  "point, not a capability gate: it runs the R6-002 runner, the R6-076 pipeline and `midigenesis_ws studio` commands "
  "(or the same commands over midigenesis_ws_mcp) from a table of argv templates so that the transcript and replay know "
  "the exact command; arguments are checked against the catalog schema so a typo fails early with the field named; "
  "children are started with an argv list (shell=False), the plan's pinned binary paths, offline defaults and the "
  "session scratch directory as working directory; at most 4 child processes at once; it never retries a failed step "
  "and never resends an uncertain provider-class request. The session may still call binaries directly; such calls "
  "are simply not recorded and do not count as operator evidence",
  ["governance.r6_operator_wrapper_table", "governance.r6_operator_wrapper_schema", "governance.r6_operator_exit_codes",
   "cli.r6_operator_wrapper_smoke"],
  "Each verb runs on fixtures with the documented R6-061 exit code and op.py declares no code outside that table "
  "(governance.r6_operator_exit_codes); an unknown request exits 2 and a schema-invalid argument exits 5, each with "
  "the field named and no process started; a failing step ends the run with exit 0 and `result.outcome: "
  "step_unexpected_exit` naming the step, and is not retried; every started child appears "
  "in the transcript with its template id; the smoke test drives `midigenesis_ws studio info` and the R6-002 runner "
  "self-test through the wrapper; tests named here pass",
  ["docs/round6/operator/op-cli.md", "cli.r6_operator_wrapper_smoke transcript"],
  "Behaviour: the operating agent has one small, documented interface whose every action is recorded (C20-R4), drives "
  "the product through the studio CLI (C20-R2), and keeps at-most-once behaviour (C12-R3). Basis: " + YANG + " (a small "
  "agent-computer interface with informative feedback); " + SS + " (economy of mechanism).",
  "A started child is missing from the transcript, a schema-invalid request starts a process, or a failed step is "
  "retried.",
  "R6-062 catalog; R6-002 runner self-test fixtures; workspace fixtures copied into scratch.",
  [("Why a wrapper at all?", "One recording point is easy to check and to replay; it is for convenience and evidence, "
    "not to stop the session doing anything. " + NOGUARD),
   ("Windows process start?", "subprocess with argv list, CREATE_NO_WINDOW, BelowNormal priority as the agent build "
    "rule; no cmd.exe or PowerShell in between."),
   ("Where do outputs go?", "out/r6-operator/<session>/ (gitignored); results copied into docs/round6/results/E-NN/ "
    "only by the runner itself, as in the agent-free pipeline."),
   ("Unknown verbs or extra flags?", "Exit 2 (usage), or 5 (validation) for a schema-invalid argument; never "
    "ignored."),
   ("Own exit codes?", "None: the earlier tool-local codes 20-24 are replaced by the R6-061 table (2, 5, 7) and by "
    "`result.outcome` values for negative verdicts, so a shell script reads one table across the studio CLI and the "
    "operator wrapper."),
   NOSPEND_Q],
  "Stdlib Python script plus a command-template module checked against the R6-062 catalog. " + PYONLY)

F(183, "Dry-run experiment planner and plan-hash binding", "AC", [R + "182", R + "076"], "T30", "build", "offline",
  ["C20-R3", "C20-R4"], [],
  ["scripts/r6/operator/planner.py", "docs/round6/operator/schema/plan.schema.json", "tests/r6/operator/planner/"],
  "`op.py plan E-NN|--family <name>|--all` resolves the frozen entry (hash-checked as the R6-002 runner does), its "
  "R6-076 registry record and the studio scripts it uses into the full ordered command list before anything runs: per "
  "step the argv, command template id, side-effect class, expected exit codes, inputs with sha256, expected outputs, seeds, "
  "pinned binary sha256 and route (CLI or MCP); printed as a readable table and as JSON (`mg.r6.operator.plan/1`) "
  "with a plan hash over the canonical JSON; `op.py run --plan-hash <h>` refuses (exit 7, diagnostic `operator.plan_stale`) unless the hash equals a "
  "plan recomputed from the same inputs, and executes exactly the planned steps in order",
  ["governance.r6_operator_plan_golden", "governance.r6_operator_plan_binding", "governance.r6_operator_plan_complete"],
  "Plan output is byte-identical across two invocations; a changed entry, fixture or binary changes the plan hash and "
  "an old hash is refused with exit 7; every step the runner would execute appears in the plan (checked by running a "
  "synthetic entry and comparing the executed list with the plan); tests named here pass",
  ["docs/round6/operator/schema/plan.schema.json", "tests/r6/operator/planner/plan-golden.json"],
  "Behaviour: the complete experiment procedure is printed and fixed before execution, so a recorded run is bound to "
  "a plan that is visible in its transcript (C20-R3, C20-R4). Basis: " + NOS + " (fix the plan before data); " +
  SAN + " (record every step that produced a result).",
  "A step executes that the plan did not list, or two plan invocations on the same inputs differ.",
  "Frozen entries and R6-076 registry at the frozen revision; synthetic entries in tests/r6/operator/planner/.",
  [("Overlap with `run_all.py --dry-run` (R6-076)?", "The planner calls the R6-076 dry run for experiment order and "
    "adds the per-step template, expected-exit and route fields the operator needs; it does not reimplement ordering."),
   ("Partial runs?", "`--only-steps a..b` produces a sub-plan with its own hash; a sub-plan never skips a dependency."),
   ("Who reads the table?", "The operating agent shows it in its session before `run`; the transcript stores the plan "
    "hash, not the agent's text.")],
  "Stdlib planner reusing the R6-076 registry reader. " + PYONLY)

F(184, "Operator transcript as hash-chained evidence", "AC", [R + "182", R + "070", R + "076"], "T30", "build", "offline",
  ["C20-R4", "C19-R1"], [],
  ["scripts/r6/operator/transcript.py", "docs/round6/operator/schema/transcript.schema.json",
   "tests/r6/operator/transcript/"],
  "Every `op.py` invocation appends to the session transcript out/r6-operator/<session>/transcript.jsonl "
  "(`mg.r6.operator.transcript/1`): a header with session id, operator-guide hash, plan hash, hashes of the r6-* skill files in use, "
  "wrapper version and pinned binary sha256; per step the command template id, argv, route, environment digest, exit code, "
  "stdout and stderr sha256 and byte counts, output file paths relative to scratch with sha256, studio envelope "
  "`revision` and `content_hash`, runner result hash, and requests the wrapper or client rejected (unknown or schema-invalid) with their diagnostic code; each record "
  "carries the sha256 of the previous record (hash chain) and the final record the chain head; no model text, prompt, "
  "chat content or credentials are recorded; `op.py verify --chain` checks the chain",
  ["governance.r6_operator_transcript_schema", "governance.r6_operator_transcript_chain",
   "governance.r6_operator_transcript_redaction"],
  "Transcripts validate against the schema; deleting, reordering or editing any record breaks verification at that "
  "record; a planted secret-like string in an argument is rejected by the wrapper before recording (redaction, not "
  "access control), and the transcript contains no free-text field beyond the fixed diagnostic codes; tests named here pass",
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
  "recorded argv list in order with no agent, through the same command templates; per step it compares exit code, "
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
   ("Different build?", "Replay pins the binary sha256 from the header and refuses (exit 7, diagnostic `replay.build_mismatch`) on a "
    "different build "
    "unless `--cross-build` is given, which labels the report cross-build and never counts as identity evidence."),
   ("Rejected requests?", "Replayed as rejections: the replay checks the same request is rejected with the same "
    "diagnostic code."),
   NOAGENT_Q],
  "Stdlib replay engine sharing the command-template and transcript modules. " + PYONLY)

F(187, "Project Claude Code skills: experiment-family runbooks", "AC",
  [R + "182", R + "183", R + "185"], "T30", "build", "offline", ["C20-R3", "C20-R4"], [],
  [".claude/skills/r6-run-experiment/SKILL.md", ".claude/skills/r6-run-experiment/families/",
   ".claude/skills/r6-plan-experiment/SKILL.md", ".claude/skills/r6-replay-verify/SKILL.md",
   "tests/r6/operator/skills/"],
  "Three project skills beside the existing speckit-* skills, invoked the same way from " + DESKTOP + ": "
  "r6-plan-experiment (run `op.py plan`, show the table, "
  "stop), r6-run-experiment (plan, run with the plan hash, verify the chain, replay, report hashes; stop rules from the "
  "operator guide, R6-181) and r6-replay-verify (replay a transcript with no further action). r6-run-experiment carries one runbook "
  "per experiment family under families/ (CLI and tool safety E23-E25, E33-E36; pipeline and provenance E26-E28; "
  "production and album E29-E32; metamorphic validity E41-E44; cost and critique E45-E48; operator harness E53 and E55), "
  "each naming the entries, the plan command, expected exit codes and what to report. Frontmatter: name and "
  "description only; the skills declare no hook and no tool restriction (no safety guard is used, owner decision "
  "2026-12-03), so they run under the app's ordinary permission prompts. A governance check verifies every command in "
  "a skill is an existing op.py verb or catalogued studio command, every entry named exists in the frozen entry list "
  "and the R6-076 registry, and skill hashes match the ones transcripts record",
  ["governance.r6_operator_skills_lint", "governance.r6_operator_skills_commands", "governance.r6_operator_skills_cover"],
  "Every offline entry in the R6-076 registry is covered by exactly one family runbook; every command line in the "
  "skills parses as an existing op.py verb or catalogued studio command with schema-valid arguments; tests named here "
  "pass",
  [".claude/skills/r6-run-experiment/SKILL.md", "skill hash list in .autonomy/evidence/<MG>/operator-skills.txt"],
  "Behaviour: a Claude Code session finds a complete, runnable procedure for each experiment family inside the "
  "repository (C20-R3), and the procedure itself is hashed into every transcript (C20-R4). Basis: " + YANG + " (the "
  "interface and its documentation change agent success); " + PIN + " (complete, runnable procedures).",
  "A skill names a command that does not exist, an entry that is not registered, or an offline registry entry is not "
  "covered.",
  "Skills themselves; frozen entry list; R6-076 registry.",
  [("Skill layout?", "Same as the existing .claude/skills/speckit-*/SKILL.md: one directory per skill with YAML "
    "frontmatter and Markdown body; family runbooks as supporting files."),
   ("Model invocation?", "The skills may be invoked by the model and by `/r6-run-experiment E-NN`; they never ask the "
    "agent to judge a result, only to report hashes and outcomes as written by the runner."),
   ("Overlap with the studio CLI cookbook (docs/cli/cookbook-experiments.md)?", "The cookbook teaches studio commands; "
    "the skills only call the wrapper and link to the cookbook for background."),
   NOSPEND_Q],
  "Markdown skills plus a `python -I` linter that checks every command line in the skills against the op.py verb "
  "table and the R6-062 catalog. " + PYONLY)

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
   ("Grants for write tools?", "As MG-196: mutating tools need the embedding application's grant; the operator "
    "harness adds no grant of its own, so the host's existing grants decide."),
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
  "client completes the MCP handshake and calls every catalogued studio tool on fixtures; a CLI-recorded fixture transcript "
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
  "entry, the skill hashes are the released ones, every executed step was in the plan, every recorded provider call "
  "used a mock or replay arm, an agent-free replay "
  "report is fully identical, and the result file equals the one the agent-free R6-076 pipeline writes for the same "
  "entry and build; accepted sessions are added to the R6-079 evidence bundle as transcript, freeze lock and replay "
  "report; rejected ones are listed with the failed condition and their results are taken from the pipeline run "
  "instead",
  ["governance.r6_operator_evidence", "governance.r6_operator_evidence_reject"],
  "A complete fixture session is accepted and bundled; each of seven planted defects (broken chain, stale plan hash, "
  "unreleased skill hash, extra step, non-mock provider call, replay mismatch, result differing from the pipeline) is "
  "rejected with its "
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
  "A session's environment record lists exactly the variables named in environment.md; a binary replaced "
  "mid-session is refused before its next step; fixtures with a wrong hash are refused at start; the egress record shows zero non-loopback "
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
  "`op.py freeze` (recording the reproducibility-lint findings in the lock), run each script through the runner with "
  "every studio-client call recorded, replay the recorded call list agent-free and script-free on a fresh "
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
    "recorded call) must each be flagged by the reproducibility lint or reported as a mismatch; if any passes both, the census is "
    "invalid."),
   NOAGENT_Q],
  "Architecture: the R6-002 runner reads the frozen entry E53 (hash-checked) and drives op.py (freeze, run, "
  "replay), replay.py and `midigenesis_ws studio` through the R6-196 client on the frozen script set written by "
  "the scripted non-LLM session driver; the experiment adds only `python -I` scripts and frozen inputs under "
  "tests/r6/e53/ and writes results to docs/round6/results/E-53/ with manifest, attempts and deviations. Qt-free "
  "boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and "
  "import the one stats package, and every product action goes through the shipped Release binaries named in the "
  "manifest. Tests: research.r6_e53 first runs the runner self-check and a dry run on a two-unit subset with the "
  "mock provider (manifest complete, outcome field present), then the full registered run; planted hazard scripts "
  "must be refused by the freeze lint or reported as replay mismatches.")

F(195, "E55 CLI-vs-MCP route parity census", "AC",
  [R + "002", R + "004", R + "032", R + "061", R + "112", R + "188", R + "189"], "T30", "experiment", "offline",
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
  "Architecture: the R6-002 runner reads the frozen entry E55 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out and the midigenesis_ws_mcp studio route (R6-188) "
  "through op.py and the R6-189 stdio client; the experiment adds only `python -I` scripts and frozen inputs under "
  "tests/r6/e55/ and writes results to docs/round6/results/E-55/ with manifest, attempts and deviations. Qt-free "
  "boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and "
  "import the one stats package, and every product action goes through the shipped Release binaries named in the "
  "manifest. Tests: research.r6_e55 first runs the runner self-check and a dry run on a two-unit subset with the "
  "mock provider (manifest complete, outcome field present), then the full registered run; replay cells come only "
  "from the frozen E33 census (R6-112).")

F(196, "Python studio client and experiment scaffold for research sessions", "AC",
  [R + "002", R + "004", R + "032", R + "061", R + "062", R + "070", R + "182", R + "183", R + "184", R + "185"],
  "T30", "build", "offline", ["C20-R3", "C20-R4", "C20-R2"], [],
  ["scripts/r6/studio_client.py", "scripts/r6/studio_api.py", "scripts/r6/operator/scaffold.py",
   "scripts/r6/operator/script_lint.py", "scripts/r6/operator/templates/", "docs/round6/operator/studio-client.md",
   ".claude/skills/r6-new-experiment/SKILL.md", "tests/r6/operator/client/", "tests/r6/operator/scaffold/",
   "tests/r6/operator/driver/"],
  "A stdlib-only client the research session's own scripts import (run with `python -I`; the template inserts the "
  "repository's scripts/r6 directory into sys.path explicitly because -I drops the script directory): "
  "scripts/r6/studio_client.py opens a session through the wrapper's command-template module in-process (same "
  "templates, transcript and diagnostic codes as op.py), loads the R6-062 catalog from `midigenesis_ws studio --help "
  "--json` and validates every request against its closed schema so a mistake fails early with the field named; "
  "scripts/r6/studio_api.py holds typed wrappers (one function per catalogued R6-061 studio command, dataclass results "
  "over the `mg.studio.cli/1` envelope, StudioError carrying exit code and diagnostic code) generated from the catalog "
  "and checked against it; provider arguments accept `mock:` and `replay:` (operator evidence is offline); every call "
  "(command id, arguments digest, exit code, envelope sha256, revision content hash) is appended to the operator "
  "transcript, so R6-185 replay can re-execute the call list with no script. `op.py new-experiment <name>` scaffolds "
  "docs/lab/experiments/<name>/ in the calling worktree: prereg.md as a draft entry with all 16 fields of "
  "docs/round6/experiments-r6.md (research question; claims and reasons; features; design with arms, baselines and "
  "ablations; units, sample size and power or precision; primary metric; secondary metrics; analysis plan; stopping "
  "rule; exclusion rules; seeds and pinning; cost class; falsifier; back to the paper if supported, if null, if "
  "contrary), run.py from a template that uses the client, fixtures.json (fixture paths and sha256, R6-004 sets or new "
  "MGL test songs under the experiment folder) and results/. `op.py freeze <name>` refuses unless every field is "
  "filled, cost class is offline and fixture hashes match (preregistration integrity), runs the reproducibility lint "
  "(scripts/r6/operator/script_lint.py, an AST scan of run.py and its local imports for unseeded random, wall-clock "
  "reads, file reads not listed in fixtures.json, subprocess or socket use that would bypass the recorded client, and "
  "hash-order-dependent output) and records its findings without refusing, then writes prereg.lock.json with the "
  "sha256 of prereg.md, run.py and fixtures.json and the lint findings; the R6-002 runner then executes it "
  "(`--entry docs/lab/experiments/<name>/prereg.md`, an additive runner option that checks the lock exactly as it "
  "checks E-NN hashes) and refuses a changed frozen entry. The lint reports, it does not restrict: no safety guard is "
  "used (owner decision 2026-12-03). Research experiments never touch product code. A scripted non-LLM session driver "
  "in tests/r6/operator/driver/ performs these steps for the tests and for E53. A project skill r6-new-experiment "
  "walks a session through scaffold, edit, freeze, plan and run",
  ["governance.r6_studio_client_catalog", "governance.r6_studio_client_schema", "governance.r6_experiment_scaffold",
   "governance.r6_experiment_freeze", "governance.r6_experiment_script_lint", "cli.r6_studio_client_smoke"],
  "studio_api.py equals a fresh generation from the catalog; every catalogued command has a typed wrapper; an "
  "unknown command and a schema-invalid argument are rejected with the field named before any process starts; every "
  "client call appears in the transcript and a fixture script's call list replays identically through R6-185; "
  "new-experiment output validates against the 16-field form; freeze refuses a missing field, a non-offline cost and a "
  "wrong fixture hash, records every planted lint finding in the lock, and a changed prereg.md, run.py or fixtures.json "
  "after freeze is refused by the runner; the driver completes scaffold, freeze and run on the mock provider; tests "
  "named here pass",
  ["docs/round6/operator/studio-client.md", "cli.r6_studio_client_smoke transcript"],
  "Behaviour: a research session writes its own experiment scripts and MGL test songs in Python and reaches the studio "
  "through typed, recorded calls (C20-R2, C20-R4), and every research-authored experiment is a complete, "
  "preregistered procedure frozen by hash before it runs (C20-R3). Basis: " + NOS + " (preregistration: plan fixed "
  "before data); " + SAN + " (record every step); " + YANG + " (a small, documented agent interface).",
  "A client call is not recorded, an uncatalogued command reaches a process, a frozen entry runs after an edit, a "
  "planted lint hazard is not recorded in the lock, or the scaffold produces an entry missing a field.",
  "R6-062 catalog at the frozen revision; R6-004 fixtures; R6-032 mock scripts; constructed scaffold fixtures and "
  "planted lint-hazard scripts.",
  [("Why Python and not only the CLI?", "The research agent writes analysis code; a typed client gives it the studio "
    "commands as functions with one recording point and one transcript. The CLI stays the product surface; the client "
    "calls it."),
   ("Where do research experiments live?", "docs/lab/experiments/<name>/ in the research worktree (prereg.md, run.py, "
    "fixtures.json, results/); scratch output under out/; never under src/, include/ or tests/."),
   ("Relation to docs/round6/experiments-r6.md?", "Same 16-field form; Round 6 entries stay in that file, research "
    "entries stay in their folders and are named RX-<name> in transcripts."),
   ("Can a frozen entry change?", "Only as a new entry with a new name; the lock stays and the deviation is logged. "
    "The runner's lock check is preregistration integrity, not a guard: the session may edit any file, but an edited "
    "frozen entry no longer runs as that entry."),
   ("Is the lint a gate?", "No. It records reproducibility findings in the lock; whether a result counts is decided by "
    "agent-free replay (R6-185) and the operator evidence acceptance check."),
   NOSPEND_Q,
   NOAGENT_Q],
  "Stdlib client, generated typed API, scaffold templates and AST lint; the client imports the wrapper's "
  "command-template and transcript modules. " + PYONLY)

F(197, "Desktop-app operator walkthrough", "AC", [R + "187", R + "196"], "T30", "research-only",
  "offline", ["C20-R3", "C10-R1"], [],
  ["docs/round6/operator/desktop-app.md", "tests/r6/operator/walkthrough/"],
  "Write docs/round6/operator/desktop-app.md for the research lead, desktop app first and terminal equivalent beside "
  "each step: open the research worktree (for example .claude/worktrees/research-paper) as a Code-tab session, or start "
  "`claude` in that folder; nothing is installed and no .claude/ settings file is touched (no safety guard is used, "
  "owner decision 2026-12-03; the app's ordinary permission prompts apply); invoke the r6-* skills (r6-new-experiment, "
  "r6-plan-experiment, r6-run-experiment, r6-replay-verify); the cycle scaffold -> edit -> freeze -> plan -> run -> "
  "verify -> replay -> report; where transcripts (out/r6-operator/<session>/), locks and results "
  "(docs/lab/experiments/<name>/results/) land; how to read a replay mismatch and a freeze lint finding; and when a "
  "result counts as evidence (operator evidence acceptance). Add a docs test that every command in the walkthrough is an existing op.py verb, "
  "catalogued studio command or skill, and that the walkthrough names no install step and no .claude/ settings edit",
  ["docs.r6_operator_desktop_walkthrough", "docs.r6_operator_walkthrough_no_settings"],
  "Every walkthrough command exists in op-cli.md, the R6-062 catalog or .claude/skills/; the doc names both the "
  "desktop-app and terminal form of each step; it contains no install step and no .claude/ settings edit; tests named "
  "here pass",
  ["docs/round6/operator/desktop-app.md"],
  "Behaviour: the owner's desktop-app research session can start working without command-line flags, installs or "
  "shared configuration, and the walkthrough is a checked procedure (C20-R3) that adds no outbound connection "
  "(C10-R1). Basis: " + PIN + " (complete, runnable procedures).",
  "A walkthrough command does not exist, or the walkthrough asks for an install step or a .claude/ settings change.",
  "The walkthrough itself; op-cli.md; R6-062 catalog; .claude/skills/r6-*.",
  [("Desktop app or CLI?", "Desktop app (Code tab) first, as the owner works; every step has the terminal form beside "
    "it."),
   ("Does the walkthrough need a live session to test?", "No; the docs test parses the commands and checks them against "
    "the op.py verb table, the catalog and the skill list."),
   ("Engineering sessions?", "Unaffected: nothing is installed in any worktree."),
   ("Who reads it?", "The research lead and its Claude Code session; plain English, short sentences.")],
  "Architecture: docs/round6/operator/desktop-app.md walks through the scaffold, freeze, plan, run, verify, replay "
  "and report cycle in the desktop app with the terminal equivalent beside each step; a `python -I` docs test "
  "under tests/r6/operator/walkthrough/ checks every command against the op.py verb table and the catalog. Qt-free "
  "boundary: docs only, no C++ or CMake, and no .claude/ settings file is created or changed (owner decision: no "
  "safety guard). Tests: docs.r6_operator_desktop_walkthrough and docs.r6_operator_walkthrough_no_settings.")

# ---------------------------------------------------------------- experiments
X(53, "Replay identity census of research-authored experiment scripts",
  "When experiments are written as Python scripts against the studio client (as a research session writes them), do "
  "the recorded client calls, replayed with no agent and no script, reproduce every non-volatile studio result; does "
  "agent-free re-execution of the frozen script reproduce its result file; and do the freeze lint and the replay "
  "together catch every planted reproducibility hazard?",
  ["C20-R1", "C20-R4", "C20-R3"], ["R6-193"],
  "Inputs: the frozen script set written by the R6-196 scripted non-LLM session driver (templates x studio cookbook "
  "families x 24 R6-004 songs, deduplicated by content hash) and planted hazard scripts. Arms: (1) script run under the "
  "runner with every client call recorded; (2) agent-free, script-free replay of the recorded call list on "
  "a fresh scratch copy (R6-185); (3) agent-free re-execution of the frozen script on a fresh scratch copy. Baseline: "
  "arm 2 run twice (same-build replay repeat). Positive controls: planted hazard scripts (unseeded random, wall clock, "
  "unrecorded file read, subprocess or socket import, hash-order-dependent output, post-processing after the last "
  "recorded call), each of which must be flagged by the freeze-time reproducibility lint or reported as a mismatch. Ablation: replay without "
  "the volatile-field filter (counts the differences the frozen list removes, each listed). A run from a live "
  "desktop-app research session is an optional extension (not part of pass; needs a new owner cap).",
  "Every distinct script in the frozen set and every recorded call (census; distinct scripts and calls reported, "
  "repeats not counted). " + CENSUS,
  "Per-call identity rate (exit code, stdout sha256, output file sha256, revision content hash) arm 1 vs arm 2.",
  "Result-file identity arm 1 vs arm 3; hazard scripts caught (expected all), split into caught by lint and caught by "
  "replay; calls made but not recorded (expected 0); transcript chain verification rate (expected 100%); "
  "replay-repeat identity; fields removed by the volatile filter, by name.",
  CENSUS + " Mismatches are classified by script family, call command group and first differing field.",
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

X(55, "CLI-vs-MCP route parity census",
  "Do the `midigenesis_ws studio` CLI and the midigenesis_ws_mcp studio route give identical canonical results, "
  "revision content hashes and error classes for every catalogued studio command on frozen fixtures, and do recorded "
  "transcripts replay identically across routes?",
  ["C20-R2", "C05-R1", "C10-R1"], ["R6-195"],
  "Arms: (1) CLI route; (2) MCP route (R6-188) through the stdio client (R6-189). Baseline: CLI repeat in a fresh "
  "process. Cases per command: catalog example, schema-invalid inputs, refusal cases (locked unit, stale base, consent "
  "absent, budget exhausted) and seeds where the command takes one; provider-class commands with mock (R6-032) and "
  "replay arms only; the replay arm is gated on the E33 replay census (R6-112, a predecessor of R6-195) and reads only the existing dataset of frozen "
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
