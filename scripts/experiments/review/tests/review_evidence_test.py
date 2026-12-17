"""Integration checks for supplied-edit review. No model, playback or project writes."""
import json
from pathlib import Path
import random
import shutil
import subprocess
import sys
import tempfile
import wave
import os  # MG-3618 (F11): hashes come from mg_evidence review-serve in the binary folder
os.environ.setdefault("MG_BIN_DIR", str(Path(sys.argv[1]).resolve()))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from review_evidence import bytes_hash as _sha  # noqa: E402

ROOT = Path(__file__).resolve().parents[4]
BIN = Path(sys.argv[1]).resolve()
SCRIPT = BIN/"chart_review.py" if (BIN/"chart_review.py").exists() else ROOT/"scripts/experiments/review/chart_review.py"
SRC = ROOT/"tests/fixtures/chart/funk-002.mgchart"
SHA = _sha(SRC.read_bytes())


def run(edits, plan, *args):
    (tmp/"edits.json").write_text(json.dumps(edits))
    (tmp/"plan.json").write_text(json.dumps(plan))
    cmd = [sys.executable, "-I","-B",SCRIPT,SRC,"--sha256",SHA,"--lane","BASS","--section","3",
           "--lead","GTL","--dialect","funk","--weights","funk","--bin-dir",BIN,
           "--plan",tmp/"plan.json","--edits",tmp/"edits.json",*args]
    proc = subprocess.run(cmd,capture_output=True,timeout=36)
    assert proc.returncode == 0, proc.stderr[:500]
    assert SHA == _sha(SRC.read_bytes())
    return json.loads(proc.stdout)


def diagnostic_checks():
    sys.path.insert(0,str(SCRIPT.parent))
    import review_evidence as ev
    from itertools import product
    import chart_review as cr
    from types import SimpleNamespace
    anchor=dict(request=dict(notes=[dict(start=40,duration=102,pitch=50,velocity=55)],scope_sha256="a"*64,
                             lane="A",section=2),begin_tick=480,end_tick=960)
    peer=dict(request=dict(notes=[dict(start=157,duration=10,pitch=60,velocity=70)],scope_sha256="b"*64,
                           lane="B",section=2),begin_tick=480,end_tick=960)
    runner=SimpleNamespace(scope=lambda *args:peer)
    ref=dict(lane="B",section=2,index=1)
    def resolve(**kwargs):
        return cr.directed_step(runner,None,anchor,dict(morph=dict(changes=[dict(index=1,**kwargs)])))["morph"]["changes"][0]
    assert resolve(octaves=1,gap_to=dict(ref,ticks=31),accent_from=dict(ref,delta=-5))==dict(index=1,pitch=62,duration=86,velocity=65)
    assert resolve(start_delta=4,release_delta=0)==dict(index=1,start=44,duration=98)
    for wrong in (dict(octaves=1,pitch=62),dict(velocity_delta=-55),dict(scope_sha256="c"*64),dict(gap_to=dict(ref,ticks=300))):
        try:
            resolve(**wrong)
        except ValueError:
            continue
        raise AssertionError("unsafe directed edit accepted")
    conductor={"other":[(480,255,81,(1000000).to_bytes(3,"big"))]}
    e=dict(before=dict(start=470,duration=20,velocity=80),after=dict(start=480,duration=10,velocity=82),index=1)
    seconds=ev.event_times(conductor)
    assert cr.tick_at_offset(seconds,470,31.25,0,960)==490
    assert cr.tick_at_offset(seconds,490,-31.25,0,960)==470
    runner.seconds_at=seconds
    assert resolve(start_delta_ms=1000/480,release_delta_ms=0)["duration"]==101
    start=dict(lane="A",section=2,index=1)
    link={"kind":"gap","from":start,"to":ref}
    scopes={("A",2):anchor,("B",2):peer}
    plan=dict(timing_links=[link])
    def move(part,amount):
        n=part["request"]["notes"][0]
        return dict(track=part["request"]["lane"],lane=part["request"]["lane"],section=2,begin=480,
                    events=[dict(index=1,before=n,after=dict(n,start=n["start"]+amount))])
    ev.timing_guards(plan,scopes,[move(anchor,1),move(peer,1)],{})
    for guards in (plan,dict(keep_control_order=True)):
        try:
            ev.timing_guards(guards,scopes,[move(anchor,1)],{"A":{"controls":[(521,7,1)]}})
        except ValueError:
            continue
        raise AssertionError("unprotected timing shift")
    peer["request"]["notes"][0]["start"]=40
    link["kind"]="unison"
    ev.timing_guards(plan,scopes,[move(anchor,1),move(peer,1)],{})
    try:
        ev.timing_guards(plan,scopes,[move(anchor,1)],{})
        raise AssertionError("unison separated")
    except ValueError:
        pass
    assert ev.motion_check([dict(lane="A",section=2,events=[e],begin=0)],{"conductor":conductor},
                           {"*":{"max_velocity_delta":1}})["violations"]==1
    measured=ev.motion_check([dict(lane="A",section=2,events=[e],begin=0)],{"conductor":conductor},
                             {"*":{"max_start_ms":15},"A":{"min_duration_ratio":.8}})
    assert abs(measured["max_start_ms"]-1000/96)<1e-7 and measured["max_release_ms"]==0
    assert measured["violations"]==1 and measured["first"]["field"]=="min_duration_ratio"
    # Order-statistic bound must agree with exhaustive endpoint choices.
    values=[8,22,40,65,97,115,120]*5
    notes=[dict(start=i*50,duration=10,pitch=60,velocity=v) for i,v in enumerate(values)]
    part=dict(begin_tick=0,end_tick=1920,context=dict(channel=0,metres=[dict(start=0)]),
              request=dict(notes=notes,locked_notes=[]))
    tracks={"A":dict(notes=[(*ev.tuple4(n),0) for n in notes])}
    base=dict(velocity=ev.velocity_snapshot(tracks),bounds={k:dict(bottlenecks=[]) for k in ("chart","midi")})
    bound=ev.velocity_bounds(tracks,part,[1,2,3],base,.9)
    def span(v):
        ordered=sorted(v)
        return ordered[len(v)*95//100]-ordered[len(v)*5//100]
    assert bound["maximum_joint_span"]==max(span(list(p)+values[3:]) for p in product((1,127),repeat=3))
    part["request"].update(lane="TEST",section=1,scope_sha256="a"*64)
    plan=dict(velocity_limits=[8,112],locks=[dict(lane="TEST",section=1,index=2)])
    limited=ev.velocity_bounds(tracks,part,[1,2,3],base,.9,plan)
    assert limited["eligible_attacks"]==2 and limited["excluded"]==1
    assert limited["maximum_joint_span"]==max(span([a,22,b]+values[3:]) for a,b in product((8,112),repeat=2))
    plan["all_lanes"]=["velocity"]
    assert ev.velocity_bounds(tracks,part,[1,2,3],base,.9,plan)["maximum_joint_span"]==span(values)
    edits=[dict(n) for n in notes]
    edits[0]["duration"]+=3
    bar=ev._bar_detail(part,edits)[0]
    assert bar["occupied_rests"]==[[10,13]] and bar["lost_rest_ticks"]==3
    a={"id":(0,0,0,0)}
    assert ev._difference(a,{"id":(0,3,5,2)},True) is not None
    assert ev._difference(a,{"id":(1,0,0,0)},True) is None
    assert ev._difference(a,{"id":(0,0,0,3)},True) is None
    track="17 Trumpet"
    before={"conductor":{"other":[]} ,track:{"notes":[(0,10,87,100,0)]}}
    after={"conductor":{"other":[]} ,track:{"notes":[(n*960,10,87,100,0) for n in range(39,48)]}}
    policy=ev.lane_remarks({track:[50,86]},before,after)
    assert policy["introduced"]==9 and policy["tracks"][0]["first_seconds"]==39
    assert policy["tracks"][0]["resolved"]==1 and policy["tracks"][0]["highest"]==87
    assert not ev.lane_remarks({track:[50,86]},after,after)["introduced"]
    print("range bound, sub-grid rest loss and contrast checks OK")


def check():
    a = dict(section=3,index=1,velocity=110,group="A")
    b = dict(section=2,lane="CLAV",index=2,velocity=74,group="B")
    edits = [dict(bundle=[a,b])]
    plan = dict(goal=.9, hypothesis="linked hand edits",repeat=True,
                windows=[dict(lane="BASS",section=3,label="A"),dict(lane="CLAV",section=2,label="B")])
    preview = run(edits, plan, "--scope-only")
    assert len(preview["scopes"]) == 2
    event_id = preview["scopes"][0]["events"][0]["id"]
    lock = dict(lane="BASS",section=3,id=event_id,fields=["velocity"])
    denied = run(edits,dict(plan, locks=[lock]))
    assert denied["results"][0]["status"]=="refused"
    plan["locks"] = [dict(lock,fields=["start","pitch","release"])]
    baseline = run(edits,plan,"--history",tmp/"history")
    row = baseline["results"][0]
    assert "scores" in row, row.get("reason")
    assert len(row["remove_one"])==2 and "interaction" in row
    assert baseline["control"]["repeated"] and baseline["control"]["noop_midi"]
    assert len(row["windows"]) == 2 and row["evidence"][0]["events"][0]["id"]==event_id
    assert len(row["evidence"])==2 and row["evidence"][0]["patch_evidence"][0]["attack"]
    saved=json.loads(subprocess.check_output([sys.executable,"-I","-B",SCRIPT.with_name("review_evidence.py"),
                                              baseline["history_record"]]))
    assert saved["source_sha256"]==SHA and saved["requested"]==1
    again=run(edits,plan,"--history",tmp/"history")
    assert again["cache"]["hits"]>0 and again["proof"]==baseline["proof"]
    resumed=run(edits,plan,"--resume",baseline["history_record"])
    assert resumed["resumed"]==1 and resumed["proof"]==baseline["proof"]
    replay=run(edits,plan,"--replay",baseline["history_record"])
    assert replay["replay"]["match"], replay["replay"]
    drift=run(edits,dict(plan,goal=.91),"--replay",baseline["history_record"])
    assert not drift["replay"]["match"] and drift["recommendation"] is None
    partial=run(edits*8,{}, "--seconds","1.4","--history",tmp/"partial")
    assert partial["timed_out"] and partial["pending"]>0
    continued=run(edits*8,{}, "--resume",partial["history_record"])
    assert continued["completed"]==8 and continued["resumed"]==partial["completed"]
    assert continued["attribution"]["pending"]==0
    assert len(row["localized_effects"])>=2
    assert all(t["events"] and "metric_delta" in t for t in row["localized_effects"])
    assert row["bar_summary"]["bars_with_flags"]>=1 and row["worst_bar"]
    assert baseline["unique_score_pairs"]==1 and baseline["metric_vectors"]["chart"]==1
    assert "weighted_changes" in row and row["bar_summary"]["occupied_rest_ticks"]>=0
    print("linked lanes, per-field locks, contexts, omissions, repeat control, cache and drift OK")

    calibration=dict(kit="kit",plugin_state="state",articulation="normal",id="probe",date="2026-12-16",offset=12,gain_db=0)
    profile=tmp/"patch.json"
    profile.write_text(json.dumps(dict(dialect="funk",lane="BASS",patch="test",calibration=calibration,
                                      velocity_bands=[dict(key=45,low=110,high=110,db=-114.8)],floor_db=-80)))
    test = dict(kit=dict(BASS=calibration),profiles=dict(BASS=str(profile)))
    one = [dict(bundle=[dict(a,start=1,duration=106)])]
    quiet=run(one,test)["results"][0]
    assert quiet["status"]=="calibrated patch refusal",quiet["status"]
    probe=quiet["evidence"][0]["patch_evidence"][0]
    assert probe["trigger"]==45 and probe["written"]==33
    profile.write_text(json.dumps(dict(dialect="funk",lane="BASS",patch="test",calibration=calibration,
        responses=[dict(id="short",key=45,when={"duration":[105,106],"velocity":[110,110]},db=-114.8),
                   dict(id="normal",key=45,when={"duration":[107,109],"velocity":[105,115]},db=-26)],floor_db=-80)))
    probed=run(one,test)["results"][0]["evidence"][0]["patch_evidence"][0]
    assert probed["response_changed"] and probed["response_id"]=="short" and probed["prior_probe_db"]==-26
    assert probed["attack_seconds"] < probed["isolated_until_seconds"] <= probed["release_seconds"]
    test["kit"]["BASS"]=dict(calibration,plugin_state="other")
    unknown=run(one,test)["results"][0]
    assert unknown["patch_check"]["status"]=="unverified" and unknown["status"]=="eligible"
    valid=run(one,{},"--history",tmp/"history")
    blocked=run(one,{"lane_ranges":{preview["scopes"][0]["track"]:[34,127]}})
    assert blocked["results"][0]["status"]=="new lane range remark" and not blocked["recommendation"]
    assert blocked["results"][0]["scores"]==valid["results"][0]["scores"]
    assert blocked["results"][0]["patch_check"]["status"]=="unverified"
    restored=run(one,{},"--resume",valid["history_record"])
    assert restored["recommendation"]==valid["recommendation"]
    assert valid["counts"]["distinct_eligible_midi"]==1 and valid["leader_changes"][0]["seconds"]>0
    file=tmp/"take.mgchart"
    file.write_bytes(valid["recommendation"]["source"].encode())
    supplied=dict(path=str(file),sha256=_sha(file.read_bytes()),changes=one[0]["bundle"])
    tested=run([dict(alternative=supplied)],{})
    assert tested["results"][0]["scores"]==valid["results"][0]["scores"]
    supplied["sha256"]="0"*64
    rejected=run([dict(alternative=supplied)],{})
    assert rejected["results"][0]["status"]=="refused"
    print("calibration offset, stale state and supplied TAKE proof OK")
    if shutil.which("ffmpeg"):
        # Nonmusical noise for a local metering control.
        noise=tmp/"control.wav"
        with wave.open(str(noise),"wb") as w:
            w.setparams((2,2,48000,0,"NONE",""))
            w.writeframes(random.Random(7).randbytes(48000*4))
        item=dict(wav=str(noise),sha256=_sha(noise.read_bytes()),kit="fixture",mix="fixture",
                  origin=0,midi_sha256=valid["baseline"]["midi_sha256"])
        stems=dict(item,target_stem=item,backing_stem=item)
        pair=dict(index=1,before=stems,after=stems,start=0,seconds=1,rests=[[.1,.2]],attacks=[[.3,.4]])
        audio=run([{"transpose":0}],dict(audio=[pair,dict(pair,after=dict(item,mix="different"))]))["audio"]
        assert "before" in audio[0],audio
        assert audio[0]["masking"]["before"]["mean_backing_minus_target_db"] == 0
        assert audio[0]["before"]==audio[0]["after"] and audio[1]["status"]=="inconclusive"
        # Expand identical noise into signed 24-bit PCM without changing sample levels.
        with wave.open(str(noise),"rb") as w:
            raw=w.readframes(w.getnframes())
        other=tmp/"noise24.wav"
        buf=bytearray(len(raw)*3//2)
        buf[1::3]=raw[::2]
        buf[2::3]=raw[1::2]
        with wave.open(str(other),"wb") as w:
            w.setparams((2,3,48000,0,"NONE",""))
            w.writeframes(buf)
        before=dict(item,origin=probe["attack_seconds"]-.1)
        after=dict(before,wav=str(other),sha256=_sha(other.read_bytes()),
                   midi_sha256=valid["results"][0]["scores"]["midi_sha256"])
        cue=dict(index=1,before=before,after=after,event=dict(lane="BASS",section=3,index=1),
                 start=before["origin"],seconds=.8)
        aligned=run(one,dict(audio=[cue]))["audio"][0]
        assert aligned["status"]=="measured", aligned
        assert aligned["event_window"][1] == probe["isolated_until_seconds"]
        assert aligned["after"]["pcm_bits"]==24 and aligned["before"]["peak_dbfs"]==aligned["after"]["peak_dbfs"]
        print("nonmusical 16/24-bit WAV parity, bounded cue and mismatched mix rejection OK")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as folder:
        tmp = Path(folder)
        diagnostic_checks()
        check()
