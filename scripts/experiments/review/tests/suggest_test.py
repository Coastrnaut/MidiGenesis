"""Read-only paired diagnostics on a repository fixture and isolated negative controls."""
import base64
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import os  # MG-3618 (F11): hashes come from mg_evidence review-serve in the binary folder
os.environ.setdefault("MG_BIN_DIR", str(Path(sys.argv[1]).resolve()))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from review_evidence import bytes_hash as _sha  # noqa: E402

folder = Path(sys.argv[1]).resolve()
cli = folder/"midigenesis.exe"
adapter = folder/"morph_stdio.py"
if not adapter.is_file():
    adapter = (Path(__file__).resolve().parents[1]/"morph_stdio.py")
source = Path("tests/fixtures/chart/funk-002.mgchart")
raw = source.read_bytes()


def digest(data):
    return _sha(data)


def mcp(name, args):
    req = dict(jsonrpc="2.0", id=1, method="tools/call", params=dict(name=name, arguments=args))
    data = subprocess.check_output([sys.executable, "-I", "-B", adapter, "--bin-dir", folder],
                                   input=(json.dumps(req)+"\n").encode())
    return json.loads(data)["result"]


with tempfile.TemporaryDirectory() as tmp:
    mid = Path(tmp)/"reference.mid"
    subprocess.check_call([cli, "midi-export", source, "--out", mid, "--dialect", "funk", "--credit", "Pair A"])
    ref = mid.read_bytes()
    base = [cli, "suggest", source, "--reference-midi", mid, "--dialect", "funk",
            "--lead", "CLAV", "--weights", "funk", "--json"]

    def read(*extra):
        return json.loads(subprocess.check_output([*base, *extra]))

    def refuse(args, message):
        res = subprocess.run(args, capture_output=True)
        assert res.returncode and not res.stdout and message in res.stderr, res.stderr[:200]

    result = read()
    assert result["verified"] and result["tracks"] == 28 and 0 < len(result["questions"]) <= 3
    values = dict(source=raw.decode(), reference_base64=base64.b64encode(ref).decode(), dialect="funk",
                  sha256=digest(raw), midi_sha256=digest(ref), lead="CLAV", weights="funk")
    response = mcp("chart.suggest", values)["structuredContent"]
    for x in (response, result):
        x.pop("elapsed_seconds")
    assert result == response
    assert result["reader"]["executable_sha256"]==digest(cli.read_bytes())
    assert result["reader"]["minimum_reader"] is None
    unmeasured=result["patch_coverage"]["CLAV"]
    assert unmeasured["trigger_offset"] is None and unmeasured["measured_above_floor"]==0
    assert sum(n for _,n in unmeasured["unmeasured_written_keys"])==unmeasured["attacks"]
    preflight=[cli,"midi-export",source,"--dialect","funk","--reader-check","--credit","Pair A"]
    proof=json.loads(subprocess.check_output(preflight))
    assert proof["midi_sha256"]==digest(ref) and proof["source_sha256"]==digest(raw)
    assert subprocess.run([*preflight,"--out",mid],capture_output=True).returncode==2
    unsupported=mid.parent/"unsupported-plan.json"
    unsupported.write_text(json.dumps(dict(all_lanes=["start"],lane_ranges={})))
    refuse(base+["--plan",unsupported],b'Unsupported Suggest plan field "lane_ranges"')
    form=result["form"]
    assert form[0]["start_tick"]==0 and all(x["end_tick"]==y["start_tick"] for x,y in zip(form,form[1:]))
    gaps=result["gate_gaps"]
    assert gaps["count"]==len(gaps["windows"])+gaps["omitted"]
    assert all(0<=a<b for a,b in gaps["windows"])
    ceiling=result["fixed_timing"]
    if ceiling["status"]=="conditional":
        assert ceiling["at_observed_span"]<=ceiling["at_max_span"]
        assert result["chart"]["score"]<=ceiling["at_observed_span"]+1e-9
        assert read("--require-above","1")["fixed_timing"]["minimum_span_for_strict_gain"] is None
    assert result["protected_timing"]["status"]=="unavailable"
    pinned=mcp("chart.suggest",dict(values,plan={"all_lanes":["start","pitch"]}))["structuredContent"]
    trace=result["stepwise"]
    if ceiling["status"]=="conditional":
        locked=pinned["protected_timing"]
        assert locked["forced_nonsteps"]==trace["moves"]-trace["steps"]
        assert locked["at_max_span"]<=ceiling["at_max_span"]
        assert locked["at_observed_span"]+1e-9>=result["chart"]["score"]
        loose=mcp("chart.suggest",dict(values,plan={"all_lanes":["start"]}))["structuredContent"]
        assert loose["protected_timing"]["forced_nonsteps"]==0
    assert trace["moves"]>0 and abs(trace["steps"]/trace["moves"]-trace["chart"]["melody.stepwise_ratio"])<1e-8
    assert trace["in_focus"]==trace["moves"]-trace["steps"]
    assert trace["moves_over_two"]
    for move in trace["moves_over_two"]:
        assert abs(move["incoming"])>2 and move["pitch"]-move["previous"]["pitch"]==move["incoming"]
        if move["next"]:
            assert move["next"]["pitch"]-move["pitch"]==move["outgoing"]
    target=next(x for x in trace["moves_over_two"] if x["event_id"])
    protected=dict(lane="CLAV",section=target["section"],id=target["event_id"],fields=["pitch"])
    focused=mcp("chart.suggest",dict(values,bar=target["bar"],plan={"locks":[protected]}))["structuredContent"]["stepwise"]
    repeated=mcp("chart.suggest",dict(values,bar=target["bar"],plan={"locks":[protected]*4}))["structuredContent"]
    assert repeated["scope_reads"]["reused"]>=3 and repeated["stepwise"]["moves"]==focused["moves"]
    assert focused["moves"]==trace["moves"] and any(m["event_id"]==target["event_id"] and m["locked"]
                                                   for m in focused["moves_over_two"])
    assert mcp("chart.suggest", dict(values, path="no"))["isError"]
    assert mcp("chart.suggest", dict(values, sha256="0"*64))["isError"]
    assert len(read("--limit", "1")["questions"]) == 1
    for opt in ("source-sha256", "midi-sha256"):
        refuse(base+["--"+opt, "0"*64], b"Stale")
    refuse(base+["--limit", "4"], b"Invalid")
    bad = list(base)
    bad[bad.index("CLAV")] = "NO_LANE"
    refuse(bad, b"Unknown")
    question = next(q for q in result["questions"] if "events" in q)
    event = question["events"][0]
    bounds = read("--bar", str(question["bar"]))["focused_median_reach"]["tracks"]
    assert bounds and all(r["lower_bound"] <= r["median"] <= r["upper_bound"] and
                          r["fixed_even_if_unlocked"] == (r["lower_bound"] == r["upper_bound"]) for r in bounds)
    lock = dict(lane=event["lane"], section=event["section"], id=event["event_id"], fields=["pitch"])
    calibration = dict(id="control", kit="test", offset=2, articulation="fixed", date="fixture",
                       plugin_state="state", gain_db=0)
    patch = dict(lane=event["lane"], dialect="funk", calibration=calibration,
                 blocked_keys=[event["pitch"]+2])
    plan = dict(locks=[lock], kit={event["lane"]:calibration}, patches={event["lane"]:patch})
    history = dict(source_sha256="different", baseline=dict(midi_sha256=digest(ref)), results=[
        dict(index=1, interaction=dict(chart=.02), delta=dict(chart=.01)),
        dict(index=2, coverage_changes=dict(chart=dict(lost=["melody.leap_recovery"])))])
    measured = mcp("chart.suggest", dict(values, plan=plan, prior=history))["structuredContent"]
    assert not measured["prior"]["same_pair_and_profile"] and len(measured["prior"]["observations"]) == 2
    hit = next(q for q in measured["questions"] if "events" in q)["events"][0]
    assert hit["locked"] and hit["trigger_key"] == event["pitch"]+2 and hit["patch_key"].startswith("blocked")
    assert "attack_controls" in hit and "release_controls" in hit
    coverage=measured["patch_coverage"][event["lane"]]
    assert coverage["audibility"]=="unknown" and coverage["other_keys"]
    assert any(k["trigger"]==event["pitch"]+2 and "blocked" in k["statuses"] for k in coverage["other_keys"])
    plan["kit"][event["lane"]] = dict(calibration, plugin_state="other")
    hit = next(q for q in mcp("chart.suggest", dict(values, plan=plan))["structuredContent"]["questions"]
               if "events" in q)["events"][0]
    assert "trigger_key" not in hit
    lock["id"] = "0"*64
    assert mcp("chart.suggest", dict(values, plan=plan))["isError"]
    assert source.read_bytes() == raw and mid.read_bytes() == ref
    changed = ref.replace(b"13 Clavinet", b"13 ClavineX", 1)
    assert changed != ref
    mid.write_bytes(changed)
    refuse(base, b"metadata mismatch at track 13 tick 0")
print("Verified hashes, score and event parity, stale and metadata refusal, locks, evidence separation")
