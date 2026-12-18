"""Run with Python 3.10+ and a directory of MG-3605 Release binaries."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "scripts/experiments/review"))
import chart_review as review
import os  # MG-3618 (F11): hashes come from mg_evidence review-serve in the binary folder
os.environ.setdefault("MG_BIN_DIR", str(Path(sys.argv[1]).resolve()))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from review_evidence import bytes_hash as _sha, file_hash as _file_sha  # noqa: E402


def check(value, message):
    if not value:
        raise RuntimeError(message)


def diagnostic_checks():
    import review_summary as summary
    from chart_review import lead_selection
    scope=dict(begin_tick=100,request=dict(lane="GTL",scope_sha256="scope",
               notes=[dict(start=0,pitch=49),dict(start=0,pitch=60),dict(start=100,pitch=60),dict(start=200,pitch=58)]))
    line=[(70,53),(100,60),(200,60),(300,58)]
    rule=dict(select="lead_moves_over_two",policy={"transpose":-1})
    check(lead_selection(rule,scope,line,"GTL")["morph"]["indices"]==[2],"cross-section top attack")
    for invalid in (dict(rule,indices=[1,3]),dict(rule,scope_sha256="stale"),dict(rule,indices=[2,2]),
                    dict(rule,policy={"remove_matched":True})):
        try:
            lead_selection(invalid,scope,line,"GTL")
            raise AssertionError("unexpected selector acceptance")
        except ValueError:
            pass
    lead=summary.lead_line([(0,8,48),(0,2,52),(10,2,52),(20,2,54),(30,2,61),(40,2,60),(50,2,59)])
    counts=summary.lead_counts(lead,dict(onsets=6,moves=4,stepwise_share=.75),{})
    check(counts["steps"]==3 and counts["matches_chart_observation"],"top line and repeat denominator")
    change=summary.lead_diff(lead,lead[:2]+[(20,52)]+lead[3:],[], "TEST")
    check(change["affected"]==3 and change["affected_figures"]==2,"adjacent motion and overlapping figures")
    check(summary.lead_counts(lead[:2],dict(onsets=2,moves=0,stepwise_share="unknown"),{})["share"] is None,"flat lead")
    fault=summary.conflict("CLAV pitch 66 at absolute tick 83764 precedes its previous release at 83815 by 51 ticks")
    check(fault["key"]==66 and fault["tick"]==83764 and fault["previous_release"]==83815
          and fault["overlap_ticks"]==51,"overlap location")
    for track,lane,channel,tick,a,b in [(13,"CLAV",14,30620,"57 90","55 88"),(11,"GTR",12,119766,"77 86","62 90")]:
        reason=(f"Protected MIDI mismatch on {lane} (track {track}, conductor 0), before: tick {tick} "
                f"channel {channel} note-on {a}, after: tick {tick} channel {channel} note-on {b} (same-tick event order changed)")
        conflict=summary.conflict(reason)
        check(conflict["track"]==track and conflict["before"]["tick"]==tick and
              conflict["after"]["channel"]==channel and conflict["after"]["key"]==int(b.split()[0]),"MIDI conflict")
    # Protocol-only fixture. Preserve wire order even though decoded notes sort by key.
    import deliver_review as delivery
    import review_evidence as ev
    track_data=bytes.fromhex("00 ff 03 05 4f5247414e 00 9d 39 5a 00 9d 37 58 01 8d 37 00 00 8d 39 00 00 ff 2f 00")
    def track_chunk(data):
        return b"MTrk"+len(data).to_bytes(4,"big")+data
    raw=bytes.fromhex("4d546864000000060001000201e0")+track_chunk(bytes.fromhex("00ff2f00"))+track_chunk(track_data)
    tracks=ev.midi_events(raw,capture_order=True)
    wire=("Protected MIDI mismatch on ORGAN (track 1, conductor 0), before: tick 0 channel 14 note-on 57 90, "
          "after: tick 0 channel 14 note-on 55 88 (same-tick event order changed)")
    summary.bind_indices(tracks,{("ORGAN",1):dict(track="ORGAN",begin_tick=0,
                          request=dict(notes=[dict(start=0,pitch=57,velocity=90)]))})
    failure=summary.conflict(wire,tracks)
    hood=failure["original"]["neighborhood"]
    check(hood[0]["editable"]["index"]==1 and hood[1]["editable"] is None,"unprovable original index")
    check(counts["qualifying_leaps"]==1 and counts["last_leap_tick"]==30,"leap qualification")
    tracks0={"A":{"notes":[(5,10,60,80,0)]},"B":{"notes":[(10,10,61,80,1)]},
             "D":{"notes":[(0,40,62,80,9)]}}
    contact=summary.contact_diff(set(),summary.contacts(tracks0),lambda tick:tick/1000)
    check(contact["introduced"]==1 and contact["examples"][0]["start_tick"]==10 and
          contact["examples"][0]["end_tick"]==15 and abs(contact["examples"][0]["duration_ms"]-5)<1e-8,
          "semitone windows exclude drums")
    original=failure["original"]
    check(original["before_positions"]==[1] and original["after_positions"]==[2] and
          original["status"]=="present" and failure["same_tick_reorder"],"original wire order")
    check(summary.conflict(wire.replace("57 90","57 89"),tracks)["original"]["status"]=="absent",
          "intermediate event mislabeled original")
    check(summary.conflict(wire.replace("track 1","track 15"),tracks)["original"]["status"]=="unavailable",
          "missing original track")
    check(delivery.decision(dict(inspection={"failure":failure}))["first_conflict"]==failure,"compact conflict")
    case=dict(edit={"bundle":[dict(group="G",section=6,lane="CLAV",index=i) for i in (11,12)]+[dict(section=7,index=5)]},
              evidence=[dict(lane="CLAV",section=6,events=[dict(index=11,id="original",original=dict(tick=83764))])],
              scores={}, remove_one=[dict(status="unavailable",reason=reason,indices=[1])],
              remove_group=[dict(by="group",label="G",indices=[1,2],scores={},gain_with_change={})])
    info=summary.inspect_row(case,"GTR",1)["unavailable"][0]
    check(info["entries"][0]["events"][0]["tick"]==83764 and
          info["smallest_tested_comparable_group"]["smaller_groups_tested"]==0,"group evidence")
    p=summary.progress(dict(requested=2,results=[case,case]),summary.Phases(time.monotonic()),review.omissions)
    check(p["events"]==dict(requested=6,returned=2,measured=0,unavailable=2,pending=4) and
          p["groups"]["measured"]==2 and p["primary_complete"] and not p["attribution_complete"],"aggregate progress")
    entry=dict(written=37,trigger=49,probe_db=-31.1,attack_seconds=1.5)
    meter=dict(track="GTR",kit="kit",mix="mix",start_seconds=1,end_seconds=2,peak_dbfs=-23,midi_sha256="a"*64)
    plan=dict(track_activity=[meter],kit={"GTR":{"kit":"kit","mix":"mix"}},lane_ranges={"GTR":[40,82]})
    scope=dict(track="GTR",lane="GTR",patch_evidence=[entry])
    summary.meter_evidence(plan,dict(scores={"midi_sha256":"a"*64},evidence=[scope]))
    check(entry["track_windows"]==[0] and entry["note_audibility"]=="unknown" and entry["written_outside_range"],
          "activity cannot waive written range")
    summary.meter_evidence(plan,dict(scores={"midi_sha256":"b"*64},evidence=[scope]))
    check(entry["track_windows"]==[],"wrong export meter leak")

def test_decisions():
    # Synthetic measurements isolate the decision rule from music quality.
    base = dict(chart=.5, midi=.6, chart_coverage=.5, midi_coverage=.6, basis=["x", "x"],
                excluded=[], warnings=0, hard_gate=True, midi_sha256="a")
    values = {"chart": {"x": .1}, "midi": {"x": .2}}

    def result(**changes):
        scores = dict(base, chart=.6, midi=.7, midi_sha256="b")
        scores.update(changes)
        return review.compare(base, values, scores, values)

    ceiling = review.bounds({"chart": .75, "midi": .75, "chart_coverage": .5, "midi_coverage": .5},
        {side: {"melody.stepwise_ratio": .5, "rhythm.syncopation": .3} for side in ("chart", "midi")},
        {"melody.stepwise_ratio": {"weight": 1}, "rhythm.syncopation": {"weight": 1, "target": .3},
         "missing": {"weight": 2}})
    check(ceiling["chart"]["upper_bound"] == .75 and ceiling["midi"]["excluded"] == ["missing"], "weight math")
    test_metrics = {"rhythm.meter_coherence": .5, "rhythm.syncopation": .5, "expression.velocity_range": .5}
    rhythm = review.bounds({"chart": .5, "midi": .5, "chart_coverage": 1, "midi_coverage": 1},
                           {"chart": test_metrics, "midi": test_metrics},
                           {k: {"weight": 2 if k == "rhythm.syncopation" else 1} for k in test_metrics})["chart"]
    check(abs(rhythm["upper_bound"] - (1.8 + 126/127)/4) < 1e-10, "shared onsets")
    check(rhythm["independent_upper_bound"] == 1, "independent bound")
    changed = review.compare(base,values,base,{"chart":{"replaced":1},"midi":values["midi"]})
    check(not changed["comparable"] and changed["coverage_changes"]["chart"]["lost"]==["x"],"lost metric")
    check(changed["coverage_changes"]["chart"]["gained"]==["replaced"],"gained metric")
    check(result()["status"] == "eligible", "strict dual gain")
    for change in (dict(midi=.6), dict(chart=.49), dict(chart_coverage=.8), dict(hard_gate=False),
                   dict(warnings=1), dict(midi_sha256="a"), dict(excluded=["x"])):
        check(result(**change)["status"] != "eligible", "false positive")
    a = dict(result(), index=1)
    b = dict(result(chart=.9, midi=.61), index=2)
    blocked = dict(a)
    review.check_patch(blocked, [{"pitch": 81}, {"pitch": 81}], {"blocked_keys": [81]})
    check(blocked["status"] == "patch key blocked" and blocked["patch_check"]["blocked_keys"] == [81],
          "061 silent patch key")
    other = dict(b, scores=dict(a["scores"], chart=.6 - 1.15e-8, midi=.65))
    ties = review.near_ties([a, other], [1, 2], .0001)
    check(ties[0]["close_on"] == ["chart"] and not ties[0]["both"], "one-axis tie")
    check(review.near_ties([a, dict(a, index=2)], [1, 2], 0)[0]["both"], "exact tie")
    check(review.rank(a) > review.rank(b), "weaker dimension must matter")
    check(review.rank(a) > review.rank(dict(a, index=3)), "stable tie")


def smoke(folder, seconds):
    src = ROOT / "tests/fixtures/chart/funk-002.mgchart"
    data = src.read_bytes()
    sha = _sha(data)
    # MG-3618 (F11): every review first hashes both binaries for its cache key (mg_evidence review-serve). Measure that
    # here and add it, twice for load, to the budget cases, so they still test the review work and not the hashing.
    started = time.monotonic()
    for exe in ("midigenesis.exe", "midigenesis_studio_core.exe"):
        _file_sha(folder / exe)
    hashing = time.monotonic() - started
    print("binary hashing", round(hashing, 3), "seconds; budget cases get", round(2 * hashing, 3), "more")
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp) / "edits.json"
        cmd = [sys.executable, "-I", str(folder / "chart_review.py" if (folder / "chart_review.py").is_file()
                                      else ROOT / "scripts/experiments/review/chart_review.py"),
               str(src), "--dialect", "funk", "--weights", "funk", "--section", "3", "--lane", "BASS",
               "--lead", "GTL", "--bin-dir", str(folder), "--edits", str(path), "--sha256"]

        def run(edits, limit=30, source_hash=sha, code=0):
            path.write_text(json.dumps(edits), encoding="utf-8")
            start = time.monotonic()
            child = subprocess.run(cmd + [source_hash, "--seconds", str(limit)], capture_output=True, timeout=limit+5)
            elapsed = time.monotonic() - start
            check(child.returncode == code, child.stderr[:350])
            check(src.read_bytes() == data, "source changed")
            check(elapsed < limit + 2, "budget overrun")
            return json.loads(child.stdout if code != 2 else child.stderr), elapsed

        same = {"transpose": 0}
        stale, _ = run([same], source_hash="0"*64, code=2)
        check("stale" in stale["error"], "stale source")
        result, elapsed = run([same, {"transpose": -48}, {"transpose": 12, "note_indices": [1, 1]},
                               {"transpose_degrees": 1, "note_indices": [1]}, {"pitch_range": [60, 71], "note_indices": [1]}])
        check(result["locked_count"] == 2 and result["baseline"]["midi_tracks"] == 28, "routing")
        check(result["lead_track"] == "10 Scratch guitar" and result["completed"] == 5, "scope")
        cmd[-1:-1] = ["--credit", "fixture credit"]
        credited, _ = run([same])
        del cmd[-3:-1]
        exported = Path(temp) / "credited.mid"
        subprocess.run([folder / "midigenesis.exe", "midi-export", src, "--dialect", "funk",
                        "--credit", "fixture credit", "--out", exported], check=True, capture_output=True)
        expected_hash = _sha(exported.read_bytes())
        check(credited["baseline"]["midi_sha256"] == expected_hash != result["baseline"]["midi_sha256"],
              "credit byte identity")
        check(credited["results"][0]["scores"]["midi_sha256"] == expected_hash, "candidate credit")
        lead_index = cmd.index("--lead") + 1
        cmd[lead_index] = "EP"
        cmd[-1:-1] = ["--lead-section", "1"]
        silent, _ = run([same], code=2)
        check("Pinned lead EP in section 1" in silent["error"] and "--lead-section" in silent["error"],
              "silent lead diagnostic")
        cmd[lead_index] = "GTL"
        del cmd[-3:-1]
        rows = result["results"]
        check(rows[0]["status"] == "identical MIDI", "identity")
        check(all(r["status"] == "refused" for r in rows[1:3]), "invalid requests")
        check(all("scores" in r for r in rows[3:]), "both scores missing")
        print("5 decisions, both locks, 28 tracks, stale rejection", round(elapsed, 3))
        cli = folder / "midigenesis.exe"
        catalog = json.loads(subprocess.check_output([cli, "chart-morph", "--catalog"]))["catalog"]
        compatible = [r["id"] for r in catalog if r["enabled"] and r["accepts_shape_notes"]]
        check(len(compatible) >= 6, "incomplete strategy discovery")
        strategies = [{"morph": {"strategy": name, "seed": 7}} for name in compatible if name.startswith(("gv_","ex_"))]
        check(len(strategies)==12 and "gv_ghost_variation" in compatible,"expression and groove coverage")
        change = {"morph": {"changes": [{"index": 1, "start": 1, "duration": 106, "velocity": 110}]}}
        mixed, elapsed = run(strategies + [change, {"transpose": -12, "note_indices": [1]},
                                         {"morph": {"strategy": "not_in_registry", "seed": 7}}])
        check(mixed["completed"] == len(strategies)+3, "mixed batch incomplete")
        check(mixed["results"][-1]["status"] == "refused", "unsupported strategy")
        for r in mixed["results"][:-1]:
            if "scores" not in r:
                print(r["edit"],r["reason"],flush=True)
        check(all("scores" in r for r in mixed["results"][:-1]), "mixed scoring")
        check(mixed["results"][-3]["changes"] == 1, "explicit timing override")
        print("catalog", len(catalog), "mixed", round(elapsed,3), "results",
              [(r["index"], r["status"]) for r in mixed["results"]])
        if mixed["recommendation"]:
            winner = mixed["recommendation"]
            check(winner["index"] == mixed["ranking"][0], "wrong recommendation")
            check(_sha(winner["source"].encode()) == winner["source_sha256"], "integrity")
        check(mixed["recommendation"]["patch_check"]["status"] == "unverified", "missing patch warning")
        profile = Path(temp) / "patch.json"
        profile.write_text(json.dumps(dict(dialect="funk", lane="BASS", patch="fixture", blocked_keys=[33])))
        cmd[-1:-1] = ["--patch-check", str(profile)]
        filtered, _ = run([change])
        check(filtered["results"][0]["status"] == "patch key blocked" and not filtered["ranking"]
              and not filtered["recommendation"], "blocked winner")
        check(filtered["results"][0]["scores"] == mixed["results"][-3]["scores"], "raw scores changed")
        band = dict(key=33, low=110, high=110, db=-114.8)
        patch = dict(dialect="funk", lane="BASS", patch="fixture", velocity_bands=[band], floor_db=-80)
        profile.write_text(json.dumps(patch))
        quiet, _ = run([change])
        check(quiet["results"][0]["status"] == "patch velocity below floor" and not quiet["ranking"], "velocity probe")
        check(quiet["results"][0]["scores"] == filtered["results"][0]["scores"], "patch rewrote score")
        profile.write_text(json.dumps(dict(patch, velocity_bands=[band, band])))
        bad, _ = run([change], code=2)
        check("overlapping" in bad["error"], "ambiguous measurements")
        profile.write_text(json.dumps(dict(dialect="funk", lane="VOX", patch="fixture", blocked_keys=[81])))
        wrong, _ = run([change], code=2)
        check("does not match" in wrong["error"], "wrong lane")
        del cmd[-3:-1]
        # A complete 65-event lane must fit in one comparison. Budget expiry
        # during single-event attribution does not invalidate the primary readback.
        items=[dict(section=3,index=i,velocity=71,group="a" if i<32 else "b") for i in range(1,66)]
        # MG-3644: exact repeats of one change merge once (round 6 counting fix).
        assert len(review.groups({"bundle":items*7+items[:57]},3,"BASS")[0][2]["morph"]["changes"])==65
        cmd[-1:-1]=["--history",str(Path(temp)/"history")]
        linked=[{"bundle":items},{"bundle":items*7+items[:58]}]
        large,_=run(linked,limit=6)
        cmd[-1:-1]=["--resume",large["history_record"]]
        continued,_=run(linked,limit=90)
        del cmd[-5:-1]
        check(continued["resumed"]==2 and continued["attribution_complete"],"resume omission checks")
        check(continued["attribution"]["groups"]["completed"]==2 and
              continued["attribution"]["events"]["completed"]==65,"separate counters")
        check(continued["results"][0]["scores"]==large["results"][0]["scores"],"checkpoint score drift")
        def complete(edits,prior=None,expect=0):
            path.write_text(json.dumps(edits),encoding="utf8")
            argv=cmd+[sha,"--until-complete","--history",str(Path(temp)/"full"),"--workers","2"]
            if prior:
                argv.extend(["--resume",prior])
            child=subprocess.run(argv,capture_output=True,timeout=120)
            check(child.returncode==expect,child.stderr[-360:])
            check(src.read_bytes()==data,"full comparison changed source")
            result=json.loads(child.stderr.splitlines()[-1] if expect else child.stdout)
            if not expect:
                check(not result["timed_out"] and result["primary_complete"] and result["attribution_complete"],
                      "full comparison left pending work")
            return result
        resumed=complete(linked,large["history_record"])
        snapshot=json.loads(subprocess.check_output(cmd[:3]+["--progress",resumed["checkpoint"]]))
        check(snapshot["groups"]["returned"]==2 and snapshot["events"]["returned"]==65
              and snapshot["attribution"]["pending"]==0,"checkpoint counts after resume")
        check(resumed["proof"]==continued["proof"],"parallel omission checkpoint drift")
        run([same],limit=91,code=2)
        whole,too_many=large["results"]
        check(large["primary_complete"] and whole["scores"]["midi_tracks"]==28,"65-event bundle")
        check(too_many["status"]=="refused" and "512" in too_many["reason"],"513-event refusal")
        check(len(whole["remove_group"])==2,"phrase omissions before individual notes")
        a = dict(section=2, index=1, velocity=71)
        b = dict(section=3, index=1, velocity=70)
        pair = {"bundle": [a, b]}
        bundled, _ = run([pair, {"bundle": [b, a]}, {"bundle": [a, a]}, {"bundle": [a]}, {"bundle": [b]}])
        ab, ba, invalid, single_a, single_b = bundled["results"]
        check(ab["scores"] == ba["scores"] and ab["sections"] == [2,3], "order-independent multi-section edit")
        check(bundled["outcomes"] == dict(scored=3, refused=1, duplicate=1, failed=0, pending=0), "outcome totals")
        check(invalid["status"] == "refused" and bundled["attribution"]["completed"] == 6, "attribution count")
        for key in ("chart", "midi"):
            expected = ab["scores"][key] + bundled["baseline"][key] - single_a["scores"][key] - single_b["scores"][key]
            check(abs(expected - ab["interaction"][key]) < 1e-12, "interaction")
        for omit, other in zip(ab["remove_one"], (single_b, single_a)):
            for key in ("chart", "midi"):
                check(omit["scores"][key] == other["scores"][key], "incorrect omission")
                check(omit["gain_with_change"][key] == ab["scores"][key] - other["scores"][key], "sign")
        for key in ("chart", "midi"):
            upper = ab["scores"]["bounds"][key]
            check(ab["scores"][key] <= upper["upper_bound"] <= 1, "optimistic ceiling")
        check(all(v > 0 for v in bundled["seconds"].values()), "time split")
        group = {"bundle": [dict(a, group="linked"), dict(b, group="linked"), dict(a, index=2)]}
        grouped, _ = run([group])
        check(grouped["primary_complete"] and grouped["attribution_complete"], "completion flags")
        path.write_text(json.dumps([group,group]),encoding="utf8")
        def stage(mode,prior=None,*rows):
            argv=cmd+[sha,"--history",str(Path(temp)/"staged"),"--diagnostics",mode]
            if prior:
                argv+=["--resume",prior["history_record"]]
            for i in rows:
                argv+=["--diagnostic-row",str(i)]
            return json.loads(subprocess.check_output(argv,timeout=35))
        first=stage("primary")
        check(first["primary_complete"] and not first["attribution_complete"] and
              first["requested_work_complete"] and not first["timed_out"] and
              first["progress"]["deferred"]=={"groups":4,"events":6},"primary-only work")
        middle=stage("groups",first,2)
        check(middle["resumed"]==2 and middle["requested_work_complete"] and
              middle["progress"]["deferred"]=={"groups":2,"events":6} and
              middle["results"][1]["remove_group"]==grouped["results"][0]["remove_group"]
              and not middle["results"][0].get("remove_group"),"selected group scope")
        last=stage("full",middle)
        check(last["attribution_complete"] and last["attribution"]["completed"]==10 and
              first["ranking"]==middle["ranking"]==last["ranking"] and
              first["recommendation"]==last["recommendation"] and
              last["results"][0]["scores"]==grouped["results"][0]["scores"],"resume drift")
        parallel=complete([group])
        check(parallel["verified_steps_reused"]>0 and parallel["proof"]==grouped["proof"],
              "verified prefix changed results")
        restart=complete([group],parallel["checkpoint"])
        check(restart["resumed"]==1 and restart["proof"]==grouped["proof"],"progress file drift")
        check("changed" in complete([pair],parallel["checkpoint"],2)["error"],"changed bundle accepted")
        removed = grouped["results"][0]["remove_group"]
        check([o["by"] for o in removed] == ["section", "group"], "grouping modes")
        check(removed[0]["scores"]["chart"] == single_b["scores"]["chart"], "section omission")
        check("gain_with_change" in removed[1] and grouped["attribution"]["completed"] == 5, "group omission")
        print("bundle A/B/AB, omission and patch checks passed", bundled["outcomes"])
        partial, elapsed = run((strategies + [same])*min(32, 256//(len(strategies)+1)), limit=seconds + 2 * hashing)
        check(partial["completed"] + partial["pending"] == partial["requested"], "missing outcomes")
        if partial["timed_out"]:
            check(partial["pending"] > 0, "deadline without pending work")
        else:
            check(partial["pending"] == 0 and partial["cache"]["hits"] > 0, "early return without cache hits")
        forced, _ = run([pair]*20, limit=1.5 + 2 * hashing)
        check(forced["timed_out"] and forced["pending"] > 0, "timeout")
        if partial["recommendation"]:
            check(partial["recommendation"]["index"] == partial["ranking"][0] <= partial["completed"],
                  "only recommend a completed candidate")
        print("budget", seconds, "seconds, wall", round(elapsed, 3), "completed", partial["completed"])


if __name__ == "__main__":
    diagnostic_checks()
    test_decisions()
    smoke(Path(sys.argv[1]).resolve(), float(sys.argv[2]) if len(sys.argv) > 2 else 1.5)
