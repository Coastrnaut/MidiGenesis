# MG-810 (R6-187): helpers shared by the operator skill checks (`cmake -P`). Inputs: PYTHON, REPO, WORK; WS
# (midigenesis_ws, empty when the target is not built). One embedded Python script (run with `python -I`, it imports
# scripts/experiments/studio.py for the wrapper verbs, their options and the studio request checks) reads the skill
# files .claude/skills/r6-*/**.md and prints one `error: <rule>: <where>: <text>` line per finding, then a JSON summary
# line. Each check runs it on the repository's skills and on planted copies under WORK, whose defects must be reported.
# Offline, 0 USD; writes only below WORK.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/../wrapper/op_common.cmake")
foreach(v PYTHON REPO WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "skills check: -D${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/empty.txt" "")
set(MG_SK_SKILLS "${REPO}/.claude/skills")
set(MG_SK_HAVE_WS FALSE)
if(WS AND EXISTS "${WS}")
    set(MG_SK_HAVE_WS TRUE)
    get_filename_component(BIN "${WS}" DIRECTORY)
endif()

file(WRITE "${WORK}/skills_check.py" [=[
"""MG-810 skill checks. argv: mode (lint|commands|cover), skills dir, repo, [catalog.json or -], [transcript or -]."""
import hashlib, json, os, re, shlex, sys
from pathlib import Path
sys.path.insert(0, os.environ["MG_EXPERIMENTS"])
import studio

mode, skills, repo = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
extra = sys.argv[4:] + ["-", "-"]
catalog = json.loads(Path(extra[0]).read_text(encoding="utf-8")) if extra[0] != "-" else None
transcript = Path(extra[1]) if extra[1] != "-" else None
SAMPLES = {"<bin>": "build/bin", "<session>": "e01-run", "<entry>": "E01", "<fresh>": "build/fresh",
           "<song>": "song.mgl", "<name>": "demo", "<evidence>": "build/evidence"}
# MG-961: skill lines call the executables. `mg_evidence op` takes studio.py's verbs and options (the tables MG-956
# ported; `mg_evidence --help --json` lists op as one raw command); `mg_evidence run` the prereg-form options of its
# usage. A line in the old Python form (studio.py op, run_experiment.py) is a finding.
OP = ["build/evidence/mg_evidence", "op"]
RUN = ["build/evidence/mg_evidence", "run"]
RUN_OPTIONS = {"entry": "value", "bin": "value", "root": "value", "python": "value"}
OLD_FORMS = (["python", "-I", "scripts/experiments/studio.py", "op"], ["python", "-I", "scripts/experiments/run_experiment.py"])
findings, notes = [], []
registry = json.loads((repo / "scripts/experiments/evidence_registry.json").read_text(encoding="utf-8"))["entries"]
frozen = set(json.loads((repo / "scripts/experiments/frozen.json").read_text(encoding="utf-8"))["entries"])


def find(rule, where, text):
    findings.append(rule)
    print(f"error: {rule}: {where}: {text}")


def rel(p):
    return p.relative_to(skills).as_posix()


def sh_lines(text):
    """(line number, command) of every non-comment line inside a fenced sh block."""
    out, fence = [], None
    for n, line in enumerate(text.splitlines(), 1):
        s = line.strip()
        if s.startswith("```"):
            fence = None if fence else ("sh" if s == "```sh" else "other")
        elif fence == "sh" and s and not s.startswith("#"):
            out.append((n, s))
    return out


def lf_sha(path):
    return hashlib.sha256(path.read_bytes().replace(b"\r\n", b"\n")).hexdigest()


docs = sorted(p for p in skills.glob("r6-*/**/*.md"))
if mode == "commands":
    ids, lines, studio_lines = {e["id"] for e in registry}, 0, 0
    for p in docs:
        text = p.read_text(encoding="utf-8")
        for e in sorted(set(re.findall(r"\bE\d{2,3}\b", text))):
            if e not in ids or e not in frozen:
                find("entry", rel(p), f"{e} is not in evidence_registry.json and frozen.json")
        for n, line in sh_lines(text):
            lines += 1
            for k, v in SAMPLES.items():
                line = line.replace(k, v)
            toks, where = shlex.split(line), f"{rel(p)}:{n}"
            try:
                if any(toks[:len(f)] == f for f in OLD_FORMS):
                    find("old_form", where, f"calls the Python orchestration instead of mg_evidence: {line}")
                elif toks[:2] == OP and len(toks) > 2:
                    verb, rest = toks[2], toks[3:]
                    if verb not in studio.VERBS:
                        find("verb", where, f"unknown wrapper verb {verb}")
                    elif verb == "studio":
                        studio_lines += 1
                        if catalog is None:
                            notes.append(f"{where}: studio line not checked (midigenesis_ws not built)")
                            continue
                        opts, rest = studio.split_op_options(rest, studio.STUDIO_OPTIONS)
                        studio.studio_request(catalog, rest, opts)
                    else:
                        studio.parse_options(rest, studio.VERB_OPTIONS.get(verb, studio.EXP_OPTIONS))
                elif toks[:2] == RUN:
                    studio.parse_options(toks[2:], RUN_OPTIONS)
                else:
                    find("program", where, f"not an mg_evidence op or run command: {line}")
            except studio.OpError as e:
                find("option", where, f"{e.code}: {e.message}")
    summary = f"{len(docs)} files, {lines} command lines ({studio_lines} studio)"
elif mode == "cover":
    offline = {e["id"] for e in registry if e.get("cost") == "offline"}
    seen = {}
    for p in sorted(skills.glob("r6-run-experiment/families/*.md")):
        for line in p.read_text(encoding="utf-8").splitlines():
            if line.startswith("Entries:"):
                for e in re.findall(r"\bE\d{2,3}\b", line):
                    seen.setdefault(e, []).append(p.name)
    for e in sorted(offline - set(seen)):
        find("uncovered", "families", f"offline entry {e} is in no runbook")
    for e, files in sorted(seen.items()):
        if len(files) > 1:
            find("duplicate", "families", f"{e} is in {', '.join(files)}")
        if e not in offline:
            find("not_offline", "families", f"{e} is not an offline registry entry")
    summary = f"{len(offline)} offline entries, {len(seen)} covered"
else:
    folders = sorted(d for d in skills.glob("r6-*") if d.is_dir())
    for d in folders:
        sk = d / "SKILL.md"
        if not sk.is_file():
            find("missing", d.name, "no SKILL.md")
            continue
        m = re.match(r"---\r?\n(.*?)\r?\n---\r?\n", sk.read_text(encoding="utf-8"), re.S)
        keys = [x.split(":", 1)[0].strip() for x in (m.group(1).splitlines() if m else []) if x.strip()]
        if keys != ["name", "description"]:
            find("frontmatter", rel(sk), f"keys {keys}, expected exactly ['name', 'description']")
        name = re.search(r'^name:\s*"?([^"\r\n]+)"?\s*$', m.group(1), re.M) if m else None
        if not name or name.group(1) != d.name:
            find("name", rel(sk), f"name is not the folder name {d.name}")
    run = skills / "r6-run-experiment"
    table = re.findall(r"^\| [a-z-]+ \| `families/([^`]+)` \| `([0-9a-f]{64})` \|\s*$",
                       (run / "SKILL.md").read_text(encoding="utf-8"), re.M) if (run / "SKILL.md").is_file() else []
    listed = dict(table)
    files = sorted(p.name for p in (run / "families").glob("*.md"))
    for f in files:
        if f not in listed:
            find("family_unlisted", f"families/{f}", "not in the families table of SKILL.md")
        elif lf_sha(run / "families" / f) != listed[f]:
            find("family_hash", f"families/{f}", "sha256 of its LF bytes differs from the families table")
    for f in sorted(set(listed) - set(files)):
        find("family_missing", f"families/{f}", "listed in the families table but missing")
    header = "header not checked (midigenesis_ws not built)"
    if transcript is not None:
        first = json.loads(transcript.read_text(encoding="utf-8").splitlines()[0])
        want = [{"path": f"{(repo / '.claude/skills').relative_to(repo).as_posix()}/{d.name}/SKILL.md",
                 "sha256": hashlib.sha256((d / "SKILL.md").read_bytes()).hexdigest()}
                for d in folders if (d / "SKILL.md").is_file()]
        if first.get("kind") != "header" or first.get("skills") != want:
            find("header_skills", transcript.name, f"header skills {first.get('skills')} differ from {want}")
        header = f"header records {len(want)} skills"
    summary = f"{len(folders)} skills, {len(files)} runbooks, {header}"
for n in notes:
    print("note: " + n)
print(json.dumps({"findings": len(findings), "rules": sorted(set(findings)), "summary": summary}))
]=])

# mg_sk_run(<prefix> <mode> <skills dir> [catalog or -] [transcript or -]): runs the embedded check. Sets
# <prefix>_RULES (the rules found, a list), <prefix>_N (number of findings) and <prefix>_SUMMARY.
function(mg_sk_run prefix mode dir)
    execute_process(COMMAND ${CMAKE_COMMAND} -E env "MG_EXPERIMENTS=${REPO}/scripts/experiments"
                            "${PYTHON}" -I "${WORK}/skills_check.py" ${mode} "${dir}" "${REPO}" ${ARGN}
                    INPUT_FILE "${WORK}/empty.txt" RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err
                    TIMEOUT 600)
    string(STRIP "${out}" out)
    string(REGEX REPLACE ".*\n" "" last "${out}")
    string(JSON n ERROR_VARIABLE jerr GET "${last}" findings)
    if(NOT code EQUAL 0 OR jerr)
        message(FATAL_ERROR "skills check ${mode} on ${dir} exited ${code}: ${err}\n${out}")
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

# mg_sk_clean(<mode> [args...]): the repository's skills give no finding.
function(mg_sk_clean mode)
    mg_sk_run(c ${mode} "${MG_SK_SKILLS}" ${ARGN})
    if(NOT c_N EQUAL 0)
        mg_op_fail("${c_N} findings in .claude/skills (${c_RULES}):\n${c_OUT}")
    endif()
    set(MG_SK_SUMMARY "${c_SUMMARY}" PARENT_SCOPE)
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()

# mg_sk_plant(<name> <out var>): a copy of the r6-* skills under WORK/planted-<name>/; <out var> is its folder.
function(mg_sk_plant name var)
    set(d "${WORK}/planted-${name}")
    file(GLOB folders LIST_DIRECTORIES true "${MG_SK_SKILLS}/r6-*")
    file(MAKE_DIRECTORY "${d}")
    file(COPY ${folders} DESTINATION "${d}")
    set(${var} "${d}" PARENT_SCOPE)
endfunction()

# mg_sk_expect(<mode> <dir> <rule> <label>): the planted copy in <dir> is reported with <rule>.
function(mg_sk_expect mode dir rule label)
    mg_sk_run(p ${mode} "${dir}")
    if(NOT rule IN_LIST p_RULES)
        mg_op_fail("planted ${label}: rule ${rule} not reported (got: ${p_RULES})")
    endif()
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()

# mg_sk_edit(<file> <from> <to>): replaces the first <from> in <file>; fails when it is absent.
function(mg_sk_edit file from to)
    file(READ "${file}" text)
    string(FIND "${text}" "${from}" at)
    if(at LESS 0)
        message(FATAL_ERROR "planting: '${from}' not found in ${file}")
    endif()
    string(LENGTH "${from}" len)
    string(SUBSTRING "${text}" 0 ${at} head)
    math(EXPR tail_at "${at} + ${len}")
    string(SUBSTRING "${text}" ${tail_at} -1 tail)
    file(WRITE "${file}" "${head}${to}${tail}")
endfunction()
