"""RP-778 (MG-1903 AC-1): old Python analysis against the C++ analysis on five cases that were only checked on small sets.

  python -I equiv75.py run CASE SIDE     CASE e04|e17|e44|e50|e51|e51d, SIDE old|new|plant|warm|oldstats; exit 75 = time slice used, run again
  python -I equiv75.py compare CASE      old against new, and old against plant (which must differ)
  python -I equiv75.py seam              E17: old Python records, C++ records and `studio lab seam-table`
  python -I equiv75.py repeat CASE N     N cached real calls made again: is the studio deterministic?

Both sides read the same replies. A real call is made once and kept in cache/ (key: arguments and the bytes of the
input files); the side that comes second gets the kept bytes, and a call only one side makes shows up as a new call.
SIDE plant is the new side with one reply changed: the comparison must report it. SIDE oldstats is the old analysis with
today's stats.py. Everything is written under chk-r75.
"""
import hashlib
import importlib.util
import json
import math
import os
import pickle
import random
import shutil
import subprocess
import sys
import time
from pathlib import Path

W = Path("C:/GIT/MidiGenesis-tmp/research-r/chk-r75")
REPO = Path(__file__).resolve().parents[4]
BIN = Path("C:/GIT/MidiGenesis-tmp/check-1996e5c352/bin")
SLICE = 95.0  # seconds of one process before it stops and is started again
T0 = time.time()
GENRES = ["lofi_hiphop", "pop", "rnb", "rock", "trap"]
ALBUM = ["01_ignition", "02_long_watch", "03_squall_line", "04_first_light"]
DEV_SONGS = [f"tests/fixtures/mgl/genres/{g}.mgl" for g in GENRES] + [f"tests/fixtures/album/{a}.mgl" for a in ALBUM]
SONGS = "tests/fixtures/r6/main/songs"
SEED5 = [20261203, 20261204, 20261205, 20261206, 20261207]
FILES = {"e04": ["cases.json"], "e17": ["raw.json"], "e44": ["realisations.json", "matrix.json"],
         "e50": ["items.json", "per-code.json", "raw.json"], "e51": ["per-rule.json", "disagreements.json"], "e51d": ["per-rule.json", "disagreements.json"]}
OUTPUT_FLAGS = ("--out", "--labels-out")


class SliceUsed(BaseException):
    pass


def check_slice():
    if time.time() - T0 > SLICE:
        raise SliceUsed()


def sha(b):
    return hashlib.sha256(b).hexdigest()


def restore(src, dst):
    """Copy a kept file unless it is there already (same size and time)."""
    a, b = src.stat(), Path(dst).stat() if Path(dst).is_file() else None
    if b is None or (a.st_size, a.st_mtime_ns) != (b.st_size, b.st_mtime_ns):
        shutil.copy2(src, dst)


HASHES = {}


def file_sha(p):
    st = p.stat()
    k = (str(p), st.st_size, st.st_mtime_ns)
    if k not in HASHES:
        HASHES[k] = sha(p.read_bytes())
    return HASHES[k]


def put(root, rel, src=None, data=None):
    p = root / rel
    if not p.is_file():
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data if data is not None else (REPO / (src or rel)).read_bytes())
    return p


# ------------------------------------------------------------------------------------------------ planted roots
def make_root(case):
    """A folder laid out like the repository with development songs under the names of the 24 study songs."""
    root = W / f"root-{case}"
    if case == "e04":
        for i in range(24):
            put(root, f"{SONGS}/main-{i + 1:02d}.mgl", DEV_SONGS[i % 9])
        for g in GENRES:
            put(root, f"tests/fixtures/mgl/genres/{g}.mgl")
        put(root, "tests/fixtures/r6/main/planted-transform-seeds.json")
        put(root, "scripts/experiments/corpus_sources.json")
    elif case == "e17":
        for i, s in enumerate(DEV_SONGS):
            put(root, f"{SONGS}/main-{i + 4:02d}.mgl", s)
        put(root, "docs/lab/reference/catalog/strategies.md")
    elif case == "e44":
        for i in range(24):
            put(root, f"{SONGS}/main-{i + 1:02d}.mgl", data=b"MGL 1\n")
        put(root, "scripts/experiments/corpus_sources.json", data=json.dumps(
            {"schema": "midigenesis.r6.corpus_sources.v1", "sources": [
                {"id": "absent", "kind": "mg286_run", "path": "ev/MG-286/absent", "provider": "claude"}]}).encode())
    elif case == "e50":
        for g in ("pop", "rock", "trap"):
            put(root, f"{SONGS}/{g}.mgl", f"tests/fixtures/mgl/genres/{g}.mgl")
        for rel in ("tests/r6/mgl/taxonomy/taxonomy.json", "src/mgl/repair_turn.cpp",
                    "include/midigenesis/mgl/repair_turn.h"):
            put(root, rel)
    elif case == "e51d":  # beyond the five cases: the whole development split and nine songs, real replies
        for p in sorted((REPO / "tests/r6/theory/fixtures/dev").iterdir()):
            put(root, f"tests/r6/theory/fixtures/dev/{p.name}")
        put(root, "tests/r6/theory/fixtures/manifest.json")
        for i, s in enumerate(DEV_SONGS):
            put(root, f"{SONGS}/main-{i + 1:02d}.mgl", s)
    elif case == "e51":
        dev = "tests/r6/theory/fixtures/dev"
        put(root, "tests/r6/theory/fixtures/manifest.json")
        for lp in sorted((REPO / dev).glob("*.label.json")):
            lab = json.loads(lp.read_text(encoding="utf-8"))
            if lab["kind"] not in ("rule", "worked_example") or dropped(lab):
                continue
            lab["expected_absent"] = [r for r in lab["expected_absent"] if r != NO_PAIRS]
            plant = (lab.get("construction") or {}).get("plant") or {}
            if plant.get("rule") == ALL_NO:
                plant["polarity"] = plant["polarity"].replace("hard_negative", "negative")
            put(root, f"{dev}/{lp.name}", data=json.dumps(lab, indent=1, sort_keys=True).encode())
            for k in ("notes", "mgl"):
                if lab["files"].get(k):
                    put(root, f"{dev}/{lab['files'][k]}")
    return root


# E51 plants: what the pairs (product flags it, reference flags it) of one rule look like
NO_PAIRS = "vl.spacing_upper"      # no passage scores the rule: kappa has no pairs (undefined)
ALL_YES = "vl.range"               # only violations, all found by both: expected agreement pe = 1
ALL_NO = "vl.voice_crossing"       # only clean look-alikes, flagged by neither: pe = 1 (their label says `hard_negative`,
#                                    but the analysis looks for `negative`; the plant writes the word it looks for)
ONE_MISS = "vl.unresolved_seventh"  # only violations, the product misses one: pe = 1 in the resamples without it


def dropped(lab):
    plant = (lab.get("construction") or {}).get("plant") or {}
    has = {f["rule_id"] for f in lab["expected"]}
    return plant.get("rule") == NO_PAIRS or NO_PAIRS in has or ALL_NO in has


# ------------------------------------------------------------------------------------------------ simulated studios
COLUMNS = ("ind.a", "ind.b", "ind.c", "ind.d", "ind.e", "copy.x", "copy.y", "copy.z", "gap.u", "flat.c")


def sim_e44(args):
    """As the old test's simulated studio (tests/r6/e44/test_e44.py at dfef02cdba): independent, copied, partly unknown
    and flat columns; the family `contrast` fell back everywhere, so its rows equal the family `primary`."""
    if args == ["--help"]:
        return 0, {"ok": True, "result": {"commands": [{"id": "validity matrix"}]}}
    stem, seed = Path(args[3]).stem, args[args.index("--seed") + 1]
    fam = args[args.index("--engine-family") + 1]
    src = "primary" if fam == "contrast" else fam
    val = lambda c: round(random.Random(f"{stem}|{seed}|{src}|{c}").random(), 6)  # noqa: E731
    vals = [val("copy") if c.startswith("copy.") else (None if int(stem[-2:]) % 3 == 0 else val(c)) if c == "gap.u"
            else 0.5 if c == "flat.c" else val(c) for c in COLUMNS]
    collapsed = fam == "contrast"
    fb = [{"track": "BASS", "section": f"S{i}", "refusing_engine": "af_ground_bass", "fallback_engine": "x",
           "diagnostic": "form.infeasible", "family_pick": True} for i in range(4)] if collapsed else []
    ef = {"name": fam, "engine_cells": 5, "substituted": 0 if fam == "declared" else 4,
          "kept_declared": 0 if fam == "declared" else 1, "fallback": len(fb), "authored_cells": 1,
          "own_engine": 0 if collapsed else 5 if fam == "declared" else 4, "fallbacks": fb,
          "notes_sha256": sha(f"notes|{stem}|{seed}|{src}".encode())}
    return 0, {"ok": True, "result": {
        "schema": "x", "song_id": stem, "outcome": "pass", "skipped": [], "unknown": vals.count(None),
        "columns": list(COLUMNS), "pieces": [{"piece": "head", "piece_sha256": sha(f"{stem}|{seed}|{fam}".encode()),
                                              "values": vals}],
        "manifest": {"metric_registry_size": 124, "seed": seed}, "engine_family": ef}}


class SimE51:
    """As the old test's simulated studio: the product answers with the construction labels, one finding missed."""

    def __init__(self, root):
        self.root, self.dev, self.labels = root, root / "tests/r6/theory/fixtures/dev", {}
        for p in sorted(self.dev.glob("*.label.json")):
            lab = json.loads(p.read_text(encoding="utf-8"))
            for k in ("notes", "mgl"):
                if lab["files"].get(k):
                    self.labels[lab["files"][k]] = lab
        self.miss = next(x["passage_id"] for x in self.labels.values()
                         if any(f["rule_id"] == ONE_MISS for f in x["expected"]))

    def __call__(self, args):
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [{"id": i} for i in ("theory check", "theory export-notes")]}}
        if args[:2] == ["theory", "export-notes"]:
            shutil.copyfile(self.dev / "we-6b.notes.json", args[args.index("--out") + 1])
            return 0, {"ok": True, "result": {"notes_sha256": "x"}}
        lab = self.labels.get(Path(args[args.index("--notes" if "--notes" in args else "--input") + 1]).name)
        rules = args[args.index("--rules") + 1].split(",")
        found = [f for f in (lab["expected"] if lab else []) if f["rule_id"] in rules
                 and not (f["rule_id"] == ONE_MISS and lab["passage_id"] == self.miss)]
        fam = {"cadence": {"chord_map": {"findings": found}, "realised_notes": {"findings": []}}} \
            if "--input" in args else {"voice": {"findings": found}}
        return 0, {"ok": True, "result": {"families": fam}}


# ------------------------------------------------------------------------------------------------ one changed reply
def planted(case):
    """A function (args, envelope) -> True when it changed the envelope; the first change is the only one."""
    def e04(a, e):
        if a[:2] == ["lab", "detect"] and "motif" in a and e["result"]["matches"] and "cases" in a[3]:
            e["result"]["matches"], e["result"]["report"]["occurrences"] = [], []
            return True

    def e17(a, e):
        # main-04 is outside the scored songs (its notes are off the grid): a change there never reaches the result
        if a[0] == "analyze" and "--humanize" in a and "main-04" not in a[3] and e["result"]["seams"]["boundaries"]:
            b = e["result"]["seams"]["boundaries"][0]
            b["cadence_subtype"] = None if b.get("cadence_subtype") in ("PAC", "IAC", "HC") else "PAC"
            return True

    def e44(a, e):
        if a[:1] == ["validity"]:
            e["result"]["pieces"][0]["values"][0] = 2.0
            return True

    def e50(a, e):
        if a[:2] == ["mgl", "repair"] and a[-1] == "hint":
            e["result"]["errors_after"] = 0 if e["result"]["errors_after"] else 1
            return True

    def e51(a, e):
        v = e["result"].get("families", {}).get("voice", {}).get("findings") if a[:2] == ["theory", "check"] else None
        if v and v[0]["rule_id"] == ALL_YES:
            v.pop(0)
            return True
    return {"e04": e04, "e17": e17, "e44": e44, "e50": e50, "e51": e51, "e51d": e51}[case]


# ------------------------------------------------------------------------------------------------ the context
class Ctx:
    def __init__(self, case, side):
        self.case, self.side, self.root = case, side, make_root(case)
        self.out_dir = W / "run" / case / side
        (self.out_dir / "recorded").mkdir(parents=True, exist_ok=True)
        self.run_id, self.seeds, self.mode, self.fallback_active = f"r75-{case}", list(SEED5), "dry", False
        self.bin_dirs, self.calls = {"release": BIN}, 0
        self.excluded, self.checks, self.argv, self.lines, self.live = [], [], [], [], 0
        self.sim = {"e44": lambda r: sim_e44, "e51": SimE51}.get(case, lambda r: None)(self.root)
        self.plant = planted(case) if side == "plant" else None
        self.overrides, self.ov = None, OVERRIDES.get(case)
        if self.ov:
            self.overrides = W / "run" / case / "overrides.json"
            self.overrides.write_text(json.dumps(self.ov), encoding="utf-8")

    def check(self, *a):
        self.checks.append(list(a))

    def exclude(self, unit, reason):
        self.excluded.append([unit, reason])

    def log(self, note):
        pass

    def short(self, v):
        return Path(v).name

    def norm(self, a):
        return str(a).replace(str(self.out_dir), "<out>").replace(str(self.root), "<root>").replace("\\", "/")

    def key(self, args):
        parts, skip = [], False
        for a in args:
            p = Path(a)
            if skip:
                skip = False
            elif a in OUTPUT_FLAGS:
                skip = True
            elif p.is_absolute() and p.is_file():
                parts.append(file_sha(p))
                if p.name == "refs.json":
                    parts.append(sha((p.parent / "ref.mgl").read_bytes()))
            elif p.is_absolute() and p.is_dir():
                parts += [sha(q.read_bytes()) for q in sorted(p.rglob("*")) if q.is_file()]
        names = [a for a in map(self.norm, args) if not a.startswith("<out>")]
        return sha(json.dumps([names, parts]).encode())[:40]

    def real(self, args, fresh=False):
        """(exit, stdout) of one real studio call, from cache/ when an equal call was made before."""
        d = W / "cache" / self.case
        d.mkdir(parents=True, exist_ok=True)
        k = self.key(args)
        meta = d / f"{k}.json"
        outs = [args[i + 1] for i, a in enumerate(args) if a in OUTPUT_FLAGS]
        if fresh or not meta.is_file():
            check_slice()
            cmd = [str(BIN / "midigenesis_ws.exe"), "studio", *args]
            r = subprocess.run(cmd + ([] if "--json" in cmd else ["--json"]), capture_output=True, timeout=100,
                               env=dict(os.environ, QT_QPA_PLATFORM="offscreen"))
            self.live += 1
            if fresh:
                return r.returncode, r.stdout
            (d / f"{k}.out").write_bytes(r.stdout)
            made = []
            for i, o in enumerate(outs):
                made.append(Path(o).is_file())
                if made[-1]:
                    shutil.copyfile(o, d / f"{k}.file{i}")
                elif Path(o).exists():
                    raise RuntimeError(f"output {o} is a folder: not handled")
            tmp = d / f"{k}.{os.getpid()}.tmp"
            tmp.write_text(json.dumps({"exit": r.returncode, "made": made, "args": args}), encoding="utf-8")
            os.replace(tmp, meta)
        m = json.loads(meta.read_text(encoding="utf-8"))
        for i, o in enumerate(outs):
            if m["made"][i]:
                restore(d / f"{k}.file{i}", o)
        return m["exit"], (d / f"{k}.out").read_bytes()

    def studio(self, config, program, args, request=None, timeout=300, **_):
        args = [str(a) for a in args]
        if self.sim:
            code, env = self.sim(args)
            data = json.dumps(env).encode()
        else:
            code, data = self.real(args)
        env = json.loads(data) if data.strip() else None
        if self.plant and env and code == 0 and self.plant(args, env):
            self.plant, data = None, json.dumps(env).encode()
        self.calls += 1
        self.argv.append([self.norm(a) for a in args])
        if self.side in ("new", "plant"):
            rel = f"recorded/call-{self.calls:04d}.json"
            if not (self.out_dir / rel).is_file() or (self.out_dir / rel).read_bytes() != data:
                (self.out_dir / rel).write_bytes(data)
            self.lines.append(json.dumps({"run_id": self.run_id, "call": self.calls, "seq": self.calls, "path": rel,
                                          "sha256": sha(data), "program": program, "config": config,
                                          "argv": [program, "studio", *args], "exit": code}, sort_keys=True))
        return code, env

    def test_overrides(self):
        return self.overrides

    def evidence(self, args, timeout=110):
        args = [str(a) for a in args]
        final = args[:2] == ["entry", "analyze"] and "--stage" not in args
        if self.overrides:
            args += ["--test-overrides", str(self.overrides)]
        if args[:2] == ["entry", "analyze"]:
            args += ["--root", str(self.root)]
        index = "".join(x + "\n" for x in self.lines)
        steps = self.out_dir / "steps.json"
        k = sha(json.dumps([args, index, steps.read_text(encoding="utf-8") if steps.is_file() else ""]).encode())[:40]
        kept = W / "cache" / f"{self.case}-evidence" / f"{k}.json"
        kept.parent.mkdir(parents=True, exist_ok=True)
        if final or not kept.is_file():
            check_slice()
            (self.out_dir / "recorded" / "index.jsonl").write_text(index, encoding="utf-8", newline="\n")
            r = subprocess.run([str(BIN / "mg_evidence.exe"), *args, "--json"], capture_output=True, timeout=timeout)
            kept.write_text(json.dumps([r.returncode, json.loads(r.stdout) if r.stdout.strip() else None]), "utf-8")
        code, env = json.loads(kept.read_text(encoding="utf-8"))
        if code == 0 and args[:2] == ["entry", "analyze"]:
            for x in env["result"]["exclusions"]:
                self.exclude(x["unit"], x["reason"])
        return code, env

    def _steps_file(self, entry, steps):
        doc = dict(steps, schema="mg.entry.steps/1", run_id=self.run_id, entry=entry, context={
            "seeds": self.seeds, "fallback_active": self.fallback_active, "dry_run": True})
        (self.out_dir / "steps.json").write_text(json.dumps(doc, indent=1, sort_keys=True), encoding="utf-8")

    def _ask(self, entry, steps, *words):
        if steps is not None:
            self._steps_file(entry, steps)
        code, env = self.evidence(["entry", words[0], "--entry", entry, *words[1:]])
        if code != 0:
            raise RuntimeError(f"mg_evidence entry {words[0]} --entry {entry}: exit {code} {env}")
        return env["result"]

    def entry_constants(self, entry):
        return {n: c["value"] for n, c in self._ask(entry, None, "describe")["constants"].items()}

    def entry_step(self, entry, step, steps):
        return self._ask(entry, steps, "step", "--step", step, "--run", self.out_dir, "--mode", "dry")["result"]

    def entry_analyze(self, entry, steps):
        return self._ask(entry, steps, "analyze", "--run", self.out_dir, "--mode", "dry")["result"]


# Settings that differ from the registered ones; the old side gets the same values. Resamples stay at 10,000.
OVERRIDES = {"e51": {"SPLIT": "dev", "SONGS": ["main-01", "main-02"], "SONG_SEEDS": [20261203]},
             "e51d": {"SPLIT": "dev", "SONGS": [f"main-{n:02d}" for n in range(1, 10)]}}


def load(path, name, *folders):
    for f in folders:
        sys.path.insert(0, str(f))
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def keep_bootstraps(mod, case, tag=""):
    """The old side's bootstraps are slow. The value of every resample is kept, so a new time slice draws the same
    resamples again (same seed) and only computes the values it does not have yet."""
    real, n = mod.stats.cluster_bootstrap_ci, [0]
    d = W / "cache" / f"{case}-boot{tag}"
    d.mkdir(parents=True, exist_ok=True)

    def kept(clusters, *a, **kw):
        n[0] += 1
        clusters = [list(c) for c in clusters]
        names = ["stat", "resamples", "seed", "level", "effect", "zeros"]
        kw = dict(zip(names, a), **kw)
        plain = sorted((k, v) for k, v in kw.items() if k != "stat")
        p = d / f"{n[0]:03d}-{sha(repr((clusters, plain)).encode())[:24]}.pickle"
        done, row = pickle.loads(p.read_bytes()) if p.is_file() else ([], None)
        if row is None:
            stat, i = kw.get("stat", mod.stats.mean), [0]

            def value(units):
                if i[0] == len(done):
                    check_slice()
                    done.append(stat(units))
                i[0] += 1
                return done[i[0] - 1]
            try:
                row = real(clusters, **dict(kw, stat=value))
            finally:
                q = p.with_suffix(f".{os.getpid()}.tmp")
                q.write_bytes(pickle.dumps((done, row)))
                os.replace(q, p)
        return row
    mod.stats.cluster_bootstrap_ci = kept


def run(case, side):
    ctx = Ctx(case, side)
    extra, folder = {}, case[:3]
    if side in ("old", "warm", "oldstats"):
        lib = W / f"old-{folder}"
        libs = [lib]
        if side == "oldstats":  # the old analysis with today's stats.py: does a changed statistic explain a difference?
            put(W / "stats-now", "stats.py", data=(W / "new" / "stats.py").read_bytes())
            libs.append(W / "stats-now")
            sys.modules["stats"] = load(libs[-1] / "stats.py", "stats")  # first, as corpus.py puts its own folder in front
        mod = load(lib / folder / "analysis.py", f"old_{case}", *libs)
        assert Path(mod.stats.__file__).parent == libs[-1]
        for k, v in (ctx.ov or {}).items():
            setattr(mod, k, v)
        keep_bootstraps(mod, case, "-now" if side == "oldstats" else "")
        if side == "warm":  # the same real calls from the other end of the song list, to fill cache/
            mod.BRIEFS, mod.RESAMPLES = mod.BRIEFS[::-1], 1
        if case == "e17":
            real, extra["records"] = mod.realise, {}

            def realise(c, plan, song, seed, mode, plan_set, melody_only=None):
                rec = real(c, plan, song, seed, mode, plan_set, melody_only)
                extra["records"][f"{plan_set}|{song}|{seed}|{mode}"] = rec
                return rec
            mod.realise = realise
        if folder == "e51":  # which branch of kappa each rule's whole sample takes
            extra["kappa"], point = {}, mod.kappa

            def row(clusters, stat, *a, _real=mod.stats.cluster_bootstrap_ci, **kw):
                ps = [x for c in clusters for x in c]
                n = len(ps)
                pa, pb = (sum(x[i] for x in ps) / n if n else None for i in (0, 1))
                rule = mod.RULES[len(extra["kappa"])]
                extra["kappa"][rule] = {"pairs": n, "clusters": len(clusters), "kappa": point(ps) if n else None,
                                        "pe": pa * pb + (1 - pa) * (1 - pb) if n else None}
                return _real(clusters, stat, *a, **kw)
            mod.stats.cluster_bootstrap_ci = row
    else:
        lib = W / "new"
        mod = load(lib / folder / "analysis.py", f"new_{case}", lib)
    try:
        res = mod.analyze(ctx)
    except SliceUsed:
        print(f"{case} {side}: time slice used after {ctx.calls} calls ({ctx.live} new)")
        return 75
    except Exception as e:  # a failure is a result too, never hidden
        res = {"error": f"{type(e).__name__}: {str(e)[:1500]}"}
    if side == "warm":
        print("warm: done", ctx.calls, ctx.live)
        return 0
    doc = {"result": res, "excluded": ctx.excluded, "checks": ctx.checks, "argv": ctx.argv, **extra}
    (ctx.out_dir / "side.json").write_text(json.dumps(doc), encoding="utf-8")
    print(f"{case} {side}: done, {ctx.calls} calls ({ctx.live} new in this slice), planted change left: "
          f"{bool(ctx.plant)}, outcome {res.get('outcome') or res.get('error')}")
    return 0


# ------------------------------------------------------------------------------------------------ comparison
def leaves(x, path=""):
    if isinstance(x, dict) and x:
        for k in x:
            yield from leaves(x[k], f"{path}.{k}")
    elif isinstance(x, (list, tuple)) and x:
        for i, v in enumerate(x):
            yield from leaves(v, f"{path}[{i}]")
    else:
        yield path, x


def is_num(x):
    return isinstance(x, (int, float)) and not isinstance(x, bool)


def diff(a, b):
    """{values, numbers, equal, different, largest, first}: numbers must be the same double, text the same text."""
    la, lb = dict(leaves(a)), dict(leaves(b))
    out = {"values": len(set(la) | set(lb)), "numbers": sum(map(is_num, la.values())), "equal": 0, "different": 0,
           "largest": 0.0, "first": []}
    for k in list(la) + [k for k in lb if k not in la]:
        x, y = la.get(k, "<absent>"), lb.get(k, "<absent>")
        same = (x == y or (x != x and y != y)) and (is_num(x) == is_num(y))
        out["equal" if same else "different"] += 1
        if not same:
            if is_num(x) and is_num(y) and math.isfinite(x) and math.isfinite(y):
                out["largest"] = max(out["largest"], abs(x - y))
            if len(out["first"]) < 6:
                out["first"].append(f"{k}: {str(x)[:80]} | {str(y)[:80]}")
    return out


def side_doc(case, side):
    d = json.loads((W / "run" / case / side / "side.json").read_text(encoding="utf-8"))
    d["result"].pop("overrides", None)
    d["argv"] = [a for a in d["argv"] if a[:2] != ["corpus", "read"]]
    return d


def compare(case):
    pairs = [("old", "new"), ("old", "plant")]
    if (W / "run" / case / "oldstats" / "side.json").is_file():
        pairs.append(("oldstats", "new"))
    for base, side in pairs:
        old, new = side_doc(case, base), side_doc(case, side)
        print(f"== {case}: {base} against {side}")
        for part in ("result", "excluded", "checks", "argv"):
            d = diff(old[part], new[part])
            print(f"  {part}: {d['values']} values ({d['numbers']} numbers), equal {d['equal']}, different "
                  f"{d['different']}, largest {d['largest']:.3g}")
            for f in d["first"]:
                print("     ", f)
        for f in FILES[case]:
            po, pn = (W / "run" / case / s / f for s in (base, side))
            have = po.is_file(), pn.is_file()
            line = "neither writes it" if have == (False, False) else f"only one side writes it {have}" \
                if not all(have) else "bytes equal" if po.read_bytes() == pn.read_bytes() else "BYTES DIFFER"
            n = len(list(leaves(json.loads(po.read_text(encoding="utf-8"))))) if have[0] else 0
            print(f"  {f}: {line} ({n} values)")


# ------------------------------------------------------------------------------------------------ E17 seam table
CROSS = ("smf_sha256", "assert_ok", "smf_notes_match", "identity_same", "identity_check", "overlap_rewrites", "scope",
         "default_scope", "sep1", "metrics", "track_notes", "transition_fallback", "density_problems", "mg766_differs",
         "mg766_reason")
ROWS = ("index", "section_after", "subtype", "hit", "defined", "pitch_jump_semitones", "harmonic_continuity",
        "density_step_signed", "density_step_abs")


def seam():
    ctx = Ctx("e17", "seam")
    old = side_doc("e17", "old")["records"]
    recs = {}
    for side in ("new", "plant"):
        r = subprocess.run([str(BIN / "mg_evidence.exe"), "entry", "step", "--entry", "E17", "--step", "records", "--run",
                            str(W / "run" / "e17" / side), "--mode", "dry", "--json"], capture_output=True, timeout=110)
        recs[side] = {f"{x['set']}|{x['song']}|{x['seed']}|{x['engine_mode']}": x["record"]
                      for x in json.loads(r.stdout)["result"]["result"]["records"]}
    cut = lambda r: dict({k: r[k] for k in CROSS}, boundaries=[{k: b[k] for k in ROWS} for b in r["boundaries"]])  # noqa: E731
    table = {}
    try:
        for name in old:
            _, song, seed, mode = name.split("|")
            code, data = ctx.real(["lab", "seam-table", "--input", str(ctx.root / SONGS / f"{song}.mgl"), "--seeds", seed,
                                   "--mode", mode])
            got = (((json.loads(data) if data.strip() else {}).get("result") or {}).get("records") or [None])[0]
            table[name] = cut(got) if code == 0 and got else {"failed": code}
    except SliceUsed:
        print("seam: time slice used", len(table))
        return 75
    a = {n: cut(r) for n, r in old.items()}
    for label, x, y in (("old Python records | C++ records", a, {n: cut(r) for n, r in recs["new"].items()}),
                        ("old Python records | lab seam-table", a, table),
                        ("C++ records with the planted change | lab seam-table",
                         {n: cut(r) for n, r in recs["plant"].items()}, table)):
        d = diff(x, y)
        print(f"{label}: {len(x)} records, {d['values']} values ({d['numbers']} numbers), equal {d['equal']}, different "
              f"{d['different']}, largest {d['largest']:.3g}")
        for f in d["first"]:
            print("   ", f)
    return 0


def repeat(case, n):
    """N kept calls that write no file, made again: the same reply? Some commands give every reply a new
    revision number (rev_...), which no analysis reads; it is left out."""
    metas, text = [], lambda b: [x for x in leaves(json.loads(b)) if ".revision" not in x[0]]
    for p in sorted((W / "cache" / case).glob("*.json")):
        m = json.loads(p.read_text(encoding="utf-8"))
        if not any(f in m["args"] for f in OUTPUT_FLAGS):
            metas.append((p, m))
    random.Random(778).shuffle(metas)
    ctx, same, made = Ctx(case, "repeat"), 0, 0
    for p, m in metas[:n]:
        if time.time() - T0 > SLICE:
            break
        code, data = ctx.real(m["args"], fresh=True)
        made += 1
        same += code == m["exit"] and text(data) == text(p.with_suffix(".out").read_bytes())
    print(f"repeat {case}: {made} calls made again, {same} with the same exit and reply")
    return 0


if __name__ == "__main__":
    a = sys.argv[1:]
    sys.exit({"run": lambda: run(a[1], a[2]), "compare": lambda: compare(a[1]), "seam": seam,
              "repeat": lambda: repeat(a[1], int(a[2]))}[a[0]]() or 0)
