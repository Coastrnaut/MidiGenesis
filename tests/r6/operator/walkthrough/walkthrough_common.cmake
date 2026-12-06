# MG-814 (R6-197): helpers shared by the desktop-app walkthrough checks (`cmake -P`). Inputs: PYTHON, REPO, WORK, DOC
# (the walkthrough, default docs/lab/engineering/rounds/round6/operator/desktop-app.md); WS (midigenesis_ws, empty when
# the target is not built). One embedded Python script (run with `python -I`; it imports
# scripts/experiments/studio.py for the wrapper verbs, their options and the studio request checks) reads the
# walkthrough and prints one `error: <rule>: <where>: <text>` line per finding, then a JSON summary line. Each check
# runs it on the walkthrough and on planted copies under WORK, whose defects must be reported. Offline, 0 USD.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/../wrapper/op_common.cmake")
foreach(v PYTHON REPO WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "walkthrough check: -D${v} is required")
    endif()
endforeach()
if(NOT DOC)
    set(DOC "${REPO}/docs/lab/engineering/rounds/round6/operator/desktop-app.md")
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/empty.txt" "")

file(WRITE "${WORK}/walkthrough_check.py" [=[
"""MG-814 walkthrough checks. argv: mode (desktop|settings), walkthrough, repo, [catalog.json or -]."""
import json, os, re, shlex, sys
from pathlib import Path
sys.path.insert(0, os.environ["MG_EXPERIMENTS"])
import studio

mode, doc, repo = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
catalog_path = (sys.argv[4:] + ["-"])[0]
catalog = json.loads(Path(catalog_path).read_text(encoding="utf-8")) if catalog_path != "-" else None
lines = doc.read_text(encoding="utf-8").splitlines()
SAMPLES = {"<worktree>": ".claude/worktrees/research-paper", "<name>": "demo", "<session>": "e01-run",
           "<entry>": "E01", "<bin>": "build/bin", "<fresh>": "build/fresh"}
WRAPPER = ["python", "-I", "scripts/experiments/studio.py", "op"]
RUNNER = ["python", "-I", "scripts/experiments/run_experiment.py"]
SECTIONS = ["Where things land", "Reading a replay mismatch", "Reading a freeze lint finding",
            "When a result can be cited"]
findings, notes = [], []


def find(rule, where, text):
    findings.append(rule)
    print(f"error: {rule}: {where}: {text}")


if mode == "desktop":
    steps, step, commands, skills = [], None, 0, 0
    fence = None
    for n, raw in enumerate(lines, 1):
        s = raw.strip()
        m = re.match(r"^### Step (\d+) - (.+)$", raw)
        if m:
            step = {"n": m.group(1), "line": n, "desktop": False, "terminal": False}
            steps.append(step)
        elif raw.startswith("## "):
            step = None
        if step is not None and raw.startswith("- Desktop app:") and raw[14:].strip():
            step["desktop"] = True
        if step is not None and raw.startswith("- Terminal:") and raw[11:].strip():
            step["terminal"] = True
        if s.startswith("```"):
            fence = None if fence else ("sh" if s == "```sh" else "other")
            continue
        for skill in re.findall(r"(?<![\w./-])/(r6-[a-z0-9-]+)", raw):
            skills += 1
            if not (repo / ".claude" / "skills" / skill / "SKILL.md").is_file():
                find("skill", f"line {n}", f"/{skill} is not a skill in .claude/skills/")
        if fence != "sh" or not s or s.startswith("#"):
            continue
        commands += 1
        line = s
        for k, v in SAMPLES.items():
            line = line.replace(k, v)
        toks, where = shlex.split(line), f"line {n}"
        try:
            if toks == ["claude"] or (len(toks) == 2 and toks[0] == "cd"):
                pass
            elif toks[:4] == WRAPPER and len(toks) > 4:
                verb, rest = toks[4], toks[5:]
                if verb not in studio.VERBS:
                    find("verb", where, f"unknown wrapper verb {verb}")
                elif verb == "studio":
                    if catalog is None:
                        notes.append(f"{where}: studio line not checked (midigenesis_ws not built)")
                    else:
                        opts, rest = studio.split_op_options(rest, studio.STUDIO_OPTIONS)
                        studio.studio_request(catalog, rest, opts)
                else:
                    studio.parse_options(rest, studio.VERB_OPTIONS.get(verb, studio.EXP_OPTIONS))
            elif toks[:3] == RUNNER:
                studio.parse_options(toks[3:], {"entry": "value", "bin": "value", "root": "value"})
            else:
                find("program", where, f"not a wrapper, runner, cd or claude command: {s}")
        except studio.OpError as e:
            find("option", where, f"{e.code}: {e.message}")
    for st in steps:
        if not st["desktop"]:
            find("no_desktop", f"step {st['n']} (line {st['line']})", "no '- Desktop app:' form")
        if not st["terminal"]:
            find("no_terminal", f"step {st['n']} (line {st['line']})", "no '- Terminal:' form")
    if not steps:
        find("no_steps", doc.name, "no '### Step N - <title>' headings")
    for sec in SECTIONS:
        if f"## {sec}" not in lines:
            find("section", doc.name, f"no '## {sec}' section")
    summary = f"{len(steps)} steps with both forms checked, {commands} command lines, {skills} skill calls"
else:
    NEGATION = re.compile(r"\b(no|not|nothing|never|without)\b", re.I)
    RULES = [("install", re.compile(r"\b(pip|pip3|npm|pnpm|yarn|winget|choco|scoop)\s+(install|add)\b|claude\s+mcp\s+add"
                                    r"|/plugin\s+install|(^|\s)/install\b", re.I)),
             ("settings", re.compile(r"settings(\.local)?\.json|\.claude/settings|\b(add|edit|create|install|enable)\w*"
                                     r"\s+(a\s+|the\s+)?hooks?\b", re.I)),
             ("flag", re.compile(r"--dangerously-skip-permissions|--permission-mode|--allowed-?tools", re.I))]
    for n, raw in enumerate(lines, 1):
        if NEGATION.search(raw):
            continue
        for rule, rx in RULES:
            if rx.search(raw):
                find(rule, f"line {n}", raw.strip())
    summary = f"{len(lines)} lines scanned"
for n in notes:
    print("note: " + n)
print(json.dumps({"findings": len(findings), "rules": sorted(set(findings)), "summary": summary}))
]=])

# mg_wt_run(<prefix> <mode> <doc> [catalog or -]): runs the embedded check; sets <prefix>_RULES, _N, _SUMMARY, _OUT.
function(mg_wt_run prefix mode doc)
    execute_process(COMMAND ${CMAKE_COMMAND} -E env "MG_EXPERIMENTS=${REPO}/scripts/experiments"
                            "${PYTHON}" -I "${WORK}/walkthrough_check.py" ${mode} "${doc}" "${REPO}" ${ARGN}
                    INPUT_FILE "${WORK}/empty.txt" RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err
                    TIMEOUT 300)
    string(STRIP "${out}" out)
    string(REGEX REPLACE ".*\n" "" last "${out}")
    string(JSON n ERROR_VARIABLE jerr GET "${last}" findings)
    if(NOT code EQUAL 0 OR jerr)
        message(FATAL_ERROR "walkthrough check ${mode} on ${doc} exited ${code}: ${err}\n${out}")
    endif()
    string(JSON summary GET "${last}" summary)
    string(JSON nr LENGTH "${last}" rules)
    set(rules "")
    if(nr GREATER 0)
        math(EXPR top "${nr} - 1")
        foreach(i RANGE ${top})
            string(JSON r GET "${last}" rules ${i})
            list(APPEND rules "${r}")
        endforeach()
    endif()
    set(${prefix}_RULES "${rules}" PARENT_SCOPE)
    set(${prefix}_N "${n}" PARENT_SCOPE)
    set(${prefix}_SUMMARY "${summary}" PARENT_SCOPE)
    set(${prefix}_OUT "${out}" PARENT_SCOPE)
endfunction()

# mg_wt_clean(<mode> [catalog]): the walkthrough gives no finding; sets MG_WT_SUMMARY.
function(mg_wt_clean mode)
    mg_wt_run(c ${mode} "${DOC}" ${ARGN})
    if(NOT c_N EQUAL 0)
        mg_op_fail("${c_N} findings in the walkthrough (${c_RULES}):\n${c_OUT}")
    endif()
    set(MG_WT_SUMMARY "${c_SUMMARY}" PARENT_SCOPE)
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()

# mg_wt_plant(<name> <from> <to> <mode> <rule>): a copy of the walkthrough with the first <from> replaced by <to> (an
# empty <from> appends <to>) must be reported with <rule>.
function(mg_wt_plant name from to mode rule)
    file(READ "${DOC}" text)
    if(from STREQUAL "")
        set(text "${text}${to}")
    else()
        string(FIND "${text}" "${from}" at)
        if(at LESS 0)
            message(FATAL_ERROR "planting ${name}: '${from}' not found in ${DOC}")
        endif()
        string(LENGTH "${from}" len)
        string(SUBSTRING "${text}" 0 ${at} head)
        math(EXPR tail_at "${at} + ${len}")
        string(SUBSTRING "${text}" ${tail_at} -1 tail)
        set(text "${head}${to}${tail}")
    endif()
    file(WRITE "${WORK}/planted-${name}.md" "${text}")
    mg_wt_run(p ${mode} "${WORK}/planted-${name}.md")
    if(NOT rule IN_LIST p_RULES)
        mg_op_fail("planted ${name}: rule ${rule} not reported (got: ${p_RULES})")
    endif()
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()
