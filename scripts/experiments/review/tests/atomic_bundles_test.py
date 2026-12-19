"""MG-3644: lane replace entries, generator steps that add or remove notes, auto-split bundles over 512 changes and
final-state overlap checks, end to end on the funk-002 dev fixture (no private charts)."""
import atexit
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parents[1]
root = here.parents[2]
# A private package folder: this checkout's scripts beside copies of the binaries, as mg_offline_experiment installs
# them. Nothing is written into the shared build folder (a parallel test or build could be reading it), and every
# module, the runner's HERE and the mg_evidence lookup (MG_BIN_DIR) resolve to this one folder.
bin_dir = Path(sys.argv[1]).resolve()
folder = Path(tempfile.mkdtemp(prefix="mg-3644-pkg-"))
atexit.register(shutil.rmtree, folder, True)
for py in here.glob("*.py"):
    shutil.copy2(py, folder/py.name)
for name in ("midigenesis", "mg_evidence", "midigenesis_studio_core"):
    exe = name + (".exe" if os.name == "nt" else "")
    shutil.copy2(bin_dir/exe, folder/exe)
os.environ["MG_BIN_DIR"] = str(folder)
sys.path.insert(0, str(folder))
import review_evidence as ev  # noqa: E402

cli = folder/"midigenesis.exe"
sha = ev.file_hash


def call(*args, ok=True):
    p = subprocess.run([str(cli)] + [str(a) for a in args], capture_output=True, timeout=300)
    assert (p.returncode == 0) == ok, (args[:2], p.returncode, p.stderr.decode(errors="replace")[:400])
    # midi-export prints a plain summary line (MG-3742); only JSON output is parsed.
    return json.loads(p.stdout) if ok and p.stdout.lstrip().startswith(b"{") else p.stderr.decode(errors="replace")


def experiment(plan, base, workspace):
    """Run the experiment runner from the binary folder in this process. The CPU-pressure pause is switched off here
    only, because the test suite itself loads the machine; QUIET and every other check stay."""
    import experiment as ex   # from the private package folder staged above
    ex.q.Pressure.busy = lambda self: False
    workspace.mkdir()
    return ex.run(plan, base, workspace, 1, 900)


def lane_notes(chart, lane):
    """The lane's full notes in absolute ticks, from the per-section extracts (crossing notes once)."""
    notes, part = [], None
    count = sum(line.startswith("SECTION ") for line in Path(chart).read_text(encoding="utf-8").splitlines())
    for section in range(1, count + 1):
        p = subprocess.run([str(cli), "chart-extract", str(chart), "--dialect", "funk", "--lane", lane, "--section",
                            str(section), "--boundary-policy", "preserve"], capture_output=True)
        if p.returncode:
            err = p.stderr.decode(errors="replace")
            assert "section notes" in err, err[:300]   # an empty section of this lane
            continue
        part = json.loads(p.stdout)
        notes += [dict(n, start=n["start"]+part["begin_tick"]) for n in part["request"]["notes"]]
        notes += [n for n in part["request"]["locked_notes"] if n not in notes]
    return sorted(notes, key=lambda n: (n["start"], n["pitch"], n["duration"], n["velocity"])), part


import chart_review  # noqa: E402


def refused(fn, *args, text=""):
    try:
        fn(*args)
    except ValueError as error:
        assert text in str(error), str(error)
        return str(error)
    raise AssertionError("accepted: %s" % text)


def distinct(n):
    return [dict(lane="BASS", section=3, index=i, velocity=60) for i in range(1, n + 1)]


# Round 6 counting (one commit): parts are a recording label at the 512 boundary; the cap counts expanded per-note
# mutations gross (changed + added + removed), declared before any write and checked again on the final state.
assert [chart_review.parts(n) for n in (511, 512, 513, 4096)] == [[511], [512], [512, 1], [512]*8]
for n in (511, 512, 513, 4096):
    steps = chart_review.groups({"bundle": distinct(n)}, 3, "BASS")
    assert len(steps[0][2]["morph"]["changes"]) == n and chart_review.declared_cost(steps, lambda c, s: 0) == n
refused(chart_review.groups, {"bundle": distinct(4097)}, 3, "BASS", text="4096")
one = dict(lane="BASS", section=3, index=1, velocity=60)
assert len(chart_review.groups({"bundle": [one, dict(one)]}, 3, "BASS")[0][2]["morph"]["changes"]) == 1   # repeat merges
refused(chart_review.groups, {"bundle": [one, dict(one, velocity=61)]}, 3, "BASS", text="conflicting writes")
policy = [(  "BASS", 3, {"morph": {"policy": {"transpose": 1}}})]
assert chart_review.declared_cost(policy, lambda c, s: 4096) == 4096   # a policy without indices: the whole scope
assert chart_review.declared_cost(policy, lambda c, s: 4097) == 4097   # refused by evaluate before any write
note = lambda t, p=40: dict(start=t, duration=10, pitch=p, velocity=80)
for n in (4096, 4097):   # a lane replace diff: removed only, added only, and a mix counted gross
    for removed, added in ((n, 0), (0, n), (n // 2, n - n // 2)):
        c = chart_review.match_cost([note(10*k) for k in range(removed)], [note(10*k+5) for k in range(added)])
        assert chart_review.expanded_cost([dict(lane="BASS", cost=c)])["total"] == n
    events = [dict(index=k, before=note(10*k), after=note(10*k, 41)) for k in range(1, n - 96)]   # a policy that also adds
    c = chart_review.scope_cost(dict(events=events, omissions=[], before_count=n, after_count=n + 97))
    assert chart_review.expanded_cost([dict(lane="BASS", cost=c)])["total"] == n and c["added"] == 97
c = chart_review.match_cost([note(0), note(100)], [note(0, 52), note(200)])   # 1 repitch, 1 remove, 1 add
assert (c["changed"], c["added"], c["removed"], c["fields"]["pitch"]) == (1, 1, 1, 1)
c = chart_review.match_cost([note(0)], [dict(note(1, 41), velocity=90, duration=20)])   # one note, three fields: costs 1
assert (c["changed"], c["added"], c["removed"]) == (1, 0, 0) and c["fields"] == dict(pitch=1, start=1, release=1, velocity=1)
from review_evidence import category_181  # noqa: E402  (decision 181, the single definition)
from review_evidence import category_181_record  # noqa: E402
# Gross (eng-r7-p4): adding one note and removing another is an addition and a removal, never "171-none".
assert category_181(1, 1) == "171-add-remove" and category_181_record(1, 1) == dict(category="171-add-remove", added=1, removed=1,
                                                                                    ambiguous=0)
assert category_181({("BASS", 1): 1}, {("CLAV", 2): 1}) == "171-add-remove"   # across lanes: never cancels
assert category_181(0, 0) == "171-none" and category_181({"BASS": 0}, {}) == "171-none"
assert category_181(1, 0) == category_181(0, 2) == "171-add-remove"
sys.path.insert(0, str(folder))
import experiment as ex  # noqa: E402
with tempfile.TemporaryDirectory() as t:
    for n in (4096, 4097):
        call_entry = lambda: ex.entry(dict(id="x", bundle=distinct(n)), Path(t), Path(t), False)
        if n == 4096:
            call_entry()
        else:
            refused(call_entry, text="4096")
print("counting units: parts 511/512/513, caps 4096/4097 (entries, policy, replace, adds), gross pairs OK", flush=True)

with tempfile.TemporaryDirectory(prefix="mg-3644-") as tmp:
    tmp = Path(tmp)
    inputs = tmp/"inputs"
    inputs.mkdir()
    src = inputs/"parent.mgchart"
    shutil.copyfile(root/"tests/fixtures/chart/funk-002.mgchart", src)
    mid = inputs/"parent.mid"
    call("midi-export", src, "--dialect", "funk", "--out", mid)
    parent_bytes = src.read_bytes()

    # 1. chart-replace on the whole BASS lane: one note removed, one repitched, one added in section 3.
    bass, _ = lane_notes(src, "BASS")
    s3 = call("chart-extract", src, "--dialect", "funk", "--lane", "BASS", "--section", "3", "--boundary-policy", "preserve")
    begin = s3["begin_tick"]
    inside = [n for n in bass if begin <= n["start"] and n["start"]+n["duration"] <= s3["end_tick"]]
    gone, moved = inside[0], inside[1]
    new = [n for n in bass if n is not gone]
    new[new.index(moved)] = dict(moved, pitch=moved["pitch"]+12)
    new.append(dict(start=begin+7, duration=30, pitch=101, velocity=90))
    doc = dict(schema="mg.lane.replace/1", lanes=[dict(lane="BASS", notes=new)])
    rfile = inputs/"bass.replace.json"
    rfile.write_text(json.dumps(doc), encoding="utf-8")
    req = tmp/"req.json"
    req.write_text(json.dumps(dict(schema="mg.chart.replace/1", dialect="funk", source_sha256=sha(src),
                                   lanes=doc["lanes"])), encoding="utf-8")
    out = tmp/"child.mgchart"
    answer = call("chart-replace", req, "--base", src, "--out", out)
    assert [s["section"] for s in answer["scopes"]] == [3], answer["scopes"]
    assert len(answer["scopes"][0]["added"]) == 2 and len(answer["scopes"][0]["removed"]) == 2
    back, _ = lane_notes(out, "BASS")
    assert sorted(map(ev.tuple4, back)) == sorted(map(ev.tuple4, new)), "lane replace readback"
    print("chart-replace whole lane: add, remove, repitch OK", flush=True)

    # 2. Final state, not edit by edit: two notes trade places (each would overlap the other on the way).
    a, b = inside[2], inside[3]
    swap = [n for n in bass if n not in (a, b)] + [dict(a, start=b["start"], duration=b["duration"]),
                                                   dict(b, start=a["start"], duration=a["duration"])]
    req.write_text(json.dumps(dict(schema="mg.chart.replace/1", dialect="funk", source_sha256=sha(src),
                                   lanes=[dict(lane="BASS", notes=swap)])), encoding="utf-8")
    call("chart-replace", req, "--base", src)
    # 3. A real final-state overlap is refused with the notes named, and nothing is written.
    clash = new + [dict(start=begin+10, duration=30, pitch=101, velocity=90)]
    req.write_text(json.dumps(dict(schema="mg.chart.replace/1", dialect="funk", source_sha256=sha(src),
                                   lanes=[dict(lane="BASS", notes=clash)])), encoding="utf-8")
    out.unlink()
    err = call("chart-replace", req, "--base", src, "--out", out, ok=False)
    assert "chart.replace.overlap" in err and "pitch 101" in err and str(begin+10) in err and not out.exists(), err
    assert src.read_bytes() == parent_bytes
    print("final-state swap applies; real overlap refused and named; no partial output", flush=True)

    # 4. The experiment runner: a batch mixing a lane replace and a supplied morph, and a stale replace.
    grow = inputs/"grow.replace.json"   # one added note only: the lane's note count changes (decision 181)
    grow.write_text(json.dumps(dict(doc, lanes=[dict(lane="BASS", notes=bass + [dict(start=begin, duration=30, pitch=101,
                                                                                    velocity=90)])])), encoding="utf-8")
    shrink = inputs/"shrink.replace.json"   # one removed note only (a generator that drops a note)
    shrink.write_text(json.dumps(dict(doc, lanes=[dict(lane="BASS", notes=[n for n in bass if n is not gone])])),
                      encoding="utf-8")
    s2 = call("chart-extract", src, "--dialect", "funk", "--lane", "BASS", "--section", "2", "--boundary-policy", "preserve")
    def flood(n):   # n added notes over sections 2 and 3, pitch 100, 7 ticks apart: n gross mutations, nothing paired
        a = [dict(start=s2["begin_tick"]+7*k, duration=5, pitch=100, velocity=70) for k in range(n // 2)]
        b = [dict(start=begin+7*k+3, duration=5, pitch=100, velocity=70) for k in range(n - n // 2)]
        f = inputs/("flood-%d.replace.json" % n)
        f.write_text(json.dumps(dict(doc, lanes=[dict(lane="BASS", notes=bass + a + b)])), encoding="utf-8")
        return dict(replace=dict(path=f.name, sha256=sha(f)))
    stale = inputs/"stale.replace.json"
    stale.write_text(json.dumps(doc), encoding="utf-8")
    stale_ref = dict(path=stale.name, sha256=sha(stale))
    stale.write_text(json.dumps(dict(doc, lanes=[dict(lane="BASS", notes=new[:-1])])), encoding="utf-8")
    plan = dict(schema="mg.experiment/1", budget=dict(seconds=900, workers=1), question="Does a whole-lane replace score and pass the guards?",
                reference=dict(source=dict(path=src.name, sha256=sha(src)), midi=dict(path=mid.name, sha256=sha(mid)),
                               kit="KIT", mix="MIX", weights="funk", dialect="funk", lead="GTL", lead_section=3,
                               lane="BASS", section=3, plan={}),
                morph_batches=[dict(id="R", section=3, edits=[
                    dict(replace=dict(path=rfile.name, sha256=sha(rfile))),
                    dict(morph=dict(changes=[dict(index=1, velocity=max(1, s3["request"]["notes"][0]["velocity"]-1))])),
                    dict(replace=stale_ref),
                    dict(replace=dict(path=grow.name, sha256=sha(grow))),
                    dict(replace=dict(path=shrink.name, sha256=sha(shrink))), flood(4096), flood(4097)])])
    # 5. Auto-split: 600 velocity edits (parts of 512 and 88) and a two-note swap, each one row.
    sn = s3["request"]["notes"]
    big = []   # 600 distinct notes over several lanes and sections, each one step softer
    for code in ("BASS", "CLAV", "GTL", "KICK", "SNARE", "HAT"):
        for number in range(1, 11):
            q = subprocess.run([str(cli), "chart-extract", str(src), "--dialect", "funk", "--lane", code, "--section",
                                str(number), "--boundary-policy", "preserve"], capture_output=True)
            if q.returncode:
                continue
            for i, n in enumerate(json.loads(q.stdout)["request"]["notes"], 1):
                if len(big) < 600 and n["velocity"] > 1:
                    big.append(dict(lane=code, section=number, index=i, velocity=n["velocity"]-1))
    assert len(big) == 600, len(big)
    x, y = sn[2], sn[3]
    swap_bundle = [dict(lane="BASS", section=3, index=3, start=y["start"], duration=y["duration"]),
                   dict(lane="BASS", section=3, index=4, start=x["start"], duration=x["duration"])]
    plan["morph_batches"].append(dict(id="S", section=3, edits=[dict(bundle=big), dict(bundle=swap_bundle),
                                                                  dict(bundle=big[:512]), dict(bundle=big[:513])]))
    pfile = inputs/"plan.json"
    pfile.write_text(json.dumps(plan), encoding="utf-8")
    result = experiment(plan, inputs, tmp/"ws")
    print("stop:", result.get("stop"), flush=True)
    rows = {r["id"]: r for r in result["decisions"]}
    r1, r2, r3 = rows["R-01"], rows["R-02"], rows["R-03"]
    assert r1["state"] == "completed" and r1.get("kind") == "lane replace", str(r1)[:3000]
    assert r1["replaced_lanes"] == ["BASS"] and r1["notes_added"] == 2 and r1["notes_removed"] == 2, str(r1)[:600]
    cost = r1["cost"]   # one repitch, one added, one removed: gross, each changed event once
    assert (cost["changed"], cost["added"], cost["removed"], cost["total"]) == (1, 1, 1, 3), cost
    assert r1["gross_added"] == 1 and r1["gross_removed"] == 1 and r1["changes"] == 3 if "changes" in r1 else True
    assert r1["acceptance"]["verdict"] in ("strict pass", "retained reference", "inconclusive", "pending", "error", "not run")
    assert r1["acceptance"]["verdict"] == "strict pass" or not r1.get("eligible"), "eligible only on a strict pass"
    # R8-9: a row the runner does not run the guards on says why.
    assert r2["state"] == "completed" and r2["acceptance"] == dict(
        verdict="not run", causes=["guards: not run in the runner (credit needs accept.py)"]), \
        {k: r2.get(k) for k in ("state", "status", "reason", "seconds", "acceptance")}
    assert r3["state"] == "invalid" and "stale" in r3["reason"], str(r3)[:400]
    r4 = rows["R-04"]
    assert r4["state"] == "completed" and r4["notes_added"] == 1 and r4["notes_removed"] == 0, str(r4)[:600]
    # Decision 181: every row carries its category next to its verdict.
    assert r4["category"] == "171-add-remove" and r2["category"] == "171-none", (r4["category"], r2["category"])
    # R-01 adds one note and removes another (and repitches a third): gross, so it is an add-remove step.
    assert (r1["category"], r1["category_added"], r1["category_removed"]) == ("171-add-remove", 1, 1), r1["category"]
    assert (r2["category_added"], r2["category_removed"]) == (0, 0)
    r5 = rows["R-05"]
    assert r5["state"] == "completed" and r5["notes_added"] == 0 and r5["notes_removed"] == 1, str(r5)[:600]
    assert r5["category"] == "171-add-remove" and "acceptance" in r4 and "acceptance" in r5
    r6, r7 = rows["R-06"], rows["R-07"]   # the expanded cap applies to lane replaces too, before any scoring
    assert r6["state"] == "completed" and r6["cost"]["total"] == 4096 and r6["cost"]["added"] == 4096, str(r6)[:600]
    assert r7["status"] == "refused" and "expanded_mutations_exceed_4096" in r7["reason"] and "4097" in r7["reason"], str(r7)[:600]
    assert r6["mutation_cost"]["schema"] == "mg.mutation_cost/1" and r6["mutation_cost"]["kind"] == "lane_replace"
    mc = rows["S-01"]["mutation_cost"]
    assert mc["wire"] == dict(entries=600, parts=[512, 88], limit=4096) and mc["expanded"]["total"] == 600
    assert len(mc["per_entry"]) == 600 and mc["per_entry"][512]["part"] == 2 and mc["commit"]["commits"] == 1
    assert mc["expansion_ratio"] == 1 and mc["legacy"]["notes_added"] == 600 and mc["commit"]["intermediate_credit"] == 0
    assert r3["category"] == "171-none" and all("category" in r for r in result["decisions"])
    assert all("category" in v for v in result["verified"] + result.get("finalists", []))
    assert rows["S-01"]["state"] == "completed" and rows["S-01"]["parts"] == [512, 88], str(rows["S-01"])[:400]
    assert rows["S-02"]["state"] == "completed", str(rows["S-02"])[:400]
    assert rows["S-01"]["cost"]["total"] == 600 and rows["S-01"]["cost"]["fields"]["velocity"] == 600
    assert rows["S-03"]["parts"] == [512] and rows["S-04"]["parts"] == [512, 1], (rows["S-03"].get("parts"), rows["S-04"].get("parts"))
    assert result["batch_costs"]["S"]["total"] == 600 + rows["S-02"]["cost"]["total"] + 512 + 513, result["batch_costs"]
    # 6. A bundle whose final state overlaps is refused with its bundle positions named.
    # The collision crosses parts: entry 1 moves note 2, entry 513 gives it the pitch of note 3 (positions 1 and 513).
    filler = [e for e in big if not (e["lane"] == "BASS" and e["section"] == 3 and e["index"] == 2)][:511]
    clash_bundle = ([dict(lane="BASS", section=3, index=2, start=x["start"]+1)] + filler +
                    [dict(lane="BASS", section=3, index=2, pitch=x["pitch"])])
    plan2 = dict(plan, morph_batches=[dict(id="O", section=3, edits=[dict(bundle=clash_bundle)])])
    pfile.write_text(json.dumps(plan2), encoding="utf-8")
    o1 = {r["id"]: r for r in experiment(plan2, inputs, tmp/"ws2")["decisions"]}["O-01"]
    assert o1["status"] == "refused" and "overlap" in o1["reason"] and "1 (part 1)" in o1["reason"] and "513 (part 2)" in o1["reason"], str(o1)[:500]
    # A refusal in part 2 leaves nothing written: no kept pair, no shortlist, no verified entry, the parent unchanged.
    manifest = json.loads((tmp/"ws2"/"work"/o1["proof"]/"manifest.json").read_text(encoding="utf-8"))
    assert manifest.get("handoff", []) == [] and manifest.get("comparisons", []) == [], list(manifest)
    assert src.read_bytes() == parent_bytes
    print("auto-split [512, 88], swap applies, final overlap named", flush=True)
    # 7. Process kill mid-bundle (round 6 follow-up): the runner, in its own process tree, is killed while it writes a
    # scope that belongs to part 2 of the 600-entry bundle. Nothing partial is kept, and the same workspace resumes.
    killed_plan = dict(plan, morph_batches=[dict(id="K", section=3, edits=[dict(bundle=big)])])
    steps = chart_review.groups({"bundle": big}, 3, "BASS")
    last = {}
    for pos, e in enumerate(big, 1):
        last[(e["lane"], e["section"])] = pos
    target = next(i for i, (code, number, _) in enumerate(steps) if last[(code, number)] > 512)
    driver = tmp/"kill_driver.py"
    driver.write_text("\n".join([
        "import json, sys",
        "from pathlib import Path",
        "sys.path.insert(0, sys.argv[1])",
        "import experiment as ex",
        "ex.q.Pressure.busy = lambda self: False",
        "plan = json.loads(Path(sys.argv[2]).read_text(encoding='utf-8'))",
        "ws = Path(sys.argv[4]); ws.mkdir()",
        "ex.run(plan, Path(sys.argv[3]), ws, 1, 900)"]), encoding="utf-8")
    kfile = tmp/"kill-plan.json"
    kfile.write_text(json.dumps(killed_plan), encoding="utf-8")
    ws3 = tmp/"ws3"
    import os
    import time
    child = subprocess.Popen([sys.executable, "-I", "-B", str(driver), str(folder), str(kfile), str(inputs), str(ws3)],
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=os.name != "nt")
    marker, hit, deadline = "step%d.mgchart" % target, None, time.monotonic() + 600
    while hit is None and child.poll() is None and time.monotonic() < deadline:
        hit = next((Path(d) for d, _, files in os.walk(ws3) if marker in files), None)
        if hit is None:
            time.sleep(0.02)
    if os.name == "nt":
        subprocess.run(["taskkill", "/F", "/T", "/PID", str(child.pid)], capture_output=True)
    else:
        import signal
        os.killpg(child.pid, signal.SIGKILL)
    child.wait(60)
    assert hit is not None, "the runner ended before it reached part 2 (step %d)" % target
    saved = json.loads((ws3/"result.json").read_text(encoding="utf-8")) if (ws3/"result.json").exists() else dict(decisions=[])
    k_row = next((r for r in saved["decisions"] if r["id"] == "K-01"), dict(state="pending"))
    assert k_row["state"] == "pending" and not k_row.get("proof"), str(k_row)[:400]
    assert not any(f in ("primary.json", "manifest.json") for _, _, files in os.walk(ws3) for f in files), \
        "a killed bundle left a kept record"
    assert src.read_bytes() == parent_bytes
    sys.path.insert(0, str(folder))
    import experiment as ex
    resumed = {r["id"]: r for r in ex.run(killed_plan, inputs, ws3, 1, 900)["decisions"]}["K-01"]
    assert resumed["state"] == "completed" and resumed["parts"] == [512, 88], str(resumed)[:400]
    assert resumed["source_sha256"] == rows["S-01"]["source_sha256"] and resumed["cost"]["total"] == 600
    print("killed in part 2 (step %d): nothing kept; the workspace resumed to the same result" % target, flush=True)
    # The acceptance call itself (decisions 171-173): a pair equal to its parent is a tie, never a strict pass.
    import experiment as ex
    proof = tmp/"acc"/"work"/"p1"
    proof.mkdir(parents=True)
    shutil.copyfile(src, proof/"take.mgchart")
    shutil.copyfile(mid, proof/"take.mid")
    (proof/"manifest.json").write_text(json.dumps(dict(handoff=[dict(chart="take.mgchart", midi="take.mid")],
                                                       comparisons=[])), encoding="utf-8")
    ref = dict(source=dict(path=str(src)), midi=dict(path=str(mid)), weights="funk", dialect="funk", lead="GTL")
    verdict = ex.acceptance(dict(proof="p1"), tmp/"acc", ref, dict(title="fixture"), inputs)
    assert verdict["verdict"] == "retained reference" and verdict["rules_stamp"], verdict
    print("experiment: lane replace scored with acceptance", r1["acceptance"]["verdict"], "; stale refused", flush=True)
print("cli.experiment_atomic_bundles: OK")
