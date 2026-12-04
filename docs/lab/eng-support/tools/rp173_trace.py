"""RP-173: Round 5 requirement-to-test traceability on a fixed git revision (read-only, offline).

Reads the revision only through git (ls-tree, cat-file --batch). Run with `python -I`.

    python -I docs/lab/eng-support/tools/rp173_trace.py --rev origin/main \
        --json docs/lab/eng-support/rp173-data.json [--md-out tables.md]

Method (see specs/rp-173-r5-traceability/spec.md FR-003 and research.md):
- requirements: every `- **FR-NNN**` / `- **SC-NNN**` definition in specs/6NN-mg-6NN-*/spec.md (MG-612..MG-643);
- attributed tests: test code files citing MG-6NN, files named in the feature's tests/CMakeLists.txt comment block
  (12 lines) and in included cmake files, and tests/ paths named in the feature's tasks.md or plan.md;
- direct: id citation (ranges expanded) with an assertion within 40 lines, a file-header coverage list (first 40
  lines) in a file that asserts, or a distinctive requirement term within 3 lines of an assertion;
- indirect: id citation without assertion, unasserted term hit in an attributed test, or asserted term hit in a test
  of another feature;
- none: otherwise.
"""
import argparse
import json
import re
import subprocess
import sys
from collections import Counter, defaultdict

CODE_EXT = (".cpp", ".h", ".hpp", ".py", ".cmake", ".txt", ".ps1")
ASSERT_RE = re.compile(
    r"\b(CHECK\w*|REQUIRE\w*|EXPECT\w*|ASSERT\w*|QVERIFY\w*|QCOMPARE|QTRY_\w+|assert\w*|expect\w*|fail\w*|"
    r"PASS_REGULAR_EXPRESSION|FAIL_REGULAR_EXPRESSION|WILL_FAIL|REGEX|message\s*\(\s*FATAL_ERROR|"
    r"raise\s+\w*Error|sys\.exit\(\s*1|return\s+1\b|\+\+fail\w*|failures\s*\+=|errors\.append|problems\.append)",
)
REQ_DEF_RE = re.compile(r"^\s*-\s*\*\*((?:FR|SC)-\d{3}[a-z]?)\*\*:?\s*(.*)$")
CITE_RE = re.compile(
    r"\b(FR|SC)-(\d{3}[a-z]?)(?:\s*(?:\.\.|-|–|to|/|\.\.\.)\s*(?:(?:FR|SC)-)?(\d{3}))?"
)
MG_RE = re.compile(r"MG-6(1[2-9]|[2-3]\d|4[0-3])\b")
ANY_MG_RE = re.compile(r"MG-(\d{3})\b")
STOP_CAPS = {"MUST", "SHOULD", "NOT", "MAY", "NEVER", "ONLY", "AND", "THE", "WITH", "JSON", "MIDI", "MGL", "CLI",
             "MCP", "API", "HTTP", "HTTPS", "NONE", "TRUE", "FALSE", "UTF", "SMF", "LLM", "WAV", "ALL", "ANY",
             "SHALL", "DPAPI", "NFR", "TBD", "TODO", "NOTE", "WARN", "ERROR", "INFO", "PASS", "FAIL"}
GENERIC_TERMS = {"none", "true", "false", "json", "text", "name", "notes", "seed", "plan", "song", "tracks", "track",
                 "error", "warning", "ok", "id", "ids", "kind", "role", "roles", "mode", "path", "file", "help"}

# Hand review (RP-173 FR-005/FR-007): rows read at the audited commit. Each entry replaces the automatic class; the
# automatic class is kept in "auto_class". Evidence lines were read with git show at b6f72f14.
HAND = {
    ("MG-624", "FR-002"): ("direct", "tests/core_standalone/refused_plan_check.cpp:114",
                           "extracted MGL kept, raw reply not stored (:132); size bound exercised at :160"),
    ("MG-630", "FR-009"): ("direct", "tests/core_standalone/album_metrics_check.cpp:368",
                           "determinism and JSON block; Qt-free by the core-only preset"),
    ("MG-632", "FR-010"): ("direct", "tests/round5_listening.cmake:14", "offline CLI package and rank on synthetic fixtures"),
    ("MG-629", "FR-012"): ("direct", "tests/scripts/album_cli_check.py:55",
                           "album show/set/add-track/sequence through the real midigenesis_ws"),
    ("MG-642", "FR-007"): ("direct", "tests/qt/test_real_song_production.cpp:221",
                           "resumeAfterStoredResultSendsNothingTwice (mock adapters)"),
    ("MG-625", "FR-008"): ("direct", "tests/core_standalone/prompt_kit_check.cpp:162", "chord slots block"),
    ("MG-617", "FR-008"): ("direct", "tests/unit/test_mgl_compiler.cpp:676", "unknown theme in IN override -> mgl.sem.unknown_reference"),
    ("MG-629", "SC-001"): ("direct", "tests/core_standalone/album_check.cpp:70", "canonical round-trip bytes equal"),
    ("MG-629", "SC-002"): ("direct", "tests/core_standalone/album_check.cpp:257", "exhaustive sequencing evaluates 24 orders"),
    ("MG-629", "SC-004"): ("direct", "tests/core_standalone/album_check.cpp:401", "stale album change refused (ws.album.stale)"),
    ("MG-640", "FR-003"): ("indirect", "tests/round5_song_album_guide.cmake:2",
                           "guide checked against live CLI usage texts; per-option assertion not read"),
    ("MG-643", "FR-010"): ("indirect", "tests/scripts/test_final_reconcile_round5.py:164",
                           "ledger unchanged is asserted; no-tag and no-network are not"),
    ("MG-641", "FR-006"): ("indirect", "tests/core_standalone/round5_journeys_check.cpp:312",
                           "fixed ids and clock are built in; no assertion that records hold no time stamps or absolute paths"),
    ("MG-631", "FR-012"): ("indirect", "tests/core_standalone/pairwise_judge_check.cpp:63",
                           "mock judges used; no assertion that every reported result carries the mock label"),
    ("MG-618", "FR-010"): ("indirect", "tests/CMakeLists.txt:100", "structural: check links only mg_core and runs in the core-only preset"),
    ("MG-619", "FR-016"): ("indirect", "tests/CMakeLists.txt:20", "structural: core-only preset; no file-access assertion"),
    ("MG-634", "FR-010"): ("indirect", "tests/CMakeLists.txt:166", "structural: core-only preset"),
    ("MG-616", "FR-001"): ("direct", "tests/unit/test_mgl_corpus.cpp:269", "every manifest plan passes the default hard gate"),
    ("MG-616", "FR-002"): ("direct", "tests/unit/test_mgl_corpus.cpp:259", "leads stay within two octaves (same test)"),
    ("MG-616", "SC-001"): ("direct", "tests/unit/test_mgl_corpus.cpp:269", "gate pass over the corpus; pre-repair copies fail at :307"),
    ("MG-616", "SC-002"): ("direct", "tests/unit/test_mgl_corpus.cpp:259", "two-octave lead rule"),
    ("MG-615", "FR-005"): ("none", None, "longform.theme_recurrence unknown cases: no test names the metric (git grep recurrence)"),
    ("MG-615", "FR-006"): ("none", None, "longform.theme_recurrence value: no test names the metric"),
    ("MG-621", "FR-020"): ("none", None, "no idempotence (apply twice adds nothing) assertion found"),
    ("MG-642", "FR-015"): ("none", None, "no assertion that resume commits the selected song once"),
    ("MG-638", "FR-009"): ("direct", "tests/unit/test_mcp_registry.cpp:342",
                           "read-only side effect, strict schemas, output schema validated, equals the core planner (:342-366); input bound not asserted"),
    ("MG-619", "SC-005"): ("direct", "tests/core_standalone/mgl_lint_check.cpp:109", "canonical dump before and after lint compared"),
    ("MG-642", "SC-004"): ("direct", "tests/qt/test_real_song_production.cpp:84",
                           "dryRunAcceptedWithoutWorkspaceOrProvider and dryRunRefusedNearTheCap"),
    ("MG-625", "SC-003"): ("indirect", "tests/core_standalone/prompt_kit_check.cpp:127",
                           "v1 texts pinned by SHA-256 (:34) and labSource MG-593 asserted; request fingerprint equality not read"),
    ("MG-628", "SC-002"): ("indirect", "tests/core_standalone/songwriter_guide_check.cpp:31", "v1/v2 prompt pins listed; assertion line not read"),
    ("MG-629", "SC-005"): ("indirect", "tests/core_standalone/album_check.cpp:524", "manifest parsed; per-file hash match not read"),
    ("MG-631", "SC-002"): ("indirect", "tests/core_standalone/pairwise_judge_check.cpp:7", "header coverage list names flip-rate cases"),
    # sampled automatic direct rows downgraded after reading the cited lines (seed 1730 sample of 12)
    ("MG-612", "FR-013"): ("indirect", "tests/CMakeLists.txt:1302", "term 'round5' on the migration test; title wording not asserted there"),
    ("MG-620", "SC-002"): ("indirect", "tests/core_standalone/mgl_theme_follow_check.cpp:159",
                           "line asserts the FOLLOW HARMONY hint, not the 0.9 fit value"),
    ("MG-633", "FR-014"): ("indirect", "tests/core_standalone/batch_campaign_check.cpp:486", "generic term 'campaign'; unchanged behaviour not asserted"),
    ("MG-622", "FR-007"): ("indirect", "tests/core_standalone/melody_guards_check.cpp:502", "printf of a measurement, not an assertion"),
    ("MG-622", "FR-002"): ("indirect", "tests/core_standalone/melody_guards_check.cpp:436", "metric name in request arguments; formula equality not asserted"),
}
# sampled automatic direct rows confirmed by reading: MG-636 FR-011, MG-629 FR-011, MG-619 FR-003, MG-637 FR-001,
# MG-634 SC-001, MG-618 FR-007, MG-621 FR-006 (7 of 12; all 4 id+assert rows confirmed, 3 of 8 term+assert rows).
CONFIRMED = {("MG-636", "FR-011"), ("MG-629", "FR-011"), ("MG-619", "FR-003"), ("MG-637", "FR-001"),
             ("MG-634", "SC-001"), ("MG-618", "FR-007"), ("MG-621", "FR-006")}


def git(*args, inp=None):
    r = subprocess.run(["git", *args], input=inp, capture_output=True, check=True)
    return r.stdout


def read_blobs(rev, paths):
    """Read many files at rev via one cat-file --batch call."""
    req = "".join(f"{rev}:{p}\n" for p in paths).encode("utf-8")
    out = git("cat-file", "--batch", inp=req)
    res, i = {}, 0
    for p in paths:
        nl = out.index(b"\n", i)
        header = out[i:nl].decode("utf-8", "replace").split()
        i = nl + 1
        if len(header) < 3 or header[1] == "missing":
            res[p] = ""
            continue
        size = int(header[2])
        res[p] = out[i:i + size].decode("utf-8", "replace")
        i += size + 1
    return res


def expand(kind, a, b):
    if not a.isdigit():
        return [f"{kind}-{a}"]
    a = int(a)
    if b is None:
        return [f"{kind}-{a:03d}"]
    b = int(b)
    if b < a or b - a > 40:
        return [f"{kind}-{a:03d}"]
    return [f"{kind}-{n:03d}" for n in range(a, b + 1)]


def terms_of(text):
    terms = set()
    for t in re.findall(r"`([^`]{3,80})`", text):
        t = t.strip()
        if t.lower() in GENERIC_TERMS:
            continue
        terms.add(t)
        # first word of a CLI line like `midigenesis mgl validate --lint PLAN` -> keep flags and subcommand pairs
        for flag in re.findall(r"--[a-z][a-z0-9-]{2,}", t):
            terms.add(flag)
    for t in re.findall(r"\b[a-z][a-z0-9_]+(?:\.[a-z][a-z0-9_]+)+\b", text):
        if not re.search(r"\.(md|json|mgl|cpp|py|h|txt|cmake)$", t) and t not in ("e.g", "i.e"):
            terms.add(t)
    for t in re.findall(r"\b[A-Z][A-Z_]{3,}(?:\s+[A-Z]{2,})?\b", text):
        if t.split()[0] not in STOP_CAPS and (" " in t or "_" in t):
            terms.add(t)  # single upper-case words (PHRASE, SECTION) are too common to be evidence
    for t in re.findall(r"\b[a-z]+_[a-z0-9_]+\b", text):
        if len(t) >= 6:
            terms.add(t)
    return sorted(terms, key=lambda s: (-len(s), s))


def is_comment(line):
    t = line.strip()
    return t.startswith(("#", "//", "/*", "* ", '"""', "'''"))


STOP_WORDS = set("""must should never always every which their there these those other where while about after before
being would could system feature person product track tracks notes plan plans songs value values within without least
number given using under between output input report reports names shows stays stay first second""".split())


def keywords(text):
    words = re.findall(r"[a-z][a-z_]{4,}", text.lower())
    out = []
    for w in words:
        if w in STOP_WORDS or w in out:
            continue
        out.append(w[:7])  # crude stem
    return list(dict.fromkeys(out))[:12]


def tier_of(text):
    t = text.lower()
    if re.search(r"determinis|byte-identical|same seed|reproduc|hash|lock|privacy|redact|credential|consent|"
                 r"secret|api key|fallback|silent|offline|network|outbound|egress|resend|no-resend|sent again|send again|twice|raw reply|mock|budget|spend|cost|"
                 r"provider", t):
        return 1
    if re.search(r"persist|save|saved|load|store|journal|checkpoint|archive|revision|ledger|migrat|schema|atomic|"
                 r"durable|crash|restor|recover|integrity|corrupt|backup|sqlite", t):
        return 2
    if re.search(r"\bcli\b|command|mcp|tool|gui|dialog|panel|export|view|print|report|message|announce", t):
        return 3
    return 4


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--rev", default="origin/main")
    ap.add_argument("--json", required=True)
    ap.add_argument("--md-out")
    a = ap.parse_args()
    commit = git("rev-parse", a.rev).decode().strip()
    rev = commit
    all_files = git("ls-tree", "-r", "--name-only", rev).decode("utf-8").splitlines()

    spec_dirs = sorted({p.split("/")[1] for p in all_files
                        if re.match(r"specs/6(1[2-9]|[2-3]\d|4[0-3])-mg-6\d\d-[^/]+/spec\.md$", p)})
    test_code = [p for p in all_files if p.startswith("tests/") and p.endswith(CODE_EXT)
                 and "/fixtures/" not in p]
    src_files = [p for p in all_files if p.startswith("src/") and p.endswith((".cpp", ".h", ".hpp"))]
    hdr_files = [p for p in all_files if p.startswith("include/") and p.endswith((".h", ".hpp"))]
    feat_docs = []
    for d in spec_dirs:
        feat_docs += [f"specs/{d}/spec.md", f"specs/{d}/tasks.md", f"specs/{d}/plan.md"]
    blobs = read_blobs(rev, feat_docs + test_code + src_files + hdr_files)
    tlines = {p: blobs[p].splitlines() for p in test_code}
    assert_lines = {p: [bool(ASSERT_RE.search(l)) for l in ls] for p, ls in tlines.items()}

    # --- attribution -------------------------------------------------------------------------------------------
    by_base = defaultdict(list)
    for p in test_code:
        by_base[p.rsplit("/", 1)[-1]].append(p)
        by_base[p.rsplit("/", 1)[-1].rsplit(".", 1)[0]].append(p)
    attributed = defaultdict(dict)  # feature -> {path: set(line indexes) or None for whole file}

    def attach(feat, path, lines=None):
        cur = attributed[feat].get(path, set())
        if cur is None:
            return
        attributed[feat][path] = None if lines is None else cur | set(lines)

    def file_refs(text):
        out = set()
        for tok in re.findall(r"[\w./-]+\.(?:cpp|py|cmake|ps1)\b", text):
            base = tok.rsplit("/", 1)[-1]
            for p in by_base.get(base, []):
                if tok.startswith("tests/") and p != tok:
                    continue
                out.add(p)
        for tok in re.findall(r"\b(\w+_check|\w+_tests?)\b", text):
            for p in by_base.get(tok, []):
                out.add(p)
        return out

    mg_mentions = {}  # path -> list of (line, feat)
    for p, ls in tlines.items():
        ms = [(i, "MG-6" + m.group(1)) for i, l in enumerate(ls) for m in MG_RE.finditer(l)]
        mg_mentions[p] = ms
        feats = sorted({f for _, f in ms})
        for f in feats:
            if p != "tests/CMakeLists.txt":
                attach(f, p)
    cm = "tests/CMakeLists.txt"
    for i, l in enumerate(tlines.get(cm, [])):
        if l.lstrip().startswith("#"):
            for m in MG_RE.finditer(l):
                f = "MG-6" + m.group(1)
                block = range(i, min(i + 13, len(tlines[cm])))
                attach(f, cm, block)
                for p in file_refs("\n".join(tlines[cm][j] for j in block)):
                    attach(f, p)
                    if p.endswith(".cmake"):
                        for q in file_refs(blobs[p]):
                            attach(f, q)
    for d in spec_dirs:
        f = "MG-" + d.split("-")[2]
        for doc in (f"specs/{d}/tasks.md", f"specs/{d}/plan.md"):
            for tok in re.findall(r"tests/[\w./-]+\.(?:cpp|py|cmake|ps1|txt)", blobs[doc]):
                if tok in tlines and tok != cm:
                    attach(f, tok)

    any_mg = {p: [(i, "MG-" + m.group(1)) for i, l in enumerate(ls) for m in ANY_MG_RE.finditer(l)]
              for p, ls in tlines.items()}

    def owner_at(path, line):
        """MG id that owns a citation: a mention within 15 lines above (or on the line), else the file's primary
        MG id (first mention in its first 5 lines), else unknown (None)."""
        ms = any_mg.get(path, [])
        local = [f for i, f in ms if line - 15 <= i <= line]
        if local:
            return local[-1]
        primary = [f for i, f in ms if i < 5]
        return primary[0] if primary else None

    def in_scope(feat, path, line):
        scope = attributed[feat].get(path, "absent")
        if scope == "absent":
            return False
        if scope is not None and line not in scope:
            return False
        if path == cm:
            return True
        own = owner_at(path, line)
        return own is None or own == feat

    def near_assert(path, line, before, after):
        al = assert_lines[path]
        return any(al[j] for j in range(max(0, line - before), min(len(al), line + after + 1)))

    # citation index: (feat, id) -> list of (path, line)
    cites = defaultdict(list)
    for p, ls in tlines.items():
        for i, l in enumerate(ls):
            for m in CITE_RE.finditer(l):
                for rid in expand(m.group(1), m.group(2), m.group(3)):
                    cites[rid].append((p, i))

    rows, features = [], []
    for d in spec_dirs:
        feat = "MG-" + d.split("-")[2]
        spec_lines = blobs[f"specs/{d}/spec.md"].splitlines()
        reqs, cur = [], None
        for i, l in enumerate(spec_lines):
            m = REQ_DEF_RE.match(l)
            if m:
                cur = {"id": m.group(1), "line": i + 1, "text": m.group(2)}
                reqs.append(cur)
            elif cur and l.startswith("  ") and l.strip() and not l.lstrip().startswith("-"):
                cur["text"] += " " + l.strip()
            else:
                cur = None
        seen = set()
        counts = {"FR": Counter(), "SC": Counter()}
        for r in reqs:
            if r["id"] in seen:
                continue
            seen.add(r["id"])
            cls, ev, reason = "none", None, "none"
            hits = [(p, i) for p, i in cites.get(r["id"], []) if in_scope(feat, p, i)]
            for p, i in hits:
                if near_assert(p, i, 0, 40) or (i < 40 and any(assert_lines[p])):
                    cls, ev = "direct", f"{p}:{i + 1}"
                    reason = "header-covers" if (i < 40 and is_comment(tlines[p][i])) or not near_assert(p, i, 0, 40) else "id+assert"
                    break
            if cls == "none" and hits:
                cls, ev, reason = "indirect", f"{hits[0][0]}:{hits[0][1] + 1}", "id-no-assert"
            terms = terms_of(r["text"])
            if cls != "direct" and terms:
                best_ind = None
                for t in terms:
                    for p in sorted(attributed[feat]):
                        if p not in tlines:
                            continue
                        for i, l in enumerate(tlines[p]):
                            if t in l and in_scope(feat, p, i):
                                if near_assert(p, i, 3, 3) and not is_comment(l):
                                    cls, ev, reason = "direct", f"{p}:{i + 1}", f"term+assert:{t}"
                                    break
                                if best_ind is None:
                                    best_ind = (f"{p}:{i + 1}", f"term:{t}")
                        if cls == "direct":
                            break
                    if cls == "direct":
                        break
                if cls == "none" and best_ind:
                    cls, ev, reason = "indirect", best_ind[0], best_ind[1]
                if cls == "none":
                    for t in terms[:6]:
                        if len(t) < 6:
                            continue
                        for p in test_code:
                            if p in attributed[feat]:
                                continue
                            ls = tlines[p]
                            for i, l in enumerate(ls):
                                if t in l and near_assert(p, i, 3, 3) and not is_comment(l):
                                    cls, ev, reason = "indirect", f"{p}:{i + 1}", f"other-test:{t}"
                                    break
                            if cls != "none":
                                break
                        if cls != "none":
                            break
            if cls == "none":
                kw = keywords(r["text"])
                if len(kw) >= 3:
                    for p in sorted(attributed[feat]):
                        if p not in tlines:
                            continue
                        ls = tlines[p]
                        for i, l in enumerate(ls):
                            if not assert_lines[p][i] or not in_scope(feat, p, i):
                                continue
                            win = " ".join(ls[max(0, i - 3):i + 4]).lower()
                            hit = [w for w in kw if w in win]
                            if len(hit) >= 3:
                                cls, ev, reason = "indirect", f"{p}:{i + 1}", "keywords:" + ",".join(hit[:4])
                                break
                        if cls != "none":
                            break
            auto = cls
            note = None
            if (feat, r["id"]) in HAND:
                cls, ev, note = HAND[(feat, r["id"])]
                reason = "hand"
            kind = r["id"][:2]
            counts[kind][cls] += 1
            rows.append({"feature": feat, "spec": f"specs/{d}/spec.md", "id": r["id"], "line": r["line"],
                         "text": r["text"][:160], "class": cls, "evidence": ev, "reason": reason,
                         "auto_class": auto, "hand_note": note, "tier": tier_of(r["text"])})
        features.append({"feature": feat, "spec": f"specs/{d}/spec.md", "tests": sorted(attributed[feat]),
                         "counts": {k: {c: v[c] for c in ("direct", "indirect", "none")} for k, v in counts.items()}})
    totals = {k: {c: sum(f["counts"][k][c] for f in features) for c in ("direct", "indirect", "none")}
              for k in ("FR", "SC")}

    # --- modules: include graph from tests ----------------------------------------------------------------------
    inc_re = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.M)
    src_by_base = defaultdict(list)
    for p in src_files + hdr_files:
        src_by_base[p.rsplit("/", 1)[-1]].append(p)

    def resolve(inc, frm):
        base = inc.rsplit("/", 1)[-1]
        cands = src_by_base.get(base, [])
        if not cands:
            return []
        exact = [c for c in cands if c.endswith("/" + inc) or c == inc]
        if exact:
            return exact
        same = [c for c in cands if frm and c.rsplit("/", 1)[0] == frm.rsplit("/", 1)[0]]
        return same or cands

    direct_ref = set()
    for p in test_code:
        for inc in inc_re.findall(blobs[p]):
            direct_ref.update(resolve(inc, None))
    def key(p):
        parts = p.split("/")
        comp = parts[2] if parts[0] == "include" and len(parts) > 3 else (parts[1] if len(parts) > 2 else "")
        return comp + "/" + parts[-1].rsplit(".", 1)[0]
    cpp_by_key = defaultdict(list)
    for p in src_files:
        if p.endswith(".cpp"):
            cpp_by_key[key(p)].append(p)
    # transitive closure over headers and the .cpp files that implement reached headers (approximates linking)
    reach, stack = set(direct_ref), list(direct_ref)
    while stack:
        p = stack.pop()
        nxt = list(cpp_by_key.get(key(p), [])) if not p.endswith(".cpp") else []
        for inc in inc_re.findall(blobs.get(p, "")):
            nxt += resolve(inc, p)
        for q in nxt:
            if q not in reach:
                reach.add(q)
                stack.append(q)
    ref_keys_direct = {key(p) for p in direct_ref}
    ref_keys = {key(p) for p in reach}
    modules = []
    for p in sorted(src_files):
        k = key(p)
        ref = "direct" if k in ref_keys_direct else ("include" if k in ref_keys or p in reach else "none")
        if ref == "none" and p.rsplit("/", 1)[-1] in ("main.cpp", "mcp_main.cpp"):
            ref = "binary-main"  # driven by process tests; see entry points
        modules.append({"path": p, "ref": ref, "tier": tier_of(p + " " + blobs[p][:3000]),
                        "lines": blobs[p].count("\n")})

    # --- entry points ----------------------------------------------------------------------------------------------
    eps = []
    cli_specs = [("src/cli/main.cpp", r'cmd == "([a-z][a-z-]+)"', "midigenesis"),
                 ("src/cli/mgl_cli.cpp", r'sub == "([a-z][a-z-]+)"', "midigenesis mgl"),
                 ("src/cli/listen_cli.cpp", r'sub == "([a-z][a-z-]+)"', "midigenesis listen"),
                 ("src/cli_ws/ws_cli.cpp", r'sub == "([a-z][a-z-]+)"', "midigenesis_ws"),
                 ("src/cli_ws/ws_cli.cpp", r'verb == "([a-z][a-z-]+)"', "midigenesis_ws <library|album>")]
    for path, pat, prefix in cli_specs:
        for i, l in enumerate(blobs.get(path, "").splitlines()):
            for name in re.findall(pat, l):
                if name in ("help",):
                    continue
                eps.append({"kind": "cli", "name": f"{prefix} {name}", "word": name, "defined": f"{path}:{i + 1}"})
    for p in sorted(x for x in src_files if x.startswith("src/mcp/")):
        text = blobs[p]
        for m in re.finditer(r'addTool\(\s*\w+\s*,\s*"([a-z_]+\.[a-z_]+)"|\.name\s*=\s*"([a-z_]+\.[a-z_]+)"', text):
            name = m.group(1) or m.group(2)
            line = text.count("\n", 0, m.start()) + 1
            eps.append({"kind": "mcp", "name": name, "word": name, "defined": f"{p}:{line}"})
    # second pass for unreferenced modules: a public function the file defines (column-0 definition) named in a
    # test, or an MCP tool the file registers named in a test
    test_words = set(re.findall(r"[A-Za-z_][A-Za-z0-9_.]{3,}", "\n".join(blobs[p] for p in test_code)))
    tools_by_file = defaultdict(set)
    for e in eps:
        if e["kind"] == "mcp":
            tools_by_file[e["defined"].split(":")[0]].add(e["name"])
    def_re = re.compile(r"^(?!static\b)[A-Za-z][\w:<>,\s\*&]*?\b([A-Za-z_]\w{4,})\s*\([^;]*$", re.M)
    for m in modules:
        if m["ref"] != "none":
            continue
        text = blobs[m["path"]]
        names = sorted({n.split("::")[-1] for n in def_re.findall(text)} - {"main", "if", "for", "while", "switch"})
        hit = [n for n in names if n in test_words]
        tool_hit = sorted(t for t in tools_by_file.get(m["path"], ()) if t in test_words)
        if hit or tool_hit:
            m["ref"] = "symbol"
            m["via"] = (hit + tool_hit)[:4]
    seen_ep = set()
    uniq = []
    for e in eps:
        if (e["kind"], e["name"]) in seen_ep:
            continue
        seen_ep.add((e["kind"], e["name"]))
        w = e["word"]
        tested = None
        if e["kind"] == "mcp":
            pat = re.compile(re.escape(w) + r"\b")
            for p in test_code:
                for i, l in enumerate(tlines[p]):
                    if pat.search(l):
                        tested = f"{p}:{i + 1}"
                        break
                if tested:
                    break
        else:
            pw = re.compile(r"""(?i)(midigenesis|runcli|run_json|run_cli|_cli\(|target_file|_exe|\bexe\b|\bcli\b|\bcmd\b|\bargs\b|run\()"""
                            r""".*(?:["'|\s\[{,(]|^)""" + re.escape(w) + r"""(?:["'|\s\]},)]|$)""")
            for p in test_code:
                for i, l in enumerate(tlines[p]):
                    if pw.search(l):
                        tested = f"{p}:{i + 1}"
                        break
                if tested:
                    break
        e["tested"] = tested
        e["tier"] = tier_of(e["name"])
        uniq.append(e)

    data = {"commit": commit, "features": features, "totals": totals, "requirements": rows,
            "modules": modules, "entry_points": uniq,
            "module_counts": dict(Counter(m["ref"] for m in modules)),
            "attribution_note": "see module docstring"}
    with open(a.json, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(data, fh, indent=1, sort_keys=True)
        fh.write("\n")
    if a.md_out:
        out = [f"Audited commit: `{commit}`", "",
               "| Feature | FR direct | FR indirect | FR none | SC direct | SC indirect | SC none |",
               "|---|---|---|---|---|---|---|"]
        for f in features:
            c = f["counts"]
            out.append(f"| {f['feature']} | {c['FR']['direct']} | {c['FR']['indirect']} | {c['FR']['none']} | "
                       f"{c['SC']['direct']} | {c['SC']['indirect']} | {c['SC']['none']} |")
        t = totals
        out.append(f"| **Total** | {t['FR']['direct']} | {t['FR']['indirect']} | {t['FR']['none']} | "
                   f"{t['SC']['direct']} | {t['SC']['indirect']} | {t['SC']['none']} |")
        with open(a.md_out, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(out) + "\n")
    print(json.dumps({"commit": commit, "features": len(features), "requirements": len(rows), "totals": totals,
                      "modules": data["module_counts"],
                      "entry_points_untested": sum(1 for e in uniq if not e["tested"]),
                      "entry_points": len(uniq)}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
