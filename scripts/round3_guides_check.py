#!/usr/bin/env python3
"""Round 3 user guide checker (MG-572 workspace format, MG-573 quickstart, MG-574 professional guide) and the Round 4
AI-first quickstart (MG-604, same file as MG-573 with two more sections).

Standard library only; run with `python -I`. No network access, no key files read.

  python -I scripts/round3_guides_check.py --feature MG-572|MG-573|MG-574|MG-604 [--root DIR]
                                           [--ctest EXE --build-dir DIR [--config C] | --tests-file FILE]

Facts verified (sections depend on the feature, see GUIDES):
  schema   the guide's "schema by migration" rows (`| NNNN | `NNNN_name.sql` | `table`, ... |`) equal the migrations in
           src/workspace/schema/*.sql: same numbers and file names, the exact set of tables each one creates (and
           `table.column` for ALTER TABLE ... ADD COLUMN); PRAGMA user_version equals the file number; the sentence
           "current schema version is **N**" names the newest migration.
  menus    every menu path is written in bold (`**View > Panels > Tracks**`) and exists as a command (or a submenu prefix)
           in docs/lab/engineering/rounds/round3/ux/keyboard.md or docs/lab/engineering/rounds/round3/ux/inventory.json; an unbolded `Menu > ` outside code is a defect.
  keys     a key written right after a bold path (`**File > Save** (<kbd>Ctrl+S</kbd>)`) equals that command's default key;
           every other <kbd>KEY</kbd> appears in keyboard.md.
  tests    every code span that names a CTest test (`test_x`, `core.x`, `docs.x`, ...) is registered (from
           `ctest --show-only=json-v1`; `--tests-file` (one name per line) for the self-test; else a static scan of
           the CMake files and test sources).
  trace    every `### ` workflow section cites at least one registered test.
  shots    every image is an existing PNG captured natively (file name native-*.png under .autonomy/evidence/MG-302/ or
           docs/lab/engineering/rounds/round3/ux/screenshots/); "Screenshot pending" placeholders are counted and reported.
  links    relative links and #anchors resolve.
  flow     (MG-604) the eleven AI-first steps as `### Step N: <name>` headings, N = 1..11 in order, each once, each
           name containing its keyword (open, compose with ai, accept, connect, brief, plan, generate, approve, edit,
           review, export); plus an `## Offline` section that cites a registered test, and the consent and billing
           sentences ("nothing connects ... until you ... agree", "billed to your"), each reported as CONSENT when missing.
  obsolete (MG-604) no bold menu path equals or starts with a retired catalogue menu (docs/lab/engineering/rounds/round4/ux/ia-catalogue.json,
           home "retire", kind "menu") or a listed obsolete first-run path (OBSOLETE_PATHS, with the reason).

Output: `<CLASS> <file>:<line> <detail>` per defect, then one summary line
`round3 guide MG-XXX: OK (...)` or `round3 guide MG-XXX: N defects (...)`.
Exit codes: 0 clean, 1 defects, 2 usage error (unknown feature, missing guide, ctest failure).
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I: make sibling modules importable
import repo_files  # noqa: E402  (git ls-files based enumeration; never walks build trees or worktrees)

REPO = Path(__file__).resolve().parent.parent

GUIDES = {
    "MG-572": ("docs/guides/workspace-format.md", ["schema", "menus", "keys", "tests", "links"]),
    "MG-573": ("docs/guides/quickstart.md", ["menus", "keys", "tests", "shots", "links"]),
    "MG-574": ("docs/guides/professional.md", ["menus", "keys", "tests", "trace", "links"]),
    "MG-604": ("docs/guides/quickstart.md", ["menus", "keys", "tests", "trace", "shots", "links", "flow", "obsolete"]),
}
CATALOGUE = "docs/lab/engineering/rounds/round4/ux/ia-catalogue.json"
FLOW_STEPS = ["open", "compose with ai", "accept", "connect", "brief", "plan", "generate", "approve", "edit", "review",
              "export"]
STEP_RE = re.compile(r"^### Step (\d+): (.+)$")
# Paths that still exist as commands but are no longer how the AI-first flow is done (MG-604).
OBSOLETE_PATHS = {
    "View > Composer workbench": "Round 3 first-run step; proposals are reviewed in the AI composer Approvals tab (MG-592)",
}
SCHEMA_DIR = "src/workspace/schema"
KEYBOARD = "docs/lab/engineering/rounds/round3/ux/keyboard.md"
INVENTORY = "docs/lab/engineering/rounds/round3/ux/inventory.json"
SHOT_DIRS = (".autonomy/evidence/MG-302/", "docs/lab/engineering/rounds/round3/ux/screenshots/")
FILE_SUFFIXES = (".sqlite", ".lock", ".json", ".md", ".sql", ".mid", ".midi", ".mgproj", ".mgarchive", ".mgl", ".cpp",
                 ".h", ".py", ".png", ".txt", ".log", ".exe", ".mgj")

FENCE_RE = re.compile(r"^\s*(`{3,}|~{3,})(.*)$")
CODESPAN_RE = re.compile(r"`([^`\n]+)`")
BOLD_RE = re.compile(r"\*\*([^*\n]+?)\*\*")
KBD_RE = re.compile(r"<kbd>([^<]+)</kbd>")
LINK_RE = re.compile(r"!?\[(?:[^\]\[]|\[[^\]]*\])*\]\(\s*<?([^)\s>]+)>?(?:\s+\"[^\"]*\")?\s*\)")
IMG_RE = re.compile(r"!\[[^\]]*\]\(\s*<?([^)\s>]+)>?")
ROW_RE = re.compile(r"^\|\s*(\d{4})\s*\|\s*`([^`]+\.sql)`\s*\|([^|]*)\|")
VERSION_RE = re.compile(r"current schema version is \*\*(\d+)\*\*")
TEST_RE = re.compile(r"^(test_[a-z0-9_]+|[a-z][a-z0-9]*\.[a-z0-9_.]+)$")


class GuideChecker:
    def __init__(self, root: Path, feature: str, registered, test_source: str):
        self.root = root
        self.feature = feature
        self.rel, self.sections = GUIDES[feature]
        self.registered = registered
        self.test_source = test_source
        self.defects = []
        self.stats = {"migrations": 0, "menus": 0, "keys": 0, "tests": 0, "workflows": 0, "shots": 0, "pending": 0,
                      "links": 0, "steps": 0}
        self.text = (root / self.rel).read_text(encoding="utf-8").replace("\r\n", "\n")
        self.lines = self.text.split("\n")
        self.prose = list(self._prose_lines())

    def defect(self, cls, line, detail, rel=None):
        self.defects.append(f"{cls} {rel or self.rel}:{line} {detail}")

    def _prose_lines(self):
        fence = None
        for n, line in enumerate(self.lines, 1):
            m = FENCE_RE.match(line)
            if m:
                mark = m.group(1)
                if fence is None:
                    fence = mark[0] * len(mark)
                    continue
                if mark.startswith(fence) and not m.group(2).strip():
                    fence = None
                    continue
            if fence is None:
                yield n, line

    # ---------- schema ----------
    def migrations(self):
        out = {}
        for p in sorted((self.root / SCHEMA_DIR).glob("[0-9][0-9][0-9][0-9]_*.sql")):
            sql = p.read_text(encoding="utf-8")
            body = "\n".join(ln.split("--", 1)[0] for ln in sql.split("\n"))
            tables = set(re.findall(r"CREATE\s+TABLE\s+(?:IF\s+NOT\s+EXISTS\s+)?([A-Za-z_][A-Za-z0-9_]*)", body, re.I))
            for t, c in re.findall(r"ALTER\s+TABLE\s+([A-Za-z_][A-Za-z0-9_]*)\s+ADD\s+COLUMN\s+([A-Za-z_][A-Za-z0-9_]*)",
                                   body, re.I):
                tables.add(f"{t}.{c}")
            uv = re.search(r"PRAGMA\s+user_version\s*=\s*(\d+)", body, re.I)
            out[p.name[:4]] = {"file": p.name, "tables": tables, "user_version": int(uv.group(1)) if uv else None}
        return out

    def check_schema(self):
        mig = self.migrations()
        if not mig:
            self.defect("SCHEMA", 0, f"no migrations found in {SCHEMA_DIR}")
            return
        for num, m in mig.items():
            if m["user_version"] != int(num):
                self.defect("SCHEMA", 0, f"{m['file']} sets user_version {m['user_version']}, file number {int(num)}",
                            rel=f"{SCHEMA_DIR}/{m['file']}")
        rows = {}
        for n, line in self.prose:
            r = ROW_RE.match(line)
            if not r:
                continue
            num, fname, cell = r.group(1), r.group(2), r.group(3)
            if num in rows:
                self.defect("SCHEMA", n, f"migration {num} listed twice")
                continue
            rows[num] = (n, fname, {s.strip() for s in CODESPAN_RE.findall(cell)})
        for num, m in mig.items():
            if num not in rows:
                self.defect("SCHEMA", 0, f"migration {num} ({m['file']}) is not listed in the schema table")
                continue
            n, fname, tables = rows[num]
            self.stats["migrations"] += 1
            if fname != m["file"]:
                self.defect("SCHEMA", n, f"migration {num} is {m['file']}, guide says {fname}")
            for t in sorted(m["tables"] - tables):
                self.defect("SCHEMA", n, f"migration {num} creates {t}, not listed")
            for t in sorted(tables - m["tables"]):
                self.defect("SCHEMA", n, f"migration {num} does not create {t}")
        for num, (n, fname, _) in rows.items():
            if num not in mig:
                self.defect("SCHEMA", n, f"migration {num} ({fname}) does not exist")
        newest = max(int(k) for k in mig)
        m = VERSION_RE.search(self.text)
        if not m:
            self.defect("SCHEMA", 0, "missing the sentence 'current schema version is **N**'")
        elif int(m.group(1)) != newest:
            line = self.text[:m.start()].count("\n") + 1
            self.defect("SCHEMA", line, f"current schema version is {newest}, guide says {m.group(1)}")

    # ---------- menus and keys ----------
    @staticmethod
    def norm(path):
        parts = [p.strip().rstrip(".").rstrip("…").strip() for p in path.split(">")]
        return " > ".join(parts)

    def command_map(self):
        cmds = {}
        kb = (self.root / KEYBOARD).read_text(encoding="utf-8")
        keys_text = kb
        for line in kb.split("\n"):
            cells = [c.strip() for c in line.strip().strip("|").split("|")]
            if line.startswith("| `") and len(cells) >= 4 and " > " in cells[1]:
                cmds[self.norm(cells[1])] = cells[3]
        inv = json.loads((self.root / INVENTORY).read_text(encoding="utf-8"))
        menu_titles = {m["id"]: m["title"].replace("/", " > ") for m in inv.get("menus", [])}
        tops = {m["title"].split("/")[0] for m in inv.get("menus", [])}
        for a in inv.get("actions", []):
            title = menu_titles.get(a.get("menu"))
            if title and a.get("text"):
                cmds.setdefault(self.norm(f"{title} > {a['text']}"), a.get("shortcut") or "none")
        for p in list(cmds):
            tops.add(p.split(" > ")[0])
        prefixes = set()
        for p in cmds:
            parts = p.split(" > ")
            for i in range(1, len(parts)):
                prefixes.add(" > ".join(parts[:i]))
        return cmds, prefixes, tops, keys_text

    def check_menus(self, keys=False):
        cmds, prefixes, tops, keys_text = self.command_map()
        top_re = re.compile(r"(?<![A-Za-z])(" + "|".join(sorted(map(re.escape, tops), key=len, reverse=True)) + r") > ")
        cls = "OBSOLETE" if self.feature == "MG-573" else "MENU"
        for n, line in self.prose:
            stripped = CODESPAN_RE.sub("", line)
            for m in BOLD_RE.finditer(stripped):
                content = m.group(1)
                if not top_re.match(content):
                    continue
                self.stats["menus"] += 1
                path = self.norm(content)
                if path not in cmds and path not in prefixes:
                    self.defect(cls, n, f"menu path not in the current command map: {content}")
                    continue
                if keys:
                    after = stripped[m.end():]
                    k = re.match(r"\s*\(<kbd>([^<]+)</kbd>\)", after)
                    if k and path in cmds:
                        self.stats["keys"] += 1
                        if k.group(1) != cmds[path]:
                            self.defect("SHORTCUT", n, f"{content} has key {cmds[path]}, guide says {k.group(1)}")
            rest = BOLD_RE.sub("", stripped)
            for m in top_re.finditer(rest):
                self.defect("MENU", n, f"menu path not in bold (unverifiable): {rest[m.start():m.start() + 40]}")
            if keys:
                plain = BOLD_RE.sub("", stripped)
                for k in KBD_RE.findall(plain):
                    self.stats["keys"] += 1
                    if not self.key_documented(k, keys_text):
                        self.defect("SHORTCUT", n, f"key not in {KEYBOARD}: {k}")

    @staticmethod
    def key_documented(key, text):
        return re.search(r"(?<![A-Za-z0-9+])" + re.escape(key) + r"(?![A-Za-z0-9+])", text) is not None

    # ---------- tests and trace ----------
    def cited_tests(self, lines):
        out = []
        for n, line in lines:
            for span in CODESPAN_RE.findall(line):
                s = span.strip()
                if not TEST_RE.match(s) or s.endswith(FILE_SUFFIXES):
                    continue
                if s.startswith("test_") or s.split(".", 1)[0] in self.test_prefixes:
                    out.append((n, s))
        return out

    @property
    def test_prefixes(self):
        return {t.split(".", 1)[0] for t in self.registered if "." in t}

    def check_tests(self):
        for n, name in self.cited_tests(self.prose):
            self.stats["tests"] += 1
            if name not in self.registered:
                self.defect("TEST", n, f"cited test is not registered in CTest ({self.test_source}): {name}")

    def check_trace(self):
        sections, cur = [], None
        for n, line in self.prose:
            if line.startswith("### "):
                cur = {"line": n, "title": line[4:].strip(), "lines": []}
                sections.append(cur)
            elif line.startswith("## "):
                cur = None
            elif cur is not None:
                cur["lines"].append((n, line))
        for s in sections:
            self.stats["workflows"] += 1
            if not any(name in self.registered for _, name in self.cited_tests(s["lines"])):
                self.defect("TRACE", s["line"], f"workflow cites no registered test: {s['title']}")

    # ---------- screenshots ----------
    def check_shots(self):
        base = (self.root / self.rel).parent
        for n, line in self.prose:
            if "Screenshot pending" in line:
                self.stats["pending"] += 1
            for target in IMG_RE.findall(line):
                self.stats["shots"] += 1
                p = (base / target.split("#", 1)[0]).resolve()
                try:
                    rel = p.relative_to(self.root.resolve()).as_posix()
                except ValueError:
                    self.defect("SHOT", n, f"image outside the repository: {target}")
                    continue
                if not p.is_file():
                    self.defect("SHOT", n, f"image missing: {target}")
                    continue
                if not (rel.startswith(SHOT_DIRS) and (p.name.startswith("native-") or p.parent.name.startswith("native-")) and p.suffix == ".png"):
                    self.defect("SHOT", n, f"not a native capture (native-*.png under {' or '.join(SHOT_DIRS)}): {target}")
                    continue
                if p.read_bytes()[:8] != b"\x89PNG\r\n\x1a\n":
                    self.defect("SHOT", n, f"not a PNG file: {target}")

    # ---------- links ----------
    @staticmethod
    def slug(heading):
        s = heading.strip().lower()
        s = re.sub(r"[`*_]", "", s)
        s = re.sub(r"[^\w\- ]", "", s)
        return s.replace(" ", "-")

    def anchors(self, path: Path):
        out, seen = set(), {}
        for line in path.read_text(encoding="utf-8").split("\n"):
            m = re.match(r"^#{1,6}\s+(.*?)\s*#*\s*$", line)
            if m:
                s = self.slug(m.group(1))
                k = seen.get(s, 0)
                out.add(s if k == 0 else f"{s}-{k}")
                seen[s] = k + 1
        return out

    def check_links(self):
        base = (self.root / self.rel).parent
        for n, line in self.prose:
            for target in LINK_RE.findall(CODESPAN_RE.sub("", line)):
                if re.match(r"^[a-z][a-z0-9+.-]*:", target):
                    continue
                self.stats["links"] += 1
                path_part, _, anchor = target.partition("#")
                p = (base / path_part).resolve() if path_part else (self.root / self.rel).resolve()
                if not p.exists():
                    self.defect("LINK", n, f"missing target: {target}")
                    continue
                if anchor and p.suffix == ".md" and anchor not in self.anchors(p):
                    self.defect("LINK", n, f"missing anchor: {target}")

    # ---------- flow and obsolete (MG-604) ----------
    def check_flow(self):
        seen = []
        for n, line in self.prose:
            m = STEP_RE.match(line)
            if m:
                seen.append((n, int(m.group(1)), m.group(2).strip()))
        numbers = [num for _, num, _ in seen]
        for i, (n, num, name) in enumerate(seen):
            want = i + 1
            if num != want:
                self.defect("FLOW", n, f"step {num} found where step {want} belongs (steps 1..{len(FLOW_STEPS)} in order)")
                continue
            if num > len(FLOW_STEPS):
                self.defect("FLOW", n, f"step {num} is beyond the {len(FLOW_STEPS)} AI-first steps")
                continue
            self.stats["steps"] += 1
            if FLOW_STEPS[num - 1] not in name.lower():
                self.defect("FLOW", n, f"step {num} must be about '{FLOW_STEPS[num - 1]}': {name}")
        for want in range(1, len(FLOW_STEPS) + 1):
            if want not in numbers:
                self.defect("FLOW", 0, f"missing ### Step {want}: ({FLOW_STEPS[want - 1]})")
        # The offline path stays visible (owner decision; MG-604 FR-006).
        offline, cur = None, None
        for n, line in self.prose:
            if line.startswith("## "):
                cur = (n, []) if line[3:].strip().lower().startswith("offline") else None
                if cur:
                    offline = cur
            elif cur is not None:
                cur[1].append((n, line))
        if offline is None:
            self.defect("FLOW", 0, "missing the '## Offline' section (Compose offline and the announced fallback)")
        elif not any(name in self.registered for _, name in self.cited_tests(offline[1])):
            self.defect("FLOW", offline[0], "the offline section cites no registered test")
        flat = " ".join(line for _, line in self.prose).lower()
        flat = re.sub(r"\s+", " ", flat)
        if not re.search(r"nothing connects[^.]*until you[^.]*agree", flat):
            self.defect("CONSENT", 0, "missing the sentence that nothing connects until you choose AI and agree")
        if "billed to your" not in flat:
            self.defect("CONSENT", 0, "missing the sentence that Claude use is billed to your own key")

    def obsolete_paths(self):
        out = dict((self.norm(k), v) for k, v in OBSOLETE_PATHS.items())
        try:
            cat = json.loads((self.root / CATALOGUE).read_text(encoding="utf-8"))
        except (OSError, ValueError) as e:
            self.defect("OBSOLETE", 0, f"cannot read {CATALOGUE}: {e}")
            return out
        for it in cat.get("items", []):
            home = it.get("home") or {}
            if home.get("type") == "retire" and it.get("kind") == "menu" and str(it.get("id", "")).startswith("menu:"):
                path = self.norm(it["id"][5:].replace("/", " > "))
                out[path] = f"retired ({home.get('reason', 'see the IA catalogue')})"
        return out

    def check_obsolete(self):
        obsolete = self.obsolete_paths()
        for n, line in self.prose:
            for m in BOLD_RE.finditer(CODESPAN_RE.sub("", line)):
                path = self.norm(m.group(1))
                for o, why in obsolete.items():
                    if path == o or path.startswith(o + " > "):
                        self.defect("OBSOLETE", n, f"{m.group(1)}: {why}")

    def run(self):
        for s in self.sections:
            if s == "menus":
                self.check_menus(keys="keys" in self.sections)
            elif s != "keys":
                getattr(self, f"check_{s}")()
        return self.defects


def registered_tests(root: Path, ctest, build_dir, config, tests_file=None):
    if tests_file:
        names = Path(tests_file).read_text(encoding="utf-8").split()
        return set(names), "list"
    if ctest:
        argv = [ctest, "--show-only=json-v1"] + (["-C", config] if config else [])
        r = subprocess.run(argv, cwd=build_dir, capture_output=True, timeout=300)
        if r.returncode != 0:
            raise RuntimeError(f"ctest failed with exit {r.returncode}: {r.stderr.decode('utf-8', 'replace')[:200]}")
        data = json.loads(r.stdout.decode("utf-8", "replace"))
        return {t["name"] for t in data.get("tests", [])}, "ctest"
    names = set()
    for cm in ([root / "CMakeLists.txt"] + repo_files.find(root, names="CMakeLists.txt", under=("tests", "src"))
               + sorted((root / "tests" / "repo_check").rglob("*.cmake"))):  # MG-836 mg_add_repo_check batches
        txt = cm.read_text(encoding="utf-8", errors="replace")
        names |= set(re.findall(r"(?:add_test|mg_add_repo_check)\(\s*NAME\s+([A-Za-z0-9_.\-]+)", txt))
        names |= set(re.findall(r"mg_add_qtest\(\s*(?:mg_\w+_tests\s+)?([A-Za-z0-9_]+)", txt))
    for d in ("tests/unit", "tests/qt"):
        names |= {p.stem for p in (root / d).glob("test_*.cpp")}
    return names, "static"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--feature", required=True)
    ap.add_argument("--root")
    ap.add_argument("--ctest")
    ap.add_argument("--build-dir")
    ap.add_argument("--config")
    ap.add_argument("--tests-file")
    a = ap.parse_args()
    if a.feature not in GUIDES:
        print(f"round3 guide: unknown feature {a.feature}; known: {', '.join(GUIDES)}")
        return 2
    root = Path(a.root).resolve() if a.root else REPO
    rel = GUIDES[a.feature][0]
    if not (root / rel).is_file():
        print(f"round3 guide {a.feature}: guide missing: {rel}")
        return 2
    if a.ctest and not a.build_dir:
        print("round3 guide: --ctest needs --build-dir")
        return 2
    try:
        registered, source = registered_tests(root, a.ctest, a.build_dir, a.config, a.tests_file)
    except (OSError, RuntimeError, ValueError, subprocess.TimeoutExpired) as e:
        print(f"round3 guide {a.feature}: cannot list tests: {e}")
        return 2
    c = GuideChecker(root, a.feature, registered, source)
    defects = c.run()
    for d in defects:
        print(d)
    st = c.stats
    detail = (f"{st['migrations']} migrations, {st['menus']} menu paths, {st['keys']} keys, {st['tests']} cited tests "
              f"({source}), {st['workflows']} workflows, {st['shots']} screenshots, {st['pending']} pending, "
              f"{st['links']} links" + (f", {st['steps']} flow steps" if "flow" in c.sections else ""))
    if defects:
        print(f"round3 guide {a.feature}: {len(defects)} defects ({detail})")
        return 1
    print(f"round3 guide {a.feature}: OK ({detail})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
