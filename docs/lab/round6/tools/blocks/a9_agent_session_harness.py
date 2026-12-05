"""Round 6 block A9: agent-session experiment harness (R6-181, R6-182, R6-184, R6-185, R6-187, R6-196, R6-197; no
experiment entries).

Owner request (2026-12-03): a Claude Code session scripts and executes the Round 6 experiments through the studio CLI.
Owner clarification (2026-12-03): the primary operator is the owner's research-lead session in the Claude desktop app
(Code tab), working in its own worktree (for example .claude/worktrees/research-paper) and writing its own experiment
scripts and MGL test songs against the new studio CLI; a terminal `claude` session in the same worktree works the same
way. Nothing in this block needs a command-line flag at session start, because the desktop app cannot pass one.
Owner decision (2026-12-03): the desktop-app session needs no safety guard. No hook, settings entry, marker file or
command-refusing policy profile is installed; the session works under the desktop app's ordinary permission prompts,
and nothing is written into .claude/ settings. Former guard features R6-186 (hook and install), R6-191 (out-of-policy
corpus) and R6-194 (E54 refusal census) are removed; their ids stay unused.
Rework 2026-12-03 (lead decision D4, T30): the block keeps the guide, the op.py convenience wrapper, the hash-chained
transcript, agent-free replay, the project skills, the Python studio client and the walkthrough. Cut: the dry-run
planner with plan-hash binding (former R6-183), the headless MCP route and route-neutral client (former R6-188,
R6-189), the operator evidence acceptance check (former R6-190), the pinned environment (former R6-192), the replay
census E53 (former R6-193) and the CLI-vs-MCP parity census E55 (former R6-195). Replay identity of authored scripts
and client-vs-CLI parity are now acceptance tests of R6-196; the agent-free pipeline (R6-076) stays the source of record.
This block designs the layer that makes such a session's results reproducible and auditable without restricting it.
It builds on, and does not duplicate:
  R6-061..R6-075 (block A0): the `midigenesis_ws studio` command family, its catalog (R6-062), provider/consent/budget
    commands (R6-063), script mode with transcript and `studio replay` (R6-070);
  R6-076..R6-090 (block A1): the unattended pipeline `scripts/experiments/evidence.py` with its registry (R6-076), the
    hashed evidence bundle (R6-079) and the evidence release (R6-090);
  R6-002 runner `scripts/experiments/run_experiment.py`, R6-004 frozen fixtures, R6-032 mock provider.

Design in one paragraph. The session works normally: it reads and writes its worktree, writes experiment scripts, MGL
test songs, preregistration drafts and results write-ups under docs/lab/**, and runs `python -I` scripts, with the
desktop app's ordinary permission prompts. What makes its results count as evidence is recording, freezing and
replay, not refusal. Its scripts reach the studio through the stdlib Python studio client scripts/experiments/studio.py
(R6-196), which records every studio call (command id, arguments digest, exit code, envelope and revision hashes) into
a hash-chained transcript (R6-184); `python -I scripts/experiments/studio.py op <verb>` (R6-182) is a convenience entry point
for the same steps (plan, run, replay, verify, new-experiment, freeze). `op.py plan` prints the R6-002 runner dry-run command
list before a run; experiments are scaffolded (`op.py new-experiment`) and frozen by hash
(`op.py freeze`), after which the R6-002 runner refuses a changed frozen entry (preregistration integrity); an
agent-free replay re-executes the recorded calls and must reproduce every non-volatile hash (R6-185), and only a fully
identical replay that also equals the agent-free pipeline result lets an operator trail be cited, so no result depends
on the agent's judgement. A short written operator
guide (R6-181) says what a research session should do; nothing enforces it. Project skills under .claude/skills/r6-*
are the runbooks; docs/lab/engineering/rounds/round6/operator/desktop-app.md (R6-197) is the walkthrough.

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
from r6_features import F, PH, THEMES, R, FIX, ENTRY_FIELD_LABELS, ENTRY_FORM

ENTRY_FIELDS_TEXT = "; ".join(l[0].lower() + l[1:] for l in ENTRY_FIELD_LABELS).replace("R6-127 ids", "validated method ids")
from r6_themes import th, OFF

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
PIN = "Pineau et al. 2021, arXiv:2003.12206"
OPERATOR = "`python -I scripts/experiments/studio.py op`"
VOLATILE = ("start and end UTC, durations, host name, absolute paths, process ids and executable sha256 of build "
            "trees; a frozen list in scripts/experiments/studio_volatile.json, which the evidence bundle reuses)")
PYONLY = ("Python 3 standard library only, run with `python -I`; no C++ or CMake change except the ctest registration "
          "inside the feature's own tests/r6/operator/ directory; mg_core (src/core, midi, theory, generators, analysis, "
          "evolution, export) is untouched and stays Qt-free; the operator scripts call the product only as child "
          "processes (the R6-002 runner, the agent-free pipeline script and `midigenesis_ws studio`), never by "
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
             "no verb that records consent, raises a budget or opens a non-loopback connection, and an operator trail is "
             "cited only when every recorded provider call used a mock or replay arm. The session itself is not "
             "restricted; the project's offline rules apply to it as to any session. A paid or live-local operator "
             "run is an optional extension (not part of pass; needs a new owner cap).")

th("T30", "C20-R1, C20-R2, C20-R3, C20-R4, C10-R1, C12-R3, C05-R1, C19-R1",
   "A research-lead Claude Code session (desktop app Code tab first, terminal CLI equivalent) can write its own "
   "experiment scripts and MGL test songs and execute them against the studio through a recording client without its "
   "judgement entering the evidence: the recorded studio-client calls of each agent-authored script, replayed with no "
   "agent and no script, reproduce every non-volatile result hash, and the client gives the same envelopes as the "
   "studio CLI called directly (acceptance tests of R6-185 and R6-196, no experiment entry). The session is not "
   "restricted by a guard (owner decision 2026-12-03); evidence trust comes from recording, freezing and agent-free "
   "replay, and the agent-free pipeline (R6-076) stays the source of record.",
   "Any replay mismatch on a non-volatile field for a script that passed the freeze lint, any planted hazard script "
   "that passes both lint and replay, any studio call made through the client that is missing from the transcript, or "
   "any client-vs-CLI difference in an envelope, revision content hash or error class.",
   "Script-driven run vs agent-free replay of its recorded client calls vs agent-free re-execution of the frozen script; "
   "same-build replay repeat; planted hazard scripts as positive controls; direct CLI call as the parity baseline.",
   OFF,
   "The owner runs the Round 6 experiments from a Claude desktop app session whose research agent writes scripts and "
   "experiments for the studio through the new studio CLI. The session is not restricted, so the evidence must not rest "
   "on what it did between steps: preregistration by hash (" + NOS + ") fixes each experiment before data, a "
   "hash-chained transcript (" + SK + ") records every studio call, record and replay (" + CHEN + ") make the agent "
   "removable from the evidence chain, and a narrow, documented client interface (" + YANG + ") keeps those calls few "
   "and checkable.",
   "These are verification checks (by_construction), reported in the method section and never counted as claim "
   "support: research-session experiments were frozen before running and their recorded studio calls replayed without "
   "the agent to identical hashes. Contrary: mismatching scripts are named, results from those sessions are rerun by "
   "the agent-free pipeline (R6-076) before use.")

# ---------------------------------------------------------------- AC agent-session harness
F(181, "Operator guide for research sessions (written contract, no enforcement)", "AC",
  [R + "001", R + "002", R + "032", R + "061", R + "062"], "T30", "research-only",
  "offline", ["C20-R3", "C20-R4"], [],
  ["docs/lab/engineering/rounds/round6/operator/operator-contract.md", "tests/r6/operator/guide/"],
  "Write a short operator guide for a research Claude Code session (" + DESKTOP + "): what it should do so its results "
  "can count as evidence. Work offline with the mock (R6-032) and replay providers only; write experiment scripts, MGL "
  "test songs, preregistration drafts and results write-ups under docs/lab/** of its own worktree; reach the studio from "
  "scripts through scripts/experiments/studio.py (R6-196) so every call is recorded, or through " + OPERATOR + "; "
  "scaffold with `op.py new-experiment`, fill all " + str(len(ENTRY_FIELD_LABELS)) + " fields, freeze with `op.py freeze` before the first run and never "
  "edit a frozen entry (a change is a new entry); show the dry-run plan (`op.py plan`) before running; after a run verify the "
  "transcript chain, replay it agent-free (R6-185) and report hashes and outcomes as the runner wrote them; stop and "
  "report on any exit code outside the plan's expected set or any replay mismatch, never retry with changed "
  "arguments; leave product code, tests and frozen Round 6 entries to the engineering session. " + NOGUARD + " The "
  "guide is advice and a checklist, not a policy: nothing reads it at run time. A docs test checks that every command "
  "the guide names exists (op.py verbs, catalogued studio commands, skill names)",
  ["docs.r6_operator_guide_commands"],
  "The guide covers offline providers, recording through the client, freeze before run, plan, replay and the stop "
  "rule; every op.py verb, studio command and skill it names exists in op-cli.md, the R6-062 catalog and "
  ".claude/skills/; it states that no guard is used; tests named here pass",
  ["docs/lab/engineering/rounds/round6/operator/operator-contract.md"],
  "Behaviour: a research session has one short, written procedure for producing recorded, frozen, replayable results "
  "(C20-R3), and the steps that make results trustworthy are named in one place (C20-R4). Basis: " + PIN + " "
  "(complete, runnable procedures); " + SAN + " (record every step).",
  "The guide names a command, verb or skill that does not exist, or omits freeze-before-run or replay.",
  "The R6-062 catalog and the op.py verb list at the frozen revision.",
  [("Is the guide enforced?", "No. " + NOGUARD + " An operator trail is cited only when its transcript chain "
    "verifies, its entry was frozen, its agent-free replay (R6-185) is identical and its result equals the agent-free "
    "pipeline result; that checks outcomes, not behaviour, and the pipeline stays the source of record."),
   ("May the research session commit?", "Yes, its own docs/lab/** files on its own branch with ordinary git and the "
    "app's normal prompts. Product-side results under docs/lab/engineering/rounds/round6/results/ are committed by the engineering lead after "
    "replay and pipeline comparison."),
   ("Studio write commands?", "Run them against the scratch copy of the fixture project the plan names "
    "(`--project out/r6-operator/<session>/proj`), never the repo's fixtures, so replay can recreate the state."),
   NOSPEND_Q],
  "Architecture: a Markdown guide (docs/lab/engineering/rounds/round6/operator/operator-contract.md) plus a `python -I` docs test under "
  "tests/r6/operator/guide/ that reads the R6-062 `studio --help --json` catalog and the op.py verb table and "
  "checks every command the guide names exists. Qt-free boundary: no C++ or CMake, no .claude/ settings change, "
  "nothing enforced. Tests: docs.r6_operator_guide_commands fails on a guide command missing from the catalog or "
  "the verb table.")

F(182, "Operator wrapper: convenience entry point for recorded runs", "AC",
  [R + "181", R + "002", R + "061", R + "062"], "T30",
  "build", "offline", ["C20-R4", "C20-R2", "C12-R3"], [],
  ["scripts/experiments/studio.py", "scripts/experiments/studio.py", "docs/lab/engineering/rounds/round6/operator/op-cli.md",
   "tests/r6/operator/wrapper/"],
  OPERATOR + " with verbs `plan`, `run`, `status`, `replay`, `verify` and `report` (every child process it starts gets the Qt bin folder prepended to PATH as preamble P5 describes, so midigenesis_ws never fails to start for a missing Qt DLL; later features add verbs to the "
  "same table: `new-experiment`/`freeze`; `plan` prints the R6-002 runner's dry-run command list for the entry (`run_experiment.py --dry-run`), with "
  "the argv, expected exit codes and pinned binaries per step, and stores its sha256 in the transcript header), JSON on stdout, diagnostics on stderr and no exit "
  "codes of its own (review finding N22): op.py uses only the R6-061 table, mapped as follows: 0 ok, including every "
  "completed check whose verdict is negative, which travels in `result.outcome` (`step_unexpected_exit` when a step's "
  "exit code is outside the plan's expected set, `replay_mismatch`, `chain_broken`); 2 usage (unknown verb, flag or "
  "request template); 3 io; 5 validation (schema-invalid argument, field named in the diagnostic); 7 refused/stale "
  "(replay on a different build without `--cross-build`); 1 internal error for a bug in "
  "op.py itself. It is a convenience entry "
  "point, not a capability gate: it runs the R6-002 runner, the agent-free pipeline script (scripts/experiments/evidence.py, once it exists) and `midigenesis_ws studio` commands "
  "from a table of argv templates so that the transcript and replay know "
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
  ["docs/lab/engineering/rounds/round6/operator/op-cli.md", "cli.r6_operator_wrapper_smoke transcript"],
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
   ("Where do outputs go?", "out/r6-operator/<session>/ (gitignored); results copied into docs/lab/engineering/rounds/round6/results/E-NN/ "
    "only by the runner itself, as in the agent-free pipeline."),
   ("Unknown verbs or extra flags?", "Exit 2 (usage), or 5 (validation) for a schema-invalid argument; never "
    "ignored."),
   ("Own exit codes?", "None: the earlier tool-local codes 20-24 are replaced by the R6-061 table (2, 5, 7) and by "
    "`result.outcome` values for negative verdicts, so a shell script reads one table across the studio CLI and the "
    "operator wrapper."),
   NOSPEND_Q],
  "Stdlib Python script plus a command-template module checked against the R6-062 catalog. " + PYONLY)

F(184, "Operator transcript as hash-chained evidence", "AC", [R + "182", R + "070"], "T30", "build", "offline",
  ["C20-R4", "C19-R1"], [],
  ["scripts/experiments/studio.py", "docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json",
   "tests/r6/operator/transcript/"],
  "Every `op.py` invocation appends to the session transcript out/r6-operator/<session>/transcript.jsonl "
  "(`mg.r6.operator.transcript/1`): a header with session id, operator-guide hash, plan hash, hashes of the r6-* skill files in use, "
  "wrapper version and the build identity (source commit, preset, compiler full version; the binary sha256 is "
  "recorded as information only, because MSVC binaries embed paths and link timestamps); per step the command template id, argv, environment digest, exit code, "
  "stdout and stderr sha256 and byte counts, output file paths relative to scratch with sha256, studio envelope "
  "`revision` and `content_hash`, runner result hash, and requests the wrapper or client rejected (unknown or schema-invalid) with their diagnostic code; each record "
  "carries the sha256 of the previous record (hash chain) and the final record the chain head; no model text, prompt, "
  "chat content or credentials are recorded; `op.py verify --chain` checks the chain",
  ["governance.r6_operator_transcript_schema", "governance.r6_operator_transcript_chain",
   "governance.r6_operator_transcript_redaction"],
  "Transcripts validate against the schema; deleting, reordering or editing any record breaks verification at that "
  "record; a planted secret-like string in an argument is rejected by the wrapper before recording (redaction, not "
  "access control), and the transcript contains no free-text field beyond the fixed diagnostic codes; tests named here pass",
  ["docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json", "chain-tamper test log"],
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

F(185, "Deterministic agent-free operator replay", "AC", [R + "184", R + "070"], "T30", "build", "offline",
  ["C20-R1", "C20-R4", "C20-R3"], [],
  ["scripts/experiments/studio.py", "docs/lab/engineering/rounds/round6/operator/replay.md", "tests/r6/operator/replay/"],
  "`python -I scripts/experiments/studio.py replay <transcript.jsonl> --fresh <dir>` (also `op.py replay`) verifies the "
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
  ["docs/lab/engineering/rounds/round6/operator/replay.md", "cli.r6_operator_replay report"],
  "Behaviour: the agent is removable from the evidence chain, because the recorded command list alone reproduces every "
  "non-volatile result (C20-R1, C20-R4) and a mismatch is reported, not hidden (C20-R3). Basis: " + CHEN + "; " + RR +
  " (record and replay for re-execution); " + CP + " (repeatability is shown by re-running).",
  "Replay of an unmodified transcript differs on a non-volatile field, or a planted nondeterministic step passes.",
  "Fixture transcripts from R6-184 tests; planted nondeterministic stub and edited fixture.",
  [("What may differ?", "Only the frozen volatile list in scripts/experiments/studio_volatile.json (later reused by the evidence bundle); anything else is a mismatch."),
   ("Different build?", "Replay compares the build identity in the header (source commit, preset, compiler full "
    "version, as for the R6-230 evidence build; never the binary sha256, which is informational) and refuses (exit 7, "
    "diagnostic `replay.build_mismatch`) on a different build unless `--cross-build` is given, which labels the report "
    "cross-build and never counts as identity evidence."),
   ("Rejected requests?", "Replayed as rejections: the replay checks the same request is rejected with the same "
    "diagnostic code."),
   NOAGENT_Q],
  "Stdlib replay engine sharing the command-template and transcript modules. " + PYONLY)

F(187, "Project Claude Code skills: experiment-family runbooks", "AC",
  [R + "076", R + "182", R + "185"], "T30", "build", "offline", ["C20-R3", "C20-R4"], [],
  [".claude/skills/r6-run-experiment/SKILL.md", ".claude/skills/r6-run-experiment/families/",
   ".claude/skills/r6-plan-experiment/SKILL.md", ".claude/skills/r6-replay-verify/SKILL.md",
   "tests/r6/operator/skills/"],
  "Three project skills beside the existing speckit-* skills, invoked the same way from " + DESKTOP + ": "
  "r6-plan-experiment (run `op.py plan`, show the table, "
  "stop), r6-run-experiment (plan, run, verify the chain, replay, report hashes; stop rules from the "
  "operator guide, R6-181) and r6-replay-verify (replay a transcript with no further action). r6-run-experiment carries one runbook "
  "per experiment family of the R6-076 registry under families/ (for example recorded LLM plans, pipeline and "
  "provenance, production and album, tool safety, metamorphic validity, critique; the family list is read from the "
  "registry at run time, never a fixed range of entry ids), each naming the entries, the plan command, expected exit codes and what to report. Frontmatter: name and "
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

F(196, "Python studio client and experiment scaffold for research sessions", "AC",
  [R + "002", R + "004", R + "032", R + "061", R + "062", R + "070", R + "072", R + "182", R + "184", R + "185"],
  "T30", "build", "offline", ["C20-R3", "C20-R4", "C20-R2"], [],
  ["scripts/experiments/studio.py", "scripts/experiments/studio.py", "scripts/experiments/run_experiment.py", "scripts/experiments/studio.py",
   "scripts/experiments/studio.py", "scripts/experiments/studio_templates/", "docs/lab/engineering/rounds/round6/operator/studio-client.md",
   ".claude/skills/r6-new-experiment/SKILL.md", "tests/r6/operator/client/", "tests/r6/operator/scaffold/",
   "tests/r6/operator/driver/"],
  "A stdlib-only client the research session's own scripts import (run with `python -I`; the template inserts the "
  "repository's scripts/experiments directory into sys.path explicitly because -I drops the script directory): "
  "scripts/experiments/studio.py opens a session through the wrapper's command-template module in-process (same "
  "templates, transcript and diagnostic codes as op.py), loads the R6-062 catalog from `midigenesis_ws studio --help "
  "--json` and validates every request against its closed schema so a mistake fails early with the field named; "
  "scripts/experiments/studio.py holds typed wrappers (one function per catalogued R6-061 studio command, dataclass results "
  "over the `mg.studio.cli/1` envelope, StudioError carrying exit code and diagnostic code) generated from the catalog "
  "and checked against it; provider arguments accept `mock:` and `replay:` (operator evidence is offline); every call "
  "(command id, arguments digest, exit code, envelope sha256, revision content hash) is appended to the operator "
  "transcript, so R6-185 replay can re-execute the call list with no script. `op.py new-experiment <name>` scaffolds "
  "docs/lab/experiments/<name>/ in the calling worktree: prereg.md as a draft entry with all " + str(len(ENTRY_FIELD_LABELS)) + " fields of "
  "docs/lab/round6/experiments-r6.md (" + ENTRY_FIELDS_TEXT + "), run.py from a template that uses the client, fixtures.json (fixture paths and sha256, R6-004 sets or new "
  "MGL test songs under the experiment folder) and results/. `op.py freeze <name>` refuses unless every field is "
  "filled, cost class is offline and fixture hashes match (preregistration integrity), runs the reproducibility lint "
  "(scripts/experiments/studio.py, an AST scan of run.py and its local imports for unseeded random, wall-clock "
  "reads, file reads not listed in fixtures.json, subprocess or socket use that would bypass the recorded client, and "
  "hash-order-dependent output) and records its findings without refusing, then writes prereg.lock.json with the "
  "sha256 of prereg.md, run.py and fixtures.json and the lint findings; the R6-002 runner then executes it "
  "(`--entry docs/lab/experiments/<name>/prereg.md`, an additive runner option that checks the lock exactly as it "
  "checks E-NN hashes) and refuses a changed frozen entry. The lint reports, it does not restrict: no safety guard is "
  "used (owner decision 2026-12-03). Research experiments never touch product code. A scripted non-LLM session driver "
  "in tests/r6/operator/driver/ performs these steps for the tests. A project skill r6-new-experiment walks a session "
  "through scaffold, edit, freeze, plan and run. Two acceptance tests replace the cut experiment entries E53 and E55 "
  "(lead decision D4, no experiment entry): cli.r6_operator_authored_replay runs the driver-authored script set "
  "(templates x studio cookbook families x 24 R6-004 songs, deduplicated by content hash) plus planted hazard "
  "scripts (unseeded random, wall clock, unrecorded file read, subprocess or socket import, hash-order-dependent "
  "output, post-processing after the last recorded call), replays each recorded call list agent-free and script-free "
  "on a fresh scratch copy (R6-185) and re-executes each frozen script; cli.r6_studio_client_cli_parity calls every "
  "catalogued studio command with its catalog example and its refusal cases (locked unit, stale base, consent absent, "
  "budget exhausted, schema-invalid input) once through the client and once as a direct `midigenesis_ws studio` call "
  "and compares envelopes, revision content hashes and error classes",
  ["governance.r6_studio_client_catalog", "governance.r6_studio_client_schema", "governance.r6_experiment_scaffold",
   "governance.r6_experiment_freeze", "governance.r6_experiment_script_lint", "cli.r6_studio_client_smoke",
   "cli.r6_operator_authored_replay", "cli.r6_studio_client_cli_parity"],
  "studio_api.py equals a fresh generation from the catalog; every catalogued command has a typed wrapper; an "
  "unknown command and a schema-invalid argument are rejected with the field named before any process starts; every "
  "client call appears in the transcript and a fixture script's call list replays identically through R6-185; "
  "new-experiment output validates against the " + ENTRY_FORM + " form; freeze refuses a missing field, a non-offline cost and a "
  "wrong fixture hash, records every planted lint finding in the lock, and a changed prereg.md, run.py or fixtures.json "
  "after freeze is refused by the runner; the driver completes scaffold, freeze and run on the mock provider; "
  "cli.r6_operator_authored_replay gives 100% per-call identity (exit code, stdout sha256, output file sha256, revision "
  "content hash) for every lint-clean non-hazard script, identical result files on re-execution, 0 unrecorded calls, "
  "and flags every planted hazard by the lint or as a mismatch; cli.r6_studio_client_cli_parity gives 100% identical "
  "envelopes, revision hashes and error classes; these are verification checks (by_construction), never claim "
  "support; tests named here pass",
  ["docs/lab/engineering/rounds/round6/operator/studio-client.md", "cli.r6_studio_client_smoke transcript"],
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
   ("Relation to docs/lab/round6/experiments-r6.md?", "Same " + ENTRY_FORM + " form; Round 6 entries stay in that file, research "
    "entries stay in their folders and are named RX-<name> in transcripts."),
   ("Can a frozen entry change?", "Only as a new entry with a new name; the lock stays and the deviation is logged. "
    "The runner's lock check is preregistration integrity, not a guard: the session may edit any file, but an edited "
    "frozen entry no longer runs as that entry."),
   ("Is the lint a gate?", "No. It records reproducibility findings in the lock; whether a result counts is decided by "
    "agent-free replay (R6-185) and the comparison with the agent-free pipeline result."),
   NOSPEND_Q,
   NOAGENT_Q],
  "Stdlib client, generated typed API, scaffold templates and AST lint; the client imports the wrapper's "
  "command-template and transcript modules. " + PYONLY)

F(197, "Desktop-app operator walkthrough", "AC", [R + "187", R + "196"], "T30", "research-only",
  "offline", ["C20-R3", "C10-R1"], [],
  ["docs/lab/engineering/rounds/round6/operator/desktop-app.md", "tests/r6/operator/walkthrough/"],
  "Write docs/lab/engineering/rounds/round6/operator/desktop-app.md for the research lead, desktop app first and terminal equivalent beside "
  "each step: open the research worktree (for example .claude/worktrees/research-paper) as a Code-tab session, or start "
  "`claude` in that folder; nothing is installed and no .claude/ settings file is touched (no safety guard is used, "
  "owner decision 2026-12-03; the app's ordinary permission prompts apply); invoke the r6-* skills (r6-new-experiment, "
  "r6-plan-experiment, r6-run-experiment, r6-replay-verify); the cycle scaffold -> edit -> freeze -> plan -> run -> "
  "verify -> replay -> report; where transcripts (out/r6-operator/<session>/), locks and results "
  "(docs/lab/experiments/<name>/results/) land; how to read a replay mismatch and a freeze lint finding; and when a "
  "result can be cited (identical agent-free replay and equality with the agent-free pipeline result). Add a docs test that every command in the walkthrough is an existing op.py verb, "
  "catalogued studio command or skill, and that the walkthrough names no install step and no .claude/ settings edit",
  ["docs.r6_operator_desktop_walkthrough", "docs.r6_operator_walkthrough_no_settings"],
  "Every walkthrough command exists in op-cli.md, the R6-062 catalog or .claude/skills/; the doc names both the "
  "desktop-app and terminal form of each step; it contains no install step and no .claude/ settings edit; tests named "
  "here pass",
  ["docs/lab/engineering/rounds/round6/operator/desktop-app.md"],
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
  "Architecture: docs/lab/engineering/rounds/round6/operator/desktop-app.md walks through the scaffold, freeze, plan, run, verify, replay "
  "and report cycle in the desktop app with the terminal equivalent beside each step; a `python -I` docs test "
  "under tests/r6/operator/walkthrough/ checks every command against the op.py verb table and the catalog. Qt-free "
  "boundary: docs only, no C++ or CMake, and no .claude/ settings file is created or changed (owner decision: no "
  "safety guard). Tests: docs.r6_operator_desktop_walkthrough and docs.r6_operator_walkthrough_no_settings.")


# ---------------------------------------------------------------- E39 predecessors (review 3, R6-128)
# a9 is the last block build_proposal.py loads (filename order), so every entry of every block exists here. E39 (R6-128)
# runs over the final confirmatory primaries: it depends on the experiment feature of every entry that names a
# claim-reason family. Computed here, deterministically, so the edge list never drifts from the tables; a central
# finalize step in build_proposal.py may replace this hook.
def _e39_preds():
    from r6_features import FEATURES
    from r6_experiments import E
    fams = {x["id"] for x in E if x.get("family")}
    by = {f["n"]: f for f in FEATURES}
    if 128 not in by:
        return
    want = set(by[128]["preds"])
    for f in FEATURES:
        if f["n"] != 128 and f["kind"] == "experiment" and not f.get("optional") and fams & set(f["experiments"]):
            want.add(R + "%03d" % f["n"])
    by[128]["preds"] = sorted(want)


_e39_preds()
