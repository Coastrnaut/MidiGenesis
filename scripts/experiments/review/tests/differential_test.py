"""MG-3621 (F14): differential harness over malformed input, interrupted writes, old clients and repeated exports.

Deterministic, offline and non-musical: seeded byte mutations of the two archival chart fixtures, synthetic queue
stores, memory entries and manifests in a temporary folder. No provider, REAPER, network or private data.

Legs compared on every mutated chart: native (diff_native_check, in process), CLI (`studio chart check --json`) and
stdio (MCP chart.check, modern per-request metadata and a legacy initialize client). `midi-export` is checked for
repeated-export identity and for leaving the previous output intact on refusal, access failure and cancellation.
A mismatch is minimized and saved with its seed and pin; committed records under fixtures/differential/failures are
replayed and reported as still reproducing or not. Run one record alone with --replay FILE.
"""
import argparse
import base64
import json
import os
from pathlib import Path
import random
import shutil
import stat
import subprocess
import sys
import tempfile
import time
from types import SimpleNamespace
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import review_queue as q  # noqa: E402
import queue_store as store  # noqa: E402
import review_evidence as ev  # noqa: E402
import experiment as ex  # noqa: E402

FIXTURES = (("funk-002.mgchart", "funk"), ("industrial-035.mgchart", "industrial"))
TOKENS = (b"SECTION", b"PATTERN", b"END OF SONG", b"TEMPO 0", b"TEMPO 99999", b"METRE 0/4", b"@@@", b"\t")
FAILURES = []
CHECKS = []


def sha(data):
    return ev.bytes_hash(data)


def check(ok, what):
    CHECKS.append(what)
    if not ok:
        raise AssertionError(what)


# ---- seeded, non-musical mutations -------------------------------------------------------------------------------
def mutate(data, rng):
    lines = data.split(b"\n")
    kind = rng.choice(("truncate", "truncate_line", "flip", "delete_line", "duplicate_line", "swap_lines", "crlf",
                       "nul", "token", "no_final_newline", "empty", "long_line", "bad_utf8"))
    i = rng.randrange(max(1, len(data)))
    n = rng.randrange(max(1, len(lines)))
    if kind == "truncate":
        out = data[:i]
    elif kind == "truncate_line":
        out = b"\n".join(lines[:n])
    elif kind == "flip":
        out = data[:i] + bytes([data[i] ^ rng.choice((1, 2, 4, 8, 16, 32))]) + data[i+1:]
    elif kind == "delete_line":
        out = b"\n".join(lines[:n] + lines[n+1:])
    elif kind == "duplicate_line":
        out = b"\n".join(lines[:n+1] + lines[n:])
    elif kind == "swap_lines":
        m = min(n + 1, len(lines) - 1)
        lines[n], lines[m] = lines[m], lines[n]
        out = b"\n".join(lines)
    elif kind == "crlf":
        out = data.replace(b"\n", b"\r\n")
    elif kind == "nul":
        out = data[:i] + b"\0" + data[i:]
    elif kind == "token":
        out = b"\n".join(lines[:n] + [rng.choice(TOKENS)] + lines[n:])
    elif kind == "no_final_newline":
        out = data.rstrip(b"\n")
    elif kind == "empty":
        out = b""
    elif kind == "long_line":
        out = b"\n".join(lines[:n] + [b"X" * 5000] + lines[n:])
    else:
        out = data[:i] + b"\xff" + data[i:]
    return kind, out


def cases(fixtures, seed, count):
    rng = random.Random(seed)
    result = []
    for name, dialect in FIXTURES:
        base = (fixtures / "chart" / name).read_bytes()
        result.append(dict(id=f"{name}:original", dialect=dialect, data=base))
        for k in range(count):
            kind, data = mutate(base, rng)
            result.append(dict(id=f"{name}:{k:02d}:{kind}", dialect=dialect, data=data))
    return result


# ---- the three contracts ------------------------------------------------------------------------------------------
def canonical(obj):
    return ev.canonical(obj, "spaced")


def native_leg(tools, dialect, files):
    p = subprocess.run([tools.native, "diff_native_check", dialect, *map(str, files)], capture_output=True, timeout=300)
    check(p.returncode == 0, "native leg ran: " + p.stdout[-300:].decode(errors="replace"))
    out = {}
    for line in p.stdout.splitlines():
        name, _, body = line.decode("utf-8", "surrogateescape").partition("\t")
        out[name] = canonical(json.loads(body)) if body.startswith("{") else "ERROR " + body
    return out


def cli_leg(tools, dialect, path):
    p = subprocess.run([tools.cli, "studio", "chart", "check", str(path), "--dialect", dialect, "--json"],
                       capture_output=True, timeout=120, stdin=subprocess.DEVNULL)
    try:
        reply = json.loads(p.stdout.decode("utf-8", "surrogateescape"))
    except ValueError:
        return f"EXIT {p.returncode} unparsable"
    return canonical(reply["result"]) if "result" in reply else f"EXIT {p.returncode} " + canonical(reply.get("error"))


META = {"io.modelcontextprotocol/protocolVersion": "2026-07-28", "io.modelcontextprotocol/clientCapabilities": {}}


def stdio(tools, requests):
    """Send newline-delimited JSON-RPC to one server process; return the replies by id."""
    data = b"".join(json.dumps(r).encode() + b"\n" for r in requests)
    p = subprocess.run([tools.mcp], input=data, capture_output=True, timeout=300)
    replies = {}
    for line in p.stdout.splitlines():
        if line.strip():
            reply = json.loads(line)
            replies[reply.get("id")] = reply
    return p.returncode, replies


# MG-5371: answers of these tools through the protocol server carry the mark "song_text_is_data": true, because they give
# text from the song. The other two legs don't have it. The mark must be there and exactly true; the rest is compared as before.
SONG_TEXT_TOOLS = ("chart.check",)
MARK = "song_text_is_data"


def without_mark(tool, answer):
    """The answer without the mark, or None when a marked tool's mark is missing or not exactly true."""
    if tool not in SONG_TEXT_TOOLS:
        return answer
    if not isinstance(answer, dict) or answer.get(MARK) is not True:
        return None
    return {k: v for k, v in answer.items() if k != MARK}


def mark_case():
    plain = {"ok": True, "findings": []}
    check(without_mark("chart.check", dict(plain, **{MARK: True})) == plain, "mark: a true mark is taken off, the rest kept")
    for wrong in ("missing", False, 1, "true"):
        answer = dict(plain) if wrong == "missing" else dict(plain, **{MARK: wrong})
        check(without_mark("chart.check", answer) is None, f"mark: {wrong!r} is refused")
    check(without_mark("chart.check", dict(plain, extra=1, **{MARK: True})) != plain, "mark: another extra field still differs")
    check(without_mark("other.tool", dict(plain, **{MARK: True})) == dict(plain, **{MARK: True}), "mark: an unlisted tool keeps it")


def tool_reply(reply, tool="chart.check"):
    if reply is None:
        return "NO REPLY"
    if "error" in reply:
        return "RPC " + str(reply["error"].get("code"))
    result = reply["result"]
    if result.get("isError"):
        return "TOOL ERROR"
    answer = without_mark(tool, result["structuredContent"])
    return "MARK MISSING OR NOT TRUE" if answer is None else canonical(answer)


def stdio_leg(tools, batch, legacy=False):
    """Modern clients send _meta on every request; a legacy (2025-11-25) client initializes first."""
    requests = []
    if legacy:
        requests += [dict(jsonrpc="2.0", id="init", method="initialize",
                          params=dict(protocolVersion="2025-11-25", capabilities={},
                                      clientInfo=dict(name="differential", version="0"))),
                     dict(jsonrpc="2.0", method="notifications/initialized", params={})]
    for i, (dialect, data) in enumerate(batch):
        params = dict(name="chart.check", arguments=dict(source=data.decode("utf-8"), dialect=dialect))
        if not legacy:
            params["_meta"] = META
        requests.append(dict(jsonrpc="2.0", id=i, method="tools/call", params=params))
    rc, replies = stdio(tools, requests)
    return [tool_reply(replies.get(i)) for i in range(len(batch))]


def representable(data):
    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError:
        return False
    return 0 < len(text) <= 262144


def legs(tools, work, items):
    """Return {case id: {leg: canonical result}} for every case."""
    work.mkdir(parents=True, exist_ok=True)
    files = {}
    for n, c in enumerate(items):
        f = work / f"case-{n:03d}.mgchart"
        f.write_bytes(c["data"])
        files[c["id"]] = f
    result = {c["id"]: {} for c in items}
    for dialect in sorted({c["dialect"] for c in items}):
        group = [c for c in items if c["dialect"] == dialect]
        nat = native_leg(tools, dialect, [files[c["id"]] for c in group])
        stdio_cases = [c for c in group if representable(c["data"])]
        modern = stdio_leg(tools, [(dialect, c["data"]) for c in stdio_cases])
        legacy = stdio_leg(tools, [(dialect, c["data"]) for c in stdio_cases], legacy=True)
        for c in group:
            result[c["id"]].update(native=nat.get(str(files[c["id"]]), "MISSING"),
                                   cli=cli_leg(tools, dialect, files[c["id"]]))
        for c, m, l in zip(stdio_cases, modern, legacy):
            result[c["id"]].update(stdio=m, stdio_legacy=l)
    return result


def agree(row):
    values = set(row.values())
    return len(values) == 1 and not any(v.startswith(("ERROR", "EXIT", "RPC", "TOOL", "NO ", "MISSING")) for v in values)


# ---- minimization and records -------------------------------------------------------------------------------------
def minimize(tools, work, case, budget=60):
    """Greedy line then byte reduction that keeps the legs disagreeing."""
    def fails(data):
        nonlocal budget
        budget -= 1
        row = legs(tools, work, [dict(case, data=data)])[case["id"]]
        return not agree(row)
    data = case["data"]
    lines = data.split(b"\n")
    chunk = max(1, len(lines) // 2)
    while chunk >= 1 and budget > 0:
        i, changed = 0, False
        while i < len(lines) and budget > 0:
            trial = lines[:i] + lines[i+chunk:]
            if trial and fails(b"\n".join(trial)):
                lines, changed = trial, True
            else:
                i += chunk
        if not changed:
            chunk //= 2
    data = b"\n".join(lines)
    while len(data) > 1 and budget > 0 and fails(data[:len(data) // 2]):
        data = data[:len(data) // 2]
    return data


def pin(tools):
    def h(path):
        return ev.file_hash(path)  # tool binaries exceed the review-serve request limit; hash the file by path
    git = subprocess.run(["git", "-C", str(HERE), "rev-parse", "HEAD"], capture_output=True, text=True)
    return dict(git=git.stdout.strip() or None, tools={Path(t).name: h(t) for t in (tools.native, tools.cli, tools.mcp, tools.export)},
                harness=h(Path(__file__)))


def record(tools, out, case, seed, row, kind="contract mismatch"):
    item = dict(schema="mg.differential.failure/1", kind=kind, case=case["id"], dialect=case["dialect"], seed=seed,
                pin=pin(tools), legs={k: sha(v.encode()) for k, v in row.items()},
                input_sha256=sha(case["data"]), input_base64=base64.b64encode(case["data"]).decode())
    out.mkdir(parents=True, exist_ok=True)
    path = out / f"failure-{item['input_sha256'][:16]}.json"
    path.write_text(ev.canonical(item, "indent1"), encoding="utf-8")
    return path


def replay(tools, work, path):
    item = json.loads(Path(path).read_text(encoding="utf-8"))
    data = base64.b64decode(item["input_base64"])
    check(sha(data) == item["input_sha256"], "record intact: " + Path(path).name)
    row = legs(tools, work, [dict(id=item["case"], dialect=item["dialect"], data=data)])[item["case"]]
    return dict(record=Path(path).name, seed=item["seed"], reproduces=not agree(row))


# ---- midi-export: repeated exports, refusal, access failure, cancellation --------------------------------------------
SENTINEL = b"SENTINEL: the previous output"


def export(tools, src, dialect, out):
    return subprocess.run([tools.export, "midi-export", str(src), "--dialect", dialect, "--out", str(out)],
                          capture_output=True, timeout=120, stdin=subprocess.DEVNULL).returncode


def export_leg(tools, work, items):
    work.mkdir(parents=True, exist_ok=True)
    counts = dict(exported=0, refused=0)
    for n, c in enumerate(items):
        src = work / f"in-{n:03d}.mgchart"
        src.write_bytes(c["data"])
        first, second = work / f"a-{n:03d}.mid", work / f"b-{n:03d}.mid"
        first.write_bytes(SENTINEL)
        rc = export(tools, src, c["dialect"], first)
        if rc == 0:
            check(export(tools, src, c["dialect"], second) == 0, "repeat export succeeds: " + c["id"])
            data = first.read_bytes()
            check(data[:4] == b"MThd" and data == second.read_bytes(), "repeated exports identical: " + c["id"])
            counts["exported"] += 1
        else:
            check(first.read_bytes() == SENTINEL, f"refusal {rc} leaves the previous output: " + c["id"])
            counts["refused"] += 1
    stray = [p.name for p in work.iterdir() if not p.name.startswith(("in-", "a-", "b-"))]
    check(not stray, "no temporary files left by refused or completed exports: " + ",".join(stray))
    good = next(c for c in items if c["id"].endswith(":original"))
    src = work / "good.mgchart"
    src.write_bytes(good["data"])
    locked = work / "locked.mid"
    locked.write_bytes(SENTINEL)
    os.chmod(locked, stat.S_IREAD)
    try:
        rc = export(tools, src, good["dialect"], locked)
        check(rc != 0 and locked.read_bytes() == SENTINEL, f"read-only output refused ({rc}) and intact")
    finally:
        os.chmod(locked, stat.S_IREAD | stat.S_IWRITE)
    folder = work / "folder.mid"
    folder.mkdir()
    check(export(tools, src, good["dialect"], folder) != 0 and folder.is_dir(), "directory output refused")
    check(export(tools, src, good["dialect"], work / "missing" / "x.mid") != 0, "missing parent refused")
    reference = work / "reference.mid"
    check(export(tools, src, good["dialect"], reference) == 0, "reference export")
    expected = reference.read_bytes()
    victim = work / "cancel.mid"
    for k in range(6):
        victim.write_bytes(SENTINEL)
        p = subprocess.Popen([tools.export, "midi-export", str(src), "--dialect", good["dialect"], "--out", str(victim)],
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, stdin=subprocess.DEVNULL)
        time.sleep(0.004 * k)
        p.kill()
        p.wait(timeout=60)
        check(victim.read_bytes() in (SENTINEL, expected), f"cancelled export {k} left whole bytes")
    return counts


# ---- queue store: interrupted writes, cancellation, access failure, two writers, partial queue ------------------------
def pair(folder, tag):
    folder.mkdir(parents=True, exist_ok=True)
    paths = {"take.mgchart": folder / f"{tag}.mgchart", "take.mid": folder / f"{tag}.mid"}
    paths["take.mgchart"].write_bytes(b"chart " + tag.encode())
    paths["take.mid"].write_bytes(b"MThd " + tag.encode())
    return paths, {k: q.digest(v) for k, v in paths.items()}


def published(title_store):
    return store.recover(title_store)


def publish(title_store, src, tag, parent, precheck=lambda: None):
    paths, hashes = pair(src, tag)
    return store.publish(title_store, "key-" + tag, parent, paths, hashes, {}, dict(tag=tag), precheck), hashes


class Fault:
    """Raise once at the n-th call of the wrapped function."""
    def __init__(self, real, n, error):
        self.real, self.n, self.error, self.calls = real, n, error, 0

    def __call__(self, *a, **k):
        self.calls += 1
        if self.calls == self.n:
            raise self.error
        return self.real(*a, **k)


def store_cases(tmp):
    root = tmp / "store"
    src = tmp / "src"
    root.mkdir()
    first = store.location(root, "T-001")
    _, a = publish(first, src, "a", None)
    before = published(first)
    check(before["hashes"] == a, "first generation published")
    faults = 0
    for target, error in ((store, "atomic"), (store.os, "replace"), (store.shutil, "copyfileobj")):
        for n in range(1, 8):
            title = store.location(root, f"T-{error}-{n}")
            publish(title, src, "base", None)
            base = published(title)
            real = getattr(target, error)
            fault = Fault(real, n, PermissionError("injected access failure") if error == "replace" else OSError("injected"))
            with mock.patch.object(target, error, fault):
                try:
                    publish(title, src, f"next{n}", base["hashes"])
                    failed = False
                except Exception:
                    failed = True
            after = published(title)
            if failed:
                faults += 1
                check(after == base, f"failed write {error}#{n} never advances the pointer")
            else:
                check(after["hashes"] != base["hashes"], f"{error}#{n} unhit: the switch completed")
    cancelled = 0
    for n in range(1, 4):
        title = store.location(root, f"T-cancel-{n}")
        publish(title, src, "base", None)
        base = published(title)
        calls = dict(n=0)

        def cancel():
            calls["n"] += 1
            if calls["n"] == n:
                raise RuntimeError("cancelled")
        try:
            publish(title, src, f"c{n}", base["hashes"], cancel)
            check(n > calls["n"] and published(title) != base, f"no cancellation at check {n}: the switch completed")
        except RuntimeError:
            cancelled += 1
            check(published(title) == base, f"cancellation at check {n} keeps the pointer")
    # A truncated pointer is refused, never read as empty.
    torn = store.location(root, "T-torn")
    publish(torn, src, "t", None)
    raw = (torn / "current.json").read_bytes()
    (torn / "current.json").write_bytes(raw[:len(raw) // 2])
    try:
        published(torn)
        check(False, "truncated pointer refused")
    except (ValueError, KeyError, TypeError):
        CHECKS.append("truncated pointer refused")
    # Two writers from different workspaces target one title: the later one sees a moved parent.
    shared = store.location(root, "T-147")
    publish(shared, tmp / "ws1", "w0", None)
    parent = published(shared)["hashes"]
    publish(shared, tmp / "ws1", "w1", parent)
    try:
        publish(shared, tmp / "ws2", "w2", parent)
        check(False, "second writer with a stale parent refused")
    except ValueError as e:
        check("stale" in str(e), "second writer refused as stale: " + str(e))
    current = published(shared)["hashes"]

    def interleave():
        if not interleave.done:
            interleave.done = True
            publish(shared, tmp / "ws1", "w3", current)
    interleave.done = False
    try:
        publish(shared, tmp / "ws2", "w4", current, interleave)
        check(False, "interleaved writer refused")
    except ValueError as e:
        check("parent moved" in str(e) or "stale" in str(e), "interleaved writer refused: " + str(e))
    check(published(shared)["hashes"] != current and published(shared)["hashes"] == pair(tmp / "ws1", "w3")[1],
          "the first writer's generation stays current")
    # A partial queue: one title fails mid-switch, its sibling succeeds; the failed title keeps its pointer even
    # when the caller swallows the error and exits zero.
    ok, bad = store.location(root, "T-058-ok"), store.location(root, "T-058-bad")
    publish(ok, src, "s0", None)
    publish(bad, src, "f0", None)
    ok0, bad0 = published(ok), published(bad)
    publish(ok, src, "s1", ok0["hashes"])
    with mock.patch.object(store, "atomic", Fault(store.atomic, 3, OSError("injected"))):
        try:
            publish(bad, src, "f1", bad0["hashes"])
        except OSError:
            pass
    check(published(ok)["hashes"] != ok0["hashes"], "successful sibling advanced")
    check(published(bad) == bad0, "failed sibling never advanced")
    return dict(faults=faults, cancelled=cancelled)


# ---- memory (006), manifest (147), ceiling and native context (058), old plans ------------------------------------
def memory_case(tmp):
    folder = tmp / "history"
    probe = tmp / "probe.bin"
    probe.write_bytes(b"probe")
    args = SimpleNamespace(history=folder, sha256="a" * 64, weights="default", dialect="funk", lead="CLAV",
                           lead_section=None, lane="CLAV", section=1, credit=None, replay=None)
    runner = SimpleNamespace(cli=probe, studio=probe)
    journal = ev.MeasurementCache(args, runner, {"plan": 1}, {"profile": 1})
    check(journal.cached("score", lambda: {"chart": 0.91}) == {"chart": 0.91}, "memory saved")
    entry = next(folder.glob("*.json"))
    damaged = 0
    for bad in (json.dumps(dict(value={"chart": 0.99}, digest="0" * 64)).encode(),
                entry.read_bytes()[:20], b"", b"\xff\xfe not json"):
        entry.write_bytes(bad)
        fresh = ev.MeasurementCache(args, runner, {"plan": 1}, {"profile": 1})
        check(fresh.cached("score", lambda: {"chart": 0.91}) == {"chart": 0.91}, "damaged memory never trusted")
        check(fresh.repaired == 1, "damaged memory repaired in place")
        again = ev.MeasurementCache(args, runner, {"plan": 1}, {"profile": 1})
        check(again.cached("score", lambda: {"chart": -1}) == {"chart": 0.91} and again.hits == 1, "repaired entry reused")
        damaged += 1
    check(sorted(p.name for p in folder.iterdir()) == [entry.name], "no repair debris")
    return damaged


def manifest_case(tmp):
    root = tmp / "exp"
    proof = root / "work" / "proof"
    proof.mkdir(parents=True)
    (proof / "c.mgchart").write_bytes(b"chart")
    (proof / "c.mid").write_bytes(b"MThd")
    manifest = dict(handoff=[dict(chart="c.mgchart", midi="c.mid", minimum_reader=None)], comparisons=[],
                    results=[dict(scores={}, known_metrics=[])], lead_track="t")
    q.atomic(proof / "manifest.json", manifest)
    row = dict(proof="proof", manifest=q.digest(proof / "manifest.json"), source_sha256=q.digest(proof / "c.mgchart"),
               scores=dict(midi_sha256=q.digest(proof / "c.mid")))
    with mock.patch.object(q, "native_proof", lambda *a: dict(known_metrics=[], track="t")):
        check(ex.reprove(row, root, {}, {})["source_sha256"] == row["source_sha256"], "unchanged manifest reproves")
        q.atomic(proof / "manifest.json", dict(manifest, lead_track="other"))
        for name in ("manifest drift", "manifest drift"):
            try:
                ex.reprove(row, root, {}, {})
                check(False, "changed manifest refused")
            except ValueError as e:
                check(str(e) == name, "changed manifest refused: " + str(e))
    items = q.load(root / "quarantine.json")
    check(items == [dict(proof="proof", manifest=row["manifest"], reason="manifest drift")], "drift quarantined once")
    check((proof / "manifest.json").is_file(), "quarantined evidence kept")


def ceiling_case(tmp):
    ref = dict(plan=dict(all_lanes=["start"]), source=dict(path="s", sha256="a"), midi=dict(path="m", sha256="b"),
               lead="CLAV", dialect="funk", weights="default")
    plan = dict(goal_only=True, choices=[dict(bundle=[dict(index=1, velocity=90)])])
    # Missing native context: no executable beside the scheduler means no ceiling, never a silent prune.
    with mock.patch.object(ex, "HERE", tmp / "no-binaries"):
        try:
            ex.conditional_limit(plan, ref)
            check(False, "missing native context refused")
        except (OSError, ValueError):
            CHECKS.append("missing native context refused")

    def reply(verified, ceiling):
        out = json.dumps(dict(verified=verified, hard_gate=True, track="t", fixed_timing=ceiling)).encode()
        return lambda *a, **k: subprocess.CompletedProcess(a, 0, out, b"")
    with mock.patch.object(ex.subprocess, "run", reply(True, dict(at_max_span=0.89))):
        check(ex.conditional_limit(plan, ref) == dict(at_max_span=0.89), "058 ceiling reproved from the native reply")
    with mock.patch.object(ex.subprocess, "run", reply(False, dict(at_max_span=0.89))):
        try:
            ex.conditional_limit(plan, ref)
            check(False, "unverified reference refused")
        except ValueError:
            CHECKS.append("unverified reference refused")
    moved = dict(plan, choices=[dict(bundle=[dict(index=1, start=5)])])
    try:
        ex.conditional_limit(moved, ref)
        check(False, "onset edit cannot use the ceiling")
    except ValueError:
        CHECKS.append("onset edit cannot use the ceiling")


def old_client_cases(tools, tmp):
    try:
        ex.normalized(dict(schema="mg.experiment/0", question="q", reference={}), tmp, tmp / "old", False)
        check(False, "old plan schema refused")
    except ValueError as e:
        check("mg.experiment/1" in str(e), "old plan schema refused")
    bad = dict(jsonrpc="2.0", id=1, method="tools/list",
               params={"_meta": {"io.modelcontextprotocol/protocolVersion": "2024-11-05",
                                 "io.modelcontextprotocol/clientCapabilities": {}}})
    good = dict(jsonrpc="2.0", id=2, method="tools/list", params={"_meta": META})
    rc, replies = stdio(tools, [bad, dict(jsonrpc="2.0", id=3, method="tools/call", params=dict(name="chart.check")),
                                good])
    check("error" in replies.get(1, {}) and "supported" in replies[1]["error"].get("data", {}),
          "unsupported revision answered with the supported list")
    check("error" in replies.get(3, {}), "request without revision refused")
    check("result" in replies.get(2, {}), "server keeps answering after old clients")


# ---- main ------------------------------------------------------------------------------------------------------
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for k in ("native", "cli", "export", "mcp", "fixtures", "out"):
        parser.add_argument("--" + k, required=True, type=Path)
    parser.add_argument("--seed", type=int, default=3621)
    parser.add_argument("--count", type=int, default=24)
    parser.add_argument("--replay", type=Path)
    a = parser.parse_args()
    tools = SimpleNamespace(native=a.native, cli=a.cli, export=a.export, mcp=a.mcp)
    mark_case()
    a.out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="mg-differential-", dir=a.out) as t:
        tmp = Path(t)
        if a.replay:
            print(json.dumps(replay(tools, tmp / "replay", a.replay)))
            return 0
        known = {}
        corpus = a.fixtures / "differential" / "failures"
        for path in sorted(corpus.glob("*.json")) if corpus.is_dir() else []:
            r = replay(tools, tmp / "replay", path)
            known[json.loads(path.read_text(encoding="utf-8"))["input_sha256"]] = r
            print("old failure", json.dumps(r), flush=True)
        items = cases(a.fixtures, a.seed, a.count)
        # FR-001: the seed and the count alone decide the cases and their order.
        named = lambda seed: [(c["id"], sha(c["data"])) for c in cases(a.fixtures, seed, a.count)]
        check(named(a.seed) == [(c["id"], sha(c["data"])) for c in items], "the same seed gives the same cases in the same order")
        check(named(a.seed + 1) != named(a.seed), "another seed gives other cases")
        rows = legs(tools, tmp / "legs", items)
        new = []
        for c in items:
            if not agree(rows[c["id"]]) and sha(c["data"]) not in known:
                small = minimize(tools, tmp / "min", c)
                path = record(tools, a.out / "failures", dict(c, data=small), a.seed,
                              legs(tools, tmp / "min", [dict(c, data=small)])[c["id"]])
                new.append(c["id"])
                print("NEW FAILURE", c["id"], "->", path, json.dumps(rows[c["id"]])[:400], flush=True)
        # The replay path is exercised every run: an agreeing case saved as a record must replay intact and not reproduce.
        original = items[0]
        trip = replay(tools, tmp / "replay", record(tools, tmp / "round-trip", original, a.seed, rows[original["id"]], "round trip"))
        check(trip["reproduces"] is False and trip["seed"] == a.seed, "record round trip replays and does not reproduce")
        stdio_count = sum("stdio" in r for r in rows.values())
        print(f"contracts: {len(items)} cases, {stdio_count} through stdio, {len(new)} new mismatches", flush=True)
        exported = export_leg(tools, tmp / "export", items)
        print("exports", json.dumps(exported), flush=True)
        print("store", json.dumps(store_cases(tmp)), flush=True)
        print("memory damaged and repaired", memory_case(tmp), flush=True)
        manifest_case(tmp)
        ceiling_case(tmp)
        old_client_cases(tools, tmp)
        print(f"{len(CHECKS)} checks", flush=True)
        if new:
            print(f"differential_test: FAIL {len(new)} new mismatches saved under {a.out / 'failures'} (seed {a.seed})")
            return 1
    print("differential_test: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
