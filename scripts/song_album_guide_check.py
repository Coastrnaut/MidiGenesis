#!/usr/bin/env python3
"""MG-640: check the song and album guide (docs/guides/song-and-album.md) against the live product catalogues.

Usage:
  python -I scripts/song_album_guide_check.py --midigenesis EXE --ws EXE --mcp EXE --ws-mcp EXE
         --metric-tool EXE [--program metric_tool] [--root DIR] [--guide PATH] [--write]
  python -I scripts/song_album_guide_check.py --self-test (same tool arguments)

Live catalogues (read from the built tools on every run, never from a copy):
  commands  usage texts of `midigenesis` (no arguments, mgl, judge, listen), `midigenesis_ws` (no arguments, album),
            `midigenesis_mcp --help` and `midigenesis_ws_mcp --help`: tool -> sub-command path -> options
  tools     `tools/list` of midigenesis_mcp and midigenesis_ws_mcp over stdio (the ws server on a fresh workspace)
  metrics   `metric_tool write-docs` -> metric-registry.json ids
  presets   `midigenesis presets` ids

Guide rules (contract: specs/640-mg-640-song-and-album-guide/contracts/guide-check.md):
  - code spans and `$ ` lines that start with a product tool are commands: the sub-command path must exist and every
    --option must be in that path's usage, or be run in an `mg-verify` block of the guide (docs.check executes those);
    a --preset value must be a live preset;
  - other dotted code spans are MCP tools (if in a tools list) or metric ids (if in the metric catalogue); a dotted
    span whose prefix is a tool group or metric family but that is in neither list is a defect;
  - a code span right after the word "preset" must be a live preset id;
  - every `### ` step under `## One song` and `## An album` names at least one verified command or tool;
  - required policy phrases present; no musical-quality claims; pending Round 5 features only under
    `## Not yet available`;
  - the generated reference block lists every tool, metric and preset the guide names with its live catalogue text.

Output: one `<CLASS> <file>:<line> <detail>` line per defect, then
  `song album guide: S steps, C commands, T tools, M metrics, P presets checked; D defects`.
Exit 0 clean, 1 defects, 2 usage error or missing tool/catalogue. No network access, no key files, product tools only.
"""
import argparse
import json
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
GUIDE = Path("docs/guides/song-and-album.md")
TIMEOUT = 120
TOOLS = ("midigenesis", "midigenesis_ws", "midigenesis_mcp", "midigenesis_ws_mcp")
GEN_START = "<!-- mg640:generated:start -->"
GEN_END = "<!-- mg640:generated:end -->"
STEP_SECTIONS = ("One song", "An album")
PENDING_SECTION = "Not yet available"
# MG-642 (real song production check) passed on 2026-12-03; the Budget section cites its record (RP-178 F8-02), so it is
# no longer a pending id. MG-636, MG-637, MG-638 and MG-641 passed and are described in the stages where they apply
# (RP-178 F8-08). MG-633 passed as a core-only feature that no command runs yet: the guide describes it under
# 'Not yet available' without naming the id, and the id stays guarded so no stage advertises it as runnable.
PENDING_IDS = ("MG-633",)
POLICY_PHRASES = ("nothing connects", "consent", "reserve", "never silent", "never resent automatically",
                  "never switches", "guards", "blind", "both orders", "spend cap", "approve", "locked", "stale",
                  "draft", "every reason", "cannot be saved, nothing is sent",
                  "reopening a workspace never contacts a provider")
QUALITY_CLAIMS = ("sounds good", "sounds great", "great-sounding", "good-sounding", "high-quality music",
                  "high quality music", "better music", "better songs", "better song", "hit song", "radio-ready",
                  "professional-sounding", "beautiful", "catchy", "guaranteed")
FILE_EXT = (".mgl", ".mid", ".json", ".jsonl", ".md", ".mgproj", ".csv", ".wav", ".txt", ".exe", ".py", ".cpp", ".h")
CLASSES = ("UNKNOWN-COMMAND", "UNKNOWN-OPTION", "UNKNOWN-TOOL", "UNKNOWN-METRIC", "UNKNOWN-PRESET", "STEP-NO-COMMAND",
           "POLICY-MISSING", "QUALITY-CLAIM", "PENDING-OUTSIDE", "GENERATED-STALE", "GENERATED-MISSING")

FENCE_RE = re.compile(r"^(\s*)(`{3,}|~{3,})(.*)$")
SPAN_RE = re.compile(r"`([^`\n]+)`")
OPT_RE = re.compile(r"--[a-z][a-z0-9-]*")
DOTTED_RE = re.compile(r"^[a-z][a-z0-9_]*\.[a-z][a-z0-9_]*$")
WORD_RE = re.compile(r"^[a-z][a-z0-9-]*$")


class CatalogueError(Exception):
    pass


# ---------------------------------------------------------------- catalogues
def run(argv, cwd, stdin_text=None):
    try:
        r = subprocess.run([str(a) for a in argv], cwd=cwd, capture_output=True, timeout=TIMEOUT,
                           input=(stdin_text.encode("utf-8") if stdin_text is not None else None),
                           stdin=(None if stdin_text is not None else subprocess.DEVNULL))
    except (OSError, subprocess.TimeoutExpired) as e:
        raise CatalogueError(f"cannot run {Path(str(argv[0])).name}: {e}")
    return r.returncode, (r.stdout.decode("utf-8", "replace") + "\n" + r.stderr.decode("utf-8", "replace"))


def parse_usage(tool, text, table):
    """Adds every usage line `tool word|word word ... [--opt]` to table[tool][path] = set(options)."""
    last = None
    for raw in text.replace("\r\n", "\n").split("\n"):
        toks = raw.strip().split()
        if toks and toks[0] == "usage:":
            toks = toks[1:]
        if toks and last is not None and toks[0][0] in "[(-":
            for p in last:  # continuation line of the previous usage line
                table[tool][p].update(OPT_RE.findall(" ".join(toks)))
            continue
        last = None
        if not toks or toks[0] != tool:
            continue
        rest = toks[1:]
        paths = [()]
        i = 0
        while i < len(rest):
            alts = rest[i].split("|")
            if not all(WORD_RE.match(a) for a in alts):
                break
            paths = [p + (a,) for p in paths for a in alts]
            i += 1
        opts = set(OPT_RE.findall(" ".join(rest[i:])))
        for p in paths:
            table.setdefault(tool, {}).setdefault(p, set()).update(opts)
        last = paths


def mcp_tools(argv, cwd):
    names, cursor = {}, None
    for _ in range(50):
        msgs = [{"jsonrpc": "2.0", "id": 1, "method": "initialize",
                 "params": {"protocolVersion": "2025-11-25", "capabilities": {},
                            "clientInfo": {"name": "song-album-guide-check", "version": "1"}}},
                {"jsonrpc": "2.0", "method": "notifications/initialized"},
                {"jsonrpc": "2.0", "id": 2, "method": "tools/list", "params": ({"cursor": cursor} if cursor else {})}]
        _, out = run(argv, cwd, "".join(json.dumps(m) + "\n" for m in msgs))
        result = None
        for line in out.splitlines():
            try:
                msg = json.loads(line)
            except ValueError:
                continue
            if isinstance(msg, dict) and msg.get("id") == 2:
                result = msg.get("result")
        if not isinstance(result, dict):
            raise CatalogueError(f"{Path(str(argv[0])).name}: no tools/list answer")
        for t in result.get("tools", []):
            names[t.get("name")] = " ".join(str(t.get("description", "")).split())
        cursor = result.get("nextCursor")
        if not cursor:
            return names
    raise CatalogueError("tools/list pagination did not end")


def collect(tools, program):
    cat = {"commands": {}, "tools": {}, "metrics": {}, "presets": {}}
    with tempfile.TemporaryDirectory(prefix="mg640-cat-") as tmp:
        t = Path(tmp)
        mg, ws = tools["midigenesis"], tools["midigenesis_ws"]
        for args in ([], ["mgl"], ["judge"], ["listen"]):
            parse_usage("midigenesis", run([mg] + args, tmp)[1], cat["commands"])
        for args in ([], ["album"]):
            parse_usage("midigenesis_ws", run([ws] + args, tmp)[1], cat["commands"])
        parse_usage("midigenesis_mcp", run([tools["midigenesis_mcp"], "--help"], tmp)[1], cat["commands"])
        parse_usage("midigenesis_ws_mcp", run([tools["midigenesis_ws_mcp"], "--help"], tmp)[1], cat["commands"])
        for tool in TOOLS:
            if not cat["commands"].get(tool):
                raise CatalogueError(f"no usage lines read from {tool}")
        root = t / "mcp-root"
        root.mkdir()
        for name, desc in mcp_tools([tools["midigenesis_mcp"], "--quiet", "--root", root], tmp).items():
            cat["tools"][name] = ("midigenesis_mcp", desc)
        code, out = run([ws, "create", t / "ws", "--title", "guide check"], tmp)
        if code != 0:
            raise CatalogueError(f"midigenesis_ws create failed (exit {code}): {out.strip()[:120]}")
        for name, desc in mcp_tools([tools["midigenesis_ws_mcp"], "--workspace", t / "ws"], tmp).items():
            cat["tools"].setdefault(name, ("midigenesis_ws_mcp", desc))
        docs = t / "metric-docs"
        docs.mkdir()
        code, out = run([tools["metric_tool"], *([program] if program else []), "write-docs", docs], tmp)
        reg = docs / "metric-registry.json"
        if code != 0 or not reg.is_file():
            raise CatalogueError(f"metric_tool write-docs failed (exit {code})")
        for m in json.loads(reg.read_text(encoding="utf-8")).get("metrics", []):
            cat["metrics"][m["id"]] = f"{m.get('kind', '?')}, {m.get('category', '?')}, scope {m.get('scope', 'song')}"
        code, out = run([mg, "presets"], tmp)
        for line in out.splitlines():
            cols = line.split("\t")
            if len(cols) >= 5 and re.fullmatch(r"[a-z0-9_]+", cols[0]):
                cat["presets"][cols[0]] = f"{cols[4]} ({cols[1]}, {cols[2]}, {cols[3]} BPM)"
        if code != 0 or not cat["presets"]:
            raise CatalogueError("midigenesis presets returned no presets")
    if not cat["tools"] or not cat["metrics"]:
        raise CatalogueError("empty tool or metric catalogue")
    return cat


# ---------------------------------------------------------------- guide
def split_lines(text):
    """(line_no, line, in_fence, fence_info) for every line; fence lines themselves have in_fence=None."""
    out, fence, info = [], None, ""
    for n, line in enumerate(text.split("\n"), 1):
        m = FENCE_RE.match(line)
        if m and fence is None:
            fence, info = m.group(2)[0] * len(m.group(2)), m.group(3).strip()
            out.append((n, line, None, info))
            continue
        if m and fence is not None and m.group(2).startswith(fence) and not m.group(3).strip():
            fence, info = None, ""
            out.append((n, line, None, ""))
            continue
        out.append((n, line, fence is not None, info))
    return out


class Checker:
    def __init__(self, cat, rel="docs/guides/song-and-album.md"):
        self.cat = cat
        self.rel = rel
        self.defects = []
        self.seen = {"commands": 0, "tools": set(), "metrics": set(), "presets": set(), "steps": 0}
        self.tool_groups = {n.split(".")[0] for n in cat["tools"] if "." in n}
        self.metric_families = {n.split(".")[0] for n in cat["metrics"]}

    def defect(self, cls, line, detail):
        self.defects.append((cls, f"{cls} {self.rel}:{line} {detail}"))

    # ---- commands
    def check_command(self, n, cmd, verified_opts):
        try:
            argv = shlex.split(cmd, posix=True)
        except ValueError as e:
            self.defect("UNKNOWN-COMMAND", n, f"cannot split: {e}")
            return False
        tool = argv[0]
        paths = self.cat["commands"].get(tool, {})
        words = []
        for a in argv[1:]:
            if a.startswith("-") or not WORD_RE.match(a):
                break
            words.append(a)
        path = None
        for k in range(len(words), -1, -1):
            if tuple(words[:k]) in paths:
                path = tuple(words[:k])
                break
        if path is None or (path == () and words):
            self.defect("UNKNOWN-COMMAND", n, f"`{tool} {' '.join(words)}` is not in the live usage of {tool}")
            return False
        self.seen["commands"] += 1
        ok = True
        allowed = paths[path] | verified_opts.get((tool, path), set())
        for i, a in enumerate(argv[1:], 1):
            if a.startswith("--"):
                opt = a.split("=", 1)[0]
                if opt not in allowed:
                    self.defect("UNKNOWN-OPTION", n, f"{opt} is not an option of `{' '.join((tool,) + path)}`")
                    ok = False
                if opt == "--preset" and i + 1 < len(argv):
                    ok = self.check_preset(n, argv[i + 1]) and ok
        return ok

    def check_preset(self, n, value):
        if re.fullmatch(r"[A-Z_]+|ID|<.*>", value):
            return True  # placeholder
        if value in self.cat["presets"]:
            self.seen["presets"].add(value)
            return True
        self.defect("UNKNOWN-PRESET", n, f"preset {value} is not in `midigenesis presets`")
        return False

    # ---- names
    def check_name(self, n, span):
        """Returns True when the span is a verified tool (counts for steps)."""
        if span in self.cat["tools"]:
            self.seen["tools"].add(span)
            return True
        if span in self.cat["metrics"]:
            self.seen["metrics"].add(span)
            return False
        if not DOTTED_RE.match(span) or span.endswith(FILE_EXT):
            return False
        prefix = span.split(".")[0]
        if prefix in self.metric_families:
            self.defect("UNKNOWN-METRIC", n, f"{span} is not in the live metric catalogue")
        elif prefix in self.tool_groups:
            self.defect("UNKNOWN-TOOL", n, f"{span} is not in the tools/list of midigenesis_mcp or midigenesis_ws_mcp")
        return False

    # ---- main
    def check(self, text):
        lines = split_lines(text)
        gen_lines = [n for n, l, f, _ in lines if l.strip() in (GEN_START, GEN_END)]
        in_gen = set()
        if len(gen_lines) == 2:
            in_gen = set(range(gen_lines[0], gen_lines[1] + 1))
        # options proven by an mg-verify run (docs.check executes those blocks)
        verified = {}
        for n, line, fence, info in lines:
            if fence and "mg-verify" in info.split() and line.strip().startswith("$ "):
                try:
                    argv = shlex.split(line.strip()[2:], posix=True)
                except ValueError:
                    continue
                if argv and argv[0] in TOOLS:
                    words = []
                    for a in argv[1:]:
                        if a.startswith("-") or not WORD_RE.match(a):
                            break
                        words.append(a)
                    for k in range(len(words), -1, -1):
                        if tuple(words[:k]) in self.cat["commands"].get(argv[0], {}):
                            verified.setdefault((argv[0], tuple(words[:k])), set()).update(
                                a.split("=", 1)[0] for a in argv[1:] if a.startswith("--"))
                            break
        section, step, step_line, step_ok = None, None, 0, False

        def close_step():
            if step is not None and section in STEP_SECTIONS:
                self.seen["steps"] += 1
                if not step_ok:
                    self.defect("STEP-NO-COMMAND", step_line, f"step '{step}' names no reachable command or MCP tool")

        for n, line, fence, info in lines:
            if n in in_gen:
                continue
            if fence is False:
                h2 = re.match(r"^##\s+(.*?)\s*$", line)
                h3 = re.match(r"^###\s+(.*?)\s*$", line)
                if h2:
                    close_step()
                    section, step = h2.group(1), None
                    continue
                if h3:
                    close_step()
                    step, step_line, step_ok = h3.group(1), n, False
                    continue
            low = line.lower()
            for pid in PENDING_IDS:
                if pid in line and section != PENDING_SECTION:
                    self.defect("PENDING-OUTSIDE", n, f"{pid} is pending; name it only under '## {PENDING_SECTION}'")
            if fence is None:
                continue
            if fence:
                s = line.strip()
                if s.startswith("$ "):
                    cmd = s[2:].strip()
                    if cmd.split(" ")[0] in TOOLS and self.check_command(n, cmd, verified):
                        step_ok = True
                continue
            for claim in QUALITY_CLAIMS:
                if claim in low:
                    self.defect("QUALITY-CLAIM", n, f"musical-quality claim '{claim}'")
            prev_end = 0
            for m in SPAN_RE.finditer(line):
                span = m.group(1).strip()
                before = line[prev_end:m.start()].lower()
                prev_end = m.end()
                first = span.split(" ")[0]
                if first in TOOLS:
                    if " " in span or span in TOOLS:
                        if self.check_command(n, span, verified):
                            step_ok = True
                    continue
                if re.search(r"\bpresets?\s*$", before) and re.fullmatch(r"[a-z0-9_]+", span):
                    self.check_preset(n, span)
                    continue
                if self.check_name(n, span):
                    step_ok = True
        close_step()
        full = text.lower()
        for p in POLICY_PHRASES:
            if p not in full:
                self.defect("POLICY-MISSING", 1, f"required statement missing: '{p}'")
        self.check_generated(text, gen_lines)

    # ---- generated block
    def render_block(self):
        rows = ["| Kind | Name | Live catalogue entry |", "|---|---|---|"]

        def cell(s):
            s = " ".join(str(s).split()).replace("|", "\\|")
            return s if len(s) <= 160 else s[:157].rstrip() + "..."
        for name in sorted(self.seen["tools"]):
            server, desc = self.cat["tools"][name]
            rows.append(f"| MCP tool ({server}) | `{name}` | {cell(desc)} |")
        for name in sorted(self.seen["metrics"]):
            rows.append(f"| metric | `{name}` | {cell(self.cat['metrics'][name])} |")
        for name in sorted(self.seen["presets"]):
            rows.append(f"| preset | `{name}` | {cell(self.cat['presets'][name])} |")
        return "\n".join(rows)

    def check_generated(self, text, gen_lines):
        if len(gen_lines) != 2:
            self.defect("GENERATED-MISSING", 1, f"the guide needs one block between {GEN_START} and {GEN_END}")
            return
        body = "\n".join(text.split("\n")[gen_lines[0]:gen_lines[1] - 1]).strip()
        if body != self.render_block():
            self.defect("GENERATED-STALE", gen_lines[0],
                        "reference block differs from the live catalogues; regenerate with --write")


def rewrite(text, block):
    lines = text.split("\n")
    idx = [i for i, l in enumerate(lines) if l.strip() in (GEN_START, GEN_END)]
    if len(idx) != 2:
        return None
    return "\n".join(lines[:idx[0] + 1] + [block] + lines[idx[1]:])


def check_text(cat, text):
    c = Checker(cat)
    c.check(text)
    return c


def summary(c):
    s = c.seen
    return (f"song album guide: {s['steps']} steps, {s['commands']} commands, {len(s['tools'])} tools, "
            f"{len(s['metrics'])} metrics, {len(s['presets'])} presets checked; {len(c.defects)} defects")


# ---------------------------------------------------------------- self-test
MUTATIONS = [
    ("UNKNOWN-COMMAND", lambda t: t.replace("\n## One song\n", "\n## One song\n\nRun `midigenesis mgl lintify plan.mgl`.\n", 1)),
    ("UNKNOWN-OPTION", lambda t: t.replace("\n## An album\n", "\n## An album\n\nRun `midigenesis_ws album show DIR --colour`.\n", 1)),
    ("UNKNOWN-TOOL", lambda t: t.replace("\n## One song\n", "\n## One song\n\nAsk `evaluate.vibes`.\n", 1)),
    ("UNKNOWN-METRIC", lambda t: t.replace("\n## One song\n", "\n## One song\n\nWatch `melody.sparkle_index`.\n", 1)),
    ("UNKNOWN-PRESET", lambda t: t.replace("\n## One song\n", "\n## One song\n\nUse the preset `no_such_genre`.\n", 1)),
    ("STEP-NO-COMMAND", lambda t: t.replace("\n## An album\n", "\n## An album\n\n### Think about it\n\nNo command here.\n", 1)),
    ("POLICY-MISSING", lambda t: re.sub(r"(?i)never resent automatically", "not resent", t)),
    ("QUALITY-CLAIM", lambda t: t.replace("\n## One song\n", "\n## One song\n\nThis makes great-sounding songs.\n", 1)),
    ("PENDING-OUTSIDE", lambda t: t.replace("\n## One song\n", "\n## One song\n\nBatch runs use MG-633.\n", 1)),
    ("GENERATED-STALE", lambda t: t.replace(GEN_END, "| extra | row | x |\n" + GEN_END, 1)),
    ("GENERATED-MISSING", lambda t: t.replace(GEN_START, "", 1)),
]


def self_test(cat, text):
    base = check_text(cat, text)
    if base.defects:
        for _, d in base.defects:
            print(d)
        print("song album guide selftest: the committed guide is not clean; fix it first")
        return 1
    missed = []
    for cls, mutate in MUTATIONS:
        mutated = mutate(text)
        if mutated == text:
            missed.append(f"{cls}(mutation did not apply)")
            continue
        found = {c for c, _ in check_text(cat, mutated).defects}
        if cls not in found:
            missed.append(cls)
    covered = {cls for cls, _ in MUTATIONS}
    missed += [f"{c}(no case)" for c in CLASSES if c not in covered]
    if missed:
        print("song album guide selftest: MISSED " + ", ".join(missed))
        return 1
    print(f"song album guide selftest: all {len(MUTATIONS)} defects detected")
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for k in ("--midigenesis", "--ws", "--mcp", "--ws-mcp", "--metric-tool"):
        ap.add_argument(k, required=True)
    ap.add_argument("--program", default=None)
    ap.add_argument("--root")
    ap.add_argument("--guide")
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    tools = {}
    for key, val in (("midigenesis", a.midigenesis), ("midigenesis_ws", a.ws), ("midigenesis_mcp", a.mcp),
                     ("midigenesis_ws_mcp", a.ws_mcp), ("metric_tool", a.metric_tool)):
        p = Path(val).resolve()
        if not p.is_file():
            print(f"song album guide: tool not found: {val}")
            return 2
        tools[key] = p
    root = Path(a.root).resolve() if a.root else REPO
    guide = Path(a.guide).resolve() if a.guide else root / GUIDE
    if not guide.is_file():
        print(f"song album guide: guide not found: {guide}")
        return 2
    try:
        cat = collect(tools, a.program)
    except CatalogueError as e:
        print(f"song album guide: catalogue unavailable: {e}")
        return 2
    text = guide.read_text(encoding="utf-8").replace("\r\n", "\n")
    if a.self_test:
        return self_test(cat, text)
    c = check_text(cat, text)
    if a.write:
        others = [d for cls, d in c.defects if not cls.startswith("GENERATED")]
        if others:
            for d in others:
                print(d)
            print("song album guide: --write refused while other defects exist")
            return 1
        new = rewrite(text, c.render_block())
        if new is None:
            print("song album guide: no generated block markers to write into")
            return 1
        guide.write_text(new, encoding="utf-8", newline="\n")
        c = check_text(cat, new)
    for _, d in c.defects:
        print(d)
    print(summary(c))
    return 1 if c.defects else 0


if __name__ == "__main__":
    sys.exit(main())
