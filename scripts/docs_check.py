#!/usr/bin/env python3
"""MG-300 documentation checker (standard library only, run with `python -I`).

Driven by the built product tools, so it can be rerun after every merge:

  python -I scripts/docs_check.py --midigenesis EXE [--mcp EXE] [--metric-tool EXE [--program NAME]] [--ws EXE] [--root DIR]
                                  [--only examples,counts,generated,models,links,samples] [--write-samples]

Sections
  examples   every fenced block tagged `mg-verify` is run command by command in a fresh scratch directory
             (copies of examples/ and docs/samples/ available as `examples/` and `samples/`); `$ ` lines are
             commands (product tools only, no shell: midigenesis, midigenesis_mcp and, with --ws, the song
             workspace command line midigenesis_ws), following lines are expected output matched in order,
             `...` matches any text, `[exit N]` sets the expected exit code, `# ` lines are comments.
  counts     `<!--count:KIND-->N` markers equal the product's own counts.
  generated  docs/mgl/model-reference.md, coverage-matrix.md, mgl-1.schema.json equal `midigenesis mgl ...` output.
  models     removed neural-model names (term list tools/repo_check/data/removed-model-terms.txt) only on lines
             that state removal.
  links      relative links and anchors resolve (external links are never fetched).
  samples    docs/samples/samples.json: every sample regenerates byte-identically (SHA-256).

Output: `<CLASS> <file>:<line> <detail>` per defect, then a summary line.
Exit codes: 0 clean, 1 defects, 2 usage error or required tool missing. No network access, no key files read.
"""
import argparse
import hashlib
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
TERMS_FILE = Path("tools/repo_check/data/removed-model-terms.txt")  # MG-836: one term list for docs and active-scope
SECTIONS = ["examples", "counts", "generated", "models", "links", "samples"]
COUNT_KINDS = ["strategies", "presets", "metrics", "mgl-constructs", "mcp-tools"]
DOC_DIRS = ["docs/guides", "docs/mgl", "docs/mcp", "docs/catalog", "docs/metrics", "docs/samples"]
DOC_FILES = ["README.md", "examples/README.md"]
# Generated history (all 301 features incl. round-1 records): links are checked, the model rule is not applied.
MODEL_EXEMPT = {"docs/lab/engineering/reports/feature-evidence.md"}
REMOVAL_CONTEXT = ("removed", "retired", "historical", "legacy", "round-1", "round 1", "no longer", "archive")
GENERATED = [("docs/mgl/model-reference.md", "examples"), ("docs/mgl/coverage-matrix.md", "coverage"),
             ("docs/mgl/mgl-1.schema.json", "schema")]
TIMEOUT = 300
SAMPLE_MAX_BYTES = 64 * 1024

FENCE_RE = re.compile(r"^(\s*)(`{3,}|~{3,})(.*)$")
COUNT_RE = re.compile(r"<!--\s*count:([A-Za-z0-9_-]+)\s*-->\s*(\d+)")
LINK_RE = re.compile(r"!?\[(?:[^\]\[]|\[[^\]]*\])*\]\(\s*<?([^)\s>]+)>?(?:\s+\"[^\"]*\")?\s*\)")
REFDEF_RE = re.compile(r"^\s*\[[^\]]+\]:\s*(\S+)")
CODESPAN_RE = re.compile(r"`+[^`]*`+")


class Checker:
    def __init__(self, root: Path, tools: dict, metric_program: str | None = None):
        self.root = root
        self.tools = tools
        self.metric_program = metric_program  # runner program name for metric_tool (`<runner> NAME ...`)
        self.defects = []
        self.stats = {"blocks": 0, "commands": 0, "counts": 0, "generated": 0, "samples": 0, "links": 0}
        self._counts = {}
        self._docs = None

    # ---------- helpers ----------
    def defect(self, cls, rel, line, detail):
        self.defects.append(f"{cls} {rel}:{line} {detail}")

    def docs(self):
        if self._docs is None:
            files = []
            for d in DOC_DIRS:
                base = self.root / d
                if base.is_dir():
                    files += [p for p in base.rglob("*.md") if p.is_file()]
            files += [self.root / f for f in DOC_FILES if (self.root / f).is_file()]
            self._docs = sorted(set(files))
        return self._docs

    def rel(self, p: Path):
        return p.relative_to(self.root).as_posix()

    @staticmethod
    def read(p: Path):
        return p.read_text(encoding="utf-8").replace("\r\n", "\n")

    def run_tool(self, argv, cwd, timeout=TIMEOUT, stdin_text=None):
        return subprocess.run(argv, cwd=cwd, capture_output=True, timeout=timeout,
                              input=(stdin_text.encode("utf-8") if stdin_text is not None else None),
                              stdin=(None if stdin_text is not None else subprocess.DEVNULL))

    @staticmethod
    def lines_without_fences(text):
        """Yields (line_no, line) outside fenced code blocks."""
        fence = None
        for n, line in enumerate(text.split("\n"), 1):
            m = FENCE_RE.match(line)
            if m:
                mark = m.group(2)
                if fence is None:
                    fence = mark[0] * len(mark)
                    continue
                if mark.startswith(fence) and not m.group(3).strip():
                    fence = None
                    continue
            if fence is None:
                yield n, line

    # ---------- examples ----------
    def blocks(self, text):
        out, cur, fence = [], None, None
        for n, line in enumerate(text.split("\n"), 1):
            m = FENCE_RE.match(line)
            if fence is None:
                if m:
                    fence = m.group(2)[0] * len(m.group(2))
                    info = m.group(3).split()
                    cur = {"line": n, "lines": []} if "mg-verify" in info else None
                continue
            if m and m.group(2).startswith(fence) and not m.group(3).strip():
                if cur is not None:
                    out.append(cur)
                fence, cur = None, None
                continue
            if cur is not None:
                cur["lines"].append((n, line))
        return out

    @staticmethod
    def parse_steps(block):
        steps = []
        for n, line in block["lines"]:
            s = line.rstrip()
            if s.startswith("$ "):
                steps.append({"line": n, "cmd": s[2:].strip(), "expect": [], "exit": 0})
            elif not steps or not s.strip() or s.lstrip().startswith("# "):
                continue
            elif re.fullmatch(r"\[exit (\d+)\]", s.strip()):
                steps[-1]["exit"] = int(re.fullmatch(r"\[exit (\d+)\]", s.strip()).group(1))
            else:
                steps[-1]["expect"].append((n, s.strip()))
        return steps

    @staticmethod
    def pattern(expected):
        if expected == "...":
            return None
        return re.compile(".*".join(re.escape(part) for part in expected.split("...")))

    def check_examples(self):
        tool_names = {"midigenesis": self.tools.get("midigenesis"), "midigenesis_mcp": self.tools.get("mcp"),
                      "midigenesis_ws": self.tools.get("ws")}
        for doc in self.docs():
            rel = self.rel(doc)
            for block in self.blocks(self.read(doc)):
                self.stats["blocks"] += 1
                steps = self.parse_steps(block)
                if not steps:
                    self.defect("DRIFT", rel, block["line"], "mg-verify block has no `$ ` command")
                    continue
                with tempfile.TemporaryDirectory(prefix="mg-docs-") as tmp:
                    scratch = Path(tmp)
                    for src, dst in (("examples", "examples"), ("docs/samples", "samples")):
                        if (self.root / src).is_dir():
                            shutil.copytree(self.root / src, scratch / dst)
                    for st in steps:
                        if not self.run_step(rel, st, scratch, tool_names):
                            break

    def run_step(self, rel, st, scratch, tool_names):
        try:
            argv = shlex.split(st["cmd"], posix=True)
        except ValueError as e:
            self.defect("DRIFT", rel, st["line"], f"cannot split command: {e}")
            return False
        if not argv or argv[0] not in tool_names:
            self.defect("FOREIGN", rel, st["line"], f"only product tools may run in mg-verify blocks: {st['cmd'][:60]}")
            return False
        exe = tool_names[argv[0]]
        if not exe:
            self.defect("FOREIGN", rel, st["line"], f"tool {argv[0]} was not supplied to the checker")
            return False
        self.stats["commands"] += 1
        try:
            r = self.run_tool([str(exe)] + argv[1:], scratch)
        except subprocess.TimeoutExpired:
            self.defect("EXIT", rel, st["line"], f"timeout after {TIMEOUT}s: {st['cmd'][:60]}")
            return False
        out = (r.stdout.decode("utf-8", "replace") + "\n" + r.stderr.decode("utf-8", "replace")).replace("\r\n", "\n")
        actual = [ln.strip() for ln in out.split("\n")]   # indentation is not compared (JSON output)
        ok = True
        if r.returncode != st["exit"]:
            self.defect("EXIT", rel, st["line"], f"exit {r.returncode}, documented {st['exit']}: {st['cmd'][:60]}")
            ok = False
        i = 0
        for n, exp in st["expect"]:
            pat = self.pattern(exp)
            if pat is None:
                continue
            while i < len(actual) and not pat.fullmatch(actual[i]):
                i += 1
            if i == len(actual):
                self.defect("DRIFT", rel, n, f"documented output not found (in order): {exp[:80]}")
                ok = False
                break
            i += 1
        return ok

    # ---------- counts ----------
    def actual_count(self, kind):
        if kind in self._counts:
            return self._counts[kind]
        value, why = None, ""
        mg = self.tools.get("midigenesis")
        try:
            with tempfile.TemporaryDirectory(prefix="mg-docs-count-") as tmp:
                if kind == "strategies":
                    value = self.last_line_count(self.run_tool([str(mg), "catalog"], tmp), "strategies")
                elif kind == "presets":
                    value = self.last_line_count(self.run_tool([str(mg), "presets"], tmp), "presets")
                elif kind == "mgl-constructs":
                    r = self.run_tool([str(mg), "mgl", "coverage"], tmp)
                    m = re.search(r"(\d+) constructs", r.stdout.decode("utf-8", "replace"))
                    value = int(m.group(1)) if r.returncode == 0 and m else None
                elif kind == "metrics":
                    tool = self.tools.get("metric_tool")
                    if not tool:
                        why = "metric_tool not supplied (--metric-tool)"
                    else:
                        r = self.run_tool([str(tool), *([self.metric_program] if self.metric_program else []), "write-docs", tmp], tmp)
                        cat = Path(tmp) / "metric-catalog.md"
                        m = re.search(r"Registered metrics: \*\*(\d+)\*\*", cat.read_text(encoding="utf-8")) if cat.is_file() else None
                        value = int(m.group(1)) if r.returncode == 0 and m else None
                elif kind == "mcp-tools":
                    if not self.tools.get("mcp"):
                        why = "midigenesis_mcp not supplied (--mcp)"
                    else:
                        value = self.mcp_tool_count(tmp)
        except (OSError, subprocess.TimeoutExpired) as e:
            why = str(e)
        if value is None and not why:
            why = "the product did not report a count"
        self._counts[kind] = (value, why)
        return self._counts[kind]

    @staticmethod
    def last_line_count(r, noun):
        lines = [ln.strip() for ln in r.stdout.decode("utf-8", "replace").splitlines() if ln.strip()]
        m = re.fullmatch(rf"(\d+) {noun}", lines[-1]) if r.returncode == 0 and lines else None
        return int(m.group(1)) if m else None

    def mcp_tool_count(self, cwd):
        """tools/list over stdio (legacy initialize handshake); follows nextCursor pagination."""
        names, cursor = set(), None
        for _ in range(50):
            msgs = [{"jsonrpc": "2.0", "id": 1, "method": "initialize",
                     "params": {"protocolVersion": "2025-11-25", "capabilities": {},
                                "clientInfo": {"name": "docs-check", "version": "1"}}},
                    {"jsonrpc": "2.0", "method": "notifications/initialized"},
                    {"jsonrpc": "2.0", "id": 2, "method": "tools/list", "params": ({"cursor": cursor} if cursor else {})}]
            stdin = "".join(json.dumps(m) + "\n" for m in msgs)
            r = self.run_tool([str(self.tools["mcp"]), "--quiet", "--root", str(cwd)], cwd, stdin_text=stdin)
            result = None
            for line in r.stdout.decode("utf-8", "replace").splitlines():
                try:
                    msg = json.loads(line)
                except ValueError:
                    continue
                if msg.get("id") == 2:
                    result = msg.get("result")
            if not isinstance(result, dict):
                return None
            names.update(t.get("name") for t in result.get("tools", []))
            cursor = result.get("nextCursor")
            if not cursor:
                return len(names)
        return None

    def check_counts(self):
        for doc in self.docs():
            rel = self.rel(doc)
            for n, line in self.lines_without_fences(self.read(doc)):
                for m in COUNT_RE.finditer(line):
                    kind, documented = m.group(1), int(m.group(2))
                    self.stats["counts"] += 1
                    if kind not in COUNT_KINDS:
                        self.defect("COUNT-KIND", rel, n, f"unknown count kind '{kind}' (known: {', '.join(COUNT_KINDS)})")
                        continue
                    value, why = self.actual_count(kind)
                    if value is None:
                        self.defect("COUNT", rel, n, f"{kind}: cannot obtain the product count ({why})")
                    elif value != documented:
                        self.defect("COUNT", rel, n, f"{kind}: documented {documented}, product reports {value}")

    # ---------- generated pages ----------
    def check_generated(self):
        mg = self.tools.get("midigenesis")
        for rel, sub in GENERATED:
            page = self.root / rel
            if not page.is_file():
                continue
            self.stats["generated"] += 1
            with tempfile.TemporaryDirectory(prefix="mg-docs-gen-") as tmp:
                out = Path(tmp) / "page"
                r = self.run_tool([str(mg), "mgl", sub, "--out", str(out)], tmp)
                if r.returncode != 0 or not out.is_file():
                    self.defect("GENERATED", rel, 1, f"`midigenesis mgl {sub}` failed (exit {r.returncode})")
                    continue
                want = out.read_bytes().replace(b"\r\n", b"\n")
            have = page.read_bytes().replace(b"\r\n", b"\n")
            if have != want:
                self.defect("GENERATED", rel, 1, f"stale: differs from `midigenesis mgl {sub}` (regenerate with --out {rel})")

    # ---------- removed models ----------
    def check_models(self):
        terms = load_removed_terms(self.root)
        for doc in self.docs():
            rel = self.rel(doc)
            if rel in MODEL_EXEMPT:
                continue
            for n, line in enumerate(self.read(doc).split("\n"), 1):
                low = line.lower()
                hits = [t for t in terms if t in low]
                if hits and not any(c in low for c in REMOVAL_CONTEXT):
                    self.defect("MODEL", rel, n, f"removed model named without removal context: {hits[0]}")

    # ---------- links ----------
    @staticmethod
    def slug(heading):
        h = re.sub(r"!?\[([^\]]*)\]\([^)]*\)", r"\1", heading)
        h = re.sub(r"<[^>]+>", "", h).replace("`", "").strip().lower()
        h = "".join(ch for ch in h if ch.isalnum() or ch in " -_")
        return h.replace(" ", "-")

    def anchors(self, path: Path, cache={}):
        key = str(path)
        if key not in cache:
            seen, out = {}, set()
            for _, line in self.lines_without_fences(self.read(path)):
                m = re.match(r"^\s{0,3}#{1,6}\s+(.*?)\s*#*\s*$", line)
                if m:
                    s = self.slug(m.group(1))
                    k = seen.get(s, 0)
                    out.add(s if k == 0 else f"{s}-{k}")
                    seen[s] = k + 1
            for m in re.finditer(r"<a\s+(?:name|id)=\"([^\"]+)\"", self.read(path)):
                out.add(m.group(1))
            cache[key] = out
        return cache[key]

    def check_links(self):
        for doc in self.docs():
            rel = self.rel(doc)
            for n, line in self.lines_without_fences(self.read(doc)):
                line = CODESPAN_RE.sub("", line)
                targets = [m.group(1) for m in LINK_RE.finditer(line)]
                m = REFDEF_RE.match(line)
                if m:
                    targets.append(m.group(1))
                for t in targets:
                    if re.match(r"^[a-zA-Z][a-zA-Z0-9+.-]*:", t):   # http:, https:, mailto: ... never fetched
                        continue
                    self.stats["links"] += 1
                    path_part, _, anchor = t.partition("#")
                    target = doc if not path_part else (doc.parent / path_part.replace("%20", " "))
                    try:
                        target.resolve().relative_to(self.root.resolve())
                    except ValueError:
                        self.defect("LINK", rel, n, f"link leaves the repository: {t}")
                        continue
                    if not target.exists():
                        self.defect("LINK", rel, n, f"missing link target: {t}")
                        continue
                    if anchor and target.is_file() and target.suffix.lower() == ".md":
                        if anchor.lower() not in self.anchors(target):
                            self.defect("ANCHOR", rel, n, f"no heading for anchor: {t}")

    # ---------- samples ----------
    def check_samples(self, write=False):
        rel = "docs/samples/samples.json"
        manifest_path = self.root / rel
        if not manifest_path.is_file():
            self.defect("SAMPLE", rel, 1, "samples manifest missing")
            return
        try:
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        except ValueError as e:
            self.defect("SAMPLE", rel, 1, f"invalid JSON: {e}")
            return
        samples = manifest.get("samples", [])
        if manifest.get("schema") != "midigenesis.samples" or manifest.get("version") != 1:
            self.defect("SAMPLE", rel, 1, "schema must be midigenesis.samples version 1")
        if not 3 <= len(samples) <= 5:
            self.defect("SAMPLE", rel, 1, f"expected 3 to 5 samples, found {len(samples)}")
        mg = self.tools.get("midigenesis")
        for s in samples:
            sid = s.get("id", "?")
            fname = s.get("file", "")
            args = s.get("args", [])
            if not re.fullmatch(r"[a-z0-9_]+\.mid", fname) or not isinstance(args, list) or "{out}" not in args:
                self.defect("SAMPLE", rel, 1, f"{sid}: needs a plain .mid file name and args containing {{out}}")
                continue
            self.stats["samples"] += 1
            with tempfile.TemporaryDirectory(prefix="mg-docs-sample-") as tmp:
                scratch = Path(tmp)
                shutil.copytree(self.root / "docs/samples", scratch / "samples")
                out = scratch / "out" / fname
                out.parent.mkdir()
                argv = [str(mg)] + [str(out) if a == "{out}" else a for a in args]
                r = self.run_tool(argv, scratch)
                if r.returncode != 0 or not out.is_file():
                    self.defect("SAMPLE", rel, 1, f"{sid}: command failed (exit {r.returncode})")
                    continue
                data = out.read_bytes()
            digest = hashlib.sha256(data).hexdigest()
            committed = self.root / "docs/samples" / fname
            if write:
                committed.write_bytes(data)
                s["sha256"], s["bytes"] = digest, len(data)
                continue
            if len(data) > SAMPLE_MAX_BYTES:
                self.defect("SAMPLE", rel, 1, f"{sid}: {len(data)} bytes exceeds {SAMPLE_MAX_BYTES}")
            if s.get("sha256") != digest:
                self.defect("SAMPLE", rel, 1, f"{sid}: regenerated sha256 {digest[:12]} != manifest {str(s.get('sha256'))[:12]}")
            if not committed.is_file() or hashlib.sha256(committed.read_bytes()).hexdigest() != s.get("sha256"):
                self.defect("SAMPLE", rel, 1, f"{sid}: committed docs/samples/{fname} does not hash to the manifest value")
        if write:
            manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")


def load_removed_terms(root: Path):
    """The MG-138 term list, read (not copied) from the data file the active-scope check (mg_repo_check) also reads."""
    path = root / TERMS_FILE
    if not path.is_file():
        path = REPO / TERMS_FILE
    return [t.strip().lower() for t in path.read_text(encoding="utf-8").splitlines() if t.strip()]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--midigenesis", required=True)
    ap.add_argument("--mcp")
    ap.add_argument("--metric-tool")
    ap.add_argument("--program", default=None, help="program name passed first to --metric-tool (test runner)")
    ap.add_argument("--ws")
    ap.add_argument("--root")
    ap.add_argument("--only")
    ap.add_argument("--write-samples", action="store_true")
    a = ap.parse_args()
    root = Path(a.root).resolve() if a.root else REPO
    tools = {}
    for key, val in (("midigenesis", a.midigenesis), ("mcp", a.mcp), ("metric_tool", a.metric_tool), ("ws", a.ws)):
        if val is None:
            continue
        p = Path(val).resolve()
        if not p.is_file():
            print(f"docs check: tool not found: {val}")
            return 2
        tools[key] = p
    only = SECTIONS if not a.only else [s.strip() for s in a.only.split(",") if s.strip()]
    bad = [s for s in only if s not in SECTIONS]
    if bad:
        print(f"docs check: unknown section(s) {', '.join(bad)}; known: {', '.join(SECTIONS)}")
        return 2
    c = Checker(root, tools, a.program)
    if a.write_samples:
        c.check_samples(write=True)
        print(f"docs check: wrote {c.stats['samples']} samples; {len(c.defects)} defects")
        for d in c.defects:
            print(d)
        return 1 if c.defects else 0
    for s in only:
        getattr(c, f"check_{s}")()
    for d in c.defects:
        print(d)
    st = c.stats
    print(f"docs check: {st['blocks']} blocks/{st['commands']} commands verified, {st['counts']} count markers, "
          f"{st['generated']} generated pages, {st['samples']} samples, {st['links']} links; {len(c.defects)} defects")
    return 1 if c.defects else 0


if __name__ == "__main__":
    sys.exit(main())
